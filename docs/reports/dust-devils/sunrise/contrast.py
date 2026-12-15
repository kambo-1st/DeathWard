"""Measure the live silhouettes in place, including the surrounding seven pixels."""
import json
from pathlib import Path
import runpy
import sys
import numpy as np
from PIL import Image

root = Path(sys.argv[1])
capture = runpy.run_path("scripts/canyon-visibility-report.py")["capture"]
print("scene\tview\treference\tprevious_linux\tlinux\twindows")
for group, file in [("camera", "camera"), ("visibility", "actors"), ("firelight", "actors")]:
    views = json.loads((root / "linux" / group / (file+".json")).read_text())
    for view in views:
        name = view["name"]
        source = root / "linux" / group
        faded = (source / (name+"-source-under.png")).is_file()
        def gap(build, away):
            folder = source if build=="source" else root / build / group
            engine = "source" if build=="source" else "roughshod"
            return capture(folder, name, engine, faded, away=away)[2]["gap"]
        for away in ([False, True] if group=="firelight" else [False]):
            record = [group, name+("-away" if away else ""), gap("source",away)]
            if group=="camera":
                def mask(build):
                    with Image.open(root / build / group / (name+"-roughshod-mask.png")) as photo:
                        return np.asarray(photo.convert("L"))
                assert np.array_equal(mask("before"),mask("linux")), name
                record.append(gap("before",away))
            else:
                record.append("")
            record.extend(gap(os,away) for os in ["linux","win"])
            print(*record,sep="\t")
