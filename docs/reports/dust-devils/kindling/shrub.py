"""Measure the shadowed plant behind a moving outlaw using the original pose masks."""
import csv
import json
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageFilter

root, out = map(Path, sys.argv[1:])
x, z, width = json.loads((root / 'lamp-root.json').read_text())
assert abs(x-2.6264)<.001 and abs(z+3.1588)<.001 and width>0
with (out / 'shrub.tsv').open('w', newline='') as handle:
    table = csv.writer(handle, delimiter='\t', lineterminator='\n')
    table.writerow(['pose', 'body', 'surround', 'contrast', 'no_shrub_body',
                    'no_shrub_surround', 'no_shrub_contrast'])
    for j in range(1, 9):
        name = f'pass-{j}'
        def read(tag):
            return (root / f'{name}-{tag}.png').read_bytes()

        assert read('lamp-full') == read('source-under'), name
        assert read('lamp-mask') == read('source-mask'), name
        assert read('lamp-turn') == read('source-turn'), name
        with Image.open(root / f'{name}-source-mask.png') as im:
            mask = im.convert('L').point(lambda p: 255 if p >= 128 else 0)
        x0, y0, x1, y1 = mask.getbbox()
        region = x0-8, y0-8, x1+8, y1+8
        mask = mask.crop(region)
        body = np.asarray(mask) > 0
        surround = (np.asarray(mask.filter(ImageFilter.MaxFilter(15))) > 0) & ~body
        values = [name]
        for tag in ('lamp-full', 'lamp-control'):
            with Image.open(root / f'{name}-{tag}.png') as im:
                crop = im.crop(region).convert('RGB')
                y = np.asarray(crop) @ np.asarray([.2126, .7152, .0722])
                a, b = y[body].mean(), y[surround].mean()
                values.extend(round(float(v), 3) for v in (a, b, b-a))
                if tag == 'lamp-control':
                    im.crop((587,331,955,571)).convert('RGB').save(
                        out / f'{name}-control.webp', lossless=True, method=5)
        table.writerow(values)
        print(*values)
