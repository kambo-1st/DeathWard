"""Verify canyon.js scenery shadows against two native --canyon-dressing runs."""
import argparse
import csv
import json
from pathlib import Path
import runpy

import numpy as np
from PIL import Image, ImageChops


def frame(path):
    with Image.open(path) as image:
        assert image.size == (1280, 800), path
        return image.convert("RGB")


def save(image, path):
    image.save(path, lossless=True)
    with Image.open(path) as verified:
        assert not ImageChops.difference(image, verified.convert("RGB")).getbbox()


def brightness(image):
    return np.asarray(image, dtype=np.float32) @ np.array([.2126, .7152, .0722], dtype=np.float32)


def compare_sites(source, old, new, system, output):
    surveys = sorted(new.glob("*-native-shade.txt"))
    assert len(surveys) == 11
    counts = np.zeros(5, dtype=int)
    total = 0
    for path in surveys:
        name = path.name.removesuffix("-native-shade.txt")
        # All original proposals, including rejected roots, must keep their
        # order. A ground shadow must not consume a cosmetic random draw.
        original = name + "-native.txt"
        assert (old / original).read_bytes() == (new / original).read_bytes(), name
        roots = np.loadtxt(new / original)
        reference = np.loadtxt(source / (name + "-source.txt"))
        assert np.array_equal(roots[:, :3], reference[:, :3]), name
        assert np.abs(roots[:, 3:5] - reference[:, 3:5]).max() <= 8e-6, name
        assert np.abs(roots[:, 5:8] - reference[:, 5:8]).max() <= 3e-7, name
        total += len(roots)
        expected = np.loadtxt(source / (name + "-source-shade.txt"))
        actual = np.loadtxt(path)
        assert actual.shape == (len(expected), 5), name
        assert np.array_equal(expected[:, 0], actual[:, 0]), name
        error = np.abs(expected - actual[:, :4]).max(axis=0)
        assert max(error) <= 8e-6 and error[3] < 2e-7, (name, error)
        by_root = {(r[0], r[3], r[4]): r[8] for r in roots}
        assert all(by_root[room, x, z] == code for room, x, z, _, code in actual)
        categories = np.bincount(actual[:, 4].astype(int), minlength=5)
        counts += categories
        output.writerow([system, name, len(roots), len(actual), *categories, *[f"{v:.10g}" for v in error[1:]]])
    assert total == 13799 and counts.sum() == 2925
    print("All anchors", total, "shade requests", counts.sum(), "by exclusion", counts)


def lamp_check(root, out, previous):
    """Recheck the earlier 46 actor views and isolate the source shrub."""
    helpers = runpy.run_path(str(Path(__file__).with_name("canyon-contact-report.py")))
    image, mask, gap = (helpers[k] for k in ("image", "mask", "gap"))
    lamp = root / "lamp"
    print("Source shrub [x, z, width]", json.loads((lamp / "lamp-root.json").read_text()))
    with (previous / "contacts.tsv").open() as stream:
        old = {(r["view"], r["platform"]): r for r in csv.DictReader(stream, delimiter="\t")}
    assert len(old) == 92
    with (out / "actors.tsv").open("w") as stream:
        table = csv.writer(stream, delimiter="\t", lineterminator="\n")
        table.writerow("platform view source without_shrub calico mesquite".split())
        for system in ("linux", "win"):
            changes = []
            for group in ("visibility", "firelight", "outlaw"):
                base = root / system / group
                poses = json.loads((base / "actors.json").read_text())
                for pose in poses:
                    name = pose["name"]
                    x, y = map(round, pose["feet"])
                    box = (x - 85, y - 130, x + 85, y + 48)
                    native = image(base, name, "roughshod")
                    current = gap(native.crop(box), mask(base, name, "roughshod").crop(box))
                    row = old[name, system]
                    source, before = float(row["source_gap"]), float(row["after_gap"])
                    changes.append((abs(source - before), abs(source - current)))
                    control_gap = ""
                    if name in ("coat-lamp", "bee-lamp"):
                        crop = (x - 166, y - 155, x + 166, y + 77)
                        silhouette = mask(lamp, name, "lamp").crop(box)
                        donor = image(lamp, name, "lamp-full")
                        control = image(lamp, name, "lamp-control")
                        with Image.open(previous / f"{name}-source.webp") as ref:
                            assert not ImageChops.difference(donor.crop(crop), ref.convert("RGB")).getbbox()
                        assert abs(source - gap(donor.crop(box), silhouette)) < .0001
                        control_gap = round(gap(control.crop(box), silhouette), 4)
                        for label, shot in (("source", donor), ("control", control), (system, native)):
                            save(shot.crop(crop), out / f"{name}-{label}.webp")
                        (out / f"{name}-old-{system}.webp").write_bytes(
                            (previous / f"{name}-{system}.webp").read_bytes())
                    table.writerow([system, name, source, control_gap, before, round(current, 4)])
            assert len(changes) == 46
            print(system, "mean whole-figure contrast errors", np.mean(changes, axis=0))


def compare(root, out, gallery):
    source = root / "reference"
    views = json.loads((source / "views.json").read_text())
    assert len(views) == 22
    out.mkdir(parents=True, exist_ok=True)
    with (out / "sites.tsv").open("w") as sites, (out / "views.tsv").open("w") as results:
        table = csv.writer(sites, delimiter="\t", lineterminator="\n")
        table.writerow("platform layout roots requests kept sandstone crossing track cargo max_dx max_dz max_width_error".split())
        metrics = csv.writer(results, delimiter="\t", lineterminator="\n")
        metrics.writerow("platform view pixels source_loss native_loss before_error after_error before_luma_error after_luma_error".split())
        for system in ("linux", "win"):
            old, new = root / ("before-" + system), root / ("after-" + system)
            for folder in (old, new):
                assert json.loads((folder / "views.json").read_text()) == views
            compare_sites(source, old, new, system, table)
            total = np.zeros(4)
            count = improved = 0
            for view in views:
                key = view["name"]
                mask = key + "-roughshod-mask.png"
                assert (old / mask).read_bytes() == (new / mask).read_bytes(), key
                frames = {"source": frame(source / (key + "-dust-devils.png")),
                          "control": frame(source / (key + "-dust-devils-control.png")),
                          "old-" + system: frame(old / (key + "-roughshod.png")),
                          system: frame(new / (key + "-roughshod.png"))}
                on, off, before, after = map(brightness, frames.values())
                target, native = off - on, before - after
                # Union counts unmatched native shadows as well as missing
                # shadows. Include both lightening and darkening at edges.
                active = (np.abs(target) >= 1) | (np.abs(native) >= 1)
                n = int(active.sum())
                assert n, key
                target, native = target[active], native[active]
                errors = [np.abs(target), np.abs(target - native),
                          np.abs(on[active] - before[active]), np.abs(on[active] - after[active])]
                total += [np.sum(a, dtype=float) for a in errors]
                count += n
                improved += int(errors[1].mean() < errors[0].mean())
                metrics.writerow([system, key, n, *[f"{a.mean():.5f}" for a in (target, native, *errors)]])
                if key in gallery:
                    for side, image in frames.items():
                        if system == "win" and side in ("source", "control"):
                            continue
                        save(image, out / f"{key}-{side}.webp")
            print(system, "improved", improved, "of", len(views), "pixels", count,
                  "effect and colour errors", total / count)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--gallery", nargs="*", default=[])
    parser.add_argument("--actors", type=Path, help="previous Calico report directory")
    parser.add_argument("--actors-only", action="store_true")
    args = parser.parse_args()
    if not args.actors_only:
        compare(args.root, args.out, set(args.gallery))
    if args.actors:
        lamp_check(args.root, args.out, args.actors)
