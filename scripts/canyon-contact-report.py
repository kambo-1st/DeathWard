"""Compare the depth-tested contact layer to paired Dust Devils renders."""
import argparse
import csv
import json
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageFilter


def image(folder, name, suffix, mode="RGB"):
    with Image.open(folder / f"{name}-{suffix}.png") as im:
        assert im.size == (1280, 800)
        return im.convert(mode)


def luma(im):
    return np.asarray(im, dtype=np.float64) @ [.2126, .7152, .0722]


def mask(folder, name, engine):
    return image(folder, name, engine+"-mask", "L").point(lambda x: 255 if x >= 128 else 0)


def gap(im, shape):
    pixels = luma(im)
    body = np.asarray(shape) > 0
    ring = (np.asarray(shape.filter(ImageFilter.MaxFilter(15))) > 0) & ~body
    return pixels[ring].mean() - pixels[body].mean()


def analyse(root, output):
    output.mkdir(parents=True, exist_ok=True)
    fields = ("view", "platform", "sample", "source_loss", "native_loss", "error_before",
              "error_after", "source_gap", "before_gap", "after_gap")
    rows, players = [], []
    for group, count in (("visibility", 16), ("firelight", 10), ("outlaw", 20)):
        ref = root / "before" / group
        control = ref / "no-contact"
        donor = json.loads((ref / "donor.json").read_text())
        assert donor == json.loads((control / "donor.json").read_text())
        assert len(donor) == len(set(v["name"] for v in donor)) == count
        for platform, previous in (("linux", "before"), ("win", "before-win")):
            old, new = root / previous / group, root / platform / group
            native = json.loads((new / "actors.json").read_text())
            assert native == json.loads((old / "actors.json").read_text())
            for v, actor in zip(donor, native, strict=True):
                name = v["name"]
                assert name == actor["name"] and v["role"] == actor["role"]
                assert math.dist(v["feet"], actor["feet"]) < .003
                assert abs(v["floor"] - actor["floor"]) < .00005
                for suffix in ("mask", "turn"):
                    f = f"{name}-roughshod-{suffix}.png"
                    assert (old / f).read_bytes() == (new / f).read_bytes(), f
                # Exclude two pixels around both silhouettes to avoid measuring
                # antialiased limbs. Compare the change on the same ground pixels.
                x, y = map(round, v["feet"])
                roi = (x-36, y-26, x+36, y+26)
                a = mask(ref, name, "source").crop(roi)
                b = mask(new, name, "roughshod").crop(roi)
                field = np.asarray(ImageChops.lighter(a, b).filter(ImageFilter.MaxFilter(5))) == 0
                source = "source-under" if v["alpha"] < 1 else "source"
                on = image(ref, name, source)
                off = image(control, name, source)
                before = image(old, name, "roughshod")
                after = image(new, name, "roughshod")
                def change(first, second):
                    return (luma(first.crop(roi)) - luma(second.crop(roi)))[field]
                target = change(off, on)
                delta = change(before, after)
                # Measure the complete 7-pixel surround separately, with each
                # game's own mask. It also includes tracks, bushes and props.
                box = (x-85, y-130, x+85, y+48)
                shape = mask(new, name, "roughshod").crop(box)
                source_shape = mask(ref, name, "source").crop(box)
                values = [target.mean(), delta.mean(), np.abs(target).mean(),
                          np.abs(target-delta).mean(), gap(on.crop(box), source_shape),
                          gap(before.crop(box), shape), gap(after.crop(box), shape)]
                assert np.isfinite(values).all()
                rows.append([name, platform, int(field.sum()), *np.round(values, 4)])
                if name.startswith("coat-"):
                    # The camera centres the player at (640, 400) plus the
                    # projected 0.85-unit difference between target and feet.
                    area = (588, 389, 692, 457)
                    loss = luma(off.crop(area)) - luma(on.crop(area))
                    step = luma(before.crop(area)) - luma(after.crop(area))
                    players.append([name, platform, round(np.abs(loss).mean(), 4),
                                    round(np.abs(loss-step).mean(), 4)])
                if name in ("coat-deck", "coat-lamp", "coat-middle", "coat-step", "idle-0", "bee-near", "bee-lamp"):
                    crop = (x-166, y-155, x+166, y+77)
                    views = [(platform, after), ("old-"+platform, before)]
                    if platform == "linux":
                        views.extend([("source", on), ("control", off)])
                    for side, frame in views:
                        path = output / f"{name}-{side}.webp"
                        frame.crop(crop).save(path, lossless=True)
                        with Image.open(path) as saved:
                            assert not ImageChops.difference(frame.crop(crop), saved.convert("RGB")).getbbox()
    with (output / "contacts.tsv").open("w") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(fields)
        writer.writerows(rows)
    with (output / "player.tsv").open("w") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(["view", "platform", "error_before", "error_after"])
        writer.writerows(players)
    for platform in ("linux", "win"):
        values = np.array([r[2:] for r in rows if r[1] == platform])
        assert len(values) == 46 and np.all(values[:, 0] > 0)
        print(platform, "contact layer", values[:, 3:5].mean(axis=0),
              "improved", int((values[:, 3] > values[:, 4]).sum()),
              "whole surround", np.abs(values[:, 6:] - values[:, 5:6]).mean(axis=0))
        hero = np.array([r[2:] for r in players if r[1] == platform])
        assert len(hero) == 13
        print(platform, "player", hero.mean(axis=0), "improved", int((hero[:, 0] > hero[:, 1]).sum()))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    analyse(args.root, args.output)
