"""Verify matching full-map captures and assemble the offline route comparison."""

from pathlib import Path
import argparse
import csv
import json

from PIL import Image, ImageChops


def table(path):
    with path.open(newline="") as stream:
        return {r[0]: r[1:] for r in list(csv.reader(stream, delimiter="\t"))[1:]}


def same(a, b):
    if a.read_bytes() != b.read_bytes():
        with Image.open(a) as x, Image.open(b) as y:
            assert x.size == y.size
            box = ImageChops.difference(x.convert("RGB"), y.convert("RGB")).getbbox()
            if box:
                # Renderer::draw paints the live frame rate over the atlas
                # at (24,2) with a 96 × 18 panel in 1280 × 800 UI units.
                l, t, r, bottom = box
                w, h = x.size
                assert a.name != "land.png" and l >= int(24 * w / 1280) and t >= int(2 * h / 800)
                assert r <= 120 * w / 1280 + 1 and bottom <= 20 * h / 800 + 1, (a, box)


def save_crops(out, key, inputs, dims):
    # Fixed box around the northwest fork, including both pins. Each
    # lossless crop stays at the screen's original resolution.
    w, h = dims
    scale = min(w / 1586, h / 992)
    left, top = round(w / 2 - 498 * scale), round(h / 2 - 462 * scale)
    width, height = round(160 * scale), round(372 * scale)
    group = Image.new("RGB", (width * len(inputs), height))
    for i, src in enumerate(inputs):
        with Image.open(src) as frame:
            assert frame.size == dims
            crop = frame.crop((left, top, left + width, top + height))
            group.paste(crop.convert("RGB"), (i * width, 0))
    path = out / (key + ".webp")
    group.save(path, lossless=True)
    with Image.open(path) as check:
        assert group.tobytes() == check.convert("RGB").tobytes()


def compare(root, out, *, umber=False):
    gallery = {}
    rows = []
    for system in ("linux", "win"):
        old, new = (root / p / system for p in ("before", "after"))
        for mode in ("rim", "rim-extra", "center", "center-extra"):
            a, b = old / mode, new / mode
            same(a / "land.png", b / "land.png")
            edge = mode.startswith("rim")
            for part in (["all", "shaded"] if edge else ["all"]):
                name = mode + ("-shaded" if part == "shaded" else "") + ".tsv"
                previous, current = table(old / name), table(new / name)
                assert previous.keys() == current.keys() and len(current) == 15
                for view, values in current.items():
                    data = json.loads((a / (view + ".json")).read_text())
                    assert data == json.loads((b / (view + ".json")).read_text())
                    dims = (data["width"], data["height"])
                    key = f"{system}-{view}x{dims[1]}"
                    before = previous[view]
                    assert before[:2] == values[:2]
                    pictures = [
                        folder / (view + "-atlas-" + label + ".png")
                        for folder, label in [(a, "roughshod"), (a, "source"), (b, "roughshod")]
                    ]
                    if part == "all":
                        same(a / (view + "-off-roughshod.png"), b / (view + "-off-roughshod.png"))
                        if not edge and not umber:
                            same(pictures[0], pictures[2])
                            assert values == before
                    else:
                        save_crops(out, key, pictures, dims)
                        gallery[key] = [list(map(float, r[3:])) for r in (before, values)]
                    rows.append([key, part, *before, *values[2:]])
    assert len(gallery) == 60 and len(rows) == 180
    with (out / "routes.tsv").open("w", newline="") as f:
        writer = csv.writer(f, delimiter="\t", lineterminator="\n")
        fields = ["changed pixels", "RGB error", "overlap", "light overlap"]
        writer.writerow(
            ["View", "Region", "Points", "Projection error"]
            + [build + " " + field for build in
               (("Mesquite", "Umber") if umber else ("Shale", "Inkwell")) for field in fields]
        )
        writer.writerows(rows)
    (out / "metrics.js").write_text("const measurements=" + json.dumps(gallery, indent=1) + ";\n")
    regions = ["all", "shaded"]
    if umber:
        regions.append("center")
    for group in regions:
        part = "all" if group == "center" else group
        pairs = [row for row in rows if row[1] == part and (row[0] in gallery) == (group != "center")]
        assert len(pairs) == 60
        print(group, len(pairs), "comparisons")
        for i, label in enumerate(("RGB error", "combined overlap", "light overlap"), 5):
            a, b = ([float(r[j]) for r in pairs] for j in (i, i + 4))
            print(
                label,
                round(sum(a) / len(a), 6),
                round(sum(b) / len(b), 6),
                "lower",
                sum(y < x for x, y in zip(a, b)),
                "higher",
                sum(y > x for x, y in zip(a, b)),
                "minimum",
                min(b),
                pairs[b.index(min(b))][0],
            )
    if not umber:
        print("PASS 60 center routes unchanged outside the FPS panel")
    print("PASS 120 unselected views unchanged outside the FPS panel, eight matching terrain photographs")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--umber", action="store_true", help="Compare dash coverage on both center and rim routes")
    args = parser.parse_args()
    destination = Path(__file__).parent
    if args.umber:
        destination = destination.parent / "umber"
    compare(args.root, destination, umber=args.umber)
