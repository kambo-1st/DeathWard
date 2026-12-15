"""Verify the gameplay traces and extract lossless contact sheets from --canyon-stride."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image


def trace(folder):
    rows = {}
    for row in folder.with_suffix(".log").read_text().splitlines():
        if row.startswith("STRIDE "):
            _, shot, index, *values = row.split()
            assert len(values) == 5
            key = shot, int(index)
            assert key not in rows
            rows[key] = [float(v) for v in values]
    assert len(rows) == 60
    return rows


def frame(folder, shot, index):
    with Image.open(folder / f"{shot}-{index}.png") as image:
        assert image.size == (1280, 800)
        return np.asarray(image.convert("RGB"), dtype=np.int16)


def check(before, after, windows, publish):
    sources = {"before": before, "linux": after}
    if windows:
        sources["windows"] = windows
    traces = {name: trace(folder) for name, folder in sources.items()}
    assert traces["before"] == traces["linux"]
    print("PASS 60 matched positions, dodge clocks and cooldowns, Linux before and after")
    if windows:
        error = np.abs([np.subtract(traces["windows"][k], v) for k, v in traces["linux"].items()])
        assert np.max(error[:, :3]) < .0001 and not error[:, 3:].any()
        print(f"PASS Windows, largest position difference {error.max():.9g}, identical clocks")
    print("scene frame changed_pixels outside_crop max_channel_delta")
    for shot in ("ford-run", "ford-roll", "shore-run", "shore-roll"):
        sheets = {name: Image.new("RGB", (192 * 5, 176 * 3)) for name in sources}
        for i in range(15):
            frames = {name: frame(folder, shot, i) for name, folder in sources.items()}
            for name, pixels in frames.items():
                crop = Image.fromarray(pixels[304:480, 544:736].astype(np.uint8))
                sheets[name].paste(crop, (192 * (i % 5), 176 * (i // 5)))
            delta = np.max(np.abs(frames["linux"] - frames["before"]), axis=2)
            delta[:24, 1152:] = 0  # FPS
            changed = delta > 12
            outside = changed.copy()
            outside[304:480, 544:736] = False
            print(shot, i, changed.sum(), outside.sum(), delta.max())
            assert not outside.any(), (shot, i)
            if shot.endswith("roll") and 6 <= i <= 8:
                assert changed.sum() > 100, (shot, i)
            if i == 0 or i == 14:
                assert not changed.any(), (shot, i)
        if publish:
            for name, sheet in sheets.items():
                path = Path(__file__).with_name(f"{shot}-{name}.webp")
                sheet.save(path, lossless=True, method=5)
                with Image.open(path) as actual:
                    assert np.array_equal(np.asarray(actual), np.asarray(sheet))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("--windows", type=Path)
    parser.add_argument("--publish", action="store_true")
    check(**vars(parser.parse_args()))
