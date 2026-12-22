"""Report one clip, counting scene geometry once per shutter sample."""
from bisect import bisect_right
from datetime import datetime
import json
from pathlib import Path
import time

LANGUAGES = {
    'C++17': '3D scene, meshes, camera and animation',
    'GLSL': 'GPU shading and post-processing',
    'Python 3': 'scene compilation, render control and encoding pipeline',
}


def begin(project):
    """Mark a work session without changing any prior reports."""
    marker = project / 'Production' / 'construction.json'
    marker.parent.mkdir(exist_ok=True)
    data = {'started_at': datetime.now().astimezone().isoformat(timespec='milliseconds')}
    marker.write_text(json.dumps(data, indent=2)+'\n')
    return data['started_at']


def construction(project):
    """Elapsed wall time through the last input edit, independent of rerenders."""
    marker = project / 'Production' / 'construction.json'
    files = [project / 'film.json']
    for folder in ('Scene', 'Look', 'Assets', 'Tools'):
        files.extend(p for p in (project/folder).rglob('*')
                     if p.is_file() and not p.is_symlink() and not p.name.startswith('.')
                     and '__pycache__' not in p.parts)
    try:
        dates = [p.stat().st_mtime for p in files]
        end = min(max(dates), time.time())
        if marker.is_file():
            start = datetime.fromisoformat(json.loads(marker.read_text())['started_at']).timestamp()
            method = 'Session start to last production edit, including iteration'
            if end < start:
                return {'seconds': None, 'method': 'No production edits since session start'}
        else:
            start = min(dates)
            if start == end or end-start > 8*3600:
                return {'seconds': None, 'method': 'No construction session recorded'}
            method = 'Estimated from first and last saved production inputs'
        def stamp(t):
            return datetime.fromtimestamp(t).astimezone().isoformat(timespec='milliseconds')
        return dict(started_at=stamp(start), last_edit=stamp(end),
                    seconds=round(end-start, 3), method=method)
    except (OSError, KeyError, TypeError, ValueError, OverflowError):
        return {'seconds': None, 'method': 'Construction clock unavailable'}


def stats(values):
    return {'min': min(values), 'max': max(values),
            'mean': round(sum(values)/len(values), 2), 'observations': len(values)}


def summarize(cuts, frames, triangles, timing):
    # A title card bypasses the mesh builder. It represents zero scene triangles.
    by_shot = {}
    all_counts = []
    for frame, counts in zip(frames, triangles):
        shot = bisect_right(cuts, frame)
        row = by_shot.setdefault(shot, {'shot': shot, 'first_frame': frame, 'last_frame': frame,
                                        'frames': 0, 'counts': []})
        row['last_frame'] = frame
        row['frames'] += 1
        row['counts'].extend(counts)
        all_counts.extend(counts)
    if sum(r['frames'] for r in by_shot.values()) != len(frames) or len(triangles) != len(frames):
        raise ValueError('Geometry measurement does not cover the frame list')
    for row in by_shot.values():
        row['triangles'] = stats(row.pop('counts'))
    return dict(construction=timing, scene_triangles=stats(all_counts),
                shot_count=len(by_shot), frame_count=len(frames),
                shots=list(by_shot.values()), languages=LANGUAGES)


def span(values):
    lo, hi = values['min'], values['max']
    return f'{lo:,}' if lo == hi else f'{lo:,}–{hi:,}'


def report(title, meta):
    b = meta['breakdown']
    clock = b['construction']
    seconds = clock.get('seconds')
    elapsed = 'Untracked' if seconds is None else f'{seconds/60:.2f} min ({seconds:,.1f} s)'
    size = ' × '.join(str(v) for v in meta['size'])
    count = b['frame_count']
    duration = '' if meta['action']=='proof' else f" · {count/meta['fps']:g} s"
    triangles = b['scene_triangles']
    rows = [
        f"# {title} · {meta['action']}", '',
        f"{size} · {meta['fps']} fps{duration} · {meta['renderer']} · {meta.get('audio','stills')}", '',
        '| Measure | Result |', '|---|---|',
        f"| Construction | {elapsed} · {clock['method']} |",
        f"| ASHEN | {meta['render_and_encode_seconds']:,.3f} s drawing and output · {meta['total_seconds']:,.3f} s including setup |",
        f"| Scene triangles | {span(triangles)} · {triangles['mean']:,.0f} average |",
        f"| Shots | {b['shot_count']} |", f"| Frames | {count:,} |",
        '| Languages | ' + ' · '.join(b['languages']) + ' |', '',
        '| Shot | First frame | Last frame | Frames | Triangles | Average |',
        '|---:|---:|---:|---:|---:|---:|']
    for s in b['shots']:
        rows.append(f"| {s['shot']} | {s['first_frame']} | {s['last_frame']} | {s['frames']:,} | "
                    f"{span(s['triangles'])} | {s['triangles']['mean']:,.0f} |")
    rows += ['', 'Triangle counts include all opaque and transparent scene meshes before visibility tests. '
             'Each shutter sample counts once. Reflection captures and repeat drawing passes are excluded.', '',
             'Construction uses elapsed time through the last saved input. Earlier tests may overlap it. '
             'The ASHEN timer covers this run only.', '']
    rows.extend(f'* **{lang}** handles {use}.' for lang,use in b['languages'].items())
    return '\n'.join(rows)+'\n'
