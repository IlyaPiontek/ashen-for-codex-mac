"""CLI for explicit, reviewable local Blender jobs."""
import argparse
import json
import os
from pathlib import Path
import signal
import sys
import time

import cli
from .core import atomic, directory, doctor, fail, inputs, local, read
from .history import (activate, current, draw, get_manifest, history, locked, revise, revisions,
                      snapshot, usage)
from .media import assemble, report, selected, sheet

def execute(project,base,args):
    action = args.action
    if action=='revise':
        print(revise(project,base,read(Path(args.file))))
        return
    path,m = snapshot(project,base)
    print(path,flush=True)
    state = path/'status.json'
    last = read(state,{})
    preset = args.preset or ('preview' if action=='preview' else 'master')
    if action=='review':
        from .review import submit
        submit(path,m,args.preset or 'preview',args.file)
        if not args.file:
            from .compare import template
            template(path/(args.preset or 'preview'))
        return
    if action=='resume':
        if last.get('source')!=m['source']:
            fail('No matching checkpoint. Start a new preview.')
        action,preset,args.frames = last['action'],last['preset'],last['frames']
        usage(path,'resume',retries=int(last['step']!='complete'))
    if action=='render':
        from .review import approved
        if not approved(path,m,'preview'):
            fail('Preview pending visual review. Use proof or review first.')
    proof = action=='proof'
    cfg = m['film']
    frames = (sorted(set(args.frames)) or selected(cfg,m['recipe']['policy'])) if proof else list(range(1,cfg['frames']+1))
    if not 1<=min(frames)<=max(frames)<=cfg['frames']:
        fail('Proof frames outside inclusive shot range')
    checkpoint = dict(source=m['source'],action=action,preset=preset,frames=frames)
    start = time.monotonic()
    def mark(step):
        atomic(state,dict(checkpoint,step=step))
    try:
        mark('rendering')
        done = draw(path,m,preset,frames)
        draw_seconds = time.monotonic()-start
        dest = path/preset
        if proof:
            if not (dest/'delivery.json').exists():
                sheet(dest,frames)
                report(path,m,preset,frames,start,draw_seconds=draw_seconds)
            sizes = [(dest/f'{f:04}.png').stat().st_size for f in frames]
            times = [read(dest/f'{f:04}.time')['seconds'] for f in frames if (dest/f'{f:04}.time').exists()]
            if times:
                estimate = dict(frames=frames,seconds=times,wall_estimate=round(sum(times)/len(times)*cfg['frames'],2),
                                png_bytes_estimate=int(sum(sizes)/len(sizes)*cfg['frames']))
                atomic(dest/'estimate.json',estimate)
                print(estimate)
        else:
            mark('verifying')
            cached = assemble(project,path,m,preset,start,draw_seconds)
            from .review import queue
            result = queue(path,m,preset)
            print(result)
            usage(path,'delivery',wall_seconds=round(time.monotonic()-start,3),preset=preset,
                  outcome=result,cache_hits=int(cached),delivery_reused=cached)
        mark('complete')
    except BaseException as e:
        usage(path,'stopped',preset=preset,error=type(e).__name__)
        checkpoint['missing'] = [f for f in frames if not (path/preset/f'{f:04}.png').is_file()]
        checkpoint['error'] = str(e)[:360]
        mark('cancelled' if isinstance(e,KeyboardInterrupt) else 'failed')
        raise

def main(argv):
    parser = argparse.ArgumentParser(prog='./ashen studio')
    subs = parser.add_subparsers(dest='action',required=True)
    for action in ('doctor','preview','proof','render','review','revise','resume','status','view','restore','fixture','compare','usage'):
        p = subs.add_parser(action)
        p.add_argument('name')
        if action=='doctor':
            p.add_argument('--device',choices=['auto','METAL','CPU'],default='auto')
        if action in ('proof','render','review','compare'):
            p.add_argument('--preset',choices=['master','uhd']+([] if action=='render' else ['preview']))
        if action=='proof':
            p.add_argument('frames',nargs='*',type=int)
        if action=='revise':
            p.add_argument('file')
        if action=='review':
            p.add_argument('--file')
        if action=='view':
            p.add_argument('--port',type=int,default=8097)
        if action=='restore':
            p.add_argument('revision')
        if action=='compare':
            p.add_argument('revisions',nargs=2)
            p.add_argument('frames',nargs='+',type=int)
            p.add_argument('--crop',nargs=4,type=int,metavar=('LEFT','TOP','RIGHT','BOTTOM'))
    parser.set_defaults(frames=[],preset=None)
    args = parser.parse_args(argv)
    project = cli.film_path(args.name)
    if not (project/'film.json').is_file():
        fail('Unknown project')
    if args.action=='doctor':
        return doctor(project,args.device)
    cfg,spec,_ = inputs(project)
    base = history(project,spec['shot'])
    if args.action=='usage':
        from .history import summary
        for path in revisions(base):
            print(json.dumps(summary(path)))
        return
    if args.action=='status':
        if revisions(base):
            print('Active',current(base).name)
        for path in revisions(base):
            state = read(path/'status.json',{})
            preset = state.get('preset','preview')
            print(path.name,state.get('step'),preset,len(list((path/preset).glob('[0-9]*.png'))),
                  {k:read(path/k/'queue.json',{}).get('status') for k in ('preview','master','uhd')})
            if state.get('error'):
                print(state['error'],'• missing',state.get('missing',[])[:12])
        print('Last accepted',read(base/'accepted.json',{}))
        return
    if args.action=='view':
        from .viewer import serve
        return serve(current(base),args.port)
    def cancel(*_):
        raise KeyboardInterrupt
    signal.signal(signal.SIGTERM,cancel)
    try:
        with locked(base):
            if args.action=='compare':
                from .compare import comparison
                return comparison(base,args.revisions,args.preset or 'preview',args.frames,args.crop)
            if args.action=='fixture':
                from .fixture import run
                return run(project,base)
            if args.action=='restore':
                from .review import restore
                restore(project,base,args.revision)
                return activate(base,base/args.revision)
            execute(project,base,args)
    except KeyboardInterrupt:
        raise SystemExit('Cancelled. Use ./ashen studio resume with the same project.')

