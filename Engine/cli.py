"""One workspace, one engine, separate film projects."""
import argparse
import contextlib
from datetime import datetime
import json
from pathlib import Path
import shutil
import subprocess
import sys
import time
import breakdown

ENGINE = Path(__file__).resolve().parent
ROOT = ENGINE.parent
FILMS = ROOT / 'Films'
VERSION = (ENGINE / 'VERSION').read_text().strip()


def save(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False)+'\n')


def film_path(name):
    if (not name.strip() or name != name.strip() or name.startswith(('.', '-'))
            or any(c in '/:\\' or not c.isprintable() for c in name)):
        raise ValueError('Choose a simple film name without path separators or leading punctuation.')
    project = FILMS / name
    if project.is_symlink() or project.resolve().parent != FILMS.resolve():
        raise ValueError('The film must be a folder inside Films.')
    return project


def new(args):
    project = film_path(args.name)
    if project.exists():
        raise ValueError(f'{project.name} already exists. Choose a new name.')
    frames = round(args.seconds * args.fps)
    if frames < 1:
        raise ValueError('A film needs at least one frame.')
    template = ROOT / 'Templates/Starter'
    config = json.loads((template / 'film.json').read_text())
    config.update(title=args.name, frames=frames, fps=args.fps,
                  proofs=sorted({0, frames//2, frames-1}))
    shutil.copytree(template, project, ignore=shutil.ignore_patterns('.build', 'Renders', '.DS_Store'))
    for folder in ('Assets', 'Look', 'Reference', 'Renders'):
        (project / folder).mkdir(exist_ok=True)
    save(project / 'film.json', config)
    breakdown.begin(project)
    print(f'Created {project}\n{frames} frames at {args.fps} fps. Customize Scene/scene.h and film.json.')


def load(project, mode=0):
    path = project / 'film.json'
    if not path.is_file():
        raise ValueError(f'No active project at {project}. Run ./ashen list to see available films.')
    config = json.loads(path.read_text())
    if (project/'Production/native.json').is_file():
        from native_pipeline import profile_for
        config['native_pipeline'] = profile_for(project)
    for key in ('frames', 'fps'):
        if type(config[key]) is not int or config[key] < 1:
            raise ValueError(f'{key} must be a positive integer.')
    cuts = config['cuts']
    if not cuts or cuts[0] != 0 or cuts != sorted(set(cuts)):
        raise ValueError('cuts must be increasing frame numbers starting at 0.')
    values = cuts + config.get('proofs', []) + [config.get('probe_frame', 0)]
    if not all(type(v) is int and 0 <= v < config['frames'] for v in values):
        raise ValueError('A cut, proof or reflection frame is outside the film.')
    # Resolve before validation so alternatives get the same local-file
    # checks, soundtrack offset and job settings as the default track.
    audio_modes = config.get('audio_by_mode', {})
    if not isinstance(audio_modes, dict):
        raise ValueError('audio_by_mode must map mode numbers to local tracks.')
    if str(mode) in audio_modes:
        config['audio'] = audio_modes[str(mode)]
        if not isinstance(config['audio'], str) or not config['audio']:
            raise ValueError('A mode soundtrack must be a non-empty local path.')
    for surface in config.get('surface_maps',{}).values():
        p = (project/surface).resolve()
        if project.resolve() not in p.parents or not p.is_file():
            raise ValueError(f'Missing local surface map: {surface}')
    for asset in ('decal', 'atlas', 'audio'):
        if config.get(asset):
            p = (project / config[asset]).resolve()
            if project.resolve() not in p.parents or not p.is_file():
                raise ValueError(f'Missing local asset for {asset} in {project.name} — {config[asset]}')
    return config


def streams(path):
    raw = subprocess.check_output(['ffprobe', '-v', 'error', '-show_entries',
        'stream=codec_type,codec_name,width,height,nb_frames,duration,sample_rate,channels',
        '-of', 'json', path])
    return json.loads(raw)['streams']


def movie_command(path, fps, size, audio, start, end, total, bitrate):
    args = ['ffmpeg', '-nostdin', '-v', 'error', '-n', '-f', 'rawvideo', '-pix_fmt', 'rgb24',
            '-s', f'{size[0]}x{size[1]}', '-r', str(fps), '-i', '-']
    if audio:
        track = next((s for s in streams(audio) if s['codec_type']=='audio'), None)
        if track is None:
            raise ValueError('The configured soundtrack has no audio stream.')
        full = start == 0 and end == total
        copy = full and track['codec_name'] == 'aac' and abs(float(track.get('duration',0))-total/fps) < .05
        if not copy:
            args += ['-ss', str(start/fps), '-t', str((end-start)/fps)]
        args += ['-i', audio, '-map', '0:v:0', '-map', '1:a:0']
        args += ['-c:a', 'copy'] if copy else ['-c:a', 'aac', '-b:a', '256k']
    args += ['-vf', 'scale=out_color_matrix=bt709,format=nv12', '-c:v', 'h264_videotoolbox',
             '-allow_sw', '0', '-b:v', bitrate, '-profile:v', 'high', '-colorspace', 'bt709',
             '-color_primaries', 'bt709', '-color_trc', 'bt709', '-movflags', '+faststart', path]
    return args


def run(args):
    import renderer
    from PIL import Image
    project = film_path(args.name)
    config = load(project, args.mode)
    proof = args.action == 'proof'
    preview = args.action == 'preview'
    quality = dict(width=960, scale=1, samples=1) if preview else config['master']
    w, scale, samples = (getattr(args, k) if getattr(args, k) is not None else quality[k]
                         for k in ('width', 'scale', 'samples'))
    if w < 256 or w%32 or scale < 1 or samples < 1:
        raise ValueError('Use a width divisible by 32 (minimum 256) and positive scale and samples.')
    size = (w, w*9//16)
    total, fps = config['frames'], config['fps']
    if proof:
        frames = args.frames or config.get('proofs') or [0]
        if config.get('native_pipeline'):
            frames = list(dict.fromkeys(frames))
        if min(frames)<0 or max(frames)>=total:
            raise ValueError(f'Proof frames must fall between 0 and {total-1}.')
    else:
        # Preserve final cut and audio offsets while a single sequence is in progress.
        first, last = config.get('work_range', [0, total])
        if args.start is None:
            args.start = first
        end = last if args.end is None else args.end
        if not 0 <= args.start < end <= total:
            raise ValueError(f'The frame range must fall inside [0, {total}).')
        frames = range(args.start, end)
    paired = getattr(args,'team',False) or getattr(args,'team_test',False)
    if paired and (len(frames)<2 or config.get('stateful') or
                   config.get('native_pipeline',{}).get('stateful')):
        raise ValueError('Team rendering needs at least two independently renderable frames')
    timing = breakdown.construction(project)
    start = time.perf_counter()
    print(f'ASHEN {VERSION} / {args.name} / {args.action} / {len(frames)} frames / {w}×{size[1]} / {scale}× / {samples} samples', flush=True)
    profile = config.get('native_pipeline')
    if profile:
        import native_pipeline as native
        build = renderer.compile_scene(project,fps,profile)
        ctx = renderer.context()
    else:
        gpu = renderer.Renderer(project, config, w, scale, samples, args.mode)
        ctx = gpu.ctx
    job = project / 'Renders' / (datetime.now().strftime('%Y%m%d-%H%M%S-%f')+'-'+args.action)
    job.mkdir(parents=True)
    print(job, flush=True)
    meta = dict(engine=VERSION, renderer=ctx.info['GL_RENDERER'], driver=ctx.info['GL_VERSION'],
                size=size, scale=scale, samples=samples, fps=fps, mode=args.mode,
                frames=frames if proof else dict(start=args.start, end_exclusive=end), action=args.action)
    if not profile:
        meta['native_build'] = gpu.build.build_info
    save(job / 'settings.json', config)
    audio = project/config['audio'] if not proof and config.get('audio') and not args.silent else None
    if profile:
        inputs = native.identity(project,config,dict(meta),build,ctx,audio)
        native.atomic(job/'inputs.json',inputs)
        meta.update(source=inputs['source'],native_build=build.build_info,
                    spatial_samples=renderer.sample_pattern(samples,profile['balanced_samples']),
                    accumulation='float32' if profile['float_accumulation'] else 'float16',
                    cache_hit=False,visual='pending_visual_review')
        reuse = profile['job_cache'] and not args.fresh and not paired
        hit = native.retrieve(project,job,meta['source']) if reuse else None
        if hit:
            old,saved = hit
            ctx.release()
            saved.update(meta, cache_hit=True, reused_job=old.name,
                         render_and_encode_seconds=0,total_seconds=round(time.perf_counter()-start,3))
            saved['breakdown']['construction']=timing
            native.atomic(job/'Breakdown.md',breakdown.report(project.name,saved)+
                          f'\nVerified reuse from {old.name}. No drawing or encoding in this run.\n')
            native.atomic(job/'report.json',saved)
            print(f"Verified reuse from {old.name} in {saved['total_seconds']}s.")
            if not proof:
                print(job / f'{project.name} - {args.action}.mp4')
            return
        gpu = renderer.Renderer(project,config,w,scale,samples,args.mode,prepared=(build,ctx))
    with contextlib.ExitStack() as stack:
        if paired:
            import team
            info = meta['team'] = {}
            waiting = time.perf_counter()
            peer = stack.enter_context(team.connect(args,project,config,frames,(w,scale,samples),info))
            info['pairing_seconds'] = round(time.perf_counter()-waiting,3)
            results = stack.enter_context(contextlib.closing(team.distribute(peer,gpu,frames,info)))
        if not proof:
            temp = job / 'unfinished.mp4'
            movie = job / f'{project.name} - {args.action}.mp4'
            cmd = movie_command(temp, fps, size, audio, args.start, end, total, '8M' if preview else '38M')
            if profile:
                cmd[-1:-1] = ['-bsf:v','h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1']
            meta.update(encoder='h264_videotoolbox', software_fallback=False,
                        audio=cmd[cmd.index('-c:a')+1] if audio else 'silent')
            encoder = subprocess.Popen(cmd, stdin=subprocess.PIPE)
        triangles = []
        drawing = time.perf_counter()
        try:
            for j, i in enumerate(frames, 1):
                if paired:
                    data, counts = next(results)
                else:
                    data, counts = gpu.frame(i), gpu.frame_triangles
                triangles.append(counts)
                if proof or (not preview and i in config.get('proofs', [])):
                    Image.frombytes('RGB', size, data).save(job / f'frame-{i:04}.png')
                if not proof:
                    encoder.stdin.write(data)
                if proof or j%120 == 0 or j == len(frames):
                    print(f'{j}/{len(frames)}  frame {i}  {time.perf_counter()-drawing:.1f}s', flush=True)
            if paired and next(results,None) is not None:
                raise RuntimeError('Unexpected extra team frame')
        finally:
            if not proof:
                try:
                    encoder.stdin.close()
                finally:
                    rc = encoder.wait()
        finished_drawing = time.perf_counter()
    if not proof:
        if rc:
            raise RuntimeError(f'VideoToolbox encode failed ({rc}).')
        tracks = streams(temp)
        video = next(t for t in tracks if t['codec_type']=='video')
        if (int(video.get('nb_frames', 0)) != len(frames) or (video['width'],video['height']) != size
            or abs(float(video['duration'])-len(frames)/fps) > .005
            or bool(audio) != any(s['codec_type']=='audio' for s in tracks)):
            raise RuntimeError('Movie verification failed. The unfinished file is retained for inspection.')
        meta['streams'] = tracks
        if profile and profile['verify_movie']:
            review = native.review_movie(temp,config,meta,profile)
            native.atomic(job/'review.json',review)
            if set(review['color'].values())!={'bt709'}:
                raise RuntimeError('Missing BT.709 tags. See review.json.')
            meta.update(technical=review['technical'],review_frames=review['selected'])
            print(len(review['outliers']),'temporal flags • pending visual review •',job/'review.json')
        temp.rename(movie)
        print(movie)
    meta.update(render_and_encode_seconds=round((finished_drawing if profile else time.perf_counter())-drawing,3),
                total_seconds=round(time.perf_counter()-start,3))
    # A single continuous scene can change camera without rewinding its clock.
    points = config.get('edit_points', {}).get(str(args.mode), [])
    reporting_cuts = sorted(set(config['cuts'] + points))
    meta['breakdown'] = breakdown.summarize(reporting_cuts, frames, triangles, timing)
    (job/'Breakdown.md').write_text(breakdown.report(project.name, meta))
    if paired:
        with (job/'Breakdown.md').open('a') as f:
            f.write(f"\nTeam rendering on {meta['renderer']} and {info['worker']} "
                    f"({'loopback' if info['loopback'] else 'LAN'}). "
                    f"{info['local_count']} local and {len(info['worker_frames'])} worker frames. "
                    f"Both rendered control frame {info['control']}, counted once. "
                    f"Drawing, transfer and encoding overlap. Total includes "
                    f"{info['pairing_seconds']} s for pairing and worker setup.\n")
    if profile:
        meta['artifacts']={p.name:native.sha(p) for p in job.iterdir()
                           if p.suffix in ('.png','.mp4') or p.name=='review.json'}
        native.atomic(job/'report.json',meta)
        if not paired and profile['job_cache'] and native.assets(project,config,audio)==inputs['assets']:
            native.remember(project,job,meta['source'])
    else:
        save(job/'report.json', meta)
    print(f"Completed in {meta['total_seconds']}s including setup.")


def production_mode(token):
    mode = int(token)
    if mode == 6 or not 0 <= mode <= 2147483647:
        raise argparse.ArgumentTypeError('Choose a nonnegative 32-bit scene mode. Mode 6 is reserved for reflections.')
    return mode


def main():
    if sys.argv[1:2] == ['human']:
        from Human.cli import main as human
        return human(sys.argv[2:])
    if sys.argv[1:2] == ['studio']:
        from Studio.pipeline import main as studio
        return studio(sys.argv[2:])
    parser = argparse.ArgumentParser(prog='./ashen', description='ASHEN '+VERSION+' — local film production')
    sub = parser.add_subparsers(dest='action')
    worker = sub.add_parser('worker',help='join a single authenticated native render')
    worker.add_argument('name')
    worker.add_argument('--connect',required=True)
    worker.add_argument('--port',type=int,default=49172)
    worker.add_argument('--mode',type=production_mode,default=0)
    sub.add_parser('list', help='show active and historical films')
    sub.add_parser('check', help='check this Mac and its GPU')
    sub.add_parser('human', help='optional private actor registry (human --help)')
    sub.add_parser('studio', help='opt-in local 3D jobs and visual review (studio --help)')
    p = sub.add_parser('audit',help='check an existing native movie without rendering')
    p.add_argument('name')
    p.add_argument('--job',help='completed folder name under Renders, default latest')
    p = sub.add_parser('begin', help='mark the start of work on a new clip or revision')
    p.add_argument('name')
    p = sub.add_parser('new', help='start a film from the independent starter scene')
    p.add_argument('name')
    p.add_argument('--seconds', type=float, default=10)
    p.add_argument('--fps', type=int, default=30, choices=range(1,121), metavar='FPS')
    for action, help_text in [('proof','render PNGs'), ('preview','quick MP4'), ('render','master MP4')]:
        p = sub.add_parser(action, help=help_text)
        p.add_argument('name')
        if action == 'proof':
            p.add_argument('frames', nargs='*', type=int, help='zero-based frame numbers')
        else:
            p.add_argument('--start', type=int, help='first frame, inclusive')
            p.add_argument('--end', type=int, help='stop here, exclusive')
            p.add_argument('--silent', action='store_true')
        p.add_argument('--width', type=int)
        p.add_argument('--scale', type=int)
        p.add_argument('--samples', type=int)
        p.add_argument('--mode', type=production_mode, default=0)
        p.add_argument('--fresh',action='store_true',help='bypass native delivery reuse')
        if action=='render':
            group = p.add_mutually_exclusive_group()
            group.add_argument('--team',action='store_true',help='wait for a paired Mac, independent frames only')
            group.add_argument('--team-test',action='store_true',help='two processes on localhost')
            p.add_argument('--port',type=int,default=49172)
    args = parser.parse_args()
    if args.action=='worker':
        import team
        return team.worker(args)
    if args.action == 'list':
        for film in sorted(FILMS.glob('*')):
            if film.is_dir() and not film.name.startswith('.'):
                print(film.name, '—', 'active' if (film/'film.json').exists() else 'historical')
    elif args.action == 'audit':
        from native_pipeline import inspect_job
        inspect_job(film_path(args.name),args.job)
    elif args.action == 'new':
        new(args)
    elif args.action == 'begin':
        project = film_path(args.name)
        if not (project/'film.json').is_file():
            raise ValueError(f'No active project at {project}')
        print(f'{args.name} construction started {breakdown.begin(project)}')
    elif args.action == 'check':
        import renderer
        print('ASHEN', VERSION, '• Python', sys.version.split()[0], '• ModernGL', renderer.gl.__version__)
        for tool in ('clang++', 'ffmpeg', 'ffprobe'):
            if not shutil.which(tool):
                raise RuntimeError('Missing '+tool)
            print(shutil.which(tool))
        if b'h264_videotoolbox' not in subprocess.check_output(['ffmpeg','-hide_banner','-encoders']):
            raise RuntimeError('FFmpeg lacks VideoToolbox.')
        renderer.context().release()
    elif args.action:
        if load(film_path(args.name), args.mode).get('backend') == 'studio':
            raise ValueError(f'Use ./ashen studio {args.action} "{args.name}" for this 1-based project.')
        run(args)
    else:
        parser.print_help()


if __name__ == '__main__':
    try:
        main()
    except (ValueError, KeyError, OSError, RuntimeError, subprocess.CalledProcessError) as err:
        sys.exit(f'ASHEN — {err}')
