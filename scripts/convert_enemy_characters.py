"""Bake owned Western Frontier characters onto the existing animated player rig.

Blender 3.6: blender -b --python-exit-code 1 --python scripts/convert_enemy_characters.py
    -- --pack-root '/path/to/PolygonWesternFrontier'
Only the selected meshes and their original atlas are exported. No runtime FBX dependency.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys

import bpy
import bmesh
from mathutils import Matrix

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/enemies/western"
NAMES = {"thug": "Character_Thug_Male_01", "thug_02": "Character_Thug_Male_02"}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def export(name, mesh_name, source, texture, neck_height=None):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(ROOT / "assets/bandit/bandit.glb"))
    rig = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    old_mesh = next(o for o in bpy.data.objects if o.type == "MESH")
    for track in list(rig.animation_data.nla_tracks):
        clip = track.name.split("_")[0]
        if clip not in ("Idle", "Walk"):
            rig.animation_data.nla_tracks.remove(track)
        else:
            track.name = clip
            for strip in track.strips:
                strip.name = clip
                strip.action.name = clip
    rig.animation_data.action = None
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(source), use_image_search=False)
    imported = set(bpy.data.objects) - before
    original = bpy.data.objects[mesh_name]
    mesh = original.copy()
    mesh.data = original.data.copy()
    mesh.name = name
    mesh.data.transform(original.matrix_world)
    full_height = max(v.co.z for v in mesh.data.vertices) - min(v.co.z for v in mesh.data.vertices)
    if neck_height is not None:
        # Source coordinates are Z-up metres. Cut only above the collar;
        # interpolate the existing UV/deform layers and close the neck surface.
        bm = bmesh.new()
        bm.from_mesh(mesh.data)
        cut = bmesh.ops.bisect_plane(bm, geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                                    dist=1e-6, plane_co=(0,0,neck_height), plane_no=(0,0,1),
                                    clear_outer=True, clear_inner=False)
        boundary = [e for e in cut['geom_cut'] if isinstance(e,bmesh.types.BMEdge) and e.is_boundary]
        caps = bmesh.ops.holes_fill(bm, edges=boundary, sides=0)['faces']
        if not caps:
            raise RuntimeError(f'No neck cap for {name}')
        uv = bm.loops.layers.uv.active
        if uv:
            for face in caps:
                for loop in face.loops:
                    adjacent = [l for l in loop.vert.link_loops if l.face not in caps]
                    if adjacent:
                        loop[uv].uv = adjacent[0][uv].uv
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bm.to_mesh(mesh.data)
        bm.free()
        mesh.data.update()
    mesh.parent = rig
    mesh.matrix_parent_inverse = Matrix.Identity(4)
    mesh.matrix_basis = Matrix.Identity(4)
    mesh.animation_data_clear()
    # The source uses identical named humanoid joints. Imported duplicate finger
    # names use .001; the retained glTF rig names that same right-hand chain _1.
    for group in mesh.vertex_groups:
        if group.name.endswith(".001"):
            group.name = group.name[:-4] + "_1"
    weighted = {w.group for v in mesh.data.vertices for w in v.groups if w.weight > 0}
    missing = [g.name for g in mesh.vertex_groups if g.index in weighted and g.name not in rig.data.bones]
    if missing:
        raise RuntimeError(f"Unbound joints in {name}: {missing}")
    normalized = pruned = 0
    discarded_weight = 0
    for vertex in mesh.data.vertices:
        weights = sorted([(w.group, w.weight) for w in vertex.groups if w.weight > 0],
                         key=lambda pair: -pair[1])
        total = sum(w for _, w in weights)
        if total <= 0:
            raise RuntimeError(f"Invalid source skin influences in {name}, vertex {vertex.index}, weights {weights}")
        if len(weights) > 4:
            pruned += 1
            discarded_weight = max(discarded_weight, sum(w for _, w in weights[4:])/total)
            for group, _ in weights[4:]:
                mesh.vertex_groups[group].remove([vertex.index])
            weights = weights[:4]
            total = sum(w for _, w in weights)
        if abs(total-1) > .001:
            normalized += 1
        # Blender normalizes deform groups at evaluation; bake that explicitly
        # for the runtime's four-weight skinning without changing the binding.
        for group, weight in weights:
            mesh.vertex_groups[group].add([vertex.index], weight/total, "REPLACE")
    for modifier in mesh.modifiers:
        if modifier.type == "ARMATURE":
            modifier.object = rig
    for attribute in list(mesh.data.color_attributes):
        mesh.data.color_attributes.remove(attribute)
    # Preserve source UVs and atlas. Unity's vertex masks are not alpha opacity.
    material = bpy.data.materials.new("Western Frontier original atlas")
    material.use_nodes = True
    bsdf = material.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = .85
    bsdf.inputs["Metallic"].default_value = 0
    image = bpy.data.images.load(str(texture))
    image.pack()
    node = material.node_tree.nodes.new("ShaderNodeTexImage")
    node.image = image
    material.node_tree.links.new(node.outputs["Color"], bsdf.inputs["Base Color"])
    mesh.data.materials.clear()
    mesh.data.materials.append(material)
    for poly in mesh.data.polygons:
        poly.material_index = 0
    bpy.context.scene.collection.objects.link(mesh)
    for obj in imported:
        bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.objects.remove(old_mesh, do_unlink=True)
    bpy.ops.object.select_all(action="DESELECT")
    rig.select_set(True)
    mesh.select_set(True)
    bpy.context.view_layer.objects.active = rig
    bpy.context.scene.frame_set(0)
    output = OUT / (name + ".glb")
    bpy.ops.export_scene.gltf(filepath=str(output), export_format="GLB", use_selection=True,
                             export_animations=True, export_animation_mode="NLA_TRACKS",
                             export_force_sampling=True, export_frame_range=False,
                             export_skins=True, export_def_bones=False, export_morph=False)
    return {"mesh": mesh_name, "source_vertices": len(mesh.data.vertices),
            "source_triangles": sum(len(p.vertices)-2 for p in mesh.data.polygons),
            "normalized_source_vertices": normalized,
            "pruned_to_four_influences": pruned, "maximum_discarded_weight_fraction": discarded_weight,
            "authored_full_height": full_height, "neck_cut_z": neck_height,
            "clips": ["Idle", "Walk"], "output": output.name, "output_sha256": sha(output)}


def main():
    args = argparse.ArgumentParser()
    args.add_argument("--pack-root", type=Path,
                      default=Path("/mnt/c/Users/bohus/My project/Assets/PolygonWesternFrontier"))
    args.add_argument("--headless-only", action="store_true", help="Retain accepted full-model files and manifest entries")
    options = args.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    source = options.pack_root / "Models/Characters.fbx"
    texture = options.pack_root / "Textures/PolygonWesternFrontier_Texture_01_A.png"
    OUT.mkdir(parents=True, exist_ok=True)
    manifest = {"format": 1, "blender": bpy.app.version_string,
                "source": str(source), "source_sha256": sha(source),
                "texture": str(texture), "texture_sha256": sha(texture),
                "animation_source": "assets/bandit/bandit.glb",
                "animation_sha256": sha(ROOT / "assets/bandit/bandit.glb"),
                "characters": ([c for c in json.loads((OUT/'manifest.json').read_text())['characters'] if c['output'] in ('thug.glb','thug_02.glb')]
                    if options.headless_only else [export(name, mesh, source, texture) for name, mesh in NAMES.items()])}
    manifest['characters'] += [export(name+'_headless', mesh, source, texture, 1.49) for name,mesh in NAMES.items()]
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")


main()
