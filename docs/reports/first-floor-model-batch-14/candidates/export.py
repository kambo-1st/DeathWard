"""Candidate-only cup, original Miner01 hat, and low owned timber remnants."""
from pathlib import Path
import bpy, bmesh, hashlib, json, math
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[4]
REPORT = Path(__file__).resolve().parent
OUT = Path('/tmp/deathward-model-batch-14')
OUT.mkdir(exist_ok=True)
records = []
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
matrix = lambda values: Matrix([values[i:i+4] for i in range(0, 16, 4)])

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def prefab(pack, name):
    source = ROOT/'assets'/pack/'town.glb'
    manifest = source.with_name('town.manifest.json')
    placements = json.loads(manifest.read_text())['placements']
    bpy.ops.import_scene.gltf(filepath=str(source))
    parent = next(p for p in placements if p['prefab'] == name)
    parts = [p for p in placements if p['prefab'] == name and p['object'].split(':')[0] == parent['object'].split(':')[0]]
    base = matrix(parent['transform']).inverted()
    convert = Matrix.Rotation(math.pi/2, 4, 'X')
    objects = []
    for part in parts:
        original = bpy.data.objects[part['asset']]
        obj = original.copy(); obj.data = original.data.copy()
        bpy.context.collection.objects.link(obj)
        obj.data.transform(convert@base@matrix(part['transform'])@convert.inverted())
        obj.matrix_world = Matrix.Identity(4)
        objects.append(obj)
    return objects, dict(source=str(source.relative_to(ROOT)), source_sha256=sha(source),
                        manifest_sha256=sha(manifest), prefab=name, parts=parts)

def bounds(objects):
    points = [o.matrix_world@v.co for o in objects for v in o.data.vertices]
    return Vector([min(p[i] for p in points) for i in range(3)]), Vector([max(p[i] for p in points) for i in range(3)])

def transform(objects, m):
    for o in objects:
        o.data.transform(m@o.matrix_world); o.matrix_world = Matrix.Identity(4)

def fit(objects, width, height, depth):
    lo, hi = bounds(objects)
    scale = min(width/(hi.x-lo.x), depth/(hi.y-lo.y), height/(hi.z-lo.z))
    transform(objects, Matrix.Scale(scale, 4)@Matrix.Translation(Vector((-(lo.x+hi.x)/2, -(lo.y+hi.y)/2, -lo.z))))

def export(name, objects, provenance, adaptations):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects: o.select_set(True)
    path = OUT/(name+'.glb')
    bpy.ops.export_scene.gltf(filepath=str(path), export_format='GLB', use_selection=True,
        export_animations=False, export_skins=False, export_yup=True)
    lo, hi = bounds(objects)
    records.append(dict(name=name, output=str(path), sha256=sha(path), **provenance,
        faces=sum(len(o.data.polygons) for o in objects), min_z_up=list(lo), max_z_up=list(hi), adaptations=adaptations))

def components(obj):
    # Weld only for connectivity classification; original vertices/UV seams stay intact.
    keys = [tuple(round(float(c), 5) for c in v.co) for v in obj.data.vertices]
    adjacency = {}
    for face in obj.data.polygons:
        members = [keys[i] for i in face.vertices]
        for key in members: adjacency.setdefault(key, set()).update(members)
    seen, groups = set(), []
    for key in adjacency:
        if key in seen: continue
        queue, group = [key], set([key]); seen.add(key)
        while queue:
            for child in adjacency[queue.pop()]:
                if child not in seen: seen.add(child); group.add(child); queue.append(child)
        groups.append(group)
    return keys, groups

reset()
objects, source = prefab('town', 'Prefabs/Props/SM_Prop_Cup_01.prefab')
source['source_faces'] = sum(len(o.data.polygons) for o in objects)
fit(objects, .28, .165, .28)
export('cup', objects, source, ['Complete owned cup with UV/material retained; uniform fit within current cup envelope',
                              'Preview applies an explicit opaque tin tint instead of the source glass material',
                              'Final hand-joint placement, fade and timing remain integration work'])

reset()
source = ROOT/'assets/props/pickup-models/coin-1.glb'
bpy.ops.import_scene.gltf(filepath=str(source))
objects = [o for o in bpy.context.scene.objects if o.type == 'MESH']
fit(objects, .13, .13, .13)
export('cue-token', objects, dict(source=str(source.relative_to(ROOT)), source_sha256=sha(source)),
       ['Existing accepted owned pickup token, uniformly reduced for the existing brief cue; no pickup actor'])

reset()
source = ROOT/'assets/npcs/coin-beggar/miner_01.glb'
bpy.ops.import_scene.gltf(filepath=str(source))
obj = next(o for o in bpy.context.scene.objects if o.type == 'MESH')
world = obj.matrix_world.copy(); obj.parent = None; obj.modifiers.clear()
obj.data.transform(world); obj.matrix_world = Matrix.Identity(4)
keys, groups = components(obj)
hat = max(groups, key=lambda group: max(p[2] for p in group))
assert len(hat) == 97, 'Reinspect changed miner source before selecting the hat component'
source_faces = sum(all(keys[i] in hat for i in face.vertices) for face in obj.data.polygons)
bm = bmesh.new(); bm.from_mesh(obj.data); bm.verts.ensure_lookup_table()
bmesh.ops.delete(bm, geom=[v for v in bm.verts if keys[v.index] not in hat], context='VERTS')
bm.to_mesh(obj.data); bm.free()
assert len(obj.data.polygons) == source_faces
obj.vertex_groups.clear()
fit([obj], .76, .25, .76)
export('miner-hat', [obj], dict(source=str(source.relative_to(ROOT)), source_sha256=sha(source),
    selected_component_vertices=97, selected_component_faces=source_faces),
    ['Complete disconnected hat component from the accepted Miner01; original UV/material retained',
     'Static remnant only; uniformly fitted inside current .76 by .76 by .25 envelope'])

reset()
objects, source = prefab('frontier', 'Prefabs/Props/SM_Prop_Quarry_Planks_03.prefab')
source['source_faces'] = sum(len(o.data.polygons) for o in objects)
# Preserve the full pack assembly. Deliberate low fitting prevents an intact-cover silhouette.
lo, hi = bounds(objects)
scale = Vector((3.0/(hi.x-lo.x), .90/(hi.y-lo.y), .12/(hi.z-lo.z)))
transform(objects, Matrix.Diagonal((*scale, 1))@Matrix.Translation(Vector((-(lo.x+hi.x)/2, -(lo.y+hi.y)/2, -lo.z))))
export('shop-debris', objects, source,
       ['Complete owned plank assembly with UV/material retained',
        'Explicit nonuniform low fit to the current 3.0 by .90 by .12 remnant envelope; no new collision'])

(REPORT/'provenance.json').write_text(json.dumps(records, indent=2)+'\n')
print('PASS four preview-only meshes exported; no runtime asset or mapping changed')
