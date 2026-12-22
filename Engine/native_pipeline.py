"""Native projects keep their C++/GLSL scenes, timelines and artwork."""
from pathlib import Path
import json
import platform
import shutil
import subprocess
import sys
import time

import numpy as np
import PIL
from Studio.core import atomic, digest, directory, local, read, sha, verify

ENGINE = Path(__file__).resolve().parent

def profile_for(project):
    path = project/'Production/native.json'
    if not path.exists():
        return {}
    profile = read(local(project,'Production/native.json'))
    if profile.get('version')!=1:
        raise ValueError('Unsupported native pipeline version')
    for key in ('local_clock','balanced_samples','float_accumulation','compile_cache',
                'job_cache','verify_movie'):
        if type(profile.get(key)) is not bool:
            raise ValueError('Expected native setting '+key)
    return profile


def versions():
    return dict(python=sys.version.split()[0],platform=platform.platform(),pillow=PIL.__version__,
                numpy=np.__version__,**{name:subprocess.check_output([name,'-version'],text=True).splitlines()[0]
                                        for name in ('ffmpeg','ffprobe')})

def assets(project,config,audio):
    paths = [config.get('atlas'),config.get('decal'),*config.get('surface_maps',{}).values()]
    paths.extend(config['native_pipeline'].get('scene_assets',[]))
    if audio:
        paths.append(str(audio.relative_to(project)))
    return {s:sha(local(project,s)) for s in paths if s}

def identity(project,config,meta,build,ctx,audio):
    files = {str(f.relative_to(ENGINE)):sha(f)
             for f in [ENGINE/name for name in ('renderer.py','cli.py','native_pipeline.py',
                          'native_build.py','Studio/media.py','Studio/core.py','breakdown.py')]}
    for folder in (ENGINE/'Shaders',project/'Look'):
        for p in sorted(folder.rglob('*')):
            if p.is_file() and not p.name.startswith('.'):
                files[str(p.relative_to(ENGINE.parent))]=sha(p)
    if not config.get('atlas'):
        files['default_atlas']=sha(ENGINE/'Materials/atlas.png')
    import renderer
    data = dict(schema=1,scene=build.build_info['key'],files=files,
                assets=assets(project,config,audio),versions=versions(),moderngl=renderer.gl.__version__,
                vendor=ctx.info['GL_VENDOR'],settings=meta)
    settings = {k:v for k,v in config.items() if k not in ('audio','audio_by_mode','work_range')}
    if not config.get('title_card'):
        settings.pop('title',None)
    data['source']=digest(data,settings)
    return data

def cache_file(project,key):
    return directory(directory(project,'.build'),'deliveries-v1')/(key+'.json')

def remember(project,job,source):
    files={p.name:sha(p) for p in job.iterdir() if p.is_file() and
           (p.suffix in ('.png','.mp4') or p.name in ('report.json','review.json','inputs.json'))}
    atomic(cache_file(project,source),dict(source=source,job=job.name,files=files))

def retrieve(project,job,source):
    """Reuse only an entire matching invocation. No skipping stateful rig samples."""
    index = cache_file(project,source)
    if not index.is_file() or index.is_symlink():
        return None
    try:
        row=read(index)
        old=project/'Renders'/row['job']
        if (row['source']!=source or old.resolve().parent!=(project/'Renders').resolve()
            or old.is_symlink() or 'report.json' not in row['files'] or
            'inputs.json' not in row['files'] or not verify(old,row['files'])):
            return None
        report=read(old/'report.json')
        if report['source']!=source or report['artifacts']!={
                n:h for n,h in row['files'].items() if n not in ('inputs.json','report.json')}:
            return None
        for name,h in report['artifacts'].items():
            if Path(name).name!=name or (Path(name).suffix not in ('.png','.mp4') and name!='review.json'):
                return None
        for name,h in report['artifacts'].items():
            saved = job/(name+'.part')
            shutil.copyfile(local(old,name),saved)
            if sha(saved)!=h:
                raise RuntimeError('Cached output changed during copy')
            saved.replace(job/name)
        return old,report
    except (ValueError,TypeError,KeyError,FileNotFoundError):
        return None

def boundaries(cfg,mode,first,end):
    points = set(cfg['cuts']) | set(cfg.get('edit_points',{}).get(str(mode),[]))
    return sorted({first} | {v for v in points if first<v<end})

def review_movie(movie,config,meta,profile):
    """Decode every frame and audio packet. Evidence uses native frame numbers."""
    from Studio.media import analyze,selected
    start,end=meta['frames']['start'],meta['frames']['end_exclusive']
    count,fps=end-start,meta['fps']
    streams=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams',
                         '-of','json',movie]))['streams']
    video,=[t for t in streams if t['codec_type']=='video']
    audio=[t for t in streams if t['codec_type']=='audio']
    if (int(video.get('nb_frames',0))!=count or [video['width'],video['height']]!=list(meta['size'])
        or abs(float(video['duration'])-count/fps)>.005 or
        bool(audio)!=(meta.get('audio','silent')!='silent')):
        raise ValueError('Decoded track layout or duration does not match the job')
    stamps=json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0',
           '-show_entries','frame=best_effort_timestamp_time','-of','json',movie]))['frames']
    if len(stamps)!=count:
        raise ValueError('Unexpected timestamp count')
    error=max(abs(float(t['best_effort_timestamp_time'])-i/fps) for i,t in enumerate(stamps))
    if error>.0001:
        raise ValueError('Nonuniform video timestamps')
    if audio:
        track=audio[0]
        if (len(audio)!=1 or abs(float(track['duration'])-count/fps)>.05
                or abs(float(track.get('start_time',0)))>.025):
            raise ValueError('Soundtrack offset or duration mismatch')
        subprocess.run(['ffmpeg','-nostdin','-v','error','-xerror','-i',movie,'-map','0:a:0',
                        '-f','null','-'],check=True)
    rows=[]
    prev=None
    cmd=['ffmpeg','-nostdin','-v','error','-xerror','-threads','2','-i',movie,'-map','0:v:0',
         '-vf','scale=192:108:flags=area,format=gray','-fps_mode','passthrough','-f','rawvideo','-']
    with subprocess.Popen(cmd,stdout=subprocess.PIPE) as proc:
        try:
            for i in range(count):
                raw=proc.stdout.read(192*108)
                if len(raw)!=192*108:
                    raise ValueError(f'Failed to decode frame {start+i}')
                im=np.frombuffer(raw,'u1').reshape(108,192).astype('f4')
                row=dict(frame=i+1,mean=round(float(im.mean()),4),contrast=round(float(im.std()),4))
                if prev is not None:
                    d=abs(im-prev)
                    tiles=d.reshape(9,12,16,12).mean(axis=(1,3))
                    y,x=np.unravel_index(tiles.argmax(),tiles.shape)
                    row.update(delta=round(float(d.mean()),5),peak=round(float(tiles.max()),4),
                               region=[int(x),int(y)])
                rows.append(row)
                prev=im
            if proc.stdout.read(1) or proc.wait():
                raise ValueError('Unexpected extra video data or failed decode')
        finally:
            if proc.poll() is None:
                proc.terminate()
    cuts=boundaries(config,meta['mode'],start,end)
    timeline=dict(cuts=[f-start for f in cuts],frames=count)
    rules=profile.get('review',{})
    policy=dict(exposure=rules.get('exposure',6),motionFloor=rules.get('motion_floor',3),
                deltaRatio=rules.get('delta_ratio',2.6))
    for k in ('events','bursts'):
        policy[k]=[f-start+1 for f in rules.get(k,[]) if start<=f<end]
    for k in ('holds','transitions'):
        policy[k]=[[a-start+1,b-start+1] for a,b in rules.get(k,[]) if b>=start and a<end]
    flags=analyze(rows,timeline,policy)
    watch=set(selected(timeline,policy))
    for item in flags:
        watch.update(item['inspect'])
        item['frame']+=start-1
        item['inspect']=[f+start-1 for f in item['inspect']]
    for row in rows:
        row['frame']+=start-1
    color={k:video.get(k,'unknown') for k in ('color_space','color_transfer','color_primaries')}
    return dict(schema=1,frames=count,range=[start,end],cuts=cuts,mode=meta['mode'],
                movie=sha(movie),color=color,pts_max_error_seconds=error,
                audio=[{k:t.get(k) for k in ('channels','sample_rate','duration','start_time')} for t in audio],
                selected=sorted(f+start-1 for f in watch),outliers=flags,measurements=rows,
                technical='attention' if flags or set(color.values())!={'bt709'} else 'pass',
                visual='pending_visual_review')

def inspect_job(project,name):
    """Only read completed jobs. Keep retrospective reports separate from the film."""
    folder=project/'Renders'
    if name:
        if Path(name).name!=name or name.startswith('.') or (folder/name).is_symlink():
            raise ValueError('Expected a local job folder name')
        job=folder/name
    else:
        matches=sorted(p for p in folder.iterdir() if p.is_dir() and not p.is_symlink()
                 and p.name.endswith(('-render','-preview')) and (p/'report.json').is_file())
        if not matches:
            raise ValueError('No completed native movie jobs found')
        job=matches[-1]
    meta=read(local(job,'report.json'))
    cfg=read(local(job,'settings.json'))
    if meta['action'] not in ('preview','render'):
        raise ValueError('Choose a completed native movie job')
    movie=local(job,f"{project.name} - {meta['action']}.mp4")
    profile=cfg.get('native_pipeline',profile_for(project))
    out=directory(directory(ENGINE.parent,'.build'),'audits')
    report=out/(project.name+'-'+job.name+'.json')
    key=digest(sha(movie),meta,cfg,profile,sha(Path(__file__)),sha(ENGINE/'Studio/media.py'),versions())
    existing=read(report,{})
    cached=existing.get('key')==key and existing.get('checksum')==digest(existing.get('scan'))
    if cached:
        result=existing['scan']
    else:
        result=review_movie(movie,cfg,meta,profile)
        atomic(report,dict(key=key,checksum=digest(result),scan=result))
    print(job.name,'•',result['frames'],'frames • cuts',result['cuts'],'•',len(result['outliers']),
          'flags •',result['technical'],'•',result['visual'],'•',('verified reuse' if cached else 'decoded'))
    print(report)

