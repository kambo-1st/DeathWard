"""Measure the game's minimap against pinned browser captures on both desktops."""
import argparse
import json
import math
from pathlib import Path
import runpy
import shutil

import numpy as np
from PIL import Image


HERE = Path(__file__).resolve().parent
prior = runpy.run_path(str(HERE.parent / 'sundial/verify.py'))
check, read, compare, passes, summary, load, desktop_deltas = (
    prior[k] for k in ('check', 'read', 'compare', 'passes', 'summary', 'load', 'desktop_deltas')
)
layouts = prior['layouts']
groups = {
    'map-range': prior['states'](prior['controls']),
    'map-snap': prior['states'](prior['snaps']),
    'atlas': {'start', 'road', 'climb', 'half', 'clear', 'all', 'w640', 'w1024', 'w1440', 'w1920'},
}


def gameplay(root):
    """Measure the browser SVG and native overlay against the same bare scene."""
    for label in ('damaged', 'cooldown', 'full-640', 'full-1280', 'full-1920'):
        info = load(root / ('hud-' + label + '.json'))
        x, y, w, h = info['box']
        left, top = math.floor(x) - 10, math.floor(y) - 10
        crop = left, top, left + math.ceil(w) + 21, top + math.ceil(h) + 21
        frames = []
        for name in ('scene-' + label, 'hud-' + label + '-source', 'hud-' + label):
            with Image.open(root / (name + '.png')) as frame:
                check(frame.size == (info['width'], info['height']), name + ' dimensions')
                frames.append(np.array(frame.convert('RGB').crop(crop)))
        bg, ref, game = [image.astype(np.int16) for image in frames]
        a, b = [np.abs(image-bg).max(axis=2) > 12 for image in (ref, game)]
        check(a.any() and b.any(), label + ' missing map')
        diff = np.abs(ref-game)
        stats = [float(diff[a | b].mean()), float((a & b).sum() / (a | b).sum()), float(diff.mean())]
        yield label, stats, frames


def verify_gameplay(previous, linux, windows, publish):
    rows = ['desktop\tview\terror\toverlap\tcrop']
    states = {}
    originals = {}
    for system, root in [('previous', previous), ('linux', linux), ('windows', windows)]:
        for label, stats, (scene, reference, game) in gameplay(root / 'atlas'):
            check(passes(stats), system + ' ' + label)
            rows.append('\t'.join(map(str, (system, label, *stats))))
            states.setdefault(label, []).append(stats)
            if system == 'previous':
                originals[label] = scene, reference, game
            elif system == 'linux':
                bg, ref, old = originals[label]
                check(np.array_equal(bg, scene) and np.array_equal(ref, reference), label + ' scene changed')
                if publish:
                    for frame, tag in [(reference, 'source'), (old, 'previous'), (game, 'ink')]:
                        Image.fromarray(frame).save(HERE / 'views' / f'play-{label}-{tag}.png')
    for name, (old, new, win) in states.items():
        check(new[0] < old[0] and new[1] > old[1], name + ' gameplay regression')
        print(name, 'Linux', *np.round(new, 6), 'Windows', *np.round(win, 6))
    if publish:
        (HERE / 'gameplay.tsv').write_text('\n'.join(rows)+'\n')
    return {'play-'+key: values[:2] for key, values in states.items()}


def verify(previous, linux, windows, publish):
    measurements = {}
    files = {}
    table = ['series\tcase\tbackground\told_error\told_overlap\told_crop\terror\toverlap\tcrop']
    for group, cases in groups.items():
        before, left, right = (root / group for root in (previous, linux, windows))
        sets = [load(base / 'metrics.json') for base in (before, left, right)]
        for data in sets:
            check(data['viewport'] < .00001, group + ' CSS rectangle changed')
            check(len(data['ink']) == len(cases)*2, group + ' case count')
        check(sets[1]['ink'] == sets[2]['ink'], group + ' differing desktop metrics')
        old_rows, new_rows = [{(name, bg): stats for name, bg, *stats in data['ink']} for data in sets[:2]]
        pairs = []
        for name in sorted(cases):
            old, current, other = (load(base / (name + '.json')) for base in (before, left, right))
            check(old == current, name + ' different input to previous build')
            desktop_deltas(current, other, name)
            for bg in ('dark', 'sand'):
                key = name + '-' + bg
                source = key + '-source.png'
                native = key + '-roughshod.png'
                reference, a, b = read(left / source), read(before / native), read(left / native)
                check(np.array_equal(reference, read(before / source)), key + ' old source')
                check(np.array_equal(reference, read(right / source)), key + ' new source')
                check(np.array_equal(b, read(right / native)), key + ' desktop pixels')
                old_stats, new_stats = compare(reference, a, bg), compare(reference, b, bg)
                check(old_stats == old_rows[name, bg] and new_stats == new_rows[name, bg], key + ' stale readings')
                check(passes(new_stats), key + ' outside the original limits')
                check(new_stats[0] < old_stats[0] and new_stats[2] < old_stats[2], key + ' colour regression')
                pairs.append((old_stats, new_stats))
                measurements[key] = (old_stats, new_stats)
                table.append('\t'.join(map(str, (group, name, bg, *old_stats, *new_stats))))
                if group != 'atlas':
                    files[key] = (left / source, before / native, left / native)
        summary(group, pairs)
    check(len(measurements) == 404, 'missing measurements')
    values = list(measurements.values())
    summary('All', values)
    delta = {key: new[1]-old[1] for key, (old, new) in measurements.items()}
    for label, fn in [('higher', lambda d: d > 0), ('equal', lambda d: d == 0), ('lower', lambda d: d < 0)]:
        print('Overlap', label, sum(fn(d) for d in delta.values()))
    for key in sorted(delta, key=delta.get):
        if delta[key] < 0:
            print(key, f'{delta[key]*100:.6f} percentage points')
    print('PASS 404 matching source images and desktop pairs, lower mean absolute colour error in all 404')
    if publish:
        (HERE / 'views').mkdir(exist_ok=True)
    gameplay_views = verify_gameplay(previous, linux, windows, publish)
    if not publish:
        return

    # Include the weakest results and every loss, with both backgrounds,
    # for the same two discovery states at each selected window width.
    cases = {k for k in files if delta[k] < 0}
    for layout in layouts:
        keys = [k for k in files if k.startswith(layout+'-')]
        cases.add(min(keys, key=lambda k: measurements[k][1][1]))
        cases.add(max(keys, key=lambda k: measurements[k][1][0]))
        cases.add(min(keys, key=lambda k: measurements[k][1][0]-measurements[k][0][0]))
    selections = {(*k.split('-')[:3], k.split('-')[-2]) for k in cases}
    gallery = dict(gameplay_views)
    views = HERE / 'views'
    for k, paths in files.items():
        if (*k.split('-')[:3], k.split('-')[-2]) not in selections:
            continue
        gallery[k] = measurements[k]
        for src, label in zip(paths, ('source', 'previous', 'ink')):
            shutil.copyfile(src, views / (k+'-'+label+'.png'))
    (HERE / 'pairs.tsv').write_text('\n'.join(table)+'\n')
    (HERE / 'pairs.js').write_text('const pairs='+json.dumps(gallery,separators=(',', ':'))+';\n')
    print('Published', len(gallery), 'matched triplets')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('previous','linux','windows'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--publish',action='store_true')
    verify(**vars(parser.parse_args()))
