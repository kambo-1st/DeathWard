"""Split the owned mounted-gun prefab at existing disconnected parts. Blender3.6.

No vertex positions, faces, UVs or materials are redesigned. The split supplies
a fixed carriage, traversing receiver/magazine and existing separate barrel.
"""
from pathlib import Path
import bpy,bmesh,json,math,hashlib
from mathutils import Matrix,Vector
root=Path(__file__).resolve().parents[1]
source=root/'assets/frontier/town.glb'
data=json.loads((root/'assets/frontier/town.manifest.json').read_text())
prefab='Prefabs/Weapons/SM_Wep_ChainGun_01.prefab'
parts=[p for p in data['placements'] if p['prefab']==prefab and p['object'].startswith('736007598:')]
anchor=next(p for p in parts if p['name']=='SM_Wep_ChainGun_01')
matrix=lambda flat:Matrix([flat[i:i+4] for i in range(0,16,4)])
base=matrix(anchor['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(source))
objects={}
for p in parts:
    obj=bpy.data.objects[p['asset']]
    obj.data.transform(convert@base@matrix(p['transform'])@convert.inverted())
    obj.matrix_world=Matrix.Identity(4);objects[p['name']]=obj
body=objects['SM_Wep_ChainGun_01'];mesh=body.data
# Weld only classification indices across UV seams. Export the untouched mesh.
parent=list(range(len(mesh.vertices)))
def find(i):
    while parent[i]!=i:parent[i]=parent[parent[i]];i=parent[i]
    return i
def union(a,b):parent[find(a)]=find(b)
points={}
for v in mesh.vertices:
    key=tuple(round(x,5) for x in v.co)
    if key in points:union(v.index,points[key])
    else:points[key]=v.index
for edge in mesh.edges:union(*edge.vertices)
groups={}
for v in mesh.vertices:groups.setdefault(find(v.index),[]).append(v.index)
upper=set();components=[]
for indices in groups.values():
    positions=[mesh.vertices[i].co for i in indices]
    lo=[min(p[a] for p in positions) for a in range(3)]
    hi=[max(p[a] for p in positions) for a in range(3)]
    # Z-up: upper mechanism sits above the carriage's original pivot cup.
    moving=lo[2]>.79 and max(abs(lo[0]),abs(hi[0]))<.4
    if moving:upper.update(indices)
    components.append({'vertices':len(indices),'min_z_up':lo,'max_z_up':hi,'receiver':moving})
assert len(components)==54 and 0<len(upper)<len(mesh.vertices)
out=root/'assets/enemies/mounted-gun';out.mkdir(parents=True,exist_ok=True)
records=[]
def split(name,selected):
    obj=body.copy();obj.data=body.data.copy();obj.name=name;bpy.context.scene.collection.objects.link(obj)
    bm=bmesh.new();bm.from_mesh(obj.data);bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm,geom=[v for v in bm.verts if (v.index in upper)!=selected],context='VERTS')
    bm.to_mesh(obj.data);bm.free();return obj
carriage=split('carriage',False);receiver=split('receiver',True)
assert len(carriage.data.polygons)+len(receiver.data.polygons)==len(mesh.polygons)
def export(name,selected):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in selected:obj.select_set(True);bpy.context.view_layer.objects.active=obj
    path=out/(name+'.glb')
    bpy.ops.export_scene.gltf(filepath=str(path),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
    records.append({'file':path.name,'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'vertices':sum(len(o.data.vertices) for o in selected),'polygons':sum(len(o.data.polygons) for o in selected)})
export('carriage',[carriage]);export('receiver',[receiver,objects['SM_Wep_ChainGun_Mag_01']]);export('barrel',[objects['SM_Wep_ChainGun_Barrel_01']])
barrel=objects['SM_Wep_ChainGun_Barrel_01']
positions=[convert.inverted()@v.co for v in barrel.data.vertices]
lo=[min(p[a] for p in positions) for a in range(3)];hi=[max(p[a] for p in positions) for a in range(3)]
(out/'manifest.json').write_text(json.dumps({'source':str(source.relative_to(root)),'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'prefab':prefab,'parts':parts,'components':components,'original_body_polygons':len(mesh.polygons),'split_body_polygons':len(carriage.data.polygons)+len(receiver.data.polygons),'geometry':'Exact whole-face partition of original body; original magazine/barrel; original UV/materials and local coordinates. No cut faces or invented geometry.','pivot_y_up':[0,.84,.375],'barrel_axis_y_up':[(lo[0]+hi[0])/2,(lo[1]+hi[1])/2,(lo[2]+hi[2])/2],'muzzle_y_up':[(lo[0]+hi[0])/2,(lo[1]+hi[1])/2,hi[2]],'outputs':records},indent=2)+'\n')
