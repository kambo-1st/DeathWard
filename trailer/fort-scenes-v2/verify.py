#!/usr/bin/env python3
"""Check the three recaptured hub moments and preservation of the action edit."""
import csv
import hashlib
import json
import math
import re
import subprocess
from pathlib import Path
import imageio_ffmpeg

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).parent
WORK = ROOT / 'artifacts/trailer-fort-scenes-v2'
REPORT = ROOT / 'docs/reports/trailer-fort-scenes-v2'
read = lambda p: json.loads(p.read_text())
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
def rows(p):
    with p.open() as stream:
        return list(csv.DictReader(stream))

edit = read(HERE / 'edit.json')
old = read(ROOT / 'trailer/vegetation-350/edit.json')
prior = read(ROOT / 'docs/reports/trailer-vegetation-350/verification.json')
assert sha(ROOT / old['output']) == prior['video_sha256']
protected = read(ROOT / 'docs/reports/trailer-fort-cut/protected-inputs.json')
for file, digest in protected.items():
    assert sha(ROOT / file) == digest, file
assert len(edit['shots']) == len(old['shots']) == 28
assert sum(s['frames'] for s in edit['shots']) == 900
assert {k: v for k, v in edit.items() if k not in ('title', 'output', 'shots')} == {
    k: v for k, v in old.items() if k not in ('title', 'output', 'shots')}
scenes = read(HERE / 'scenes.json')['shots']
reference = rows(ROOT / 'artifacts/trailer-vegetation-350/red-bees/visual.csv')[0]
unchanged, records = 0, []
for index, (shot, before) in enumerate(zip(edit['shots'], old['shots'])):
    if 'scene' not in shot:
        assert shot == before, shot['name']
        assert sha(WORK / 'edit' / f'{index:02d}.mp4') == sha(
            ROOT / 'artifacts/trailer-vegetation-350/edit' / f'{index:02d}.mp4'), shot['name']
        unchanged += 1
        continue
    for key in ('take', 'frames', 'crop_zoom', 'beat', 'scene'):
        assert shot[key] == before[key], key
    path = ROOT / shot['source_root'] / shot['take']
    meta = read(path / 'capture.json')
    assert meta['capture_returncode'] == meta['encoder_returncode'] == 0
    assert meta['shot'] == scenes[shot['take']]
    trace, visual = rows(path / 'trace.csv'), rows(path / 'visual.csv')
    assert len(trace) == len(visual) == meta['frames'] == 60
    assert all(r['walkable'] == r['draw_state_unchanged'] == '1' and int(r['hp']) > 0 for r in trace)
    for frame in visual:
        assert int(frame['vegetation_percent']) == 350
        assert all(abs(float(frame[k]) - float(reference[k])) < .0002
                   for k in ('offset_x', 'offset_y', 'offset_z', 'fovy'))
    selected = trace[shot['in_frame']:shot['in_frame'] + shot['frames']]
    assert len(selected) == shot['frames']
    assert all(100 < float(r['screen_x']) < 1820 and 100 < float(r['screen_y']) < 980 for r in selected)
    distance = sum(math.hypot(float(b['x']) - float(a['x']), float(b['z']) - float(a['z']))
                   for a, b in zip(selected, selected[1:]))
    assert distance > 2.5, (shot['take'], distance)
    assert sum(float(r['speed']) > .5 for r in selected) >= len(selected) * .6
    log = (path / 'capture.log').read_text()
    assert 'original_scene=1 hud=0 helpers=0' in log and 'FAIL ' not in log
    records.append({'take': shot['take'], 'selected_frames': len(selected),
                    'player_travel_metres': round(distance, 3), 'player_in_frame': True,
                    'walkable_and_draw_state_unchanged': True, 'camera_offset_fov_preserved': True,
                    'source_video_sha256': sha(path / 'video.mp4')})
assert unchanged == 25 and len(records) == 3
for file in ('sound-events.json', 'music.wav', 'effects.wav', 'master.wav'):
    assert sha(WORK / 'edit' / file) == sha(ROOT / 'artifacts/trailer-vegetation-350/edit' / file)
assert sum(s.get('take') == 'boar' for s in edit['shots']) == 1
assert sum('dust_storm' in s for s in edit['shots']) == 3
video = ROOT / edit['output']
frames, seconds = imageio_ffmpeg.count_frames_and_secs(str(video))
assert frames == 900 and abs(seconds - 30) < .04
reader = imageio_ffmpeg.read_frames(str(video))
metadata = next(reader)
reader.close()
assert tuple(metadata['size']) == (1920, 1080) and abs(metadata['fps'] - 30) < .01
result = subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), '-hide_banner', '-i', str(video),
                         '-map', '0:v', '-map', '0:a', '-af',
                         'loudnorm=I=-16:TP=-1.5:LRA=11:print_format=json', '-f', 'null', '-'],
                        capture_output=True, text=True)
assert result.returncode == 0
(REPORT / 'decode.log').write_text(result.stderr)
levels = json.loads(re.findall(r'\{[^{}]+\}', result.stderr)[-1])
assert float(levels['input_tp']) <= -1 and abs(float(levels['input_i']) + 16) < 1
assert '48000 Hz, stereo' in result.stderr
summary = {'status': 'technical checks passed; human visual acceptance pending',
           'frames': frames, 'seconds': seconds, 'resolution': list(metadata['size']),
           'revised_hub_shots': records, 'unchanged_encoded_other_clips': unchanged,
           'vegetation_percent': 350, 'dust_storm_shots': 3, 'boar_appearances': 1,
           'audio_and_cut_timing_unchanged': True, 'protected_files_verified': len(protected),
           'previous_movie_unchanged': True, 'integrated_lufs': float(levels['input_i']),
           'true_peak_db': float(levels['input_tp']), 'video_sha256': sha(video)}
(REPORT / 'verification.json').write_text(json.dumps(summary, indent=2) + '\n')
print(json.dumps(summary, indent=2))
