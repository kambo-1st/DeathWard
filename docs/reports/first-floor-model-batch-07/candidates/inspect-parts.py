from pathlib import Path
import bpy,json
report=Path(__file__).resolve().parent
results=[]
for name in ['vegetables1','vegetables2','vegetables3','vegetables4','vegetables5','podium','machine','rail','washing','saddle']:
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath='/tmp/deathward-model-batch-07-research/'+name+'.glb')
 for o in bpy.data.objects:
  if o.type!='MESH':continue
  vertices=[o.matrix_world@v.co for v in o.data.vertices];parent=list(range(len(vertices)));at={}
  def find(v):
   while parent[v]!=v:parent[v]=parent[parent[v]];v=parent[v]
   return v
  def join(a,b):parent[find(a)]=find(b)
  for i,v in enumerate(vertices):
   key=tuple(round(x,5) for x in v)
   if key in at:join(i,at[key])
   else:at[key]=i
  for p in o.data.polygons:
   for v in p.vertices:join(p.vertices[0],v)
  groups={}
  for p in o.data.polygons:groups.setdefault(find(p.vertices[0]),[]).append(p.index)
  groups=sorted(groups.values(),key=lambda ids:(-len(ids),ids[0]))
  for i,ids in enumerate(groups):
   used={v for f in ids for v in o.data.polygons[f].vertices};points=[vertices[v] for v in used]
   results.append(dict(source=name,object=o.name,component=i,faces=len(ids),min=[round(min(v[j] for v in points),4) for j in range(3)],max=[round(max(v[j] for v in points),4) for j in range(3)],polygons=ids))
(report/'parts-inventory.json').write_text(json.dumps(results,indent=2)+'\n')
