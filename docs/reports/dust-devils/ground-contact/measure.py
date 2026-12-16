"""Measure geometry coverage with the source ground and with fitted sand."""
import csv
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image

source, fitted, linux, win = map(Path, sys.argv[1:])
views = json.loads((source / 'views.json').read_text())
assert len(views) == len({v['name'] for v in views}) == 42
for folder in (fitted, linux, win):
    assert json.loads((folder / 'views.json').read_text()) == views, folder


def coverage(folder, name, renderer):
    with Image.open(folder / f'{name}-{renderer}-coverage.png') as im:
        raw = np.asarray(im.convert('L'))
        assert raw.shape == (800, 1280)
        assert np.isin(raw, [0, 127, 128, 255]).all()
        return ((raw.astype(np.int16)+64)//127)


out = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
out.writerow(('view', 'source_vs_fitted', 'linux_vs_fitted', 'win_vs_fitted',
              'linux_vs_source', 'win_vs_source', 'linux_vs_win', 'both_samples_changed',
              'less_rock_in_linux', 'more_rock_in_linux'))
for view in views:
    name = view['name']
    a, b = [coverage(folder, name, 'dust-devils') for folder in (source, fitted)]
    c, d = [coverage(folder, name, 'roughshod') for folder in (linux, win)]
    out.writerow([name, *map(np.count_nonzero, (a-b, c-b, d-b, c-a, d-a, c-d,
                                                abs(c-a) == 2, c < a, c > a))])
