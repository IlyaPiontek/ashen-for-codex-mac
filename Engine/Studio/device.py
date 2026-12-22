"""Small Cycles smoke render. Called with factory startup and autoexec disabled."""
import bpy, json, platform, sys, time
from pathlib import Path

def select(kind):
    prefs = bpy.context.preferences.addons['cycles'].preferences
    if kind == 'METAL':
        prefs.compute_device_type = kind
    prefs.refresh_devices()
    for dev in prefs.devices:
        dev.use = dev.type == kind
    devices = [d.name for d in prefs.devices if d.use]
    if not devices:
        raise RuntimeError(f"No {kind} devices found")
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'GPU' if kind == 'METAL' else 'CPU'
    return devices

if __name__ == '__main__':
    kind, output = sys.argv[-2:]
    start = time.monotonic()
    devices = select(kind)
    s = bpy.context.scene
    s.render.resolution_x = 320
    s.render.resolution_y = 180
    s.render.resolution_percentage = 100
    s.cycles.samples = 4
    s.cycles.use_denoising = True
    s.render.filepath = str(Path(output).with_suffix('.png'))
    bpy.ops.render.render(write_still=True)
    data = dict(kind=kind, devices=devices, version=bpy.app.version_string,
                build=bpy.app.build_hash.decode(), python=platform.python_version(),
                arch=platform.machine(), platform=platform.platform(), seconds=round(time.monotonic()-start,3))
    Path(output).write_text(json.dumps(data,indent=2))
