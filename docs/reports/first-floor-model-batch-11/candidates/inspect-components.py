from pathlib import Path
import bpy,json
from mathutils import Vector
out=[]
for name in ['pike-fence-01','quarry-planks-02','quarry-planks-03','iron-panel']:
 bpy.ops.wm.read_factory_settings(use_empty=True);bpy.ops.import_scene.gltf(filepath='/tmp/deathward-model-batch-11-research/'+name+'.glb')
 for o in [o for o in bpy.context.scene.objects if o.type=='MESH']:
  # Weld positions only for the connectivity audit; keep source vertices intact.
  roots=list(range(len(o.data.vertices)));keys={}
  def find(x):
   while roots[x]!=x:roots[x]=roots[roots[x]];x=roots[x]
   return x
  def join(a,b):roots[find(a)]=find(b)
  for v in o.data.vertices:
   k=tuple(round(x,5) for x in v.co)
   if k in keys:join(v.index,keys[k])
   else:keys[k]=v.index
  for f in o.data.polygons:
   for v in f.vertices[1:]:join(f.vertices[0],v)
  groups={}
  for f in o.data.polygons:groups.setdefault(find(f.vertices[0]),[]).append(f.index)
  for n,faces in enumerate(sorted(groups.values(),key=lambda fs:min(fs))):
   ids=sorted({v for i in faces for v in o.data.polygons[i].vertices});ps=[o.matrix_world@o.data.vertices[v].co for v in ids]
   lo=[min(v[i] for v in ps) for i in range(3)];hi=[max(v[i] for v in ps) for i in range(3)]
   out.append(dict(name=name,object=o.name,component=n,faces=faces,vertices=len(ids),min=lo,max=hi,size=[hi[i]-lo[i] for i in range(3)]))
p=Path(__file__).resolve().parent/'component-inspection.json';p.write_text(json.dumps(out,indent=2)+'\n')
for r in out:print(r['name'],r['object'],r['component'],len(r['faces']),[round(x,3) for x in r['size']])
