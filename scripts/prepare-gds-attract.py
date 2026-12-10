#!/usr/bin/env python3
"""Create portable playback copies of the accepted trailer; preserve the master."""
from pathlib import Path
import hashlib
import json
import subprocess
import imageio_ffmpeg

root = Path(__file__).resolve().parents[1]
source = root / 'trailer/fort-scenes-v2/roughshod-30s-fort-scenes-v2.mp4'
accepted = 'ed5881cb6f7309fcb5a36e2febcf1eeb8908894bb771e5f0db2dfd799d024d6d'
assert hashlib.sha256(source.read_bytes()).hexdigest() == accepted, 'Accepted trailer changed'
out = root / 'assets/gds/attract'
out.mkdir(parents=True, exist_ok=True)
ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()
subprocess.run([ffmpeg, '-y', '-v', 'error', '-i', str(source), '-an',
                '-vf', 'scale=1280:720', '-r', '30', '-c:v', 'mpeg1video',
                '-q:v', '2', '-bf', '0', '-f', 'mpeg', str(out / 'trailer.mpg')], check=True)
subprocess.run([ffmpeg, '-y', '-v', 'error', '-i', str(source), '-vn',
                '-c:a', 'libvorbis', '-q:a', '6', str(out / 'trailer.ogg')], check=True)
metadata = {'source': str(source.relative_to(root)), 'source_sha256': accepted,
            'duration_seconds': 30, 'resolution': [1280, 720], 'fps': 30,
            'files': {p.name: hashlib.sha256(p.read_bytes()).hexdigest()
                      for p in (out / 'trailer.mpg', out / 'trailer.ogg')}}
(out / 'provenance.json').write_text(json.dumps(metadata, indent=2) + '\n')
print(json.dumps(metadata, indent=2))
