"""Candidate-only tutorial case, story evidence and hub mission board."""
from pathlib import Path
import bpy, bmesh, hashlib, json, math
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[4]
REPORT = Path(__file__).resolve().parent
OUT = Path('/tmp/deathward-model-batch-15')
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

# Full assemblies only. Orientation changes are explicit, with no removed faces.
for name, prefab_name, size, turn in [
    ('suitcase-01', 'SM_Prop_Suitcase_01', (1.4,.38,.9), 0),
    ('suitcase-02', 'SM_Prop_Suitcase_02', (1.4,.38,.9), 0),
    ('map', 'SM_Prop_Map_02', (1.08,.26,.72), 0),
    ('message-board', 'SM_Prop_MessageBoard', (1.5,2.075,.8), 0),
    ('evidence-revolver', 'SM_Wep_Revolver_01', (.76,.18,.48), 0),
]:
    reset()
    category='Weapons' if name=='evidence-revolver' else 'Props'
    objects, source = prefab('town', 'Prefabs/'+category+'/'+prefab_name+'.prefab')
    source['source_faces'] = sum(len(o.data.polygons) for o in objects)
    lo, hi = bounds(objects)
    source['original_bounds_z_up']=[list(lo),list(hi)]
    # Flat evidence must remain within the existing nonblocking ground display.
    if name in ('map','evidence-revolver'):
        dims=hi-lo
        thin=min(range(3),key=lambda i:dims[i])
        if thin==0: transform(objects,Matrix.Rotation(math.pi/2,4,'Y'))
        elif thin==1: transform(objects,Matrix.Rotation(math.pi/2,4,'X'))
        lo,hi=bounds(objects)
        if hi.y-lo.y > hi.x-lo.x: transform(objects,Matrix.Rotation(math.pi/2,4,'Z'))
    if name.startswith('suitcase'):
        # Lay the whole case on its broad side instead of scaling it flat.
        dims=hi-lo
        thin=min(range(3),key=lambda i:dims[i])
        if thin==0: transform(objects,Matrix.Rotation(math.pi/2,4,'Y'))
        elif thin==1: transform(objects,Matrix.Rotation(math.pi/2,4,'X'))
        lo,hi=bounds(objects)
        if hi.y-lo.y > hi.x-lo.x: transform(objects,Matrix.Rotation(math.pi/2,4,'Z'))
    fit(objects,*size)
    export(name,objects,source,['Complete owned prefab; original faces, UVs and materials retained',
        'Uniform fit within '+str(size)+' width/height/depth; laid flat for ground displays where needed',
        'Candidate only; shared presentation, collision and interaction integration await choice'])
(REPORT/'provenance.json').write_text(json.dumps(records,indent=2)+'\n')
print('PASS five candidate meshes exported; no production mapping changed')
