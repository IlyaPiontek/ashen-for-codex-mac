"""Local review queue. Deterministic passes never imply visual approval."""
from pathlib import Path
import time
from PIL import Image

from .core import atomic, digest, directory, fail, inputs, local, read, sha, verify
from .history import get_manifest, revisions, safe_tree, usage
from .media import export_key

def evidence(path,m,preset):
    folder = path/preset
    delivery = read(folder/'delivery.json')
    cache = read(path/'cache.json')
    files = cache[preset]['files']
    if (len(files)!=m['film']['frames'] or cache[preset]['key']!=m['keys'][preset]
        or not verify(path,files) or not verify(folder,delivery['files'])
        or delivery['key']!=export_key(m,preset,files)
        or delivery['policy']!=digest(m['recipe']['policy'])):
        fail('Evidence changed. Repeat the affected render or preview.')
    for stage in ('geometry','simulation','scene'):
        row = cache[stage]
        if row['key']!=m['keys'][stage] or not verify(path,row['files']):
            fail('Upstream artifact changed. Rebuild before visual review.')
    if read(path/'checks.json')['errors'] or read(path/'mesh.json')['errors']:
        fail('Unresolved geometry findings')
    return digest(m['source'],delivery,cache['scene']['files']['checks.json'],sha(Path(__file__)))

def decision_ok(folder,q):
    p = folder/'decision.json'
    if not p.exists() or q.get('decision_hash')!=sha(p):
        return False
    decision = read(p)
    return (decision['evidence']==q['evidence'] and decision['verdict']==q['status']
            and decision['revision']==q['revision'] and decision['shot']==q['shot'])

def approved(path,m,preset):
    folder = path/preset
    q = read(folder/'queue.json',{})
    return (q.get('status') in ('approved','user_override') and decision_ok(folder,q)
            and q['evidence']==evidence(path,m,preset))

def queue(path,m,preset):
    folder = path/preset
    key = evidence(path,m,preset)
    q = read(folder/'queue.json',{})
    if q.get('evidence')==key and (q['status']=='pending_visual_review' or decision_ok(folder,q)):
        return q['status']
    scan = read(folder/'scan.json')
    q = dict(shot=m['shot'],revision=path.name,preset=preset,technical='pass',
             status='pending_visual_review',evidence=key,intent=m['recipe']['brief'],
             criteria=m['recipe']['policy']['criteria'],changes=m.get('changed',[]),
             frames=scan['selected'],outliers=scan['flags'],unresolved=['Confirm visual criteria and motion'],
             evidence_ids=['contact.png','decoded-contact.png','movie.mp4','scan.json']+
                         [f'decoded-{f:04}.png' for f in scan['selected']])
    atomic(folder/'queue.json',q)
    usage(path,'queued',preset=preset,outcome=q['status'])
    return q['status']

def validate(data,q):
    required = {'shot','revision','preset','evidence','reviewer','verdict','frames',
                'evidence_ids','severity','finding','object','cause','operation','recheck','usage'}
    if set(data)!=required or any(data[k]!=q[k] for k in ('shot','revision','preset','evidence')):
        fail('Stale or malformed review')
    verdict = data['verdict']
    if verdict not in ('approved','user_override','needs_revision','pending_visual_review'):
        fail('Unknown verdict')
    for key in ('reviewer','finding','severity','object','cause','recheck'):
        if not isinstance(data[key],str) or not data[key].strip() or len(data[key])>2500:
            fail('Missing or excessive review field '+key)
    if verdict=='user_override' and data['reviewer']!='user':
        fail('Only the user may override, with a reason')
    if not data['evidence_ids'] or not set(data['evidence_ids'])<=set(q['evidence_ids']):
        fail('Unrecognized evidence')
    if verdict=='approved' and (not set(q['frames'])<=set(data['frames']) or
        not {'movie.mp4','decoded-contact.png'}<=set(data['evidence_ids'])):
        fail('Inspect the decoded movie, contact sheet and requested frames')
    u = data['usage']
    if (set(u)!={'calls','images','repeated','input','cached_input','output','image_tokens','reasoning'}
        or any(type(u[k])!=int or u[k]<0 for k in ('calls','repeated'))
        or any(x is not None and (type(x)!=int or x<0) for k,x in u.items() if k!='images')
        or not all(len(pair)==2 and all(type(v)==int and v>0 for v in pair) for pair in u['images'])
        or u['repeated']>len(u['images'])):
        fail('Invalid usage. Leave unavailable token counts null.')

def submit(path,m,preset,file):
    folder = path/preset
    queue(path,m,preset)
    q = read(folder/'queue.json')
    if not file:
        print(folder/'queue.json',q['status'])
        return
    data = read(Path(file))
    validate(data,q)
    if data['operation'] is not None:
        from .history import correct
        import copy
        correct(copy.deepcopy(m['recipe']),data['operation'])
    u = data['usage']
    data['at'] = time.time()
    directory(folder,'reviews')
    atomic(folder/'reviews'/f'{time.time_ns()}.json',data)
    atomic(folder/'decision.json',data)
    q.update(status=data['verdict'],decision_hash=sha(folder/'decision.json'))
    q['unresolved'] = [] if q['status']=='approved' else [data['finding']]
    atomic(folder/'queue.json',q)
    usage(path,'review',preset=preset,outcome=q['status'],production_model_calls=u['calls'],
          images_sent=len(u['images']),repeated_evidence=u['repeated'],reported=u)
    if q['status'] in ('approved','user_override'):
        links = read(path.parent/'accepted.json',{})
        links[preset] = dict(revision=path.name,evidence=q['evidence'],verdict=q['status'])
        atomic(path.parent/'accepted.json',links)
    print(q['status'],folder/'decision.json')

def restore(project,base,name):
    matches = [p for p in revisions(base) if p.name==name]
    if not matches:
        fail('Unknown revision')
    path = matches[0]
    safe_tree(path)
    m = get_manifest(path)
    if not approved(path,m,'preview'):
        fail('Only a reviewed revision can be restored')
    cfg,spec,assets = inputs(project)
    if assets!=m['assets'] or cfg['studio']!=m['film']['studio']:
        fail('Asset or recipe path changed. Preserve the current sources and restore assets first.')
    saved = directory(base,'backups')
    atomic(saved/f'{time.time_ns()}.json',dict(film=cfg,recipe=spec))
    atomic(local(project,cfg['studio']),m['recipe'])
    atomic(project/'film.json',m['film'])
    print('Restored inputs from',name,'• original accepted files remain at',path)
