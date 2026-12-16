"""Audit two sets of --canyon-routes frames for the map lettering change."""
import argparse
import csv
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image


def edge_strength(region):
    """RMS difference between pixels one step apart, horizontal and vertical."""
    lum = np.asarray(region, dtype=np.float32) @ np.array([.2126, .7152, .0722], dtype=np.float32)
    return np.sqrt(sum(np.mean(np.diff(lum, axis=ax)**2) for ax in (0, 1)) / 2)


def compare(old, new, name):
    data = json.loads((new / (name + ".json")).read_text())
    assert data == json.loads((old / (name + ".json")).read_text())
    w, h = data['width'], data['height']
    layout = "panels-%d.tsv" % w
    assert (old / layout).read_bytes() == (new / layout).read_bytes()
    with (old / layout).open() as stream:
        boxes = {k: list(map(float, values)) for k, *values in csv.reader(stream, delimiter="\t")}
    images = []
    for root in (old, new):
        with Image.open(root / (name + "-atlas-roughshod.png")) as frame:
            assert frame.size == (w, h)
            images.append(np.asarray(frame.convert("RGB")))
    changes = np.any(images[0] != images[1], axis=2)
    # The variable FPS counter sits on a 1280 x 800 logical canvas.
    changes[:int(20*h/800)+2, :int(120*w/1280)+2] = False
    count = int(changes.sum())
    measurements = []
    for key in ("log", "location", "backAtlas"):
        x, y, width, height = map(round, boxes[key])
        # Leave the panel border and the shadow in the unchanged area.
        area = np.s_[y+2:y+height-2, x+2:x+width-2]
        assert changes[area].any(), (name, key)
        changes[area] = False
        if key == "backAtlas":
            # RETURN [M] has identical text on every trip and no other icons.
            measurements = [edge_strength(frame[area]) for frame in images]
    assert not changes.any(), (name, int(changes.sum()), "pixels outside map controls")
    return [name, w, h, count, int(changes.sum()), *(f"{v:.3f}" for v in measurements)]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    args = parser.parse_args()
    writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
    writer.writerow(["View", "Width", "Height", "Changed", "Outside", "Return before", "Return after"])
    names = sorted(file.name.removesuffix("-atlas-roughshod.png")
                   for file in args.before.glob("*-atlas-roughshod.png"))
    assert len(names) == 15
    for name in names:
        writer.writerow(compare(args.before, args.after, name))
