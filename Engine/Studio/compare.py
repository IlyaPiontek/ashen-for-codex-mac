"""Matched native crops, controls and reproducible request templates."""
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
from .core import atomic,digest,directory,fail,local,read,sha
from .history import get_manifest,revisions,safe_tree

def comparison(base,names,preset,frames,box):
    paths = {p.name:p for p in revisions(base)}
    if any(n not in paths for n in names):
        fail('Unknown revision')
    a,b = (paths[n] for n in names)
    for p in (a,b):
        safe_tree(p)
    before,after = get_manifest(a),get_manifest(b)
    if before['film'][preset]!=after['film'][preset] or before['film']['fps']!=after['film']['fps']:
        fail('Compare matching presets and clocks')
    w = after['film'][preset]['width']
    h = w*9//16
    x,y,r,t = box or (0,0,w,h)
    if not (0<=x<r<=w and 0<=y<t<=h):
        fail('Crop must be inside the picture')
    out = directory(b,'comparisons')
    font = ImageFont.load_default(size=17)
    for f in frames:
        match = Image.new('RGB',(2*(r-x),t-y+36),'#11191e')
        label = ImageDraw.Draw(match)
        inputs = []
        for i,path in enumerate((a,b)):
            name = f'{preset}/{f:04}.png'
            image = local(path,name)
            original = sha(image)
            if read(path/'cache.json')[preset]['files'].get(name)!=original:
                fail(f'{path.name} frame {f} needs repair')
            with Image.open(image) as picture:
                match.paste(picture.crop((x,y,r,t)),(i*(r-x),36))
            inputs.append(original)
            label.text((i*(r-x)+10,8),f'{path.name}    /    {f:03}',font=font,fill='#ffdbab')
        key = digest(inputs,box)[:12]
        file = out/f'{a.name}-{b.name}-{preset}-{f:04}-{key}.png'
        if not file.exists():
            temp = out/'.saving.png'
            match.save(temp)
            temp.replace(file)
        atomic(file.with_suffix('.json'),dict(inputs=inputs,box=box,frame=f,preset=preset))
        print(file)

def template(folder):
    q = read(folder/'queue.json')
    data = {field:q[field] for field in ('shot','revision','preset','evidence','frames','evidence_ids')}
    data.update(verdict='pending_visual_review',reviewer='',severity='',object='',finding='',
                cause='',operation=None,recheck='',usage=dict(calls=0,images=[],repeated=0,
                input=None,cached_input=None,output=None,image_tokens=None,reasoning=None))
    path = folder/f"form-{q['evidence'][:12]}.json"
    if not path.exists():
        atomic(path,data)
    print(path)
