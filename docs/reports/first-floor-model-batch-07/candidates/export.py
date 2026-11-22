"""Reproducible batch07 candidates; no production assets or mappings changed.

Selected component exports preserve complete connected original faces and UVs.
Animal candidates are static rest-pose figurines, not new gameplay actors.
"""
from pathlib import Path
import bpy,bmesh,json,hashlib,math,runpy
from mathutils import Matrix
root=Path(__file__).resolve().parents[4];report=Path(__file__).resolve().parent
out=Path('/tmp/deathward-model-batch-07');out.mkdir(exist_ok=True)
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
# Rebuild inspection inputs instead of depending on a pre-existing /tmp export.
runpy.run_path(str(report/'inspect-export.py'));runpy.run_path(str(report/'inspect-parts.py'))
parts=json.loads((report/'parts-inventory.json').read_text());originals=json.loads((report/'inspection-provenance.json').read_text());records=[]
def begin(path):
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath=str(path))
def export(name,objects,record):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 target=out/(name+'.glb');bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 records.append(dict(name=name,output=str(target),sha256=sha(target),**record))
def signature(mesh,indices):
 # Each polygon's material, positions and UVs, insensitive only to cyclic start.
 rows=[]
 for i in indices:
  p=mesh.polygons[i];corners=[]
  for li in p.loop_indices:
   v=mesh.vertices[mesh.loops[li].vertex_index].co
   uv=mesh.uv_layers.active.data[li].uv if mesh.uv_layers.active else (0,0)
   corners.append(tuple(round(float(x),7) for x in (*v,*uv)))
  cyclic=min(tuple(corners[n:]+corners[:n]) for n in range(len(corners)))
  rows.append((p.material_index,cyclic))
 return hashlib.sha256(repr(sorted(rows)).encode()).hexdigest()
def component(name,source,index,turn=0,write=True):
 path=Path('/tmp/deathward-model-batch-07-research')/(source+'.glb');begin(path)
 entry=next(x for x in parts if x['source']==source and x['component']==index);o=bpy.data.objects[entry['object']]
 expected=signature(o.data,entry['polygons']);bm=bmesh.new();bm.from_mesh(o.data);bm.faces.ensure_lookup_table();keep=set(entry['polygons'])
 bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.index not in keep],context='FACES')
 bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS');bm.to_mesh(o.data);bm.free();o.data.update()
 actual=signature(o.data,range(len(o.data.polygons)));assert expected==actual,(name,'geometry/UV/material changed')
 if turn:o.matrix_world=Matrix.Rotation(turn,4,'X')@o.matrix_world
 original=next(x for x in originals if x['name']==source)
 record=dict(kind='complete connected source component',source=original['source'],source_sha256=original['source_sha256'],prefab=original['prefab'],parts=original['parts'],component=index,original_polygons=entry['polygons'],retained_faces=len(o.data.polygons),geometry_uv_material_sha256=actual,preservation_verified=True,rotation_x=turn)
 if write:export(name,[o],record)
 return o,record
def hardware():
 # An explicit assembly of two intact owned components, not a source screw prefab.
 _,sr=component('hardware_shaft','machine',7,math.pi/2)
 records.pop() # intermediate input, not a thirteenth candidate
 head,hr=component('head','machine',18,math.pi/2,False)
 before=set(bpy.data.objects);bpy.ops.import_scene.gltf(filepath=str(out/'hardware_shaft.glb'))
 shaft=next(o for o in bpy.data.objects if o not in before and o.type=='MESH')
 def bounds(o):
  points=[o.matrix_world@v.co for v in o.data.vertices]
  return [min(v[i] for v in points) for i in range(3)],[max(v[i] for v in points) for i in range(3)]
 lo,hi=bounds(shaft);hl,hh=bounds(head)
 scale=1.4*max(hi[0]-lo[0],hi[1]-lo[1])/max(hh[0]-hl[0],hh[1]-hl[1])
 target=((lo[0]+hi[0])/2,(lo[1]+hi[1])/2,hi[2]-.01*(hi[2]-lo[2]))
 head.matrix_world=Matrix.Translation(target)@Matrix.Scale(scale,4)@Matrix.Translation((-(hl[0]+hh[0])/2,-(hl[1]+hh[1])/2,-hl[2]))@head.matrix_world
 export('engine_fitting',[shaft,head],dict(kind='assembly of complete original machine components',source=sr['source'],source_sha256=sr['source_sha256'],prefab=sr['prefab'],components=[sr,hr],adaptation='Original shaft and rivet head combined into a bolt-shaped hardware charm; no original screw prefab or threads claimed.',assembly_head_transform=[list(row) for row in head.matrix_world]))
def complete(name,pack,prefab):
 path=root/'assets'/pack/'town.glb';begin(path);data=json.loads((path.parent/'town.manifest.json').read_text());parent=next(p for p in data['placements'] if p['prefab']==prefab)
 original=[p for p in data['placements'] if p['prefab']==prefab and p['object'].split(':')[0]==parent['object'].split(':')[0]]
 matrix=lambda flat:Matrix([flat[i:i+4] for i in range(0,16,4)])
 base=matrix(parent['transform']).inverted();convert=Matrix.Rotation(math.pi/2,4,'X');objects=[]
 for part in original:
  o=bpy.data.objects[part['asset']];o.matrix_world=convert@base@matrix(part['transform'])@convert.inverted();objects.append(o)
 export(name,objects,dict(kind='complete original prefab',source=str(path.relative_to(root)),source_sha256=sha(path),prefab=prefab,parts=original))
def animal(name,asset):
 path=root/'assets/animals'/(asset+'.glb');begin(path)
 for o in bpy.data.objects:
  if o.type=='ARMATURE':o.data.pose_position='REST';o.animation_data_clear()
 bpy.context.view_layer.update();objects=[];faces=0
 for o in list(bpy.data.objects):
  if o.type!='MESH':continue
  faces+=len(o.data.polygons);deps=bpy.context.evaluated_depsgraph_get();mesh=bpy.data.meshes.new_from_object(o.evaluated_get(deps),depsgraph=deps)
  copied=bpy.data.objects.new('Static '+asset,mesh);bpy.context.collection.objects.link(copied);copied.matrix_world=o.matrix_world.copy();objects.append(copied)
 export(name,objects,dict(kind='complete static animal rest-pose derivative',source=str(path.relative_to(root)),source_sha256=sha(path),original_faces=faces,exported_faces=sum(len(o.data.polygons) for o in objects),adaptation='rest pose baked; original material/UV retained; no animation, skin or AI needed for figurine'))
component('onion_bulb','vegetables3',1)
component('red_bulb','vegetables5',1)
complete('ward_scroll','town','Prefabs/Props/SM_Prop_Map_02.prefab')
complete('ward_deck','town','Prefabs/Props/SM_Prop_Card_Pile_01.prefab')
hardware()
component('iron_collar','machine',4,math.pi/2)
component('stirrup','saddle',1)
complete('looped_cord','town','Prefabs/Props/SM_Prop_Rope_Hanging_01.prefab')
animal('rabbit_figurine','rabbit_white')
complete('soft_roll','town','Prefabs/Props/SM_Prop_Fur_Roll_01.prefab')
animal('crab_charm','crab')
complete('charm_token','town','Prefabs/Props/SM_Prop_Poker_Chip_02.prefab')
(report/'static-provenance.json').write_text(json.dumps(records,indent=2)+'\n')
print('PASS twelve source-derived candidates; six preserved components (two assembled) and two static rest-pose animals')
