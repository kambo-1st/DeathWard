"""Measure rim-only draws and the matched, unmodified game frames."""
from pathlib import Path
import json
import sys

import numpy as np
from PIL import Image
from scipy.ndimage import binary_fill_holes


def image(path):
    with Image.open(path) as frame:
        assert frame.size == (1280, 800)
        return np.asarray(frame.convert("RGB"), dtype=np.int16)


def mask(path):
    return image(path)[:, :, 0] > 127


def project(walls, step):
    # Match the isolated west plateau test. raylib's orthographic height is
    # 16 world units at 800 px. Vertex 31 starts the upper edge of a column.
    angle = step * np.pi / 12
    target = [-15., walls[0, 31, 1], 0.]
    back = np.array([32*np.sin(angle), 30., 32*np.cos(angle)])
    back /= np.linalg.norm(back)
    right = np.cross([0., 1., 0.], back)
    right /= np.linalg.norm(right)
    up = np.cross(back, right)
    return (walls - target) @ np.column_stack([right, -up]) * 50 + [640, 400]


def distance(point, a, b):
    offset, edge = point - a, b - a
    t = np.clip((offset * edge).sum(1) / (edge * edge).sum(1), 0, 1)
    return np.linalg.norm(edge * t[:, None] - offset, axis=1).min()


def rim_views(root):
    walls = np.fromfile(root / "west-110-roughshod.walls", "<f4").reshape(-1, 36, 3)
    for i in range(24):
        bare = mask(root / f"rim-{i}-bare.png")
        sealed = mask(root / f"rim-{i}-sealed.png")
        assert 100000 < bare.sum() < bare.size
        # A hole is a black pixel disconnected from the image border.
        # Also report changes at an open silhouette, which may be legitimate.
        holes = binary_fill_holes(bare) & ~bare
        after = binary_fill_holes(sealed) & ~sealed
        added = sealed & ~bare
        assert not (bare & ~sealed).any(), (i, "lost coverage")
        screen = project(walls, i)
        # A concave notch on the bottom outline can be connected to the
        # background only diagonally. Require geometric evidence for each
        # such sample. Report it even though it isn't on the plateau rim.
        enclosed = binary_fill_holes(sealed, structure=np.ones((3, 3))) & ~sealed
        assert not enclosed.any(), (i, "enclosed samples", enclosed.sum())
        for y, x in np.argwhere(after):
            point = [x + .5, y + .5]
            assert distance(point, screen[:, 31], screen[:, 32]) > 1
            assert distance(point, screen[:, 0], screen[:, 5]) < 1
        for y, x in np.argwhere(added):
            assert distance([x + .5, y + .5], screen[:, 31], screen[:, 32]) < .02
        assert not (after & ~holes).any()
        yield [i * 15, bare.sum(), holes.sum(), after.sum(), (holes & added).sum(),
               (added & ~holes).sum(), enclosed.sum()]


def comparisons(before, current, ref):
    views = json.loads((current / "views.json").read_text())
    assert len(views) == 42
    for root in (before, ref):
        assert json.loads((root / "views.json").read_text()) == views
    for view in views:
        key = view["name"]
        source = image(ref / (key + "-dust-devils.png"))
        a, b = [image(folder / (key + "-roughshod.png")) for folder in (before, current)]
        source_mask = mask(ref / (key + "-dust-devils-mask.png"))
        am, bm = [mask(folder / (key + "-roughshod-mask.png")) for folder in (before, current)]
        changed = np.any(a != b, axis=2)
        # Compare all changed pixels, including those at the silhouette.
        # Sum over channels so no rounding hides a one-level difference.
        yield [key, changed.sum(), (am ^ bm).sum(), (am ^ source_mask).sum(),
               (bm ^ source_mask).sum(), abs(a - source)[changed].sum(),
               abs(b - source)[changed].sum()]


def table(path, heading, rows):
    with path.open("w") as out:
        print(*heading.split(), sep="\t", file=out)
        for row in rows:
            print(*row, sep="\t", file=out)
        totals = np.array([r[1:] for r in rows]).sum(axis=0)
        print("Total", *totals, sep="\t", file=out)
        print(path.name, *totals)


if __name__ == "__main__":
    directory = Path(sys.argv[1])
    output = Path(__file__).parent
    for platform in sys.argv[2:] or ("win", "linux"):
        new = directory / ("after-" + platform)
        old = directory / ("before-" + platform)
        table(output / (platform + "-rim.tsv"),
              "Angle BarePixels BareFourConnected SealedFourConnected RimHolesFilled OuterEdgeAdded EnclosedAfter",
              list(rim_views(new)))
        table(output / (platform + "-change.tsv"),
              "Scene ChangedPixels ChangedMask PriorMaskError NewMaskError PriorRGBSum NewRGBSum",
              list(comparisons(old, new, directory / "before-linux")))
