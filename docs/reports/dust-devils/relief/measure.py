"""Measure full cliff views and isolated outlines against the same fitted browser scene."""
import runpy
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

# Reuse Prism's survey, camera equality checks and image metrics. The first
# two arguments are the capture root and the destination for both scripts.
prism = Path(__file__).resolve().parents[1] / 'prism'
metrics = runpy.run_path(str(prism / 'compare.py'))
read, root, ref = (metrics[name] for name in ('read', 'root', 'ref'))


def edge_rows(os):
    for row in metrics['cliffs'](os):
        name = row['name']
        mask = read(ref, name, 'dust-devils', True)
        binary = Image.fromarray(mask.astype('uint8'))
        # Include the exterior samples and the tiny cracks in the source.
        # The region is fixed by the browser alone, before inspecting either build.
        band = (np.asarray(binary.filter(ImageFilter.MaxFilter(3))) !=
                np.asarray(binary.filter(ImageFilter.MinFilter(3))))
        src = read(ref, name, 'dust-devils')[band]
        row['border_pixels'] = int(band.sum())
        for version in ('before', 'after'):
            pixels = read(root / (version+'-'+os), name, 'roughshod')[band]
            row['border_'+version] = round(float(np.abs(pixels-src).mean()), 6)
        yield row


for os in sys.argv[3:] or ['win', 'linux']:
    rows = list(edge_rows(os))
    assert len(rows) == len({row['name'] for row in rows}) == 42
    metrics['summary'](rows, os)
    count = sum(row['border_pixels'] for row in rows)
    def weighted(key):
        return round(sum(r[key]*r['border_pixels'] for r in rows)/count, 6)
    improved = sum(r['border_before'] > r['border_after'] for r in rows)
    print(os, 'border', count, weighted('border_before'), weighted('border_after'), 'improved', improved, '/', len(rows))
    metrics['table'](os+'-rock.tsv', rows)
