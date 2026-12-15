"""Measure the four --canyon-bank-map scenes after running the browser reference."""
from pathlib import Path
import json
import sys

import numpy as np
from PIL import Image


def measure(root):
    reference = json.loads((root / "reference.json").read_text())
    assert set(reference) == {"west", "wide", "key", "bend"}
    print("layout", "max_projection_error_px", "fog_iou", "fog_alpha_mae", "peak_alpha_error",
          "changed_alpha_over_5", "empty_pixels", "legend_left_2x", "restored_pixels_changed",
          "fog_target", sep="\t")
    for name in ("west", "wide", "key", "bend"):
        def pixels(view, mode="RGB"):
            with Image.open(root / f"{name}-{view}.png") as image:
                return np.asarray(image.convert(mode))

        a, b = [pixels(view, "RGBA")[:, :, 3].astype(int) for view in ("source-mask", "mask")]
        assert a.shape == b.shape == (992, 1586)
        overlap = ((a >= 128) & (b >= 128)).sum() / ((a >= 128) | (b >= 128)).sum()
        err = np.abs(a - b)
        delta = reference[name]["delta"]
        clean, key = pixels("clean"), pixels("key")
        assert clean.shape == key.shape == (1984, 3172, 3)
        empty = np.all(clean == [16, 30, 33], axis=2).sum()
        edge = np.where(np.all(key[20] == [255, 203, 84], axis=1))[0]
        assert len(edge) == 6 and edge[0] >= 2552
        # The FPS counter keeps running while the map is open.
        diff = np.any(pixels("active") != pixels("restored"), axis=2)
        diff[:22, :150] = False
        assert not diff.any() and empty == 0 and delta < .002
        # Use the same threshold as scripts/canyon-atlas-metrics.py. These
        # additional observations include an outstanding eastern bank case.
        status = "met" if err.mean() < .03 and overlap > .997 else "open"
        print(name, f"{delta:.8f}", f"{overlap:.7f}", f"{err.mean():.7f}", err.max(),
              (err > 5).sum(), empty, edge[0], diff.sum(), status, sep="\t")


if __name__ == "__main__":
    measure(Path(sys.argv[1]))
