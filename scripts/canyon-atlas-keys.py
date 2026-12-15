"""Compare 2x map exports with the projected Dust Devils drawKey canvas."""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image


def image(root, name, suffix):
    with Image.open(root / f"{name}-{suffix}.png") as im:
        assert im.size == (3172, 1984), im.size
        return np.asarray(im.convert("RGBA"))


def measure_numbers(key, rooms, end):
    """Measure ink in every pin and key row, including a moat inside its border."""
    dark = np.array([16, 35, 38], dtype=np.int16)
    touched = empty = 0
    for row, room in enumerate(rooms):
        x = end + 56 if end > 2552 else 2626
        for u, v, inner in ((room["u"] * 2, room["v"] * 2, 30), (x, 258+82*row, 26)):
            y0, x0 = int(v) - inner, int(u) - inner
            patch = np.s_[y0:y0+2*inner, x0:x0+2*inner]
            j, i = np.ogrid[patch]
            radius = np.hypot(i+.5-u, j+.5-v)
            ink = np.abs(key[patch][:, :, :3].astype(np.int16)-dark).max(axis=2) > 24
            empty += int((ink & (radius < inner-3)).sum() < 60)
            touched += int((ink & (radius >= inner-3) & (radius < inner-1)).any())
    return 2*len(rooms), empty, touched


def measure(root, name, model):
    data = json.loads((root / (name + ".json")).read_text())
    assert model["branches"] == [26, 26] and model["delta"] < .002
    clean = image(root, name, "clean")
    key = image(root, name, "key")
    gold = np.array([255, 203, 84, 255])
    stripe = np.flatnonzero((key[20] == gold).all(axis=1))
    assert len(stripe) == 6 and stripe[-1] - stripe[0] == 5
    end = int(stripe[0])
    assert 2 * 1276 <= end <= 2 * 1436
    # Compare every pixel of the photograph up to the fitted legend.
    # Mask only the number interiors that use Roughshod's typeface.
    # Retain the outer ring in the overall measurement. Both the positive
    # and negative path masks below include the entire remaining field.
    field = np.ones((1984, end), dtype=bool)
    paths = field.copy()
    for r in data["rooms"]:
        u, v = r["u"] * 2, r["v"] * 2
        x, y = max(0, int(u)-36), max(0, int(v)-36)
        patch = np.s_[y:int(v)+37, x:int(u)+37]
        j, i = np.ogrid[patch]
        d2 = (i+.5-u)**2 + (j+.5-v)**2
        field[patch] &= d2 >= 30**2
        paths[patch] &= d2 >= 36**2
    actual = key[:, :end, :3].astype(np.int16)
    ref = image(root, name, "key-source")[:, :end, :3].astype(np.int16)
    base = image(root, name, "base-source")[:, :end, :3].astype(np.int16)
    def painted(values):
        return paths & (np.abs(values-base).max(axis=2) > 20)
    a, b = painted(actual), painted(ref)
    assert b.sum() > 20000, name
    error = np.abs(actual - ref)
    mean = error[field].mean()
    overlap = (a & b).sum() / (a | b).sum()
    trail_error = error[a | b].mean()
    translucent = [np.count_nonzero(im[:, :, 3] < 255) for im in (clean, key)]
    count, empty, touched = measure_numbers(key, data["rooms"], end)
    print(name, end//2, *translucent, field.sum(), f"{mean:.5f}", (a & ~b).sum(),
          (b & ~a).sum(), f"{overlap:.6f}", f"{trail_error:.4f}", count, empty, touched, sep="\t", flush=True)
    return not any(translucent) and mean < 1 and overlap > .95 and trail_error < 5 and not (empty or touched)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    references = json.loads((args.root / "keys.json").read_text())
    assert set(references) == {"west", "wide", "key", "bend"}
    print("view", "legend_x", "transparent_clean", "transparent_key", "field_pixels",
          "mean_rgb", "extra", "missing", "trail_iou", "trail_mae", "numbers", "empty",
          "near_rim", sep="\t")
    results = [measure(args.root, n, v) for n, v in references.items()]
    if not all(results):
        raise SystemExit("Survey export outside reference limits")
