#!/usr/bin/env python3
"""Verify the vegetation-only revision against the preserved 300% trailer."""
import csv
import hashlib
import json
import re
import subprocess
from pathlib import Path

import imageio_ffmpeg

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).parent
WORK = ROOT / 'artifacts/trailer-vegetation-350'
REPORT = ROOT / 'docs/reports/trailer-vegetation-350'

def read(path):
    return json.loads(path.read_text())

def rows(path):
    with path.open() as stream:
        return list(csv.DictReader(stream))

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

config = read(HERE / 'edit.json')
old = read(ROOT / 'trailer/weather-cut/edit.json')
prior = read(ROOT / 'docs/reports/trailer-weather-cut/verification.json')
assert sha(ROOT / old['output']) == prior['video_sha256']
protected = read(ROOT / 'docs/reports/trailer-fort-cut/protected-inputs.json')
for file, digest in protected.items():
    assert sha(ROOT / file) == digest, file
assert {k: v for k, v in config.items() if k not in ('title', 'output', 'shots')} == {
    k: v for k, v in old.items() if k not in ('title', 'output', 'shots')}
assert len(config['shots']) == len(old['shots']) == 28
origins = {s['take']: ROOT / s['source_root'] / s['take'] for s in old['shots'] if 'take' in s}
previous_takes = {t['name']: t for t in read(ROOT / 'trailer/weather-cut/takes.json')['takes']}
records = []
for take in read(HERE / 'takes.json')['takes']:
    name = take['name']
    assert take == dict(previous_takes[name], vegetation=350)
    path = WORK / name
    meta = read(path / 'capture.json')
    trace, original = rows(path / 'trace.csv'), rows(origins[name] / 'trace.csv')
    visual, old_visual = rows(path / 'visual.csv'), rows(origins[name] / 'visual.csv')
    assert meta['capture_returncode'] == meta['encoder_returncode'] == 0
    assert meta['arguments']['vegetation'] == 350
    assert trace == original and len(trace) == take['seconds'] * 30, name
    assert (path / 'events.csv').read_bytes() == (origins[name] / 'events.csv').read_bytes(), name
    assert len(visual) == len(old_visual) == len(trace)
    for frame, before in zip(visual, old_visual):
        assert int(frame['vegetation_percent']) == 350
        assert int(frame['vegetation_instances']) > int(before['vegetation_instances']), name
        assert {k: v for k, v in frame.items() if not k.startswith('vegetation_')} == {
            k: v for k, v in before.items() if not k.startswith('vegetation_')}, name
    log = (path / 'capture.log').read_text()
    assert 'CLEAN_CAPTURE' in log and 'FAIL ' not in log
    records.append({'take': name, 'frames': len(trace), 'vegetation_percent': 350,
                    'previous_instances': int(old_visual[-1]['vegetation_instances']),
                    'vegetation_instances': int(visual[-1]['vegetation_instances']),
                    'gameplay_events_camera_weather_unchanged': True})

start = 0
storms, hubs = [], []
for shot, before in zip(config['shots'], old['shots']):
    assert {k: v for k, v in shot.items() if k != 'source_root'} == {
        k: v for k, v in before.items() if k != 'source_root'}
    if 'take' in shot:
        path = ROOT / shot['source_root'] / shot['take']
        end = shot['in_frame'] + shot['frames']
        trace = rows(path / 'trace.csv')
        assert end <= len(trace) and all(int(r['hp']) > 0 for r in trace[shot['in_frame']:end])
        if 'scene' in shot:
            assert shot == before  # The same source files, crop and in/out points.
            hubs.append({'take': shot['take'], 'source_video_sha256': sha(path / 'video.mp4')})
        elif 'dust_storm' in shot:
            assert all(abs(float(v['storm']) - .85) < .0001
                       for v in rows(path / 'visual.csv')[shot['in_frame']:end])
            storms.append({'name': shot['name'], 'start': start / 30,
                           'seconds': shot['frames'] / 30, 'strength': .85})
        else:
            assert all(float(v['storm']) == 0 for v in rows(path / 'visual.csv')[shot['in_frame']:end])
    start += shot['frames']
assert start == 900 and storms == prior['storm_shots'] and len(hubs) == 3
assert sum(s.get('take') == 'boar' for s in config['shots']) == 1
for file in ('sound-events.json', 'music.wav', 'effects.wav', 'master.wav'):
    assert sha(WORK / 'edit' / file) == sha(ROOT / 'artifacts/trailer-weather-cut/edit' / file), file

video = ROOT / config['output']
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
summary = {'status': 'technical checks passed; human review pending', 'seconds': seconds,
           'frames': frames, 'resolution': list(metadata['size']), 'vegetation_percent': 350,
           'gameplay_captures': records, 'storm_shots': storms, 'reused_hub_sources': hubs,
           'hub_camera': prior['hub_camera'], 'authored_hub_plants': prior['authored_hub_plants'],
           'boar_appearances': 1, 'picture_shots': 28, 'edit_and_audio_unchanged': True,
           'protected_files_verified': len(protected), 'previous_movie_unchanged': True,
           'integrated_lufs': float(levels['input_i']), 'true_peak_db': float(levels['input_tp']),
           'video_sha256': sha(video)}
(REPORT / 'verification.json').write_text(json.dumps(summary, indent=2) + '\n')
print(json.dumps(summary, indent=2))
