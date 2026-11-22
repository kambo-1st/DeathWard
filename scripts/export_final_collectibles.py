"""Blender recipe for the six selected A models, with small item identity cues.

Rebuilds exact owned bases through the retained candidate extraction recipe;
all source pack files stay untouched. No item mechanics or colliders are baked.
"""
from pathlib import Path
import bpy, json, math, hashlib, runpy
from mathutils import Matrix, Vector

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'assets/pickups/collectible-models'
REPORT=ROOT/'docs/reports/first-floor-model-batch-07/candidates'
runpy.run_path(str(REPORT/'export.py'))
sources={r['name']:r for r in json.loads((REPORT/'static-provenance.json').read_text())}
outputs=[]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
def bounds(objects):
 points=[o.matrix_world@v.co for o in objects for v in o.data.vertices]
 return Vector([min(p[i] for p in points) for i in range(3)]),Vector([max(p[i] for p in points) for i in range(3)])
def begin(name,height,span):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.gltf(filepath=sources[name]['output'])
 objects=[o for o in bpy.data.objects if o.type=='MESH']
 for o in objects:
  o.data.transform(o.matrix_world);o.matrix_world=Matrix.Identity(4)
 lo,hi=bounds(objects);scale=min(height/(hi.z-lo.z),span/max(hi.x-lo.x,hi.y-lo.y))
 for o in objects:o.data.transform(Matrix.Scale(scale,4)@Matrix.Translation(-(lo+hi)/2))
 return objects,*bounds(objects)
def material(name,rgb):
 m=bpy.data.materials.new(name);m.diffuse_color=(*rgb,1);m.use_nodes=True
 m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(*rgb,1)
 m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.75
 return m
def cube(objects,name,at,size,mat):
 bpy.ops.mesh.primitive_cube_add(size=1,location=at);o=bpy.context.object;o.name=name;o.scale=size
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(mat);objects.append(o)
def shape(objects,name,vertices,faces,mat):
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(vertices,[],faces);mesh.update();mesh.materials.append(mat)
 o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o);objects.append(o)
def badge(objects,name,points,y,mat):
 n=len(points);vertices=[(x,y+layer*.006,z) for layer in [-1,1] for x,z in points]
 faces=[tuple(reversed(range(n))),tuple(range(n,2*n))]+[(i,(i+1)%n,(i+1)%n+n,i+n) for i in range(n)]
 shape(objects,name,vertices,faces,mat)
def export(name,base,objects,notes):
 bpy.ops.object.select_all(action='DESELECT')
 for o in objects:o.select_set(True)
 target=OUT/(name+'.glb')
 bpy.ops.export_scene.gltf(filepath=str(target),export_format='GLB',use_selection=True,export_animations=False,export_yup=True)
 lo,hi=bounds(objects)
 outputs.append(dict(file=target.name,sha256=sha(target),source=sources[base],min_z_up=list(lo),max_z_up=list(hi),polygons=sum(len(o.data.polygons) for o in objects),adaptations=notes))

# Original produce body with a short neck and connected low-poly leaves.
objects,lo,hi=begin('onion_bulb',.62,.72)
leaf=material('Onion leaves',(.23,.38,.08));neck=material('Onion neck',(.62,.50,.27))
cream=material('Onion tear',(.93,.82,.57))
bpy.ops.mesh.primitive_cone_add(vertices=7,radius1=.13,radius2=.055,depth=.21,location=(0,0,hi.z+.065))
o=bpy.context.object;o.name='Bulb neck';bpy.ops.object.transform_apply(location=True,rotation=True,scale=True);o.data.materials.append(neck);objects.append(o)
for dx,dy in [(.20,.025),(-.13,-.06)]:
 shape(objects,'Bulb leaf',[(-.035,0,hi.z+.13),(.035,0,hi.z+.13),(dx,dy,hi.z+.36),(dx*.6,dy-.035,hi.z+.23)],[(0,1,2),(0,2,3),(2,1,0),(3,2,0)],leaf)
for side in [-1,1]:
 badge(objects,'Tear identity',[(0,.16),(.09,.015),(.07,-.065),(0,-.10),(-.07,-.065),(-.09,.015)],(hi.y if side>0 else lo.y)+side*.008,cream)
export('sad-onion-bulb','onion_bulb',objects,['Complete original vegetable component uniformly fitted','Authored connected neck/leaves and small two-sided cream tear'])

# Original rolled map with an ink ward drawn on its open parchment surface.
objects,lo,hi=begin('ward_scroll',.35,.98)
ink=material('Ward ink',(.075,.085,.16));gold=material('Ward seal',(.66,.38,.10))
# Use downward ray tests against the original map so the seal rests on paper.
def surface(x,y):
 best=None
 for o in objects:
  hit,p,normal,idx=o.ray_cast(Vector((x,y,hi.z+1)),Vector((0,0,-1)))
  if hit and (best is None or p.z>best):best=p.z
 return best
z=surface(0,0)
assert z is not None,'center must be original parchment'
points=[(-.14,.13),(.14,.13),(.13,-.02),(0,-.18),(-.13,-.02)]
shape(objects,'Ward shield',[(x,y,z+.004) for x,y in points],[tuple(range(5)),tuple(reversed(range(5)))],ink)
cube(objects,'Ward seal',(0,-.005,z+.012),(.065,.12,.012),gold)
export('shadow-ward-scroll','ward_scroll',objects,['Complete original map prefab fitted','Small shield/seal on actual parchment surface; existing Book protection effect'])

objects,lo,hi=begin('engine_fitting',.85,.66)
ink=material('Bolt head slot',(.055,.065,.07))
cube(objects,'Bolt head slot',(0,0,hi.z+.004),((hi.x-lo.x)*.53,.028,.012),ink)
export('screw-hardware-bolt','engine_fitting',objects,['Complete original machine shaft and rivet-head assembly uniformly fitted','Small authored slot on head; no mechanical or collision changes'])

objects,lo,hi=begin('stirrup',.76,.78)
export('hanger-stirrup','stirrup',objects,['Complete original saddle stirrup, uniformly fitted; no new geometry'])

objects,lo,hi=begin('rabbit_figurine',.88,.86)
export('squeezy-rabbit','rabbit_figurine',objects,['Complete original static rabbit rest pose, uniformly fitted; original materials and shape retained','No animation or animal AI; existing Squeezy effects unchanged'])

objects,lo,hi=begin('crab_charm',.5,.8)
export('cancer-crab','crab_charm',objects,['Complete original static crab rest pose fitted as a trinket; no animation or animal AI'])

(OUT/'final-collectibles.manifest.json').write_text(json.dumps(dict(recipe='scripts/export_final_collectibles.py',selection=[f'{i}A' for i in range(1,7)],outputs=outputs),indent=2)+'\n')
print('PASS six selected final collectible models exported; original assets unchanged')
