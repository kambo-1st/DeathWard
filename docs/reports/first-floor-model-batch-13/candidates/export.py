"""Candidate-only complete owned fence post and the retained current lantern."""
from pathlib import Path
import bpy,json,hashlib,math
from mathutils import Matrix,Vector
ROOT=Path(__file__).resolve().parents[4];REPORT=Path(__file__).resolve().parent
OUT=Path('/tmp/deathward-model-batch-13');OUT.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
records=[]
def export(name,objects,source,**extra):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 path=OUT/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(path),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 records.append(dict(name=name,output=str(path),sha256=sha(path),source=str(source.relative_to(ROOT)),source_sha256=sha(source),faces=sum(len(o.data.polygons) for o in objects),**extra))
bpy.ops.wm.read_factory_settings(use_empty=True)
source=ROOT/'assets/town/town.glb';manifest=source.with_name('town.manifest.json');placements=json.loads(manifest.read_text())['placements'];prefab='Prefabs/Buildings/SM_Bld_FencePost_01.prefab'
bpy.ops.import_scene.gltf(filepath=str(source));parent=next(p for p in placements if p['prefab']==prefab);parts=[p for p in placements if p['prefab']==prefab and p['object'].split(':')[0]==parent['object'].split(':')[0]]
matrix=lambda a:Matrix([a[i:i+4] for i in range(0,16,4)])
base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X');objects=[]
for part in parts:
 original=bpy.data.objects[part['asset']];o=original.copy();o.data=original.data.copy();bpy.context.collection.objects.link(o)
 o.data.transform(convert@base@matrix(part['transform'])@convert.inverted());o.matrix_world=Matrix.Identity(4);objects.append(o)
points=[v.co for o in objects for v in o.data.vertices];lo=Vector([min(p[i] for p in points) for i in range(3)]);hi=Vector([max(p[i] for p in points) for i in range(3)])
scale=Vector((.30/(hi.x-lo.x),.30/(hi.y-lo.y),2.4/(hi.z-lo.z)))
fit=Matrix.Diagonal((*scale,1))@Matrix.Translation(Vector((-(lo.x+hi.x)/2,-(lo.y+hi.y)/2,-lo.z)))
for o in objects:o.data.transform(fit)
export('fence-post',objects,source,prefab=prefab,manifest_sha256=sha(manifest),parts=parts,adaptations=['Complete body, UVs and material retained; fitted to current .30 widest footprint and2.4 height'])
bpy.ops.wm.read_factory_settings(use_empty=True);source=ROOT/'assets/western/western.glb';bpy.ops.import_scene.gltf(filepath=str(source));o=bpy.data.objects['lantern'];o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
export('retained-lantern',[o],source,adaptations=['Existing production lantern mesh; context only, not a newly proposed replacement'])
(REPORT/'provenance.json').write_text(json.dumps(records,indent=2)+'\n')
print('PASS complete fence-post candidate and retained production lantern exported')
