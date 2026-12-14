#!/usr/bin/env python3
"""Open a fresh copy of a recorded encounter with its matching desktop build."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('fight', nargs='?', help='A unique name like carrier, or a full key like 42-3-boss')
    parser.add_argument('--root', type=Path, help='Directory containing canyon-play-SEED folders and the matching build')
    parser.add_argument('--list', action='store_true', help='Show the available seed-floor-fight keys')
    parser.add_argument('--landing', action='store_true',
                        help='Open the separate seed 15 stair test with the earlier fights skipped')
    parser.add_argument('--mute', action='store_true')
    parser.add_argument('--short-dev', action='store_true', help='Enable Game Tuning')
    args = parser.parse_args()
    root = args.root
    if root is None:
        root = (Path(os.environ['LOCALAPPDATA']) / 'Roughshod/canyon-transfer'
                if os.name == 'nt' else Path(__file__).resolve().parents[1] / 'build')
        # Snapshots include a source fingerprint. Keep the executable and
        # recordings together, even during a new build in the parent folder.
        for version in ('timber', 'ridge'):
            candidate = root / version
            binary = candidate / ('cmake/Release/deathward.exe' if os.name == 'nt' else 'deathward')
            if not binary.is_file():
                continue
            report = candidate / 'reopen.log'
            if args.landing:
                ready = (candidate / 'landing' / 'landing.save').is_file()
            else:
                ready = report.is_file() and 'PASS reopened ' in report.read_text(errors='replace')
            if ready:
                root = candidate
                break
    root = root.resolve()
    saves = {}
    for path in root.glob('canyon-play-*/floor-*-*.save'):
        match = re.fullmatch(r'canyon-play-(\d+)/floor-(\d+)-([\w-]+)\.save', path.relative_to(root).as_posix())
        if match and path.is_file():
            saves['-'.join(match.groups())] = path
    breeze = root / 'canyon-play-air' / 'wind.save'
    if breeze.is_file():
        saves['42-1-drift'] = breeze
    camp = root / 'canyon-play-camp' / 'camp.save'
    if camp.is_file():
        saves['42-1-camp'] = camp
    if args.landing:
        if args.fight or args.list:
            parser.error('Use --landing alone for the stair test')
        key = 'landing'
        saves[key] = root / 'landing' / 'landing.save'
        if not saves[key].is_file():
            parser.error(f'No landing test under {root}. Use --root with a matching review build.')
    elif not saves:
        parser.error(f'No review saves under {root}. See docs/reports/dust-devils/shells/README.md to generate them.')
    elif args.list:
        print('\n'.join(sorted(saves)))
        return
    elif args.fight in saves:
        key = args.fight
    else:
        matches = [k for k in saves if k.split('-', 2)[2] == args.fight]
        if len(matches) != 1:
            parser.error('Choose one fight from ' + ', '.join(sorted(matches or saves)))
        key = matches[0]
    game = root / ('cmake/Release/deathward.exe' if os.name == 'nt' else 'deathward')
    if not game.is_file():
        parser.error(f'Missing executable {game}')
    session = Path(tempfile.mkdtemp(prefix=f'review-{key}-', dir=root))
    save = session / 'campaign.save'
    shutil.copyfile(saves[key], save)
    print(f'Playing {key} with a private save in {session}', flush=True)
    command = [str(game), '--canyon-expedition', '--save', str(save)]
    if args.mute:
        command.append('--mute')
    if args.short_dev:
        command.append('--short-dev')
    if os.name == 'posix':
        os.chdir(game.parent)
        os.execv(game, command)
    return subprocess.call(command, cwd=game.parent)


if __name__ == '__main__':
    raise SystemExit(main())
