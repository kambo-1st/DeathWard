"""Audit donor anchors separately from plant silhouette and open-space coverage."""
from pathlib import Path
import csv
import json
import sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1])
reference = Path(sys.argv[2]) if len(sys.argv)>2 else root
views = json.loads((root / "views.json").read_text())
if views != json.loads((reference / "views.json").read_text()):
    raise SystemExit("Survey or camera changed. Re-render the source views.")
counts = np.zeros((5, 5), dtype=int)
peak = np.zeros(5)
coverage = []
surveys = 0
for v in views:
    name = v["name"]
    native = root / (name+"-native.txt")
    if native.exists():
        a = np.loadtxt(reference / (name+"-source.txt"))
        b = np.loadtxt(native)
        if b.shape != (len(a), 9) or not np.array_equal(a[:, :3], b[:, :3]):
            raise SystemExit(f"{name} has a different room, species, zone or count")
        diff = np.abs(a[:, 3:8]-b[:, 3:8])
        peak = np.maximum(peak, diff.max(0))
        if not np.all(np.isfinite(diff)) or diff.max()>0.00005:
            raise SystemExit(f"{name} anchor differs by {diff.max()}")
        np.add.at(counts, (b[:, 1].astype(int), b[:, -1].astype(int)), 1)
        surveys += 1
    elif not name.startswith("edge-"):
        raise SystemExit("Missing native anchor export for "+name)
    def mask(directory, engine):
        im = Image.open(directory / f"{name}-{engine}-mask.png")
        if im.size != (1280, 800):
            raise SystemExit("Unexpected viewport")
        return np.asarray(im.convert("L"))>127
    x = mask(reference, "dust-devils")
    y = mask(root, "roughshod")
    def iou(a,b):
        return round(float((a & b).sum())/int((a | b).sum()), 4)
    def cells(m):
        return m.reshape(20,40,32,40).sum((1,3))>=32
    if not x.any() or not y.any():
        raise SystemExit("Empty vegetation mask in "+name)
    coverage.append([name, int(x.sum()), int(y.sum()), round(y.sum()/x.sum(),4), iou(x,y), iou(cells(x), cells(y))])
    print(*coverage[-1])
required = {f"edge-{site}-{percent}" for site in ("camp", "pass") for percent in (75,110,150)}
required.update(("edge-pass-110-floor", "edge-camp-110-floor"))
if not required.issubset({row[0] for row in coverage}):
    raise SystemExit("Missing camp or underpass view")
if surveys<11 or len(coverage)<22:
    raise SystemExit("Expected 11 surveys and 22 views")
for file,columns,rows in [
    ("coverage.csv", ["view","source_pixels","native_pixels","native_to_source","mask_iou","occupied_cell_iou"],coverage),
    ("anchors.csv", ["type","drawn","sandstone","crossing","track","cargo"], [[kind,*row] for kind,row in
     zip(["rock","grass","scrub","cactus","tree"],counts)])]:
    with (root/file).open("w") as out:
        writer=csv.writer(out,lineterminator="\n")
        writer.writerow(columns)
        writer.writerows(rows)
print("PASS",surveys,"surveys,",counts.sum(),"anchors,",counts[:,0].sum(),"native roots")
print("Worst x z span height yaw differences",*peak)
total=sum(v[2] for v in coverage)/sum(v[1] for v in coverage)
print("Total area ratio",round(total,4),"median occupied-cell IoU",np.median([v[-1] for v in coverage]))
