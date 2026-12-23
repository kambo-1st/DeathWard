"""Export Synty props for canyon roads, dry creeks, riverbanks and camps with Blender 4.5."""
from pathlib import Path

import bpy

assets = Path(__file__).resolve().parents[1] / "assets"
out = assets / "props/actor-models"
prefabs = {
    "SM_Prop_WaterTrough_01": ("town", "water-trough"),
    "SM_Prop_HitchingPost_01": ("town", "hitching-post"),
    "SM_Prop_CampBed_01": ("frontier", "camp-bed"),
    "SM_Prop_LogSeat_01": ("frontier", "log-seat"),
    "SM_Prop_Cup_01": ("frontier", "camp-cup"),
    "SM_Prop_Shifting_Table_01": ("frontier", "screening-table"),
    "SM_Prop_Wagon_Destroyed_01": ("frontier", "wagon-wreck"),
    "SM_Prop_Sack_04": ("western", "spilled-sacks"),
    "SM_Env_TreeDead_Fallen_01": ("frontier", "fallen-tree"),
    "SM_Prop_Barrel_Broken_01": ("town", "broken-barrel"),
}

for prefab, (pack, name) in prefabs.items():
    source = assets / pack / "source"
    texture = "PolygonWesternFrontier" if pack == "frontier" else "PolygonWestern"
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(source / "Models" / f"{prefab}.fbx"),
                             use_image_search=False, use_anim=False)
    material = bpy.data.materials.new(name=pack)
    material.use_nodes = True
    tree = material.node_tree
    atlas = tree.nodes.new("ShaderNodeTexImage")
    atlas.image = bpy.data.images.load(str(source / f"Textures/{texture}_Texture_01_A.png"))
    tree.links.new(atlas.outputs["Color"], tree.nodes["Principled BSDF"].inputs["Base Color"])
    for obj in bpy.data.objects:
        if obj.type == "MESH":
            obj.data.materials.clear()
            obj.data.materials.append(material)
            for face in obj.data.polygons:
                face.material_index = 0
    bpy.ops.export_scene.gltf(filepath=str(out / f"{name}.glb"), export_format="GLB",
                              export_animations=False, export_cameras=False, export_lights=False)
