"""Rebuild Synty crossing geometry with Blender 4.5. Pass the checkout path after --."""
import pathlib
import sys
import bpy

root = pathlib.Path(sys.argv[sys.argv.index("--") + 1])
assets = [
    ("frontier", "SM_Env_Bridge_01", "PolygonWesternFrontier_Texture_01_A"),
    ("town", "SM_Bld_Stairs_01", "PolygonWestern_Texture_01_A"),
    ("frontier", "SM_Prop_Quarry_Planks_02", "PolygonWesternFrontier_Texture_01_A"),
]
# Keep flat palette colours from the source atlas. The renderer bends the
# vertices to the walkable deck and fits the steps to the plateau.
def extract(folder, name, texture):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    pack = root / "assets" / folder / "source"
    bpy.ops.import_scene.fbx(filepath=str(pack / "Models" / (name + ".fbx")),
                             use_image_search=False, use_anim=False)
    obj, = [o for o in bpy.data.objects if o.type == "MESH"]
    mesh = obj.data
    mesh.transform(obj.matrix_world)
    mesh.calc_loop_triangles()
    atlas = bpy.data.images.load(str(pack / "Textures" / (texture + ".png")))
    width, height = atlas.size
    pixels = atlas.pixels[:]
    uv = mesh.uv_layers.active.data
    triangles = []
    for face in mesh.loop_triangles:
        verts = [mesh.vertices[v].co for v in face.vertices]
        u, v = (sum(uv[i].uv[axis] for i in face.loops) / 3 for axis in (0, 1))
        offset = 4 * (int(v * height) % height * width + int(u * width) % width)
        color = [round(255 * c) for c in pixels[offset:offset+3]]
        coordinates = [value for point in verts for value in (point.x, point.z, -point.y)]
        triangles.append(" ".join([*(str(c) for c in color), *("%.6g" % c for c in coordinates)]))
    print(name, len(triangles), "triangles")
    return [name + " " + str(len(triangles)), *triangles]

def write_scrub():
    lines = extract("frontier","SM_Env_Shrub_01","PolygonWesternFrontier_Texture_01_A")
    (root / "assets" / "western" / "scrub.mesh").write_bytes(("\n".join(lines)+"\n").encode("ascii"))

def write_flag():
    # One pole and one fabric mesh. Drop the UVs and insignia. The two
    # canyon sites supply their own colours and dimensions in buildTrestle
    # and lookout. Blender +Y runs from the mast to the free edge.
    bpy.ops.wm.read_factory_settings(use_empty=True)
    path = root / "assets/frontier/source/Models/SM_Prop_FlagPole_01.fbx"
    bpy.ops.import_scene.fbx(filepath=str(path), use_image_search=False, use_anim=False)
    lines = []
    for name in ("SM_Prop_FlagPole_01", "SM_Prop_Flag_USA_01"):
        obj = bpy.data.objects[name]
        mesh = obj.data
        mesh.transform(obj.matrix_world)
        mesh.calc_loop_triangles()
        axes = [1, 2, 0]
        spans = [(min(v.co[k] for v in mesh.vertices), max(v.co[k] for v in mesh.vertices)) for k in axes]
        lines.append(f"{name} {len(mesh.loop_triangles)}")
        for face in mesh.loop_triangles:
            values = [(mesh.vertices[i].co[k]-lo)/(hi-lo)-.5
                      for i in face.vertices for k, (lo, hi) in zip(axes, spans)]
            lines.append(" ".join("%.8g" % v for v in values))
    (root / "assets/western/flag.mesh").write_bytes(("\n".join(lines)+"\n").encode("ascii"))

if "--scrub-only" not in sys.argv:
    write_flag()
if "--flag-only" in sys.argv:
    sys.exit(0)
write_scrub()
if "--scrub-only" in sys.argv:
    sys.exit(0)
lines = [line for asset in assets for line in extract(*asset)]
(root / "assets" / "western" / "crossing.mesh").write_bytes(("\n".join(lines)+"\n").encode("ascii"))
