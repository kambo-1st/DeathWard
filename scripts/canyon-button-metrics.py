"""Compare full-map markers in a pair of route reviews with desktop Chrome."""

import argparse
import csv
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image


def measure(before, after, ref, name, model, view, boxes):
    seen = [r["index"] for r in model["rooms"] if r["seen"]]
    with (after / f"{name}-{view}-pins.tsv").open() as file:
        rows = list(csv.DictReader(file, delimiter="\t"))
    assert [int(r["room"]) for r in rows] == seen and len(rows) == len(boxes)
    centers, sizes = [], []
    error = np.zeros(2)
    count = 0
    with (Image.open(ref / f"{name}-{view}-source.png") as original,
          Image.open(before / f"{name}-{view}-roughshod.png") as first,
          Image.open(after / f"{name}-{view}-roughshod.png") as last):
        assert original.size == first.size == last.size == (model["width"], model["height"])
        for box, row in zip(boxes, rows):
            assert box["selected"] == bool(int(row["active"])), (name, view, row)
            a, b = box["width"] / 2, box["height"] / 2
            u, v = box["x"] + a, box["y"] + b
            centers.append(max(abs(float(row["x"]) - u), abs(float(row["y"]) - v)))
            sizes.append(max(abs(float(row["width"]) - 2*a), abs(float(row["height"]) - 2*b)))
            # Use only Chrome geometry for both crops. Include the glyph,
            # border, selection outline and a two-pixel outside margin.
            margin = 2 + (6*1.15 if box["selected"] else 0)
            a, b = a + margin, b + margin
            x0, y0 = np.floor([u-a, v-b]).astype(int)
            x1, y1 = np.ceil([u+a, v+b]).astype(int)
            y, x = np.mgrid[y0:y1, x0:x1] + .5
            mask = ((x-u) / a)**2 + ((y-v) / b)**2 <= 1
            source, old, new = [np.asarray(im.crop((x0,y0,x1,y1)).convert("RGB"), np.int16)[mask]
                                for im in (original, first, last)]
            error += [np.abs(old - source).sum(), np.abs(new - source).sum()]
            count += source.size
    return (name, view, len(rows), count // 3, f"{max(centers):.6f}", f"{max(sizes):.6f}",
            *(f"{value:.5f}" for value in error / count))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("before", "after", "reference"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    observed = json.loads((args.reference / "reference.json").read_text())
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["View", "State", "Markers", "Pixels", "Max center delta", "Max size delta",
                     "Old RGB error", "New RGB error"])
    for name, metadata in observed.items():
        path = name + ".json"
        model = json.loads((args.reference / path).read_text())
        assert all(json.loads((root / path).read_text()) == model for root in (args.before, args.after))
        for view, key in [("atlas", "pinBoxes"), ("off", "offPinBoxes")]:
            writer.writerow(measure(args.before, args.after, args.reference, name, model, view, metadata[key]))


if __name__ == "__main__":
    main()
