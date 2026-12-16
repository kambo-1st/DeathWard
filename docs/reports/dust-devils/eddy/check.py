"""Measure both sides of the bank change on the original 1280 x 800 readbacks."""
import argparse
import csv
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops


def counts(before, after):
    with Image.open(before) as a, Image.open(after) as b:
        assert a.size == b.size == (1280, 800)
        # Exclude only the top 24 rows containing the live FPS display.
        change = ImageChops.difference(a.convert("RGB"), b.convert("RGB")).crop((0, 24, 1280, 800))
        red, green, blue = change.split()
        hist = ImageChops.lighter(red, ImageChops.lighter(green, blue)).histogram()
        return sum(hist[2:]), sum(hist[13:]), max(i for i, count in enumerate(hist) if count)


def inspect(root, system, report):
    prior, current = root / system, root / ("new-" + system)
    source = np.loadtxt(root / "source/ford-source.tsv")
    native = np.loadtxt(current / "sites/ford.tsv")
    assert source.shape == native.shape == (605, 10)
    assert np.array_equal(source[:, :2], native[:, :2])
    error = np.abs(source - native).max()
    assert error < .000002
    print(system, "605 local source pieces, max difference", error)
    # Seed 14 at 240 degrees. Check the original fault against adjacent
    # sandstone on the same slope and one water sample directly below it.
    def bend(path):
        with Image.open(path / "shore-orbit-80.png") as im:
            rgb = np.asarray(im.convert("RGB"), dtype=np.int16)
        edge = np.abs(rgb[245, 50] - rgb[205, 50]).max()
        return int(edge), rgb[315, 50].tolist()
    before, old_water = bend(prior)
    after, new_water = bend(current)
    print(system, "colour difference at bend", before, "to", after, "water", new_water)
    assert before > 50 and after < 10 and old_water == new_water
    for name in ("ford", "shore"):
        fixed = counts(current / f"sites/{name}-deck.png", current / f"sites/{name}-held.png")
        print(system, name, "stationary bridge", fixed)
        assert fixed[0] == 0
        for mode, size in (("walk", 113 if name == "ford" else 176), ("orbit", 120)):
            prefix = f"{name}-{mode}-"
            expected = {f"{prefix}{i}.png" for i in range(size)}
            for path in (prior, current):
                assert expected == {p.name for p in path.glob(prefix + "*.png")}
            results = []
            for frame in range(size):
                filename = prefix + str(frame) + ".png"
                values = counts(prior / filename, current / filename)
                results.append(values)
                report.writerow([system, name, mode, frame, *values])
            print(system, name, mode, size, "frames, changed by >1 in",
                  sum(v[0] > 0 for v in results), "frames, max count", max(v[0] for v in results),
                  "at frame", results.index(max(results)), "peak difference", max(v[2] for v in results),
                  flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    with args.output.open("w", newline="") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(["Platform", "Course", "Camera", "Frame", "Pixels over 1", "Pixels over 12", "Max delta"])
        for os in ("win", "linux"):
            inspect(args.root, os, writer)
