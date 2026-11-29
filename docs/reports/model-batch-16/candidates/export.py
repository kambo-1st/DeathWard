"""Candidate-only surgeon, treatment furniture and medical cases."""
from pathlib import Path
import bpy, bmesh, hashlib, json, math
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[4]
REPORT = Path(__file__).resolve().parent
OUT = Path('/tmp/deathward-model-batch-16')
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

# Export intact furniture/containers. No flattening or deleted geometry.
for name, prefab_name, size in [
    ('counter-table', 'SM_Prop_Table_01', (2.4,.89,1.4)),
    ('counter-desk', 'SM_Prop_Desk_01', (2.4,.89,.85)),
    ('medical-case-01', 'SM_Prop_Suitcase_01', (.7,.45,.45)),
    ('medical-case-02', 'SM_Prop_Suitcase_02', (.7,.45,.45)),
    ('bottle', 'SM_Prop_Bottle_05', (.13,.23,.13)),
    ('cup', 'SM_Prop_Cup_01', (.18,.15,.18)),
]:
    reset()
    objects, source = prefab('frontier' if name == 'counter-table' else 'town', 'Prefabs/Props/'+prefab_name+'.prefab')
    source['source_faces'] = sum(len(o.data.polygons) for o in objects)
    lo, hi = bounds(objects)
    source['original_bounds_z_up']=[list(lo),list(hi)]
    if name == 'counter-table':
        transform(objects,Matrix.Rotation(math.pi/2,4,'Z'))
    fit(objects,*size)
    export(name,objects,source,['Complete owned prefab; original faces, UVs and materials retained',
        'Uniform fit within '+str(size)+' width/height/depth; grounded at zero',
        'Case medical crosses in the preview are explicitly authored role cues, not pack geometry',
        'Candidate only; integration and final table placement await selection'])
(REPORT/'provenance.json').write_text(json.dumps(records,indent=2)+'\n')

# Reuse the established converter without executing its production-writing main.
script=ROOT/'scripts/convert_enemy_characters.py'
ns={'__file__':str(script),'__name__':'candidate_export'}
exec(compile(script.read_text().rsplit('\nmain()',1)[0],str(script),'exec'),ns)
ns['OUT']=OUT
characters=[]
pack_root=Path('/mnt/c/Users/bohus/My project/Assets')
for name, pack, mesh, atlas in [
    ('surgeon-salesman', 'PolygonWesternFrontier', 'Character_Salesman_Male_01', 'PolygonWesternFrontier_Texture_01_A.png'),
    ('surgeon-businessman', 'PolygonWestern', 'Character_Business_Man_01', 'PolygonWestern_Texture_01_A.png'),
]:
    source=pack_root/pack/'Models/Characters.fbx'
    texture=pack_root/pack/'Textures'/atlas
    prefab_path=pack_root/pack/'Prefabs/Characters'/(mesh+'.prefab')
    record=ns['export'](name,mesh,source,texture)
    record.update(name=name,source=str(source),source_sha256=sha(source),texture=str(texture),texture_sha256=sha(texture),
        prefab=str(prefab_path),prefab_sha256=sha(prefab_path),
        animation_source='assets/bandit/bandit.glb',animation_sha256=sha(ROOT/'assets/bandit/bandit.glb'),
        output=str(OUT/(name+'.glb')),adaptations=['Complete owned civilian mesh and original prefab atlas; no dedicated doctor found',
        'Existing humanoid Idle/Walk rig; same named skin binding with normalized four-weight runtime influences',
        'Surgeon role is a proposed themed adaptation, pending choice and service presentation'])
    characters.append(record)
(REPORT/'characters.json').write_text(json.dumps(characters,indent=2)+'\n')
print('PASS six complete static meshes and two civilian characters; no production mapping changed')
