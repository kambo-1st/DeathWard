"""Measure matched material colours before and after each game's canyon lens."""
import argparse
import json
from pathlib import Path
import numpy as np
from PIL import Image


def read(path):
    with Image.open(path) as image:
        if image.size != (1280, 800):
            raise ValueError(f"{path} wrong dimensions")
        return np.asarray(image.convert("RGB"), np.int16)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def measure(root, surface=""):
    native = json.loads((root / "targets.json").read_text())
    source = json.loads((root / "source.json").read_text())
    keys = [f"{a}-{r}" for a in (45, 135) for r in (0, 24, 49, 92, 116, 136, 170)]
    require([row["name"] for row in source] == [row["name"] for row in native] == keys, "chart list")
    require(all(("centerY" in row) == bool(surface) for row in native), "wrong material chart")
    result = []
    for row, comparison in zip(native, source):
        key = row["name"]
        climate = max(np.max(np.abs(np.array(row[k]) - comparison[k]))
                      for k in ("sun", "sky", "fog", "intensity", "fill"))
        require(climate < 1e-6, "climate mismatch " + key)
        for label in ("paint", "graded"):
            suffix = "-graded" if label == "graded" else ""
            left = read(root / f"{key}{suffix}-source.png")
            right = read(root / f"{surface}{key}{suffix}-roughshod.png")
            errors = np.abs(left-right)
            # The 32 x 32 coloured facets meet at different depths. Report full
            # frame errors too, including pixels on boundaries affected by MSAA.
            cells = errors.reshape(25, 32, 40, 32, 3)[:, 3:-3, :, 3:-3]
            means = cells.mean(axis=(1, 3, 4))
            worst = np.unravel_index(means.argmax(), means.shape)
            require(left.std() > 15 and right.std() > 15, f"blank {key} {label}")
            require(means.shape == (25, 40), key)
            result.append(dict(chart=key, stage=label, climate=float(climate),
                               mean=float(cells.mean()), peak=int(cells.max()),
                               full=float(errors.mean()), peak_full=int(errors.max()),
                               exact=float((cells == 0).mean()),
                               worst_mean=float(means[worst]), row=int(worst[0]), column=int(worst[1])))
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--surface", choices=("ground", "props", "instances"))
    args = parser.parse_args()
    prefix = f"{args.surface}-" if args.surface else ""
    rows = measure(args.root, prefix)
    (args.root / (prefix + "metrics.json")).write_text(json.dumps(rows, indent=2) + "\n")
    for label in ("paint", "graded"):
        selected = [r for r in rows if r["stage"] == label]
        print(f"{label} · 14 charts, 14,000 facets, 28,392,000 interior RGB channel samples")
        for metric in ("climate", "mean", "peak", "full", "peak_full", "exact", "worst_mean"):
            values = [r[metric] for r in selected]
            print(f"{metric} · mean {np.mean(values):.9f} · min {min(values):.9f} · max {max(values):.9f}")
    for row in rows:
        if row["stage"] == "paint":
            require(row["peak"] <= 1, f"{prefix}{row['chart']} interior paint differs by more than one level")
        else:
            # Individual pixels near depth discontinuities vary with MSAA.
            # A whole-chart shift can hide an incorrect world camera or haze.
            require(row["mean"] < 1, f"{prefix}{row['chart']} mean graded error reaches one level")
