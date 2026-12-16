"""Locate every mismatched pixel relative to the dry silhouette in both engines."""
from pathlib import Path
import json
import re
import sys

from PIL import Image
import numpy as np


def mask(path):
    with Image.open(path) as frame:
        assert frame.size == (1280, 800)
        return np.asarray(frame.convert("L")) > 127


def boundary_at(pixels, y, x):
    # Test the four edge neighbours first, then diagonals. At the viewport
    # edge, only use actual in-bounds pixels from the same screenshot.
    result = np.full(y.shape, 2)
    for dx, dy in [(1, 0), (0, 1), (-1, 0), (0, -1), (-1, 1), (1, 1), (1, -1), (-1, -1)]:
        row, col = (y + dy).clip(0, 799), (x + dx).clip(0, 1279)
        differs = pixels[row, col] != pixels[y, x]
        result[differs] = np.minimum(result[differs], abs(dx) + abs(dy) - 1)
    return result


def rim_distances(view, points):
    # Secondary cameras reuse the primary camera's exported wall buffer.
    name = re.sub("^(perch|temple|bend)-", "ridge-", view["name"])
    name = re.sub("^east-", "west-", name)
    name = re.sub("^entrance-", "floor-", name)
    walls = np.fromfile(reference / f"{name}-dust-devils.walls", "<f4").reshape(-1, 36, 3)
    target = np.float32(view["target"]).astype(float)
    back = np.float32(view["eye"]).astype(float) - target
    back /= np.linalg.norm(back)
    right = np.cross([0, 1, 0], back)
    right /= np.linalg.norm(right)
    up = np.cross(back, right)
    screen = (walls - target) @ np.column_stack([right, -up]) * (800 / 21.6) + [640, 400]
    a, b = screen[:, 31], screen[:, 32]
    edge = b - a
    relative = points[:, None] - a
    t = np.clip((relative * edge).sum(2) / (edge * edge).sum(1), 0, 1)
    return np.linalg.norm(relative - edge * t[:, :, None], axis=2).min(axis=1)


root = Path(sys.argv[1])
reference = root / "before-linux"
views = json.loads((reference / "views.json").read_text())
assert len(views) == 42
print("Desktop\tScene\tReferenceOnly\tNativeOnly\tBothEdges\tDiagonalOnly\tInterior"
      "\tNativeInterior\tSourceInterior\tUnder0.02px\tMaxRimDistancePx")
for os in ("win", "linux"):
    directory = root / ("after-" + os)
    assert views == json.loads((directory / "views.json").read_text())
    for view in views:
        key = view["name"]
        a = mask(reference / f"{key}-dust-devils-mask.png")
        b = mask(directory / f"{key}-roughshod-mask.png")
        y, x = np.where(a != b)
        worst = np.maximum(boundary_at(a, y, x), boundary_at(b, y, x))
        counts = np.bincount(worst, minlength=3)
        assert counts.sum() == len(y)
        inside = worst == 2
        under = maximum = 0
        if inside.any():
            points = np.column_stack([x[inside], y[inside]]) + .5
            distances = rim_distances(view, points)
            maximum = distances.max()
            under = (distances < .02).sum()
        print(os, key, a[y, x].sum(), b[y, x].sum(), *counts, b[y[inside], x[inside]].sum(),
              a[y[inside], x[inside]].sum(), under, f"{maximum:.8f}", sep="\t")
