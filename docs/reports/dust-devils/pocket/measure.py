"""Measure the actual HUD captures and check the rest of the screen for changes."""
from pathlib import Path
import csv
import sys

import numpy as np
from PIL import Image


def read_rows(folder, name):
    with (folder / name).open() as src:
        return {key: values for key, *values in csv.reader(src, delimiter='\t')}


def read_image(folder, scene):
    with Image.open(folder / ('hud-' + scene + '.png')) as im:
        return np.asarray(im.convert('RGB'))


def item(image, charged, before):
    h, w, _ = image.shape
    scale = min(1.5, max(.8, min(w / 1280, h / 800)))
    if before:
        x, y = round(38 * w / 1280), round(54 * h / 800 + 50)
        width, height = round(248 * w / 1280), round(32 * h / 800)
    else:
        x, y = round(.03 * w), round(.035 * h + 50) + round(25 * scale)
        width, height = round(248 * scale), round(34 * scale)
    # The border and charge track are outside the measured label.
    label = image[y + 2:y + height - (max(2, round(4 * h / 800)) if before else 5),
                  x + 4:x + width - 4, 0]
    rows = (label < 90 if charged else label > 175).any(axis=1).sum()
    track = image[y + height - (max(1, round(2.5 * h / 800)) if before else 4), x:x + width]
    teal = (track == [112, 204, 180]).all(axis=1)
    runs = np.count_nonzero(np.diff(teal.astype(int), prepend=0) == 1)
    return rows, runs


def count_hearts(image, color):
    h, w, _ = image.shape
    row = image[round(h * .035 + 10), :w // 2]
    filled = (row == color).all(axis=1)
    return np.count_nonzero(np.diff(filled.astype(int), prepend=0) == 1), filled.sum()


def measure(directory, platform):
    before, after = (directory / (phase + '-' + platform) for phase in ('before', 'after'))
    original = read_rows(before, 'hud.tsv')
    current = read_rows(after, 'hud.tsv')
    assert current.keys() - original.keys() == {'loaded-minimum'}
    assert all(current[key] == row for key, row in original.items())
    css = read_rows(after, 'hud-reference.tsv')
    assert set(css) - {'Scene'} == set(current)
    for key, data in current.items():
        w, h = map(int, data[:2])
        charged = key not in ('use', 'cooldown')
        image = read_image(after, key)
        assert image.shape == (h, w, 3)
        rows, runs = item(image, charged, False)
        assert rows >= 11 and runs == (4 if charged else 0), (key, rows, runs)
        red, red_width = count_hearts(image, [222, 65, 62])
        ward, _ = count_hearts(image, [112, 164, 220])
        if key.startswith(('loaded-', 'full-')):
            assert (red, ward) == (9, 3), (key, red, ward)
        if key in ('hit', 'use'):
            assert red_width == (60 if key == 'hit' else 72), (key, red_width)
        if key in original:
            prior = read_image(before, key)
            old_rows, old_runs = item(prior, charged, True)
            delta = (prior != image).any(axis=2)
            # Ignore the top-left inventory and changing FPS counter.
            delta[:int(.035*h + 50 + 62 * max(.8, h / 800)), :w // 2] = False
            delta[:int(.03*h + 2), int(.8*w):] = False
            outside = int(delta.sum())
        else:
            old_rows = old_runs = outside = 'n/a'
        yield (platform, key, w, h, old_rows, rows, old_runs, runs, red, ward, css[key][-1], outside)


if __name__ == '__main__':
    print('platform scene width height prior_label_rows label_rows prior_charge_runs charge_runs '
          'red_icons ward_icons anchor_error_px changes_outside_corner_and_fps'.replace(' ', '\t'))
    for os_name in sys.argv[2:] or ('win', 'linux'):
        for row in measure(Path(sys.argv[1]), os_name):
            print(*row, sep='\t')
