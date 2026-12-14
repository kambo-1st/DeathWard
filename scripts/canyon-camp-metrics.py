#!/usr/bin/env python3
"""Compare matched flame views from canyon-camp-reference and the native test."""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image

def frame(folder, view, side):
    pixels = np.asarray(Image.open(folder / f'{view}-{side}.png').convert('RGB'), dtype=np.float64)
    assert pixels.shape == (800, 1280, 3)
    return pixels

def compare(folder):
    print('| View | Source bright pixels | Native bright pixels | Intersection over union | Centre distance (px) | Mean RGB error in union (/255) |')
    print('| --- | ---: | ---: | ---: | ---: | ---: |')
    for name in ('kindle', 'spark', 'distant'):
        a, b = [frame(folder, name, who) for who in ('source', 'roughshod')]
        am, bm = a[:,:,0] > 180, b[:,:,0] > 180
        area = am | bm
        def centre(mask):
            return np.argwhere(mask).mean(axis=0)
        displacement = np.linalg.norm(centre(am) - centre(bm))
        iou = (am & bm).sum() / area.sum()
        error = np.abs(a-b)[area].mean()
        print(f'| {name} | {am.sum()} | {bm.sum()} | {iou:.4%} | {displacement:.4f} | {error:.4f} |')
        if not (iou > .95 and displacement < 1 and error < 10):
            raise SystemExit('Recheck matched flame view '+name)
    print()
    print('Bright pixels have a red channel above 180. The centre is the mean position of these pixels. '
          'The error is the average absolute channel difference across their combined area. '
          'The test uses the whole 1280 × 800 frame and excludes the dim edge of the halo from the colour comparison.')
    print()
    for who in ('source', 'roughshod'):
        a, b = [frame(folder, view, who) for view in ('south', 'north')]
        # Exclude HUD and far corners. This also covers a few airborne particles.
        delta = (a-b)[230:610,110:605,0]
        print(f'* {who} had {np.sum(delta > 1)} pixels at least two red levels brighter with the start light on.')
        if np.sum(delta > 1) < 500:
            raise SystemExit('No measurable response from the active point light')

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    compare(parser.parse_args().folder)
