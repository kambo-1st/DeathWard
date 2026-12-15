"""Compare river views taken before and after the board contact change."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image


def frame(directory, name):
    with Image.open(directory / (name + ".png")) as image:
        assert image.size == (1280, 800)
        return np.asarray(image.convert("RGB"), dtype=np.int16)


def verify(before, after, platform, publish):
    rows = (before / "ford.tsv").read_text().splitlines()
    assert len(rows) == 605 and rows == (after / "ford.tsv").read_text().splitlines()
    print(platform, "same 605 landmark components")
    for kind in ("ford", "shore"):
        for suffix in ("", "-approach", "-map", "-hidden", "-falls", "-bank", "-deck"):
            key = kind + suffix
            a, b = frame(before, key), frame(after, key)
            delta = np.abs(a - b).max(axis=2)
            # The FPS number changes with capture overhead. Leave the zoom
            # label, quick map and the rest of the screen in the comparison.
            if suffix in ("-approach", "-map", "-hidden"):
                delta[:24, 24:120] = 0
            else:
                delta[:24, 1160:1256] = 0
            y, x = np.where(delta > 12)
            region = (x.min(), y.min(), x.max()+1, y.max()+1) if len(y) else ()
            print(key, "changed", len(y), "bounds", region)
            if suffix in ("", "-bank", "-deck"):
                # The two walks stop less than one step from a board.
                # The easing can already move a boot on either apron.
                assert len(y) > 100 and x.min() >= 544 and x.max() < 768
                assert y.min() >= 312 and y.max() < 480
            else:
                assert not len(y), key
            if publish and suffix in ("", "-bank", "-deck"):
                for tag, pixels in (("before", a), ("after", b)):
                    image = Image.fromarray(pixels.astype(np.uint8))
                    base = Path(__file__).parent / f"{platform}-{kind}-{tag}"
                    # Preserve the measured actor pixels for the zoomed
                    # comparison, alongside a smaller full-scene preview.
                    step = {"": "-start", "-bank": "-bank", "-deck": ""}[suffix]
                    image.crop((544, 312, 768, 480)).save(base.with_name(base.name + step + ".png"))
                    if suffix == "-deck":
                        image.save(base.with_suffix(".webp"), quality=93)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("platform", choices=("linux", "windows"))
    parser.add_argument("--publish", action="store_true")
    verify(**vars(parser.parse_args()))
