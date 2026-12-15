"""Measure unchanged parts of the scene and compare the map field to the donor."""
from pathlib import Path
import json
import sys

import numpy as np
from PIL import Image


def read(path):
    with Image.open(path) as im:
        return np.asarray(im.convert('RGB')).astype(np.int16)


def compare(base, current):
    # All three images show the same current room without a preview route.
    # Measure a fixed strip of empty map, clear of the localized controls,
    # FPS, pins and silhouettes. Coordinates are fractions of the valley.
    for width in (640, 1024, 1280, 1368, 1920):
        case = f'climb-{width}'
        state = case + '.json'
        assert json.loads((base / state).read_text()) == json.loads((current / state).read_text())
        previous = read(base / (case + '-off-roughshod.png'))
        native = read(current / (case + '-off-roughshod.png'))
        source = read(current / (case + '-off-source.png'))
        assert previous.shape == native.shape == source.shape
        height, w, _ = native.shape
        assert w == width
        scale = min(w / 1586, height / 992)
        x, y = (w - 1586 * scale) / 2, (height - 992 * scale) / 2
        cols = slice(round(x + .04 * 1586 * scale), round(x + .68 * 1586 * scale))
        rows = slice(round(y + .06 * 992 * scale), round(y + .22 * 992 * scale))
        stats = []
        for image in (previous, native):
            err = abs(source[rows, cols] - image[rows, cols])
            stats.extend((f'{err.mean():.5f}', int((err.max(axis=2) > 3).sum())))
        yield f'{width}x{height}', err.size // 3, *stats


if __name__ == '__main__':
    print('window', 'pixels', 'old_mae', 'old_over_3', 'new_mae', 'new_over_3', sep='\t')
    for record in compare(Path(sys.argv[1]), Path(sys.argv[2])):
        print(*record, sep='\t')
