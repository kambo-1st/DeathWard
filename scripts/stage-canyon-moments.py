#!/usr/bin/env python3
"""Extend an existing canyon review with verified campaign saves and a local playtest page."""

import argparse
import filecmp
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile


HERE = Path(__file__).resolve().parent
SITE_KEYS = {
    'Dust': ('dust', '42-1-drift'),
    'Guardian': ('guardian', '42-1-boss'),
    'Rail Yard': ('rail-yard', '38-3-boss'),
    'Tether': ('tether', '81-4-tether'),
    'Outlaws': ('outlaw', '42-1-outlaw'),
    'Ambush': ('ambush', '42-7-entry-5'),
}


def recording(folder, key):
    seed, floor, scene = key.split('-', 2)
    if key == '42-1-drift':
        return folder / 'canyon-play-air/wind.save'
    suffix = '' if scene == 'start' else '-' + scene
    return folder / f'canyon-play-{seed}/floor-{floor}{suffix}.save'


def page(root, files):
    # Use only frames from this package. The version in the repository
    # retains the earlier reports for readers who want the history.
    frames = {}

    def frame(area, photo, **links):
        for item in (photo, *links.values()):
            if item not in files and not (root / item).is_file():
                raise FileNotFoundError(root / item)
        frames[area] = dict(image=photo, links=list(links.items()))

    frame('Cliffs', 'sites/perch.png', **{'West cliff': 'sites/west.png', 'Boundary': 'sites/shore-bank.png'})
    frame('Ground', 'sites/camp.png', Wagon='sites/cart.png', Fireplaces='sites/fires.png')
    frame('Routes', 'sites/ford.png', **{'Waterfall': 'sites/ford-falls.png', 'Bridge': 'sites/ford-deck.png',
                                        'Boundary river': 'sites/shore.png', 'Second waterfall': 'sites/shore-falls.png'})
    frame('Elevation', 'sites/span.png', Chute='sites/chute.png', Approach='landing/approach.png')
    frame('Camera', 'review/breeze.png', **{'River approach': 'sites/ford-approach.png'})
    frame('Characters', 'sites/pursuit.png', Outlaws='review/outlaw.png', Crowd='sites/crowd.png')
    frame('Combat', 'landing/ascent.png', Approach='landing/approach.png')
    frame('Progression', 'review/rail-yard.png', Ambush='review/ambush.png', Tether='review/tether.png')
    maps = {'Downhill': 'sites/descent-map.png', 'Northwest': 'sites/northwest-outbound.png'}
    if (root / 'Compare Maps.html').is_file():
        maps['Compare with Dust Devils'] = 'Compare Maps.html'
    frame('Map', 'sites/northwest-inbound.png', **maps)
    frame('HUD', 'review/guardian.png', Volley='review/volley.png')
    template = (HERE.parent / 'docs/reports/dust-devils/review.html').read_text(encoding='utf-8')
    if not re.fullmatch('[a-z0-9-]+', root.name) or template.count('const staged=null;') != 1:
        raise ValueError('Check the build folder name and playtest template')
    template = re.sub(r'(<span id="build">)[^<]+', lambda m: m[1]+root.name.capitalize(), template)
    return template.replace('const staged=null;', 'const staged=' + json.dumps(frames) + ';').encode()


def stage(root, release, captures):
    windows = (root / 'cmake/Release/deathward.exe').is_file()
    game = 'deathward.exe' if windows else 'deathward'
    tested = release / game
    staged = root / 'cmake/Release' / game if windows else root / game
    if not filecmp.cmp(tested, staged, shallow=False):
        raise ValueError('The staged game differs from the test build')
    late = (HERE / 'canyon-late-slots.txt').read_text().splitlines()
    keys = [key for site, key in SITE_KEYS.values()] + late
    if len(late) != 10 or len(set(keys)) != len(keys):
        raise ValueError('Unexpected late-floor slot list')

    def argument(path):
        if windows and os.name == 'posix':
            return subprocess.check_output(['wslpath', '-w', path], text=True).strip()
        return str(path)

    # The native game requires its own save fingerprint and checks that a
    # recorded encounter is live and paused, on the right floor, without god mode.
    runner = release / ('deathward_gds_tests.exe' if windows else 'deathward_gds_tests')
    with tempfile.TemporaryDirectory(prefix='canyon-moments-', dir=captures) as scratch:
        manifest = Path(scratch) / 'moments.txt'
        manifest.write_text('\n'.join(keys) + '\n', encoding='ascii')
        subprocess.run([runner, '--canyon-checkpoints', argument(captures), argument(manifest)],
                       cwd=release, check=True)

    files = {}
    for launcher, (site, key) in SITE_KEYS.items():
        source = recording(captures, key)
        files[f'sites/{site}.save'] = source
        if site != 'dust':
            files[f'review/{site}.png'] = source.with_suffix('.png')
        if windows:
            files[f'Play {launcher}.cmd'] = HERE / 'play-canyon-ford.cmd'
    files['review/breeze.png'] = captures / 'canyon-play-air/breeze-roughshod.png'
    files['review/volley.png'] = captures / 'canyon-play-42/floor-1-volley-21.png'
    for i, key in enumerate(late, start=1):
        files[f'late/{i%10}.save'] = recording(captures, key)
    if windows:
        files['Play Late Floors.cmd'] = HERE / 'play-canyon-late.cmd'
        files['Play Review.cmd'] = HERE / 'play-canyon-review.cmd'
    payload = {name: source.read_bytes() for name, source in files.items()}
    payload['Review.html'] = page(root, files)
    # An interrupted stage can be resumed. Never overwrite changed or personal files.
    pending = []
    for name, data in payload.items():
        target = root / name
        if not data or (target.exists() and target.read_bytes() != data):
            raise ValueError(f'Empty input or conflicting file at {target}')
        if not target.exists():
            pending.append(target)
    for target in pending:
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open('xb') as output:
            output.write(payload[target.relative_to(root).as_posix()])
    print(f'{len(keys)} checkpoints verified, {len(pending)} files added under {root}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path, help='Existing review with sites and landing')
    parser.add_argument('release', type=Path, help='Matching directory containing game and tests')
    parser.add_argument('captures', type=Path, help='Campaign output containing canyon-play-* directories')
    args = parser.parse_args()
    stage(args.root.resolve(), args.release.resolve(), args.captures.resolve())
