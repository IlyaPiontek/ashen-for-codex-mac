"""An isolated negative control, never eligible for film approval."""
import time
from PIL import Image, ImageDraw, ImageFont
from .core import atomic,directory,fail,inputs,local,read
from .history import correct,draw,snapshot
from .media import report

def run(project,base):
    cfg,spec,_ = inputs(project)
    test = read(local(project,'Scene/contact-test.json'))
    group,foot,floor = (test[k] for k in ('group','foot','floor'))
    spec.update(camera=test['camera'],shot=spec['shot']+'-contact',motion=[],imports=[],
                parts=[p for p in spec['parts'] if p['id']==floor or
                       (p.get('group')==group and p['id'] not in test['exclude'])],
                constraints=dict(visible=[foot],contact=[[foot,floor,test['limit_mm']]]),
                offsets={group:[0,0,test['fault_mm']]})
    cfg = dict(cfg,frames=1,cuts=[0])
    out = directory(base,'contact')
    result = []
    matched = Image.new('RGB',(960,636),'#13191f')
    draw_text = ImageDraw.Draw(matched)
    for i,phase in enumerate(['raised','repaired']):
        start = time.monotonic()
        path,m = snapshot(project,out,(cfg,spec))
        draw(path,m,'preview',[1],fixture=True)
        report(path,m,'preview',[1],start,draw_seconds=time.monotonic()-start)
        check = read(path/'checks.json')
        gap = check['frames'][0]['gaps'][foot]
        if (bool(check['errors'])!=(phase=='raised') or
            abs(gap-(test['fault_mm'] if i==0 else 0))>test['limit_mm']):
            fail(f'Unexpected contact result {gap}')
        result.append(dict(phase=phase,object=foot,gap_mm=gap,errors=check['errors'],
                           revision=path.name,image=f'{path.name}/preview/0001.png'))
        if not i:
            op = dict(type='translate_mm',object=group,axis='Z',delta=-gap)
            correct(spec,op)
            result[0]['correction'] = op
        with Image.open(path/'preview/0001.png') as im:
            matched.paste(im.crop((0,160,960,440)),(0,318*i+38))
            draw_text.text((18,318*i+7),f'{phase.upper()}     /     {foot}     /     {gap:.3f} mm',
                           fill='#ffdbab',font=ImageFont.load_default(size=18))
    matched.save(out/'matched.png')
    atomic(out/'measurements.json',result)
    print(result)


