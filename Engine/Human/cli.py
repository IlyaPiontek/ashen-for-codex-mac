"""Private registry and entry to the existing ASHEN Studio rendering and review loop."""
import argparse,copy,json,os,sys,subprocess
from pathlib import Path
from .registry import home,register,resolve,name,file,digest,require,HERE
from .glb import inspect

def main(argv):
    p=argparse.ArgumentParser(prog='./ashen human')
    actions=p.add_subparsers(dest='op',required=True)
    view=actions.add_parser('inspect',help='scan self-contained private inbox GLB')
    view.add_argument('glb',nargs='+')
    view.add_argument('--full',action='store_true')
    view.add_argument('--posed',action='store_true',help='measure posed references using their weighted joints')
    imp=actions.add_parser('import',help='register an immutable, reviewed actor')
    imp.add_argument('ref');imp.add_argument('glb')
    for op in ('info','disable'):
        sub=actions.add_parser(op);sub.add_argument('ref')
        if op=='disable':sub.add_argument('--pin',required=True)
    bind=actions.add_parser('attach',help='pin a private actor to an opt-in Studio film')
    bind.add_argument('film');bind.add_argument('ref')
    test=actions.add_parser('test',help='offline interchange checks with synthetic data')
    test.add_argument('--editor',type=Path)
    args=p.parse_args(argv)
    if args.op=='test':
        cmd=[sys.executable,'-B',str(HERE.parent/'Tests/human_test.py')]
        if args.editor:cmd.append(str(args.editor.resolve()))
        subprocess.run(cmd,check=True)
        return
    if args.op=='inspect':
        summary=[]
        for f in args.glb:
            r=inspect(file(home()/'inbox',f),posed=args.posed)
            summary.append(r if args.full else {**{k:r[k] for k in ('height','footPlane','semantics','maxInfluences','missing','extensions','maxBindError')},
                'file':f,'meshes':[v['mesh'] for v in r['meshes']],'joints':len(r['jointMap']),'morphs':len(r['morphs']),
                'clips':[[c['name'],c['duration']] for c in r['clips']],'maps':len(r['images'])})
        print(json.dumps(summary,indent=2));return
    require(os.getenv('ASHEN_HUMAN')=='1','Enable ASHEN_HUMAN=1 explicitly for registry changes')
    if args.op=='import':
        print(register(args.ref,args.glb));return
    path,m=resolve(args.ref)
    if args.op=='info':
        print(json.dumps(dict(pin=digest(m),manifest=m),indent=2));return
    if args.op=='disable':
        require(args.pin==digest(m),'Pin mismatch')
        folder=home()/'disabled'
        require(folder.resolve()==folder,'Linked archive')
        folder.mkdir(mode=0o700,exist_ok=True)
        dst=folder/args.ref
        require(not dst.exists() and not dst.is_symlink(),'Archive exists')
        path.rename(dst);print(dst);return
    import cli
    from Studio.core import atomic,local,read
    from .registry import bind as validate
    project=cli.film_path(args.film);cfg=cli.load(project)
    require(cfg.get('backend')=='studio' and not m['synthetic'],'Use an authorised actor with Studio')
    recipe=local(project,cfg['studio']);spec=read(recipe)
    require(len(spec.get('actors',[]))==1 and spec['actors'][0]['ref']==args.ref,'Expected matching actor slot')
    require(not spec['actors'][0].get('pin'),'Already pinned. Preserve this recipe for the existing revision')
    spec['actors'][0]['pin']=digest(m)
    validate(copy.deepcopy(spec),cfg)
    atomic(recipe,spec);print(recipe)
