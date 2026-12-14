"""Audit matched crossing renders and publish unscaled windows for the playable review."""
import argparse
import json
from pathlib import Path
import runpy
from statistics import mean

from PIL import Image, ImageChops

visibility = runpy.run_path(str(Path(__file__).with_name("canyon-visibility-report.py")))
capture, check = visibility["capture"], visibility["check"]


def read(folder, key):
    return json.loads((folder / (key + ".json")).read_text())


def export(output, key, frame):
    filename = key + ".webp"
    path = output / filename
    frame.save(path, lossless=True, method=4)
    with Image.open(path) as saved:
        check(not ImageChops.difference(frame, saved.convert("RGB")).getbbox(), filename)
    return filename


def review(ridge, linux, windows, output):
    output.mkdir(parents=True, exist_ok=True)
    records = []
    # The earlier cast sweep already put these three actors at the identical
    # height, camera and pose. Do not compare a nearby location as a baseline.
    previous = {"coat-lamp": "outlaw", "coat-deck": "deck", "bee-camp": "bumblebee"}
    for group, manifest, count in (("camera", "camera", 8), ("visibility", "actors", 16)):
        camera = group == "camera"
        ref = read(linux / group, "donor")
        ports = {p: read(root / group, manifest) for p, root in (("linux", linux), ("windows", windows))}
        names = [row["name"] for row in ref]
        check(len(names) == len(set(names)) == count, group)
        check(all([v["name"] for v in rows] == names for rows in ports.values()), group)
        for i, row in enumerate(ref):
            name = names[i]
            key = "hero-" + name if camera else name
            frames, boxes, data = {}, [], {}
            faded = camera and row["alpha"] < 1

            def sample(platform, root, entry, filename, engine="roughshod"):
                check(entry.get("role") == row.get("role"), key + " role")
                check(max(abs(a-b) for a,b in zip(entry["feet"], row["feet"])) < .003, key+" floor")
                frame, bounds, reading = capture(root, filename, engine, faded)
                frames[platform] = frame
                boxes.append(bounds)
                data[platform] = reading

            sample("source", linux / group, row, name, "source")
            if camera or name in previous:
                old = ridge / manifest
                old_name = name if camera else previous[name]
                match = next(v for v in read(old, manifest) if v["name"] == old_name)
                check(all(match.get(k) == ports["linux"][i].get(k)
                          for k in ("x", "z", "playerX", "playerZ", "deck", "height", "sole")), key+" pose")
                sample("ridge", old, match, old_name)
            for platform, root in (("linux", linux), ("windows", windows)):
                sample(platform, root / group, ports[platform][i], name)
            if key in ("hero-deck", "hero-road"):
                crop = 0, 0, 1280, 800
            else:
                x = (min(a[0] for a in boxes)+max(a[2] for a in boxes)) // 2
                y = (min(a[1] for a in boxes)+max(a[3] for a in boxes)) // 2
                crop = x-144, y-104, x+144, y+104
                check(crop[0]>=0 and crop[1]>=0 and crop[2]<=1280 and crop[3]<=800, key+" crop")
            for platform, frame in frames.items():
                data[platform]["file"] = export(output, key + "-" + platform, frame.crop(crop))
            records.append(dict(key=key, crop=crop, faded=faded, **data))
    (output.parent / "readings.js").write_text("const samples = " + json.dumps(records, indent=1) + ";\n")
    for group in ("hero", "coat", "bee"):
        rows = [r for r in records if r["key"].startswith(group + "-")]
        check(len(rows) == 8, group)
        for platform in ("linux", "windows"):
            print(group, platform, "mean absolute differences over eight views")
            for metric in ("body", "surround", "gap"):
                delta = [abs(r[platform][metric] - r["source"][metric]) for r in rows]
                print(metric, round(mean(delta), 3), "maximum", round(max(delta), 3))
    print("\nSigned gap by view · Dust Devils, Ridge, Timber Linux, Timber Windows")
    for row in records:
        print(row["key"], *(f"{row[k]['gap']:.2f}" if k in row else "-" for k in ("source", "ridge", "linux", "windows")))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("ridge", "linux", "windows", "output"):
        parser.add_argument(key, type=Path)
    review(**vars(parser.parse_args()))
