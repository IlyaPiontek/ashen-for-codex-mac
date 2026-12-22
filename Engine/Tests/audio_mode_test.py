"""Default soundtrack, per-mode override, job isolation and asset validation."""
import json
from pathlib import Path
import tempfile
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import cli

with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    project = root/'Test'
    project.mkdir()
    config = dict(fps=24,frames=240,cuts=[0],audio='mix.wav')
    for file in ('mix.wav','study.wav'):
        (project/file).touch()
    (root/'outside.wav').touch()
    def save():
        (project/'film.json').write_text(json.dumps(config))
    save()
    assert cli.load(project,3)['audio']=='mix.wav'
    config['audio_by_mode']={'3':'study.wav'}
    save()
    assert cli.load(project,3)['audio']=='study.wav'
    assert cli.load(project)['audio']==cli.load(project,4)['audio']=='mix.wav'
    for bad in ('../outside.wav','missing.wav',False,''):
        config['audio_by_mode']['3']=bad
        save()
        try:
            cli.load(project,3)
        except ValueError:
            continue
        raise AssertionError('Invalid alternate file accepted')
print('PASS. Local alternate, default and invalid soundtrack cases.')
