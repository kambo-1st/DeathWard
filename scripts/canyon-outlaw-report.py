"""Measure the pursuer by height bands and retain the whole-body contrast check."""
import argparse
import csv
import io
import json
import math
from pathlib import Path
import runpy
import struct
import subprocess

import numpy as np
from PIL import Image, ImageChops

tools = runpy.run_path(str(Path(__file__).with_name("canyon-trestle-report.py")))
capture, export, check = tools["capture"], tools["export"], tools["check"]
fields = ("body", "gap", "top", "middle", "bottom", "spread")


def check_felt(asset, vertices, triangles, bottom):
    # The shader chooses the original atlas coordinate, independent of the
    # deformed pose. Check the actual indexed mesh, including seam vertices.
    glb = (Path("assets/enemies/western") / asset).read_bytes()
    size = struct.unpack_from("<I", glb, 12)[0]
    doc = json.loads(glb[20:20+size])
    binary = glb[28+size:]
    mesh, = doc["meshes"]
    part, = mesh["primitives"]

    def buffer(i):
        view = doc["bufferViews"][i]
        start = view.get("byteOffset", 0)
        return binary[start:start+view["byteLength"]]

    def array(i):
        a = doc["accessors"][i]
        fmt = {5121: "u1", 5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        return np.frombuffer(buffer(a["bufferView"]), fmt, offset=a.get("byteOffset", 0)).reshape(a["count"], -1)

    uv, positions, joints, weights = [array(part["attributes"][k])
                                      for k in ("TEXCOORD_0", "POSITION", "JOINTS_0", "WEIGHTS_0")]
    hat = ((np.linalg.norm(uv-[.08031881, .7664458], axis=1) < .5/2048) |
           (np.linalg.norm(uv-[.07876754, .7243533], axis=1) < .5/2048))
    faces = array(part["indices"]).reshape(-1, 3)
    counts = hat[faces].sum(axis=1)
    check(int(hat.sum()) == vertices and int((counts == 3).sum()) == triangles, "felt coverage")
    check(set(counts) == {0, 3} and positions[hat, 1].min() > bottom, "mixed or misplaced triangle")
    owners = joints[hat][np.arange(hat.sum()), np.argmax(weights[hat], axis=1)]
    check({doc["nodes"][doc["skins"][0]["joints"][i]]["name"] for i in owners} == {"Head"}, "felt joint")
    # Both Western rigs share one hand swatch. Each has a separate cuff.
    # Check every indexed triangle, including any that could interpolate
    # through a selected texel without having a vertex inside its radius.
    jacket = asset == "thug_02.glb"
    arms = ("Hand_", "Elbow_", "Finger_", "IndexFinger_", "Thumb_")
    for label, center, count, bones in [
            ("gloves", [.024981, .811093], 280 if jacket else 260, arms),
            ("jacket cuff", [.304507, .886781], 50 if jacket else 0, arms),
            ("coat cuff", [.202841, .528625], 0 if jacket else 112, arms),
            ("hair", [.050436, .802644], 182 if jacket else 0, ("Head", "Clavicle_", "Neck", "Spine_03"))]:
        delta = uv[faces] - center
        inside = (np.linalg.norm(delta, axis=2) < .5/2048).all(axis=1)
        overlaps = ((delta.max(axis=1) > -.5/2048) & (delta.min(axis=1) < .5/2048)).all(axis=1)
        check(np.array_equal(inside, overlaps), label+" partial triangle")
        check(inside.sum() == count, label+" panel count")
        if count:
            ids = np.unique(faces[inside])
            joint = joints[ids, weights[ids].argmax(axis=1)]
            names = {doc["nodes"][doc["skins"][0]["joints"][i]]["name"] for i in joint}
            check(all(n.startswith(bones) for n in names), label+" joint")
            print(f"PASS {asset} {label} {len(ids)} vertices, {count} complete triangles")
    # Check the whole texture-coordinate triangle, including interpolated
    # values. A triangle with three unselected corners might span a swatch.
    for label, lo, hi, count, height in [
            ("jacket", [.3025658-.5/2048, .861], [.3025658+.5/2048, .896], 319, (.91, 1.48)),
            ("scarf", [.086, .8849], [.217, .88555], 45, (1.21, 1.52))]:
        selected = ((uv > lo) & (uv < hi)).all(axis=1)
        inside = selected[faces].all(axis=1)
        overlaps = ((uv[faces].max(axis=1) > lo) & (uv[faces].min(axis=1) < hi)).all(axis=1)
        check(np.array_equal(inside, overlaps), label+" partial triangle")
        check(inside.sum() == (count if asset == "thug_02.glb" else 0), label+" panel count")
        if not inside.any():
            continue
        y = positions[selected, 1]
        check(height[0] < y.min() and y.max() < height[1], label+" vertical extent")
        check(not (hat & selected).any(), label+" touches hat")
        print(f"PASS {asset} {label} {selected.sum()} vertices, {inside.sum()} complete triangles")
    with Image.open(io.BytesIO(buffer(doc["images"][0]["bufferView"]))) as atlas:
        check(atlas.size == (2048, 2048), "Frontier atlas")
    print(f"PASS {asset} {vertices} original Head vertices, {triangles} complete triangles, 2048 atlas")


def swatch(root):
    check_felt("thug_02.glb", 178, 80, 1.68)
    check_felt("thug.glb", 262, 110, 1.66)
    code = subprocess.check_output(["git", "show", "ffc1a9f:frontier.js"], cwd=root, text=True)
    check("bone = 0xf6d8a1" in code and "const skin = skull || boss ? bone" in code, "source head pigment")
    check("ink = 0x211c28" in code and 'part(elbow, "glove"' in code and
          "[trim, bone, 0xd39865, fabric, fabric, trim]" in code and
          "0x9c4a24" in code, "source ink, sleeve and russet pigments")
    for part, palette in (("fabric", "0x147a7d, 0xb33e1c"), ("trim", "0x083f49, 0x6a201a"),
                          ("band", "red, 0x209c97")):
        check(f"{part} = [{palette}," in code, "source "+part)
    print("PASS source head, sleeve, ink, russet, fabric, trim and scarf pigments")


def read(path):
    return json.loads(path.read_text())


def bands(root, name, engine, faded=False):
    image, box, stats = capture(root, name, engine, faded)
    with Image.open(root/f"{name}-{engine}-mask.png") as original:
        mask = np.array(original.convert("L").crop(box)) >= 128
    y, x = np.where(mask)
    t = (y-y.min()+.5)/(y.max()-y.min()+1)
    lum = np.asarray(image.crop(box), dtype=np.float64)[y,x] @ [.2126, .7152, .0722]
    stats.update(top=lum[t < .25].mean(), middle=lum[(t >= .25) & (t < .65)].mean(),
                 bottom=lum[t >= .65].mean(), spread=lum.std())
    return image, box, {k: round(float(stats[k]), 3) for k in fields}


def compare(folder, output):
    output.mkdir(parents=True, exist_ok=True)
    keys = ("source", "before", "linux", "win")
    records, controls = [], []
    for group, n in (("visibility", 16), ("firelight", 10), ("outlaw", 20)):
        paths = {k: folder/k/group for k in keys[1:]}
        paths["source"] = paths["before"]
        ref = read(paths["before"]/"donor.json")
        native = {k: read(paths[k]/"actors.json") for k in keys[1:]}
        check(len(ref) == len(set(r["name"] for r in ref)) == n, group)
        check(native["before"] == native["linux"], group+" Linux inputs")
        for i, v in enumerate(ref):
            name = v["name"]
            for key, views in native.items():
                sample = views[i]
                check((sample["name"], sample["role"]) == (name, v["role"]), name+" role")
                check(math.dist(v["feet"], sample["feet"]) < .003 and abs(v["floor"]-sample["floor"]) < .00005,
                      name+" alignment")
                for k in ("yaw", "moving", "deck", "x", "z", "playerX", "playerZ"):
                    check(sample.get(k) == native["before"][i].get(k), name+" "+k)
            frames, boxes, data = {}, [], {}
            for key in keys:
                engine = "source" if key == "source" else "roughshod"
                frame, box, data[key] = bands(paths[key], name, engine, v["alpha"] < 1 and key == "source")
                frames[key] = frame
                boxes.append(box)
            if v["alpha"] < 1:
                check(not v["depthWrite"] and v["alpha"] == .19, name+" span state")
                data["ordered"] = bands(paths["source"], name, "source")[2]
            # Do not constrain the surrogate against a different silhouette.
            # The native pose and masks must remain exactly the same.
            for key in ("linux", "win"):
                old = folder/("before-win" if key=="win" else "before")/group
                if not (old/"actors.json").is_file():
                    check(key == "win" and group == "outlaw", "missing baseline "+name)
                    continue
                for suffix in ("mask", "turn"):
                    file = f"{name}-roughshod-{suffix}.png"
                    with Image.open(old/file) as a, Image.open(paths[key]/file) as b:
                        check(not ImageChops.difference(a.convert("RGB"), b.convert("RGB")).getbbox(),
                              name+" "+key+" "+suffix)
                if name.startswith("bee-") or name in ("champion", "hit", "poison"):
                    with Image.open(old/f"{name}-roughshod.png") as image:
                        check(not ImageChops.difference(image.convert("RGB").crop(boxes[1]),
                                                       frames[key].crop(boxes[1])).getbbox(), name+" "+key+" unchanged")
            if name in ("hit","champion","poison","restored") or name.startswith("bee-"):
                controls.append(name)
                continue
            x = (min(a[0] for a in boxes)+max(a[2] for a in boxes)) // 2
            y = (min(a[1] for a in boxes)+max(a[3] for a in boxes)) // 2
            crop = (x-140, y-98, x+140, y+98)
            for key, frame in frames.items():
                export(output, name+"-"+key, frame.crop(crop))
            records.append(dict(name=name, group=group, **data))
    check(len(records) == 29 and len(controls) == 17, "case coverage")
    for key in keys[1:]:
        root = folder/key/"outlaw"
        with Image.open(root/"idle-0-roughshod.png") as initial:
            face = np.asarray(initial.convert("RGB"))[390:475,760:834]
        for name in ("restored", "champion", "poison", "hit"):
            with Image.open(root/f"{name}-roughshod.png") as frame:
                different = (face != np.asarray(frame.convert("RGB"))[390:475,760:834]).any(axis=2).sum()
            check(different == 0 if name == "restored" else different > 100, name+" control "+key)
    print("PASS aligned poses, original masks, bee and status controls and neutral recovery")
    with (output.parent/"readings.tsv").open("w") as f:
        writer = csv.writer(f, delimiter="\t", lineterminator="\n")
        writer.writerow(["View", "Renderer", *fields])
        for r in records:
            for k in (*keys, "ordered"):
                if k in r:
                    writer.writerow([r["name"], k, *r[k].values()])
    print("Mean absolute difference by view", *fields)
    for group in ("visibility","firelight","outlaw","all"):
        rows = [r for r in records if r["group"]==group or group=="all"]
        for key in keys[1:]:
            error = np.mean([[abs(r[key][f]-r["source"][f]) for f in fields] for r in rows], axis=0)
            print(group, key, len(rows), *(f"{q:.3f}" for q in error))
    (output.parent/"readings.js").write_text("const samples = " + json.dumps(records, indent=1) + ";\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--source", type=Path, default=Path("../test-isaac"))
    args = parser.parse_args()
    swatch(args.source)
    compare(args.folder, args.output)
