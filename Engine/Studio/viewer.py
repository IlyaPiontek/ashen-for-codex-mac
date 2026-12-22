"""Read-only loopback viewer. No directory listing, writes, CORS or remote modules."""
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
import json
import mimetypes
from pathlib import Path
import re
from .core import local, read
from .history import get_manifest, revisions

WEB = Path(__file__).resolve().parents[1]/'Viewport'

def serve(path,port):
    m = get_manifest(path)
    cfg = m['film']
    versions = {p.name:p for p in revisions(path.parent)
                if (p/'preview/0001.png').exists() and get_manifest(p)['film']['fps']==cfg['fps']}
    if path.name not in versions:
        raise ValueError('Render preview first')
    info = dict(shot=m['shot'],revision=path.name,fps=cfg['fps'],frames=cfg['frames'],
                versions=list(versions),limits=read(path/'limitations.json'),
                movies=[p for p in ['preview','master','uhd'] if (path/p/'movie.mp4').is_file()])
    class View(BaseHTTPRequestHandler):
        def do_GET(self):
            if self.headers.get('Host')!=f'127.0.0.1:{port}':
                return self.send_error(403)
            route = self.path.split('?')[0]
            target = None
            try:
                if route=='/meta':
                    data = json.dumps(info).encode()
                    mime = 'application/json'
                else:
                    if route in ('/','/view.js'):
                        target = local(WEB,'index.html' if route=='/' else 'view.js')
                    elif re.fullmatch(r'/three/[\w/.-]+\.js',route):
                        target = local(WEB/'node_modules/three',route[7:])
                    elif route=='/scene.glb':
                        target = local(path,'viewport.glb')
                    elif re.fullmatch(r'/r\d+/\d{4}\.png',route):
                        _,r,image = route.split('/')
                        target = local(versions[r]/'preview',image)
                    elif route[1:] in info['movies']:
                        target = local(path/route[1:],'movie.mp4')
                    else:
                        return self.send_error(404)
                    data = target.read_bytes()
                    mime = mimetypes.guess_type(target)[0] or 'application/octet-stream'
            except (OSError,ValueError,KeyError):
                return self.send_error(404)
            length = len(data)
            span = re.fullmatch(r'bytes=(\d+)-(\d*)',self.headers.get('Range',''))
            if span:
                start,end = int(span[1]),min(int(span[2] or length-1),length-1)
                if start>end:
                    return self.send_error(416)
                self.send_response(206)
                self.send_header('Content-Range',f'bytes {start}-{end}/{length}')
                data = data[start:end+1]
            else:
                self.send_response(200)
            self.send_header('Content-Type',mime)
            self.send_header('Content-Length',str(len(data)))
            self.send_header('Accept-Ranges','bytes')
            self.send_header('Cache-Control','no-store')
            self.send_header('Cross-Origin-Resource-Policy','same-origin')
            self.send_header('Content-Security-Policy',"default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; img-src 'self' blob: data:; connect-src 'self' blob:; frame-ancestors 'none'")
            self.end_headers()
            try:
                self.wfile.write(data)
            except (ConnectionResetError,BrokenPipeError):
                pass
        def log_message(self,*args):
            pass
    with ThreadingHTTPServer(('127.0.0.1',port),View) as server:
        print(f'http://127.0.0.1:{port}/ • Control-C to close',flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
