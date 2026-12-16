"""Export the measured triangles for overlay on native-resolution game captures."""
from pathlib import Path
import json
import runpy
import sys

import numpy as np
from PIL import Image

report = Path(__file__).parent
audit = runpy.run_path(str(report.parents[3] / "scripts/canyon-cliff-caps.py"))
data = Path(sys.argv[1])
reference = data / "before-linux"
views = {v["name"]: v for v in json.loads((reference / "views.json").read_text())}
scenes = [
    ("floor-110-rooms9-seed42", "West plateau", 0),
    ("floor-110-rooms14-seed424", "Smuggler’s Perch", 3),
    ("floor-150-rooms15-seed879", "Sun Temple", 4),
]
result = []
for name, title, index in scenes:
    view = views[name]
    walls = np.fromfile(reference / f"{name}-dust-devils.walls", "<f4").reshape(-1, 36, 3)
    cuts = np.flatnonzero(np.any(walls[:-1, 32] != walls[1:, 31], axis=1)) + 1
    sections = np.split(walls, cuts)
    ring = sections[index][:, 31]
    lookup = {tuple(p): i for i, p in enumerate(ring)}
    target = np.array(view["target"])
    eye = np.array(view["eye"])
    back = eye - target
    back /= np.linalg.norm(back)
    right = np.cross([0, 1, 0], back)
    right /= np.linalg.norm(right)
    up = np.cross(back, right)
    projected = (ring - target) @ np.column_stack([right, -up]) * (800 / 21.6) + [640, 400]
    assert np.linalg.norm(projected.mean(axis=0) - [640, 400]) < 260
    scene = dict(name=name, title=title, rim=projected.round(4).tolist())
    for key, root, engine in [
        ("source", reference, "dust-devils"),
        ("previous", data / "before-win", "roughshod"),
        ("win", data / "after-win", "roughshod"),
        ("linux", data / "after-linux", "roughshod"),
    ]:
        triangles = list(audit["caps"](root / f"{name}-{engine}.xyz", sections))[index]
        scene[key] = [[lookup[tuple(p)] for p in tri] for tri in triangles]
        # Lossless storage only. Verify each RGB pixel against the capture.
        raw = root / f"{name}-{engine}.png"
        dest = report / f"{name}-{key}.webp"
        with Image.open(raw) as image:
            assert image.size == (1280, 800)
            image.save(dest, lossless=True, method=2)
            with Image.open(dest) as check:
                assert np.array_equal(np.asarray(check)[:, :, :3], np.asarray(image)[:, :, :3])
    count = len(scene["source"])
    assert scene["win"] == scene["linux"]
    assert scene["win"][:count] == scene["source"] != scene["previous"][:count]
    print(title, len(ring), count, len(scene["win"]) - count)
    result.append(scene)
(report / "geometry.js").write_text("const scenes=" + json.dumps(result, ensure_ascii=False) + ";\n")
