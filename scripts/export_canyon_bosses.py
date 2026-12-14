"""Blender 4.5. Rebuild the vehicles used by the canyon boss renderer.
blender -b --factory-startup --python-exit-code 1 --python scripts/export_canyon_bosses.py
"""
from pathlib import Path
import hashlib
import json
import math
import bpy
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/enemies/quarry"
OUT.mkdir(parents=True, exist_ok=True)
Z_UP = Matrix.Rotation(math.pi / 2, 4, 'X')


def matrix(row):
    a = row["transform"]
    return Matrix([a[i:i+4] for i in range(0, 16, 4)])


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def export(pack, prefab, name):
    """Retain the complete demo prefab, its UVs, colors and child transforms."""
    source = ROOT / "assets" / pack / "town.glb"
    manifest = json.loads(source.with_suffix(".manifest.json").read_text())
    rows = [r for r in manifest["placements"] if r["prefab"] == prefab]
    key = rows[0]["object"].split(":")[0]
    rows = [r for r in rows if r["object"].split(":")[0] == key]
    base = next(r for r in rows if r["name"].split(" ")[0] == Path(prefab).stem)
    inverse = matrix(base).inverted()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(source))
    objects = []
    for r in rows:
        obj = bpy.data.objects[r["asset"]]
        obj.data = obj.data.copy()
        obj.data.transform(Z_UP @ inverse @ matrix(r) @ Z_UP.inverted())
        obj.matrix_world = Matrix.Identity(4)
        objects.append((r, obj))
    points = [v.co for _, obj in objects for v in obj.data.vertices]
    low = Vector([min(p[i] for p in points) for i in range(3)])
    high = Vector([max(p[i] for p in points) for i in range(3)])
    centre = (low+high)*.5
    centre.z = low.z
    for _, obj in objects:
        obj.data.transform(Matrix.Translation(-centre))
    # The loose ore is a separate draw on the cart. Keep its original pivot
    # so the vehicle is stationary when the last armor point breaks.
    record = dict(pack=pack, source_sha256=sha(source), prefab=prefab,
                  instance=key, size=list(high-low), parts=[])
    for cargo in ([False, True] if name == "cart" else [False]):
        bpy.ops.object.select_all(action="DESELECT")
        selected = []
        for r, obj in objects:
            if r["name"].endswith("_Rocks") == cargo:
                obj.select_set(True)
                selected.append(r["asset"])
        if not selected:
            raise RuntimeError("Empty group")
        target = OUT / (("ore" if cargo else name) + ".glb")
        bpy.ops.export_scene.gltf(filepath=str(target), export_format="GLB",
                                   use_selection=True, export_animations=False, export_yup=True)
        record["parts"].append(dict(file=target.name, assets=selected, sha256=sha(target)))
    print("EXPORTED", prefab, len(objects), high-low)
    return record


records = [export("town", "Prefabs/Vehicles/SM_Veh_Train_01.prefab", "engine"),
           export("frontier", "Prefabs/Props/SM_Prop_Cart_01.prefab", "cart")]
(OUT/"manifest.json").write_text(json.dumps(dict(exporter="scripts/export_canyon_bosses.py",
    blender=bpy.app.version_string, prefabs=records), indent=2)+"\n", newline="\n")
