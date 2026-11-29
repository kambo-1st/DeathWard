#!/usr/bin/env python3
"""Read-only preservation check; standard Python only, no game build or /tmp required."""
import hashlib
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
manifest = json.loads((HERE / 'archive-manifest.json').read_text())
total = 0
for entry in manifest['files']:
    path = (ROOT / entry['path']).resolve()
    assert path.is_relative_to(ROOT) and path.is_file(), entry['path']
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(chunk)
    assert path.stat().st_size == entry['bytes'] and digest.hexdigest() == entry['sha256'], entry['path']
    total += entry['bytes']
edit = json.loads((HERE / 'edit.portable.json').read_text())
assert len(edit['shots']) == 28 and sum(s['frames'] for s in edit['shots']) == 900
assert sum(s.get('take') == 'boar' for s in edit['shots']) == 1
assert sum('dust_storm' in s for s in edit['shots']) == 3
for shot in edit['shots']:
    if 'take' in shot:
        path = ROOT / shot['source_root'] / shot['take'] / 'video.mp4'
        assert path.is_relative_to(HERE / 'source-media') and path.is_file()
print(f'ARCHIVE PASS: {len(manifest["files"])} files, {total / 1048576:.2f} MiB; accepted movie and editable sources intact.')
