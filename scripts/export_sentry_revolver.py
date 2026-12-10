"""Extract the complete owned town revolver, retaining original mesh/materials. Blender3.6."""
from pathlib import Path
import bpy, json, hashlib, math
from mathutils import Matrix
root=Path(__file__).resolve().parents[1]
source=root/'assets/town/town.glb'
manifest=json.loads((root/'assets/town/town.manifest.json').read_text())
parts=[p for p in manifest['placements'] if p.get('prefab')=='Prefabs/Weapons/SM_Wep_Revolver_01.prefab' and p['object'].startswith('417696034:')]
assert len(parts)==4
matrix=lambda flat:Matrix([flat[i:i+4] for i in range(0,16,4)])
base=matrix(parts[0]['transform']).inverted()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
bpy.ops.object.select_all(action='DESELECT')
convert=Matrix.Rotation(math.pi/2,4,'X')
for part in parts:
    obj=bpy.data.objects[part['asset']]
    # Town GLB parts are local; restore prefab child offsets relative to the gun.
    obj.matrix_world=convert@base@matrix(part['transform'])@convert.inverted()
    obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
out=root/'assets/props/actor-models/revolver.glb'
bpy.ops.export_scene.gltf(filepath=str(out),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
(out.parent/'revolver-manifest.json').write_text(json.dumps({'source':str(source.relative_to(root)),'source_sha256':sha(source),'prefab':'Prefabs/Weapons/SM_Wep_Revolver_01.prefab','parts':parts,'output':out.name,'sha256':sha(out),'axes':'Y up; barrel +Z. Original scale, geometry and atlas; body/cylinder/hammer/trigger retained.'},indent=2)+'\n')
