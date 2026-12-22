"""Content-addressed native builds with fresh C++ state per renderer."""
import ctypes as ct
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile
import time

NATIVE = Path(__file__).resolve().parent/'Native'

def checksum(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''):
            h.update(chunk)
    return h.hexdigest()

def compile_library(project,fps,precise=False,reuse=True):
    start = time.perf_counter()
    base = project/'.build'
    cache = base/'native-v1'
    if base.is_symlink() or cache.is_symlink():
        raise ValueError('Unsafe native build directory')
    cache.mkdir(parents=True,exist_ok=True)
    compiler = shutil.which('clang++')
    if not compiler:
        raise RuntimeError('Missing clang++')
    flags = [compiler,'-O3','-Wno-c++11-narrowing','-std=c++17','-ffast-math',
             f'-DASHEN_FPS={fps}','-I',str(project/'Scene'),'-I',str(NATIVE)]
    if precise:
        flags.append('-DASHEN_LOCAL_CLOCK=1')
    source = str(NATIVE/'bridge.cpp')
    version = subprocess.check_output([compiler,'--version']).decode()
    with tempfile.TemporaryDirectory(dir=cache) as tmp:
        work = Path(tmp)
        output = work/'stage.dylib'
        # Hash the actual preprocessed translation unit, including __has_include,
        # generated headers, SDK declarations, expanded paths and compiler defines.
        unit = work/'stage.ii'
        subprocess.run(flags+['-E',source,'-o',unit],check=True)
        key = hashlib.sha256(json.dumps([flags,version,platform.platform(),checksum(unit),
                              checksum(Path(__file__))]).encode()).hexdigest()
        artifact = cache/(key+'.dylib')
        signature = cache/(key+'.sha256')
        hit = False
        if reuse and artifact.is_file() and signature.is_file() and not (
                artifact.is_symlink() or signature.is_symlink()):
            # A distinct inode prevents dyld from sharing mutable scene statics
            # between two renderer instances in one process.
            shutil.copyfile(artifact,output)
            hit = checksum(output)==signature.read_text().strip()
        if not hit:
            # Compile the exact snapshot hashed above, even if an artist saves a
            # header while Clang is running. Preserve source line directives.
            subprocess.run([compiler,'-O3','-Wno-c++11-narrowing','-std=c++17',
                            '-ffast-math','-dynamiclib',unit,'-o',output],check=True)
            if reuse:
                cache_copy = work/'cached.dylib'
                shutil.copyfile(output,cache_copy)
                mark = work/'cached.sha256'
                mark.write_text(checksum(output))
                cache_copy.replace(artifact)
                mark.replace(signature)
        lib = ct.CDLL(str(output))
    info = dict(key=key,cache_hit=hit,seconds=round(time.perf_counter()-start,4),
                compiler=version.splitlines()[0],arch=platform.machine())
    return lib,info
