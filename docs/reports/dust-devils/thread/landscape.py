"""Measure browser filtering at the transition between two image levels."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image


def sample(grid, u, v):
    x, y = u * grid.shape[1] - .5, v * grid.shape[0] - .5
    i, j = x.astype(int), y.astype(int)
    a, b = (x - i)[:, :, None], (y - j)[:, :, None]
    top = grid[j, i] * (1 - a) + grid[j, i+1] * a
    bottom = grid[j+1, i] * (1 - a) + grid[j+1, i+1] * a
    return top * (1 - b) + bottom * b


root = Path(sys.argv[1])
original = np.asarray(Image.open(root / 'land.png').convert('RGB')).astype('float32')
small = original.reshape(496, 2, 793, 2, 3).mean(axis=(1, 3))
print('Width', 'Fractional full', 'Fractional half', 'Snapped full', 'Snapped half', sep='\t')
for row in (root / 'survey.log').read_text().splitlines():
    w, h, xo, yo, sw, sh = map(float, row.split())
    x0, y0 = int(w*.5) - 96, int(h*.5) - 65
    y, x = np.mgrid[y0:y0+130, x0:x0+192] + .5
    target = np.asarray(Image.open(root / f'survey-{int(w)}.png').convert('RGB')).astype(float)
    results = []
    left, top, right, bottom = map(lambda z: int(z+.5), (xo, yo, xo+sw, yo+sh))
    for u, v in [((x-xo)/sw, (y-yo)/sh), ((x-left)/(right-left), (y-top)/(bottom-top))]:
        for src in (original, small):
            results.append(round(abs(sample(src, u, v) - target).mean(), 4))
    print(int(w), *results, sep='\t')
    assert results[3 if w < 793 else 2] < 1.1
