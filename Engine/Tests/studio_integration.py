"""Destructive test inputs are confined to a new benchmark job. No network or API."""
import argparse
from copy import deepcopy
from pathlib import Path
import shutil
import sys
import time

from PIL import Image,ImageChops,ImageStat
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import cli
from Studio.core import atomic,directory,inputs,read,sha,verify
from Studio.history import draw,history,revisions,get_manifest,snapshot,revise,usage,locked
from Studio.media import analyze,measure,sequence,selected,report,sheet
from Studio.review import approved,submit,queue

def flash(path,m,out):
    cfg = m['film']
    preset = 'preview'
    w = cfg[preset]['width']
    policy = m['recipe']['policy']
    folder = directory(out,'flash')
    # Copy on write: store only the replacement plus the original sequence hashes.
    f = next(i for i in range(cfg['frames']//3,cfg['frames']) if i not in selected(cfg,policy))
    source = path/preset
    with Image.open(source/f'{f:04}.png') as im:
        ImageChops.add(im.convert('RGB'),Image.new('RGB',im.size,(120,120,120))).save(folder/f'{f:04}.png')
    def images():
        for i in range(1,cfg['frames']+1):
            yield from sequence(folder if i==f else source,[i],(w,w*9//16))
    rows = measure(images())
    flags = analyze(rows,cfg,policy)
    control = analyze(rows,dict(cfg,cuts=sorted(set(cfg['cuts']+[f-1,f]))),policy)
    assert any(r['inspect']==[f-1,f,f+1] for r in flags)
    assert not any(r['frame'] in (f,f+1) for r in control)
    for i in (f-1,f+1):
        shutil.copyfile(source/f'{i:04}.png',folder/f'{i:04}.png')
    sheet(folder,[f-1,f,f+1])
    atomic(folder/'scan.json',dict(frame=f,flags=flags,cut_control=control,rows=rows,
                                  source=read(path/'cache.json')[preset]))
    return dict(injected=f,selected=flags,cut_control=control)

def negative_controls(project,path,m,out):
    # A disposable source tree and revision history exercise the public edit protocol.
    temp = directory(out,'copy')
    for name in ('Scene','Production'):
        shutil.copytree(project/name,temp/name)
    shutil.copyfile(project/'film.json',temp/'film.json')
    shutil.copytree(project/'Renders/doctor',temp/'Renders/doctor')
    base = history(temp,m['shot'])
    root = base/path.name
    shutil.copytree(path,root,ignore=shutil.ignore_patterns('master','uhd','bench','*.log'))
    assert approved(root,m,'preview')
    logs = {}
    operation = dict(type='light_size',object='Strip',factor=1.15)
    try:
        revise(temp,base,dict(revision='r000',operation=operation))
    except ValueError as err:
        assert 'Stale' in str(err)
        logs['stale']=str(err)
    else:
        raise AssertionError('stale revision accepted')
    # Corruption here must neither count as a hit nor modify the real source.
    damaged = root/'preview/0033.png'
    original = sha(damaged)
    damaged.write_bytes(b'bad')
    try:
        approved(root,m,'preview')
    except ValueError as err:
        logs['corrupt_rejected']=str(err)
    else:
        raise AssertionError('corruption undetected')
    new = draw(root,m,'preview',list(range(1,97)))
    assert new==[33] and sha(path/'preview/0033.png')==original
    logs['repaired']=new
    logs['identical_repair']=sha(damaged)==original
    recipe = temp/m['film']['studio']
    spec = read(recipe)
    spec['brief']['intent']+=' Check port cap edges.'
    atomic(recipe,spec)
    brief,other = snapshot(temp,base)
    assert m['keys']==other['keys'] and m['source']!=other['source']
    assert not draw(brief,other,'preview',list(range(1,97)))
    assert not approved(brief,other,'preview')
    # Existing decoded files may be shared for identical pixels, never the decision.
    delivery = read(root/'preview/delivery.json')
    if logs['identical_repair']:
        for name in list(delivery['files'])+['delivery.json']:
            shutil.copyfile(root/'preview'/name,brief/'preview'/name)
        assert queue(brief,other,'preview')=='pending_visual_review'
    logs['brief']=dict(verified=96,status='pending_visual_review')
    ref = temp/'Scene/angle.png'
    shutil.copyfile(path/'preview/0001.png',ref)
    spec['brief']['references']=['Scene/angle.png']
    atomic(recipe,spec)
    p1,m1 = snapshot(temp,base)
    shutil.copyfile(path/'preview/0096.png',ref)
    p2,m2 = snapshot(temp,base)
    assert m1['source']!=m2['source'] and m1['keys']==m2['keys'] and not approved(p2,m2,'preview')
    logs['reference_changed']=True
    edit = revise(temp,base,dict(revision=p2.name,operation=operation))
    edit_m = get_manifest(edit)
    assert edit_m['keys']['scene']!=m2['keys']['scene']
    assert edit_m['keys']['simulation']==m2['keys']['simulation']
    start = time.monotonic()
    changed = draw(edit,edit_m,'preview',[1,48,96])
    report(edit,edit_m,'preview',changed,start,draw_seconds=time.monotonic()-start)
    assert changed==[1,48,96]
    assert not approved(edit,edit_m,'preview')
    sheet(edit/'preview',changed)
    crops = Image.new('RGB',(960,570))
    for j,f in enumerate(changed):
        for i,d in enumerate((path,edit)):
            with Image.open(d/f'preview/{f:04}.png') as im:
                crops.paste(im.crop((460,175,940,365)),(i*480,j*190))
    crops.save(out/'lighting-comparison.png')
    logs['edit']=dict(path=edit.name,operation=operation,rendered=changed,approval=False,
                      reused=read(edit/'usage.json')['events'][1]['stages'])
    for _ in range(2):
        edit = revise(temp,base,dict(revision=edit.name,operation=operation))
    try:
        revise(temp,base,dict(revision=edit.name,operation=operation))
    except ValueError as err:
        assert 'cap' in str(err)
        logs['iteration_limit']=str(err)
    else:
        raise AssertionError('iteration cap ignored')
    return logs

def clean(project,path,m,out):
    frames = [1,48,96]
    base = directory(out,'uncached')
    fresh,fresh_m = snapshot(project,base)
    assert fresh_m['source']==m['source']
    start = time.monotonic()
    assert draw(fresh,fresh_m,'master',frames)==frames
    report(fresh,fresh_m,'master',frames,start,draw_seconds=time.monotonic()-start)
    rows = []
    for f in frames:
        a,b = [d/f'master/{f:04}.png' for d in (path,fresh)]
        with Image.open(a) as x,Image.open(b) as y:
            diff = ImageChops.difference(x.convert('RGB'),y.convert('RGB'))
            mae = float(np.mean(ImageStat.Stat(diff).mean))
            peak = max(pair[1] for pair in diff.getextrema())
            rows.append(dict(frame=f,identical_png=sha(a)==sha(b),mae_rgb8=mae,peak_rgb8=peak))
            if peak:
                diff.save(out/f'difference-{f}.png')
    atomic(out/'comparison.json',rows)
    if any(row['mae_rgb8']>.25 or row['peak_rgb8']>12 for row in rows):
        raise ValueError('Investigate pixel regression before accepting')
    return rows

if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('action',choices=['flash','controls','clean'])
    args = parser.parse_args()
    project = cli.film_path('Stroke')
    base = history(project,inputs(project)[1]['shot'])
    with locked(base):
        path = revisions(base)[0]
        m = get_manifest(path)
        out = directory(directory(base,'bench'),f'{args.action}-{time.time_ns()}')
        print(out,flush=True)
        if args.action=='flash':
            result = flash(path,m,out)
        elif args.action=='controls':
            result = negative_controls(project,path,m,out)
        else:
            result = clean(project,path,m,out)
        atomic(out/'result.json',result)
        print(result)
