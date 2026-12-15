"""Compare projected subjects and their immediate surroundings across lighting builds."""
import csv
import json
from pathlib import Path
import runpy
import sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1])
platforms = sys.argv[2:] or ['linux', 'win']
capture = runpy.run_path("scripts/canyon-visibility-report.py")["capture"]
tags = ["source", "before", *platforms]
sets = {"camera": 8, "visibility": 16, "outlaw": 20, "firelight": 10, "actors": 186}
if (root / "before" / "wildlife").is_dir():
    sets["wildlife"] = 40
keys = ["body", "surround", "gap"]
table = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
table.writerow(["group", "view", *[tag+"_"+key for tag in tags for key in keys]])
for group, count in sets.items():
    files = root / "before" / group
    stem = "camera" if group=="camera" else "actors"
    def read(base, source=False):
        records = json.loads((base / (("donor" if source else stem)+".json")).read_text())
        assert len(records)==count, (group,base,len(records))
        return records
    views = read(files)
    donors = read(files, True)
    comparisons = [read(root / os / group) for os in platforms]
    for i, view in enumerate(views):
        name = view["name"]
        ref = donors[i]
        assert name==ref["name"]
        for frames in [views,*comparisons]:
            sample = frames[i]
            assert name == sample["name"] and view.get("role")==sample.get("role")==ref.get("role")
            assert view.get("yaw")==sample.get("yaw") and view.get("moving")==sample.get("moving")
            assert max(abs(p-q) for p,q in zip(ref["feet"],sample["feet"])) < .003
        def mask(tag):
            with Image.open(root / tag / group / (name+"-roughshod-mask.png")) as photo:
                return np.asarray(photo.convert("L"))
        if "linux" in platforms:
            assert np.array_equal(mask("before"),mask("linux")), (group,name)
        for away in ([False,True] if group=="firelight" else [False]):
            record = [group, name+("-away" if away else "")]
            faded = (files/(name+"-source-under.png")).is_file()
            for tag in tags:
                donor = tag=="source"
                data = capture(files if donor else root/tag/group,name,
                               "source" if donor else "roughshod",faded,away=away)[2]
                record.extend(data[key] for key in keys)
            table.writerow(record)
