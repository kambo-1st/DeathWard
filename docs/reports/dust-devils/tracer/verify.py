"""Measure both desktops against the pinned map and a single-file Linux control."""
import argparse
import json
from pathlib import Path
import runpy
import shutil

import numpy as np

HERE = Path(__file__).resolve().parent
ink = runpy.run_path(str(HERE.parent / 'ink/verify.py'))
check, read, compare, passes, summary, load, desktop_deltas, gameplay = (
    ink[k] for k in ('check', 'read', 'compare', 'passes', 'summary', 'load', 'desktop_deltas', 'gameplay')
)


def controlled(previous, linux, win):
    cases = {}
    files = {}
    table = ['series\tcase\tbackground\told_error\told_overlap\told_crop\terror\toverlap\tcrop\told_peak\tpeak']
    for group, names in ink['groups'].items():
        old, left, right = (root / group for root in (previous, linux, win))
        m, n = [load(p / 'metrics.json') for p in (left, right)]
        check(m['ink'] == n['ink'] and len(m['ink']) == 2*len(names), group + ' desktop metrics')
        check(max(m['viewport'], n['viewport']) < .00001, group + ' viewport')
        rows = {(name, bg): stats for name, bg, *stats in m['ink']}
        for name in sorted(names):
            before, current, other = (load(p / (name + '.json')) for p in (old, left, right))
            check(before == current, name + ' control input')
            desktop_deltas(current, other, name)
            for bg in ('sand', 'dark'):
                key = name + '-' + bg
                source = key + '-source.png'
                native = key + '-roughshod.png'
                files[key] = (left / source, old / native, left / native)
                ref, a, b = map(read, files[key])
                check(np.array_equal(ref, read(right / source)), key + ' browser')
                check(np.array_equal(b, read(right / native)), key + ' desktop pixels')
                x, y = compare(ref, a, bg), compare(ref, b, bg)
                check(y == rows[name, bg] and passes(y), key + ' measurements')
                peaks = [int(np.abs(ref-image).max()) for image in (a, b)]
                cases[key] = (x, y)
                table.append('\t'.join(map(str, (group, name, bg, *x, *y, *peaks))))
    check(len(cases) == 404, 'case count')
    summary('All', list(cases.values()))
    selected = set()
    for i, label in enumerate(('mean error', 'overlap')):
        delta = {k: y[i]-x[i] for k, (x, y) in cases.items()}
        for which in (min, max):
            key = which(delta, key=delta.get)
            print(label, which.__name__, 'change', key, f'{delta[key]:.7f}')
            selected.add(key)
        selected.add((max if i == 0 else min)(cases, key=lambda k: cases[k][1][i]))
        print(label, 'lower', sum(d < 0 for d in delta.values()), 'equal', sum(d == 0 for d in delta.values()),
              'higher', sum(d > 0 for d in delta.values()))
    selected.update(('42-9-110-upper-1111-sand', '38-13-75-upper-1410-dark', 'climb-sand'))
    return table, {k: (cases[k], files[k]) for k in sorted(selected)}


def gameplay_checks(previous, linux, win):
    table = ['desktop\tview\terror\toverlap\tcrop']
    recordings = {}
    for tag, root in [('previous', previous), ('linux', linux), ('win', win)]:
        for name, stats, (scene, ref, _) in gameplay(root / 'atlas'):
            check(passes(stats), tag + ' ' + name)
            if tag == 'previous':
                recordings[name] = (scene, ref)
            if tag == 'linux':
                check(all(np.array_equal(a,b) for a,b in zip(recordings[name], (scene,ref))), name + ' control scene')
            table.append('\t'.join(map(str, (tag, name, *stats))))
    check(len(table) == 16, 'missing scene')
    print('Five gameplay views each on the control, Linux and Windows')
    return table


def full_maps(previous, linux):
    rows = ['case\tchanged_pixels\tmax_channel_error\tmean_channel_error']
    for group, pattern, count in [('atlas', '*-mask.png', 5), ('atlas', '*-atlas-roughshod.png', 5),
                                  ('routes', '*-atlas-roughshod.png', 15)]:
        images = [p for p in (previous / group).glob(pattern) if '-source-' not in p.name]
        check(len(images) == count, str((group, pattern, len(images))))
        for p in sorted(images):
            other = linux / group / p.name
            if pattern == '*-mask.png':
                check(p.read_bytes() == other.read_bytes(), p.name + ' fog mask')
                continue
            # The survey contains animated water. Only remove the FPS readout
            # at the top left. Measure all other pixels, including the river.
            state = (p.name.removesuffix('-atlas-roughshod.png') + '.json')
            check(load(p.parent / state) == load(other.parent / state), state + ' changed')
            delta = np.abs(read(p)-read(other))
            delta[:32,:150] = 0
            rows.append('\t'.join(map(str, (p.name, (delta.max(axis=2)>0).sum(), delta.max(), delta.mean()))))
    print('Five identical discovery masks and 20 full-map frames compared')
    return rows


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures', type=Path, help='Root with control, linux and win captures')
    parser.add_argument('--publish', action='store_true')
    args = parser.parse_args()
    roots = [args.captures / name for name in ('control', 'linux', 'win')]
    table, selected = controlled(*roots)
    play = gameplay_checks(*roots)
    maps = full_maps(*roots[:2])
    if args.publish:
        views = HERE / 'views'
        views.mkdir(exist_ok=True)
        for key, (_, paths) in selected.items():
            for src, label in zip(paths, ('source', 'spur', 'tracer')):
                shutil.copyfile(src, views / (key+'-'+label+'.png'))
        gallery = {k: stats for k,(stats,_) in selected.items()}
        (HERE / 'pairs.js').write_text('const pairs='+json.dumps(gallery,separators=(',', ':'))+';\n')
        (HERE / 'pairs.tsv').write_text('\n'.join(table)+'\n')
        (HERE / 'maps.tsv').write_text('\n'.join(maps)+'\n')
        (HERE / 'gameplay.tsv').write_text('\n'.join(play)+'\n')
