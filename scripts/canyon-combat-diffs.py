"""Store the old pixels of a matched combat frame over a complete new frame.

The comparison viewer stacks these at identical coordinates. A delta plus
its sibling frame must reconstruct every original RGB channel exactly.
"""
import argparse
import hashlib
from pathlib import Path
import shutil

import numpy as np
from PIL import Image


def pair(before, after, out):
    with Image.open(before) as a, Image.open(after) as b:
        old, new = a.convert("RGB"), b.convert("RGB")
    if old.size != new.size:
        raise ValueError(f"{before} and {after} use different capture sizes")
    diff = np.any(np.asarray(old) != np.asarray(new), axis=2)
    if not diff.any():
        raise ValueError(f"No visible change in {after}")
    pixels = np.zeros((*diff.shape, 4), dtype=np.uint8)
    pixels[diff, :3] = np.asarray(old)[diff]
    pixels[diff, 3] = 255
    delta = out.with_name(out.stem + "-before.png")
    if any(p.resolve() in (before.resolve(), after.resolve()) for p in (out, delta)):
        raise ValueError("Choose an output separate from both captures")
    out.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(after, out)
    Image.fromarray(pixels).save(delta)
    with Image.open(delta) as layer, Image.open(out) as base:
        restored = Image.alpha_composite(base.convert("RGB").convert("RGBA"), layer).convert("RGB")
    if restored.tobytes() != old.tobytes():
        raise ValueError(f"Original RGB mismatch in {out}")
    print(out.stem, int(diff.sum()), hashlib.sha256(old.tobytes()).hexdigest(),
          hashlib.sha256(new.tobytes()).hexdigest())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    parser.add_argument("output", type=Path, help="PNG path for the new frame")
    args = parser.parse_args()
    pair(args.before, args.after, args.output)
