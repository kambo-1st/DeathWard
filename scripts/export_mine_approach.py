"""Export the Frontier props for the canyon mine approach with Blender 4.5."""
from pathlib import Path

import bpy

assets = Path(__file__).resolve().parents[1] / "assets"
source = assets / "frontier/source"
out = assets / "props/actor-models"
prefabs = {
    "SM_Prop_GoldPan_01": "gold-pan",
    "SM_Prop_WoodBox_01": "wood-box",
    "SM_Prop_LogPile_01": "mine-timbers",
}

for prefab, name in prefabs.items():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(source / "Models" / f"{prefab}.fbx"),
                             use_image_search=False, use_anim=False)
    material = bpy.data.materials.new(name="Frontier")
    material.use_nodes = True
    tree = material.node_tree
    atlas = tree.nodes.new("ShaderNodeTexImage")
    atlas.image = bpy.data.images.load(str(source / "Textures/PolygonWesternFrontier_Texture_01_A.png"))
    tree.links.new(atlas.outputs["Color"], tree.nodes["Principled BSDF"].inputs["Base Color"])
    for obj in bpy.data.objects:
        if obj.type == "MESH":
            obj.data.materials.clear()
            obj.data.materials.append(material)
            for face in obj.data.polygons:
                face.material_index = 0
    bpy.ops.export_scene.gltf(filepath=str(out / f"{name}.glb"), export_format="GLB",
                              export_animations=False, export_cameras=False, export_lights=False)
