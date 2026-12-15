"""Separate actor brightness, background and firelight on matched crossing views."""
import csv
import json
import math
from pathlib import Path
import runpy
import sys

import numpy as np
from PIL import Image, ImageFilter

capture = runpy.run_path(str(Path(__file__).with_name("canyon-visibility-report.py")))["capture"]
platforms = ("source", "linux", "win")


def load(folder, manifest):
    rows = json.loads((folder / (manifest + ".json")).read_text())
    return {row["name"]: row for row in rows}


def measure(root, group, count):
    dirs = [root / os / group for os in ("linux", "linux", "win")]
    manifest = "camera" if group == "camera" else "actors"
    source, linux, win = [load(d, m) for d, m in zip(dirs, ("donor", manifest, manifest))]
    assert len(source) == count and source.keys() == linux.keys() == win.keys(), group
    engines = ("source", "roughshod", "roughshod")
    for name, ref in source.items():
        faded = ref["alpha"] < 1
        assert not faded or (ref["alpha"] == .19 and not ref["depthWrite"])
        for data in (linux[name], win[name]):
            assert math.dist(ref["feet"], data["feet"]) < .003, name
            assert abs(ref["floor"] - data["floor"]) < .00005, name
            assert ref.get("role") == data.get("role"), name
            if group == "camera":
                assert abs(ref["alpha"] - data["alpha"]) < .00005
                assert ref["depthWrite"] == data["depthWrite"]
            if group == "firelight":
                assert "ring" in data and "ring" in ref
        # A single screen-space sample outside all three silhouettes. The
        # usual per-character surround includes different pieces of scenery.
        masks = []
        for folder, engine in zip(dirs, engines):
            with Image.open(folder / f"{name}-{engine}-mask.png") as im:
                masks.append(np.asarray(im.convert("L")) >= 128)
        union = Image.fromarray(np.logical_or.reduce(masks).astype(np.uint8))
        x, y, X, Y = union.getbbox()
        window = x-8, y-8, X+8, Y+8
        union = union.crop(window)
        outside = np.asarray(union.filter(ImageFilter.MaxFilter(15))) > 0
        outside &= np.asarray(union.filter(ImageFilter.MaxFilter(5))) == 0
        assert outside.any(), name
        for away in ([False, True] if group == "firelight" else [False]):
            row = dict(group=group, view=name + ("-away" if away else ""),
                       shared_pixels=int(outside.sum()))
            for tag, folder, engine in zip(platforms, dirs, engines):
                frame, _, values = capture(folder, name, engine, faded, away=away)
                rgb = np.asarray(frame.crop(window))[outside]
                shared = (rgb @ np.array([.2126, .7152, .0722])).mean()
                for field in ("body", "surround", "gap"):
                    row[f"{tag}_{field}"] = values[field]
                row[f"{tag}_shared"] = round(float(shared), 3)
            yield row


def check(root, output):
    rows = [r for g, n in (("camera", 8), ("visibility", 16), ("firelight", 10))
            for r in measure(root, g, n)]
    assert len(rows) == 44
    for r in rows:
        if r["view"].endswith("-far-away"):
            lit = next(v for v in rows if v["view"] == r["view"].removesuffix("-away"))
            for tag in platforms:
                assert abs(lit[tag+"_body"] - r[tag+"_body"]) < .01
        if r["view"].endswith("-near-away"):
            lit = next(v for v in rows if v["view"] == r["view"].removesuffix("-away"))
            for tag in platforms:
                assert lit[tag+"_body"] > r[tag+"_body"]
    with output.open("w", newline="") as out:
        writer = csv.DictWriter(out, fieldnames=rows[0], delimiter="\t", lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    print("PASS 44 views per renderer, matched roles, heights, projected feet and firelight controls")


if __name__ == "__main__":
    check(Path(sys.argv[1]), Path(sys.argv[2]))
