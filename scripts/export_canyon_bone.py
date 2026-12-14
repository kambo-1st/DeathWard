"""Blender 4.5. Extract one connected Western bone with its original material."""
from pathlib import Path
import hashlib
import json
import math
import bpy
import bmesh
from mathutils import Matrix

root = Path(__file__).resolve().parents[1]
source = root / 'assets/western/western.glb'
target = root / 'assets/props/actor-models/bone.glb'
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
obj = bpy.data.objects['bones']
mesh = bmesh.new()
mesh.from_mesh(obj.data)
# Shared positions identify the same corner on the two sides of a UV seam.
# Start at the end furthest along glTF +Z (Blender -Y).
keep = {tuple(min(mesh.verts, key=lambda v: v.co.y).co)}
previous = 0
while len(keep) > previous:
    previous = len(keep)
    for edge in mesh.edges:
        if any(tuple(v.co) in keep for v in edge.verts):
            keep.update(tuple(v.co) for v in edge.verts)
assert len(keep) == 37
bmesh.ops.delete(mesh, geom=[v for v in mesh.verts if tuple(v.co) not in keep], context='VERTS')
a, b = max(((u.co, v.co) for u in mesh.verts for v in mesh.verts), key=lambda pair: (pair[0]-pair[1]).length)
axis = b-a
mesh.transform(Matrix.Rotation(-math.atan2(axis.y,axis.x), 4, 'Z'))
mesh.to_mesh(obj.data)
mesh.free()
obj.name = 'bone'
bpy.ops.object.select_all(action='DESELECT')
obj.select_set(True)
bpy.context.view_layer.objects.active = obj
bpy.ops.export_scene.gltf(filepath=str(target), export_format='GLB', use_selection=True,
                          export_animations=False, export_yup=True, export_materials='EXPORT')
digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
target.with_suffix('.manifest.json').write_text(json.dumps({
    'source': source.relative_to(root).as_posix(), 'source_sha256': digest(source),
    'source_node': 'bones', 'output': target.name, 'sha256': digest(target),
    'vertices': len(obj.data.vertices), 'triangles': len(obj.data.polygons),
}, indent=2)+'\n', encoding='utf8', newline='\n')
