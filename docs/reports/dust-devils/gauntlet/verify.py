"""Verify matching entry logs and the earned fight saves on the two desktops."""
import argparse
import csv
import json
from pathlib import Path
import re
from PIL import Image, ImageChops, ImageStat

HERE = Path(__file__).parent
SLOTS = (HERE.parents[3] / 'scripts/canyon-late-slots.txt').read_text().splitlines()
CAMPAIGNS = {42: (7, 49, 84), 2: (6, 43, 72), 15: (8, 58, 99)}
COLUMNS = 'seed floor room half_hearts threats boss items damage_on_entry idle_hit_tick walk dodge cooldown hurt'.split()


def read(root):
    entries, cleared = {}, {}
    for seed, (floors, fights, visits) in CAMPAIGNS.items():
        lines = (root / f'{seed}.log').read_text(errors='replace').splitlines()
        for action in ('record', 'replay'):
            assert f'PASS {action} seed {seed} floors {floors} fights {fights} visits {visits}' in lines
        for line in lines:
            if line.startswith('ENTRY '):
                row = dict(zip(COLUMNS, line.split()[1:], strict=True))
                key = tuple(int(row[n]) for n in ('seed', 'floor', 'room'))
                assert key[0] == seed and key not in entries
                assert float(row['damage_on_entry']) == 0 and int(row['half_hearts']) > 0, key
                assert 0 <= int(row['idle_hit_tick']) <= 180
                assert 0 <= int(row['walk']) <= 8 and 0 <= int(row['dodge']) <= 8
                assert max(int(row['walk']), int(row['dodge'])) > 0, key
                entries[key] = row
            if line.startswith('CLEAR '):
                match = re.fullmatch(r'CLEAR (\d+) floor-(\d+)-entry-(\d+) ticks (\d+) hp (\d+) equal save', line)
                a, b, c, ticks, hp = map(int, match.groups())
                assert a == seed and (a, b, c) not in cleared and ticks > 0 and hp > 0
                cleared[a, b, c] = (ticks, hp)
        assert sum(k[0] == seed for k in entries) == fights
        assert {k[1] for k, row in entries.items() if k[0] == seed and row['boss'] == '1'} == set(range(1, floors+1))
    assert len(cleared) == 8
    return entries, cleared


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('linux', type=Path)
    parser.add_argument('windows', type=Path)
    parser.add_argument('--output', type=Path, help='Write tables and the Windows gallery to this folder')
    args = parser.parse_args()
    entries, cleared = read(args.linux)
    assert (entries, cleared) == read(args.windows)
    hits = {key: int(row['idle_hit_tick']) for key, row in entries.items() if int(row['idle_hit_tick'])}
    print('Identical entries', len(entries), 'clears', len(cleared))
    print('Idle hits', len(hits), 'earliest', min(hits.items(), key=lambda p:p[1]))
    for col in ('walk', 'dodge'):
        values = [int(row[col]) for row in entries.values()]
        print(col, 'minimum', min(values), 'all directions', values.count(8))
    assert len(SLOTS) == len(set(SLOTS)) == 10
    gallery = []
    for i, key in enumerate([*SLOTS, '42-7-entry-5'], 1):
        seed, floor, scene = key.split('-', 2)
        name = f'floor-{floor}' + ('' if scene == 'start' else '-' + scene)
        src = Path(f'canyon-play-{seed}') / name
        for root in (args.linux, args.windows):
            assert (root / src.with_suffix('.save')).stat().st_size > 0
        if scene == 'start':
            continue
        at = int(seed), int(floor), int(scene.removeprefix('entry-'))
        ticks, hp = cleared[at]
        row = dict(entries[at], slot=i % 10 if i<=10 else 'ambush', clear_ticks=ticks, remaining=hp)
        print(key, 'idle', row['idle_hit_tick'], 'walk', row['walk'], 'dodge', row['dodge'], 'clear', ticks, hp)
        with Image.open(args.linux / src.with_suffix('.png')) as a, Image.open(args.windows / src.with_suffix('.png')) as b:
            assert a.size == b.size == (1280, 800)
            diff = ImageStat.Stat(ImageChops.difference(a.convert('RGB'), b.convert('RGB')))
            row['rgb_difference'] = round(sum(diff.mean) / 3, 5)
            if args.output:
                dest = args.output / f'{key}.webp'
                b.save(dest, lossless=True, exact=True)
                with Image.open(dest) as saved:
                    assert saved.convert('RGB').tobytes() == b.convert('RGB').tobytes()
        gallery.append(row)
        if row['slot'] == 'ambush':
            assert row['idle_hit_tick'] == '32'
            for tick in (15, 31):
                shot = src.with_name(name + f'-idle-{tick}.png')
                with Image.open(args.linux / shot) as a, Image.open(args.windows / shot) as b:
                    assert a.size == b.size == (1280, 800)
                    diff = ImageStat.Stat(ImageChops.difference(a.convert('RGB'), b.convert('RGB')))
                    print('Idle frame', tick, 'mean RGB difference', sum(diff.mean) / 3)
                    if args.output:
                        dest = args.output / f'{key}-idle-{tick}.webp'
                        b.save(dest, lossless=True, exact=True)
                        with Image.open(dest) as saved:
                            assert saved.convert('RGB').tobytes() == b.convert('RGB').tobytes()
    assert len(gallery) == len(cleared)
    if args.output:
        with (args.output / 'entries.tsv').open('w', newline='') as f:
            writer = csv.DictWriter(f, fieldnames=COLUMNS, delimiter='\t', lineterminator='\n')
            writer.writeheader()
            writer.writerows(entries.values())
        (args.output / 'scenes.js').write_text('const scenes = ' + json.dumps(gallery, indent=2) + ';\n')


if __name__ == '__main__':
    main()
