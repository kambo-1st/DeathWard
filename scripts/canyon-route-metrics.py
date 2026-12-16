"""Compare the change caused by selecting a destination in both rendered maps."""
import argparse
import csv
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image

SIZES = {640: 480, 1024: 768, 1280: 800, 1368: 797, 1920: 1080}
DISPLAYS = {1280: 720, 1366: 768, 1440: 900, 2560: 1440, 3840: 2160}
ROUTES = {"climb": 159, "drop": 43, "return": 102}
PERIMETER = {"outbound": 57, "inbound": 57, "ridge": 155}


def measure(root, ref, name, model, sizes=SIZES, shaded=False, components=False, isolate_trail=False):
    data = json.loads((root / (name + ".json")).read_text())
    assert data == json.loads((ref / (name + ".json")).read_text())
    assert model["delta"] < .002 and len(data["route"]) == model["points"]
    width, height = data["width"], data["height"]
    route, size = name.split("-")
    trips = PERIMETER if route in PERIMETER else ROUTES
    assert width == int(size) and height == sizes[width] and model["points"] == trips[route]
    scale = min(width / 1586, height / 992)
    points = (np.array(data["route"]) - [793, 496]) * scale + [width / 2, height / 2]
    left, top = np.floor(points.min(axis=0)).astype(int) - 16
    right, bottom = np.ceil(points.max(axis=0)).astype(int) + 16
    y, x = np.mgrid[top:bottom, left:right] + .5
    # The route runs behind the pins. Selection transfers a white outline
    # between two pins. Exclude both possible outlines in both images.
    field = np.ones(x.shape, dtype=bool)
    if shaded:
        # #valley:after is transparent inside 42% of the farthest-corner ellipse.
        u = (x - width / 2) / (1586 * scale) + .5
        v = (y - height / 2) / (992 * scale) + .5
        field &= (u - .46)**2 + (v - .46)**2 > 2 * (.54 * .42)**2
    if isolate_trail:
        # Chrome returns transformed rectangles. The active button is already
        # scaled by 1.15 and its outline adds 4px offset and 2px thickness.
        # Include the outline at *both* ends and a pixel for antialiasing.
        for box in model["pinBoxes"] + model["offPinBoxes"]:
            rx, ry = box["width"] / 2, box["height"] / 2
            u, v = box["x"] + rx, box["y"] + ry
            margin = (6 * 1.15 if box["selected"] else 0) + 1
            field &= ((x - u) / (rx + margin))**2 + ((y - v) / (ry + margin))**2 > 1
    else:
        # Retain the original circular exclusion for historical comparisons.
        for _, u, v, diameter in model["positions"]:
            r = (diameter / 2 + 6) * 1.15 + 1
            field &= (x - u)**2 + (y - v)**2 > r*r

    def frame(folder, view, side):
        with Image.open(folder / f"{name}-{view}-{side}.png") as image:
            assert image.size == (width, height)
            return np.asarray(image.crop((left, top, right, bottom)).convert("RGB"), dtype=np.int16)

    def change(folder, side):
        return frame(folder, "atlas", side) - frame(folder, "off", side)

    source, game = change(ref, "source"), change(root, "roughshod")
    marked = [field & (np.abs(layer).max(axis=2) > 12) for layer in (source, game)]
    shared, drawn = marked[0] & marked[1], marked[0] | marked[1]
    assert marked[0].any() and marked[1].any(), f"missing route {name}"
    # Also report positive changes to distinguish the light stroke from
    # faint dark shadow pixels. Keep the two-sided measurement above.
    a, b = [field & (layer.max(axis=2) > 12) for layer in (source, game)]
    assert a.any() and b.any(), f"missing light stroke {name}"
    if components:
        # Use fixed source pixels for both builds. A dark sample has no
        # channel brightened by the stroke, even at a partially covered edge.
        dark = field & (source.min(axis=2) < -12) & (source.max(axis=2) <= 0)
        assert dark.any(), f"missing source shadow {name}"
        error = np.abs(game - source)
        return (name, int(a.sum()), int(dark.sum()),
                f"{error[a].mean():.5f}", f"{error[dark].mean():.5f}")
    return (name, model["points"], round(model["delta"], 7), int(drawn.sum()),
            round(float(np.abs(game - source)[drawn].mean()), 4),
            round(float(shared.sum() / drawn.sum()), 6),
            round(float((a & b).sum() / (a | b).sum()), 6))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--reference", type=Path, help="Reuse a capture with the same room and camera inputs")
    parser.add_argument("--baseline", type=Path, help="Require lower mean error and higher overlap than this TSV")
    parser.add_argument("--displays", action="store_true", help="Use the additional 720p through 4K viewport set")
    parser.add_argument("--perimeter", action="store_true", help="Measure the northwest trail in both directions")
    parser.add_argument("--shaded", action="store_true", help="Measure only the part under the edge gradient")
    parser.add_argument("--components", action="store_true", help="Measure light and shadow error on fixed source pixels")
    parser.add_argument("--isolate-trail", action="store_true",
                        help="Exclude measured marker ellipses and both selection outlines, requires pin box captures")
    args = parser.parse_args()
    if args.components and args.baseline:
        parser.error("--baseline checks whole routes and requires the standard columns")
    if args.shaded and not args.perimeter:
        parser.error("--shaded requires --perimeter")
    ref = args.reference or args.root
    observed = json.loads((ref / "reference.json").read_text())
    sizes = DISPLAYS if args.displays else SIZES
    trips = PERIMETER if args.perimeter else ROUTES
    assert set(observed) == {f"{route}-{size}" for size in sizes for route in trips}
    if args.baseline:
        with args.baseline.open(newline="") as file:
            baseline = {r["View"]: r for r in csv.DictReader(file, delimiter="\t")}
        assert baseline.keys() == observed.keys()
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    if args.components:
        writer.writerow(["View", "Lighter pixels", "Darker pixels", "Light error", "Shadow error"])
    else:
        writer.writerow(["View", "Points", "Projection error", "Changed pixels", "Mean RGB error", "Overlap", "Light overlap"])
    for case, values in observed.items():
        row = measure(args.root, ref, case, values, sizes, args.shaded, args.components, args.isolate_trail)
        writer.writerow(row)
        if args.baseline:
            assert row[4] < float(baseline[case]["Mean RGB error"]), f"colour error {case}"
            assert row[5] > float(baseline[case]["Overlap"]), f"stroke and shadow overlap {case}"
