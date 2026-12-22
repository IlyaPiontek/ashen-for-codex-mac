"""One authenticated worker, bounded reordering, one native master encoder."""
import contextlib
from concurrent.futures import ThreadPoolExecutor
import hashlib
import hmac
import json
from pathlib import Path
import secrets
import socket
import ssl
import struct
import threading
import time
import zlib

ENGINE = Path(__file__).resolve().parent
PAIR = ENGINE.parent / '.ashen-private' / 'distributed'
PORT = 49172


def identity(project, config):
    from native_build import checksum
    settings = {k:v for k,v in config.items() if k not in
                ('proofs','audio','audio_by_mode','work_range','title')}
    if config.get('title_card'):
        settings['title'] = config['title']
    files = {}
    for folder in (ENGINE/'Native', ENGINE/'Shaders', project/'Scene', project/'Look'):
        for p in sorted(folder.rglob('*')):
            if p.is_symlink():
                raise ValueError(f'Team inputs must be local files: {p}')
            if p.is_file() and p.name != '.DS_Store':
                files[folder.name+'/'+str(p.relative_to(folder))] = checksum(p)
    for name in ('renderer.py','native_build.py','native_pipeline.py','team.py','Materials/atlas.png'):
        files[name] = checksum(ENGINE/name)
    paths = [config.get('atlas'), config.get('decal'), *config.get('surface_maps',{}).values(),
             *config.get('native_pipeline',{}).get('scene_assets',[])]
    for name in filter(None,paths):
        p = (project/name).resolve()
        if project.resolve() not in p.parents:
            raise ValueError('Nonlocal scene asset')
        files['asset/'+name] = checksum(p)
    return hashlib.sha256(json.dumps([files,settings],sort_keys=True).encode()).hexdigest()


def read(s, n):
    data = bytearray(n)
    view = memoryview(data)
    while view:
        count = s.recv_into(view)
        if not count:
            raise ConnectionError('Worker connection closed')
        view = view[count:]
    return bytes(data)


def send(s, obj):
    data = json.dumps(obj,allow_nan=False).encode()
    s.sendall(struct.pack('!I',len(data))+data)


def receive(s):
    n, = struct.unpack('!I',read(s,4))
    if n > 65536:
        raise ValueError('Invalid team header')
    return json.loads(read(s,n))


def unpack(data, size):
    decoder = zlib.decompressobj()
    raw = decoder.decompress(data,size+1)
    if len(raw)!=size or not decoder.eof or decoder.unused_data:
        raise ValueError('Invalid lossless frame')
    return raw


def fetch(s, i, size, samples):
    header = receive(s)
    index, counts, length = header
    if (index!=i or not isinstance(counts,list) or len(counts)!=samples
            or any(type(n)!=int or n<0 for n in counts)
            or type(length)!=int or not 0<length<=size):
        raise ValueError(f'Invalid reply for frame {i}')
    data = read(s,length)
    return (data if length==size else unpack(data,size)), counts


def worker(args):
    import cli, renderer, getpass, sys
    project = cli.film_path(args.name)
    cfg = cli.load(project,args.mode)
    if cfg.get('backend')=='studio':
        raise ValueError('Team rendering requires a native film')
    signature = identity(project,cfg)
    code = (getpass.getpass('One-time Air code: ') if sys.stdin.isatty()
            else sys.stdin.readline().strip())
    context = ssl.create_default_context(cafile=str(PAIR/'air.pem'))
    context.check_hostname = False  # Only the paired self-signed certificate is trusted.
    with socket.create_connection((args.connect,args.port),timeout=15) as conn, \
            context.wrap_socket(conn,server_hostname=args.connect) as s:
        s.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
        s.settimeout(180)
        send(s,[code,signature,args.mode])
        request = receive(s)
        if isinstance(request,str):
            raise ValueError(request)
        w,scale,samples,first,end = request
        master = cfg['master']
        if (not 0<=first<end<=cfg['frames'] or w%32 or
            not 256<=w<=master['width'] or not 1<=scale<=master['scale'] or
            not 1<=samples<=master['samples']):
            raise ValueError('Job exceeds local film settings')
        gpu = renderer.Renderer(project,cfg,w,scale,samples,args.mode)
        send(s,gpu.ctx.info['GL_RENDERER'])
        def deliver(index, counts, raw):
            blob = zlib.compress(raw,1)
            if len(blob)>=len(raw):
                blob = raw
            send(s,[index,counts,len(blob)])
            s.sendall(blob)

        # Only one thread writes TLS. Overlap the next draw with lossless transfer.
        last = first-1
        count = 0
        with ThreadPoolExecutor(max_workers=1) as network:
            while True:
                batch = receive(s)
                if batch is None:
                    print(f'Sent {count} frames including the shared control.')
                    return
                if not isinstance(batch,list) or not 1<=len(batch)<=4:
                    raise ValueError('Invalid batch')
                pending = None
                for i in batch:
                    if type(i)!=int or not last<i<end:
                        raise ValueError('Invalid frame request')
                    raw = gpu.frame(i)
                    if pending:
                        pending.result()
                    pending = network.submit(deliver,i,gpu.frame_triangles,raw)
                    last = i
                    count += 1
                pending.result()


@contextlib.contextmanager
def connect(args, project, cfg, frames, quality, info):
    import subprocess
    signature = identity(project,cfg)
    context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    context.load_cert_chain(PAIR/'air.pem',PAIR/'key.pem')
    code = f'{secrets.randbelow(10**10):010d}'
    with contextlib.ExitStack() as stack:
        listener = stack.enter_context(socket.socket())
        listener.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
        test = args.team_test
        listener.bind(('127.0.0.1' if test else '',0 if test else args.port))
        listener.listen(1)
        listener.settimeout(300)
        if test:
            cmd = [ENGINE.parent/'ashen','worker',args.name,'--connect','127.0.0.1',
                   '--port',str(listener.getsockname()[1]),'--mode',str(args.mode)]
            proc = stack.enter_context(subprocess.Popen(cmd,stdin=subprocess.PIPE,text=True))
            proc.stdin.write(code+'\n')
            proc.stdin.close()
        else:
            print(f'Waiting on TCP {args.port} for 5 minutes. One-time worker code {code}',flush=True)
        conn,_ = listener.accept()
        listener.close()
        stack.enter_context(conn)
        conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
        conn.settimeout(15)
        s = stack.enter_context(context.wrap_socket(conn,server_side=True))
        token,remote,mode = receive(s)
        if not hmac.compare_digest(token,code):
            raise ValueError('Incorrect team code')
        if remote!=signature or mode!=args.mode:
            send(s,'Film, engine or mode differs. Sync trusted local inputs first.')
            raise ValueError('Worker inputs differ')
        s.settimeout(180)
        send(s,[*quality,frames.start,frames.stop])
        device = receive(s)
        if not isinstance(device,str) or not device.startswith('Apple M') or len(device)>80:
            raise ValueError('Invalid worker GPU')
        info.update(worker=device,loopback=test,inputs=signature,worker_frames=[],control=frames.start)
        print('Worker ready:',device,flush=True)
        yield s
        if test and proc.wait(timeout=15):
            raise RuntimeError('Loopback worker failed')


def distribute(s, gpu, frames, info):
    """Both GPUs claim ascending frame numbers. Only the main thread touches local GL."""
    from PIL import Image, ImageChops, ImageStat
    size = gpu.w*gpu.h*3
    first = frames.start
    condition = threading.Condition()
    cursor = first+1
    output = first
    ready = {}
    window = max(2,min(12,128*1024**2//size))
    stopped = False

    def remote():
        nonlocal cursor
        while True:
            with condition:
                condition.wait_for(lambda: stopped or cursor>=frames.stop or cursor<output+window)
                if stopped:
                    return
                if cursor>=frames.stop:
                    try:
                        send(s,None)
                    except OSError:
                        pass
                    return
                batch = list(range(cursor,min(cursor+3,output+window,frames.stop)))
                cursor += len(batch)
                condition.notify_all()
            try:
                send(s,batch)
                for i in batch:
                    result = fetch(s,i,size,gpu.samples)
                    with condition:
                        ready[i] = result
                        info['worker_frames'].append(i)
                        condition.notify_all()
            except (OSError,ValueError,TypeError) as err:
                with condition:
                    info['disconnect'] = str(err)
                    for i in batch:
                        if i>=output and i not in ready:
                            ready[i] = None
                    condition.notify_all()
                print('Worker lost. Completing remaining frames locally.',flush=True)
                return

    def local(i):
        data = gpu.frame(i)
        return data, gpu.frame_triangles

    with ThreadPoolExecutor(max_workers=1) as pool:
        send(s,[first])
        control = pool.submit(fetch,s,first,size,gpu.samples)
        data,counts = local(first)
        other,remote_counts = control.result()
        pair = [Image.frombytes('RGB',(gpu.w,gpu.h),p) for p in (data,other)]
        rms = max(ImageStat.Stat(ImageChops.difference(*pair)).rms)
        info['control_rms'] = rms
        if counts!=remote_counts or rms>1:
            raise ValueError(f'Control frame mismatch (RMS {rms:.3f})')
        ready[first] = data,counts
        task = pool.submit(remote)
        with condition:
            condition.wait_for(lambda: cursor>first+1 or task.done(),timeout=1)
        try:
            while output<frames.stop:
                with condition:
                    if output in ready:
                        result = ready.pop(output)
                        i = output
                    elif cursor<min(frames.stop,output+window):
                        i = cursor
                        cursor += 1
                        result = None
                    else:
                        if task.done():
                            task.result()
                            raise RuntimeError('Missing worker frame')
                        condition.wait(0.5)
                        continue
                if result is None:
                    result = local(i)
                if i!=output:
                    with condition:
                        ready[i] = result
                    continue
                yield result
                with condition:
                    output += 1
                    condition.notify_all()
            task.result()
            info['local_count'] = len(frames)-len(info['worker_frames'])
            print(f"Local {info['local_count']} / worker {len(info['worker_frames'])}",flush=True)
        finally:
            with condition:
                stopped = True
                condition.notify_all()
