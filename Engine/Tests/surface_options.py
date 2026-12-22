"""One-frame smoke test. Run with the Mac graphics session available."""
import json
from pathlib import Path
import tempfile
import shutil
import sys
import numpy as np
from PIL import Image

engine = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(engine))
import renderer

with tempfile.TemporaryDirectory() as sandbox:
    project = Path(sandbox)/'Default'
    shutil.copytree(engine.parent/'Templates'/'Starter',project)
    config=json.loads((project/'film.json').read_text())
    gpu=renderer.Renderer(project, config, 320, 1, 1, 0)
    assert gpu.hdr.dtype=='f2' and gpu.decal is None
    data=np.frombuffer(gpu.frame(0),dtype=np.uint8)
    assert data.size==320*180*3 and data.std()>5
    del gpu
    # Bind an image accessed only in the final pass.
    (project/'Look').mkdir(exist_ok=True)
    (project/'Look'/'post.frag').write_text("""
uniform sampler2D source,decal;
uniform float blend;
in vec2 uv;
out vec4 result;
void main(){
    result=vec4(texture(decal,uv).rgb+.0001*texture(source,uv).rgb,blend);
}
""")
    config.update(full_precision_depth=True,decal='calibration.png')
    Image.new('RGB',(4,4),(51,102,153)).save(project/config['decal'])
    gpu=renderer.Renderer(project, config, 320, 1, 1, 0)
    assert gpu.hdr.dtype=='f4' and gpu.decal is not None
    data=np.frombuffer(gpu.frame(0),dtype=np.uint8).reshape(-1,3)
    assert abs(data.mean(axis=0)-[51,102,153]).max()<2
    assert not gpu.surface_maps
    del gpu
    # Surface-only maps use separate units from the existing post decal.
    config.update(surface_maps={'ink':'calibration.png','unused':'unused.png'})
    source=renderer.shader(project, 'surface.frag')
    end=source.rfind('}')
    assert end>0
    import re
    dest=re.search(r'out\s+vec4\s+(\w+)\s*;',source)[1]
    (project/'Look'/'surface.frag').write_text('uniform sampler2D ink;\n'+source[:end]+
           f'\n{dest}.rgb+=texture(ink,vec2(.5)).rgb*.025;\n'+source[end:])
    gpu=renderer.Renderer(project, config, 320, 1, 1, 0)
    assert list(gpu.surface_maps)==[7] and gpu.pr['ink'].value==7
    assert gpu.post['decal'].value==6
    gpu.frame(0)
    assert gpu.ctx.error=='GL_NO_ERROR'
    print('Default material, full depth, post decal and optional surface map passed.')
    # An opt-in variant can share one map across passes and declare its
    # own post texture. Unused maps should never need to exist on disk.
    del gpu
    config['specialise_surface_modes']=[0]
    config['surface_maps']['caption']='calibration.png'
    post=project/'Look'/'post.frag'
    post.write_text("""
#if !defined(ASHEN_MODE) || ASHEN_MODE != 0
#error Missing selected mode
#endif
uniform sampler2D ink,caption,source;
uniform float blend;
in vec2 uv;
out vec4 result;
void main(){
    result=vec4(.5*(texture(ink,uv).rgb+texture(caption,uv).rgb)+.0001*texture(source,uv).rgb,blend);
}
""")
    gpu=renderer.Renderer(project, config, 320, 1, 1, 0)
    assert list(gpu.surface_maps)==[7,9]
    assert gpu.pr['ink'].value==gpu.post['ink'].value==7
    assert gpu.post['caption'].value==9
    data=np.frombuffer(gpu.frame(0),dtype=np.uint8).reshape(-1,3)
    assert abs(data.mean(axis=0)-[51,102,153]).max()<2
    assert gpu.ctx.error=='GL_NO_ERROR'
    print('Mode selection, shared map and separate post map passed.')
