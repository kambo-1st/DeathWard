"""Collect matched, unscaled measurement windows for human review, without changing either game."""
import argparse
import json
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

def check(ok, label):
    if not ok:
        raise ValueError(label)


def capture(folder, name, engine, faded=False, *, away=False):
    key = folder / (name + "-" + engine)
    with Image.open(str(key) + "-mask.png") as original:
        mask = original.convert("L").point(lambda x: 255 if x >= 128 else 0)
    suffix = "-under" if faded and engine == "source" else ""
    if away:
        check(not faded, "inactive light and bridge modes are separate")
        suffix = "-away"
    with Image.open(str(key) + suffix + ".png") as original:
        frame = original.convert("RGB")
    check(frame.size == mask.size == (1280, 800), name + " dimensions")
    x, y, X, Y = mask.getbbox()
    window = x-8, y-8, X+8, Y+8
    mask = mask.crop(window)
    body = np.array(mask) > 0
    outside = (np.array(mask.filter(ImageFilter.MaxFilter(15))) > 0) & ~body
    luma = np.asarray(frame.crop(window)) @ np.asarray([.2126, .7152, .0722])
    measurements = dict(width=X-x, height=Y-y, pixels=int(body.sum()),
                        body=round(float(luma[body].mean()), 3),
                        surround=round(float(luma[outside].mean()), 3),
                        gap=round(float(luma[outside].mean()-luma[body].mean()), 3))
    if folder.name == "actors":
        with Image.open(str(key) + "-turn.png") as headings:
            turn = np.asarray(headings.convert("L")) >= 128
        counts = turn.reshape(2, 400, 4, 320).sum(axis=(1, 3)).reshape(8)
        check(np.min(counts) > 60, name + " heading masks")
        measurements["turn"] = counts.tolist()
    return frame, window, measurements


def review(linux, windows, output):
    output.mkdir(parents=True, exist_ok=True)
    records = []
    for group, count in (("camera", 8), ("actors", 186)):
        def load(root, key):
            return json.loads((root / group / (key+".json")).read_text())
        donor = load(linux, "donor")
        platforms = dict(source=donor, linux=load(linux, group), windows=load(windows, group))
        names = [row["name"] for row in donor]
        check(len(names) == len(set(names)) == count, group + " sample count")
        for i, name in enumerate(names):
            frames, boxes, data = {}, [], {}
            for platform, rows in platforms.items():
                root = windows if platform == "windows" else linux
                engine = "source" if platform == "source" else "roughshod"
                row = rows[i]
                check(row["name"] == name and row.get("role") == donor[i].get("role"), name)
                check(max(abs(a-b) for a,b in zip(row["feet"], donor[i]["feet"])) < .003, name+" floor")
                faded = group == "camera" and donor[i]["alpha"] < 1
                frame, bounds, reading = capture(root / group, name, engine, faded)
                reading["standing"] = row["height"]
                frames[platform] = frame
                boxes.append(bounds)
                data[platform] = reading
            # One identical crop for all three renderers, including the empty
            # space above low animal models and the local ground below them.
            left, top = min(b[0] for b in boxes), min(b[1] for b in boxes)
            right, bottom = max(b[2] for b in boxes), max(b[3] for b in boxes)
            x, y = (left+right)//2, (top+bottom)//2
            w, h = max(112, right-x+16), max(94, bottom-y+16)
            check(x>=w and x+w<=1280 and y>=h and y+h<=800, name + " crop bounds")
            key = group+"-"+name
            for platform, frame in frames.items():
                frame.crop((x-w, y-h, x+w, y+h)).save(output / f"{key}-{platform}.png")
            records.append(dict(key=key, name=name, group=group, crop=[x-w,y-h,x+w,y+h], **data))
    (output.parent / "readings.js").write_text("const readings="+json.dumps(records,separators=(",",":"))+";\n")
    for group in ("camera", "actors"):
        for platform in ("linux", "windows"):
            selection = [r for r in records if r["group"] == group]
            different = [r["name"] for r in selection if r[platform]["gap"] * r["source"]["gap"] < 0]
            diffs = [(abs(abs(r[platform]["gap"])-abs(r["source"]["gap"])), r["name"]) for r in selection]
            close = sum(d<3 for d, name in diffs)
            print(f"{group} {platform} · {len(selection)} views, {close} with absolute contrast within 3 levels")
            print("  Brighter/darker reversed", different)
            print("  Largest differences", ", ".join(f"{n} {d:.2f}" for d,n in sorted(diffs, reverse=True)[:6]))
    print("PASS",len(records),"views,",3*len(records),"matched crops")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("linux", type=Path)
    p.add_argument("windows", type=Path)
    p.add_argument("output", type=Path, help="gallery directory")
    args = p.parse_args()
    review(args.linux, args.windows, args.output / "views")
