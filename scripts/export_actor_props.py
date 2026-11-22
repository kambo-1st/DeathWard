"""Extract selected unchanged owned scenery meshes for actor presentation. Blender3.6."""
from pathlib import Path
import bpy,json,hashlib
root=Path(__file__).resolve().parents[1];source=root/'assets/western/western.glb';out=root/'assets/props/actor-models';out.mkdir(parents=True,exist_ok=True)
records=[]
for name in ['crate']:
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.gltf(filepath=str(source))
 obj=bpy.data.objects[name]
 bpy.ops.object.select_all(action='DESELECT');obj.select_set(True);bpy.context.view_layer.objects.active=obj
 target=out/(name+'.glb')
 bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True,export_texcoords=True,export_normals=True,export_materials='EXPORT')
 records.append({'source_node':name,'output':target.name,'sha256':hashlib.sha256(target.read_bytes()).hexdigest(),'vertices':len(obj.data.vertices),'polygons':len(obj.data.polygons)})
(out/'crate.manifest.json').write_text(json.dumps({'source':'assets/western/western.glb','source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'meshes':records},indent=2)+'\n')
