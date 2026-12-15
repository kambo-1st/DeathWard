"""Measure the pins and controls excluded from the route-only comparison."""
import argparse
import csv
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image


def measure(root, case, source):
    def read(side):
        with Image.open(root / f"{case}-atlas-{side}.png") as image:
            return np.asarray(image.convert("RGB"), dtype=np.int16)

    original, game = read("source"), read("roughshod")
    assert game.shape == original.shape
    field = np.zeros(original.shape[:2], dtype=bool)
    face = np.zeros_like(field)
    outline = np.zeros_like(field)
    # Fixed coordinate space shared by the two actual windows. Include
    # glyphs, outlines, antialiasing and the nearby underlying terrain.
    for symbol, x, y, diameter in source["positions"]:
        r = diameter / 2
        left, top = int(x-r)-10, int(y-r)-10
        right, bottom = int(x+r)+11, int(y+r)+11
        assert left >= 0 and top >= 0 and right <= field.shape[1] and bottom <= field.shape[0]
        rows = np.s_[top:bottom, left:right]
        j, i = np.ogrid[top:bottom, left:right]
        d2 = (i+.5-x)**2 + (j+.5-y)**2
        field[rows] |= d2 <= (r+8)**2
        face[rows] |= d2 < (r-2)**2
        outline[rows] |= (d2 >= (r-2)**2) & (d2 <= (r+1)**2)
    error = np.abs(original-game)
    assert face.any() and field.any()
    return [case, len(source["positions"]), *(round(float(error[mask].mean()), 4)
                                             for mask in (field, face, outline))]


def panels(root, models, file):
    # Distinct text, objectives and typography are intentional. Compare
    # actual control bounds against the browser's getBoundingClientRect.
    fields = ("log", "location", "ride", "backAtlas", "exportMap", "exportTerrain", "devMap")
    writer = csv.writer(file, delimiter="\t", lineterminator="\n")
    writer.writerow(["Width", "Control", "Left delta", "Top delta", "Width delta", "Height delta"])
    for width in (640, 1024, 1280, 1368, 1920):
        web = models[f"climb-{width}"]["panels"]
        with (root / f"panels-{width}.tsv").open() as source:
            native = {k: list(map(float, rect)) for k, *rect in csv.reader(source, delimiter="\t")}
        assert native.keys() == set(fields)
        for key in fields:
            delta = np.array(native[key])-web[key]
            writer.writerow([width, key, *(round(float(n), 3) for n in delta)])
            # Allow the different font advances. Reject a drift of half a
            # line or more in the left, right, top or bottom of a control.
            x, y, w, h = delta
            em = 12 if width == 640 else min(24, max(15, .0145*width))
            assert max(abs(x), abs(y), abs(x+w), abs(y+h)) < .5*em, (width, key, delta)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path, help="Parent of the routes and atlas capture folders")
    parser.add_argument("--panels", type=Path, help="Write bounds compared with the source CSS")
    parser.add_argument("--baseline", type=Path, help="Earlier capture TSV to compare with the current renderer")
    args = parser.parse_args()
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["View", "Pins", "Mean RGB error", "Interior error", "Border error"])
    results = {}
    for folder in ("routes", "atlas"):
        root = args.root / folder
        models = json.loads((root / "reference.json").read_text())
        for case, source in models.items():
            if "positions" not in source:
                continue
            row = measure(root, case, source)
            results[case] = row
            writer.writerow(row)
        if folder == "routes" and args.panels:
            with args.panels.open("w") as file:
                panels(root, models, file)
    assert len(results) == 20 and sum(row[1] for row in results.values()) == 86
    if args.baseline:
        with args.baseline.open() as file:
            old = {r["View"]: r for r in csv.DictReader(file, delimiter="\t")}
        assert old.keys() == results.keys()
        for case, row in results.items():
            assert int(old[case]["Pins"]) == row[1]
            assert float(old[case]["Mean RGB error"]) > row[2], case
            assert float(old[case]["Border error"]) > row[4], case
