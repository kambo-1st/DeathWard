#!/usr/bin/env python3
"""Play a saved encounter or start a canyon layout with a private save."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


# Order follows the ten decisions in docs/dust_devils_transfer.md.
STEPS = ('perch', 'camp', 'ford', 'span', 'dust', 'pursuit', 'landing', 'rail-yard', 'northwest', 'guardian')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('fight', nargs='?', help='A unique name like carrier, or a full key like 42-3-boss')
    parser.add_argument('--root', type=Path, help='Directory containing review saves and their matching build')
    parser.add_argument('--list', action='store_true', help='Show available fight keys or staged review options')
    parser.add_argument('--step', type=int, choices=range(1, len(STEPS)+1),
                        help='Open a transfer decision by number. ' +
                             ', '.join(f'{n} {name}' for n, name in enumerate(STEPS, 1)))
    parser.add_argument('--landing', action='store_true',
                        help='Open the stair checkpoint with the earlier fights skipped')
    parser.add_argument('--late', choices=list('1234567890'), help='Late floors menu number. '
                        '1–3 start floors 5–7, 4–6 start their bosses, 7–0 open close calls')
    site = parser.add_argument('--site', choices=['ford', 'falls', 'shore', 'inlet', 'canoe', 'west', 'east', 'tower', 'cart', 'ruins',
                                          'fires', 'camp', 'route', 'northwest', 'descent', 'pursuit', 'perch', 'span', 'chute',
                                          'dust', 'guardian', 'rail-yard', 'tether', 'outlaw', 'crowd', 'ambush'],
                        help='Inspect scenery, travel or a recorded fight in a private save')
    parser.add_argument('--layout', metavar='SEED-ROOMS-SCALE',
                        help='Start a new expedition using an exported layout, e.g. 42-9-111. Enables Game Tuning.')
    parser.add_argument('--river', choices=('on', 'off'), help='Override river eligibility on a fresh --layout')
    parser.add_argument('--mute', action='store_true')
    parser.add_argument('--short-dev', action='store_true', help='Enable Game Tuning')
    args = parser.parse_args()
    if args.step is not None:
        if args.fight or args.list or args.site or args.landing or args.layout or args.late:
            parser.error('Choose a single --step without another scene or --list')
        target = STEPS[args.step - 1]
        if target == 'landing':
            args.landing = True
        else:
            args.site = target

    def staged_options(folder):
        # Portable builds publish selected checkpoints instead of full recordings.
        for name in site.choices:
            if (folder / 'sites' / (name + '.save')).is_file():
                yield '--site ' + name
        if (folder / 'landing' / 'landing.save').is_file():
            yield '--landing'
        for number in '1234567890':
            if (folder / 'late' / (number + '.save')).is_file():
                yield '--late ' + number
        for profile in sorted((folder / 'presets').glob('*.json')):
            if profile.is_file() and re.fullmatch(r'[0-9]+-[0-9]+-[0-9]+', profile.stem):
                yield '--layout ' + profile.stem

    if args.late and (args.site or args.layout or args.landing or args.fight or args.list):
        parser.error('Choose a single --late checkpoint')
    if args.river and not args.layout:
        parser.error('Use --river with --layout. Saved games keep their terrain.')
    if args.site and (args.fight or args.list or args.layout or args.landing):
        parser.error('Choose a single --site without a layout or fight')
    if args.layout is not None:
        if args.fight or args.list or args.landing:
            parser.error('Choose either a new layout or a checkpoint')
        if not re.fullmatch(r'[0-9]+-[0-9]+-[0-9]+', args.layout):
            parser.error('Use a saved layout name such as 42-9-111')
    root = args.root
    if root is None:
        root = (Path(os.environ['LOCALAPPDATA']) / 'Roughshod/canyon-transfer'
                if os.name == 'nt' else Path(__file__).resolve().parents[1] / 'build')
        # Prefer the current Windows scratch drive. Earlier checkpoints
        # can still live on E: or under the local application data folder.
        bases = (Path('F:/Roughshod/canyon-transfer'), Path('E:/Roughshod/canyon-transfer'), root) if os.name == 'nt' else (root,)
        # Snapshots include a source fingerprint. Keep the executable and
        # recordings together, even during a new build in the parent folder.
        versions = ('rimrock', 'sepia', 'relief', 'spurs', 'quill', 'felt', 'prism', 'wick', 'parchment', 'cornice', 'pocket', 'kindling', 'eddy', 'umber', 'mesquite', 'calico', 'switchyard', 'inkwell', 'shale', 'cutbank', 'strata', 'gauntlet', 'stencil', 'current', 'denim', 'brim', 'footwork', 'footholds', 'watershed', 'packing', 'sole', 'thread', 'boardwalk', 'switchback' if os.name == 'nt' else 'switchback-stairs', 'foothold', 'tracer', 'spur', 'homing', 'relay', 'glint', 'ochre', 'sunrise', 'footfall', 'sundown', 'compass', 'ledger', 'bedrock', 'horizon', 'waterline', 'stride', 'planks', 'ink', 'silhouette', 'markers', 'wayfinder', 'creek', 'bend', 'air', 'banks', 'river')
        versions = ('waypoint', 'duster', 'projection', 'glass') + versions
        if args.site == 'canoe':
            versions = ('canoe',) + versions
        if args.site in ('camp', 'fires'):
            versions = ('campfire',) + versions
        if not args.river:
            versions += ('ford', 'beacon', 'sundial', 'timber', 'ridge')
        for candidate in (base / version for version in versions for base in bases):
            binary = candidate / ('cmake/Release/deathward.exe' if os.name == 'nt' else 'deathward')
            if not binary.is_file():
                continue
            report = candidate / 'reopen.log'
            if args.late:
                ready = (candidate / 'late' / (args.late + '.save')).is_file()
            elif args.site:
                ready = (candidate / 'sites' / (args.site + '.save')).is_file()
            elif args.layout:
                ready = (candidate / 'presets' / (args.layout + '.json')).is_file()
            elif args.landing:
                ready = (candidate / 'landing' / 'landing.save').is_file()
            elif args.fight in ('drift', '42-1-drift'):
                ready = (candidate / 'canyon-play-air' / 'wind.save').is_file()
            else:
                ready = report.is_file() and 'PASS reopened ' in report.read_text(errors='replace')
                if args.list and not ready:
                    ready = any(staged_options(candidate))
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
    if args.late:
        key = 'late-' + args.late
        saves[key] = root / 'late' / (args.late + '.save')
        if not saves[key].is_file():
            parser.error(f'Missing {saves[key]}. Use --root with a late-floor review build.')
    elif args.site:
        key = 'site-' + args.site
        saves[key] = root / 'sites' / (args.site + '.save')
        if not saves[key].is_file():
            if args.site == 'ambush':
                parser.error('Use --root with a late-floor review build containing the ambush.')
            if args.site in ('dust', 'guardian', 'rail-yard', 'tether', 'outlaw'):
                parser.error(f'Missing {saves[key]}. See docs/reports/dust-devils/silhouette/README.md for the playtest recordings.')
            flag = '--canyon-ford' if args.site in ('ford', 'falls', 'shore', 'inlet') else '--canyon-sites'
            if args.site == 'canoe':
                flag = '--canoe'
            if args.site in ('camp', 'fires'):
                flag = '--canyon-camp'
            if args.site in ('route', 'northwest', 'pursuit', 'span', 'chute'):
                flag = '--canyon-travel-review'
            parser.error(f'Missing {saves[key]}. Generate the sites with deathward_gds_tests {flag} {root / "sites"}.')
    elif args.layout:
        key = 'layout-' + args.layout
        profile = root / 'presets' / (args.layout + '.json')
        if not profile.is_file():
            parser.error(f'Missing layout {profile}')
    elif args.landing:
        if args.fight or args.list:
            parser.error('Use --landing alone for the stair test')
        key = 'landing'
        saves[key] = root / 'landing' / 'landing.save'
        if not saves[key].is_file():
            parser.error(f'No landing test under {root}. Use --root with a matching review build.')
    elif args.list:
        options = sorted(saves) or list(staged_options(root))
        if not options:
            parser.error(f'No review saves under {root}.')
        print('\n'.join(options))
        return
    elif not saves:
        parser.error(f'No fight recordings under {root}. Use --list to check for staged reviews.')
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
    command = [str(game), '--canyon-expedition', '--save', str(save)]
    if args.layout:
        command.extend(['--seed', args.layout.split('-')[0], '--overrides', str(profile)])
        if args.river:
            command.extend(['--canyon-river', args.river])
    else:
        shutil.copyfile(saves[key], save)
    print(f'Playing {key} with a private save in {session}', flush=True)
    if args.mute:
        command.append('--mute')
    if args.short_dev or args.layout or args.site or args.late or args.step:
        command.append('--short-dev')
    if os.name == 'posix':
        os.chdir(game.parent)
        os.execv(game, command)
    return subprocess.call(command, cwd=game.parent)


if __name__ == '__main__':
    raise SystemExit(main())
