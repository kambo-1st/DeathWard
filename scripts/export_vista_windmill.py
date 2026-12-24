"""Run in Blender 4.5 with --background --python scripts/export_vista_windmill.py.

Bake Polygon Western swatches in the same format as the canyon homesteads.
Keep the fan separate so the game can rotate it about the original axle.
"""
from pathlib import Path
import bpy
import numpy as np


def export():
    root = Path(__file__).resolve().parents[1] / "assets/western"
    source = root / "source"
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(source / "Models/SM_Bld_Windmill_01.fbx"),
                             use_image_search=False, use_anim=False)
    atlas = bpy.data.images.load(str(source / "Textures/PolygonWestern_Texture_01_A.png"))
    atlas.colorspace_settings.name = 'Non-Color'
    w, h = atlas.size
    pixels = np.empty(w * h * 4, dtype=np.float32)
    atlas.pixels.foreach_get(pixels)
    pixels = pixels.reshape(h, w, 4)
    lines = ["HOMESTEAD 1"]
    # Blender imports the original world positions. The FBX Top is the
    # vertical blade disc, while Spin includes the tail and pump rod.
    for name, parts in (("windmill", ("Windmill_01", "Windmill_Spin_01")),
                        ("rotor", ("WindmillTop_01",))):
        faces, points = [], {}
        for part in parts:
            obj = bpy.data.objects["SM_Bld_" + part]
            mesh = obj.data
            mesh.calc_loop_triangles()
            uv = mesh.uv_layers.active.data
            for tri in mesh.loop_triangles:
                u, v = np.mean([uv[i].uv for i in tri.loops], axis=0)
                color = pixels[int((v % 1) * h), int((u % 1) * w), :3]
                r, g, b = map(int, np.rint(color * 255))
                indices = []
                for i in tri.vertices:
                    x, y, z = obj.matrix_world @ mesh.vertices[i].co
                    key = tuple(round(q * 1000) for q in (x, z, y))
                    indices.append(points.setdefault(key, len(points)))
                faces.append((*indices, (r << 16) | (g << 8) | b))
        print(name, len(points), len(faces))
        lines.append(f"{name} {len(points)} {len(faces)}")
        lines.extend(" ".join(map(str, p)) for p in points)
        lines.extend(" ".join(map(str, f)) for f in faces)
    (root / "windmill.mesh").write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")


if __name__ == "__main__":
    export()
