"""Selected batch08 owned prefabs and nonblocking debris; run with Blender.

Original intact faces/materials/UVs are retained. Debris is cut from copies of
those faces and arranged as separate low fragments, never a second solid prop.
"""
from pathlib import Path
import bpy, bmesh, hashlib, json, math
from mathutils import Matrix, Vector

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'assets/props/breakable-models'
OUT.mkdir(parents=True, exist_ok=True)
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
records = []
choices = [
    ('clay-pot', 'frontier', 'Prefabs/Props/SM_Prop_PlantPot_02.prefab'),
    ('tnt-box', 'frontier', 'Prefabs/Props/SM_Prop_Tnt_Box.prefab'),
    ('powder-barrel', 'frontier', 'Prefabs/Props/SM_Prop_Tnt_Barrel_01.prefab'),
]

def bounds(objects):
    points = [o.matrix_world @ v.co for o in objects for v in o.data.vertices]
    return (Vector([min(v[i] for v in points) for i in range(3)]),
            Vector([max(v[i] for v in points) for i in range(3)]))

def export(name, objects):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objects:
        o.select_set(True)
    path = OUT / (name + '.glb')
    bpy.ops.export_scene.gltf(filepath=str(path), export_format='GLB',
                              use_selection=True, export_animations=False, export_yup=True)
    lo, hi = bounds(objects)
    return dict(file=path.name, sha256=sha(path), min_z_up=list(lo), max_z_up=list(hi),
                faces=sum(len(o.data.polygons) for o in objects))

for name, pack, prefab in choices:
    source = ROOT / 'assets' / pack / 'town.glb'
    manifest = source.with_name('town.manifest.json')
    placements = json.loads(manifest.read_text())['placements']
    parent = next(p for p in placements if p['prefab'] == prefab)
    parts = [p for p in placements if p['prefab'] == prefab and
             p['object'].split(':')[0] == parent['object'].split(':')[0]]
    matrix = lambda a: Matrix([a[i:i+4] for i in range(0, 16, 4)])
    base = matrix(parent['transform']).inverted()
    convert = Matrix.Rotation(math.pi/2, 4, 'X')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(source))
    objects = []
    for part in parts:
        o = bpy.data.objects[part['asset']]
        o.data = o.data.copy()
        o.data.transform(convert @ base @ matrix(part['transform']) @ convert.inverted())
        o.matrix_world = Matrix.Identity(4)
        objects.append(o)
    lo, hi = bounds(objects)
    # Uniform normalization keeps the complete intact prefab proportions.
    normalize = Matrix.Scale(1/max(hi-lo), 4) @ Matrix.Translation(
        Vector((-(lo.x+hi.x)/2, -(lo.y+hi.y)/2, -lo.z)))
    for o in objects:
        o.data.transform(normalize)
    intact = export(name, objects)

    fragments = []
    for index, (sx, sy) in enumerate([(-1, -1), (1, -1), (-1, 1), (1, 1)]):
        for original in objects:
            o = original.copy()
            o.data = original.data.copy()
            bpy.context.collection.objects.link(o)
            o.name = name + '-fragment-' + str(index)
            bm = bmesh.new()
            bm.from_mesh(o.data)
            for normal in [(sx, 0, 0), (0, sy, 0)]:
                bmesh.ops.bisect_plane(bm, geom=list(bm.verts)+list(bm.edges)+list(bm.faces),
                                      dist=1e-6, plane_co=(0, 0, 0), plane_no=normal,
                                      clear_inner=True, clear_outer=False)
            bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
            bm.to_mesh(o.data)
            bm.free()
            if not o.data.polygons:
                bpy.data.objects.remove(o, do_unlink=True)
                continue
            lo, hi = bounds([o])
            o.data.transform(Matrix.Rotation(index*.87+.3, 4, 'Z') @
                             Matrix.Rotation(math.pi/2+(index%2)*.22, 4, 'X') @
                             Matrix.Scale(.36, 4) @ Matrix.Translation(-(lo+hi)/2))
            lo, hi = bounds([o])
            o.data.transform(Matrix.Translation((sx*.27-(lo.x+hi.x)/2,
                                                  sy*.25-(lo.y+hi.y)/2, .012-lo.z)))
            fragments.append(o)
    lo, hi = bounds(fragments)
    flatten = Matrix.Diagonal((1, 1, .10/max(.001, hi.z), 1))
    for o in fragments:
        o.data.transform(flatten)
    broken = export(name+'-broken', fragments)
    records.append(dict(name=name, source=str(source.relative_to(ROOT)), source_sha256=sha(source),
                        manifest_sha256=sha(manifest), prefab=prefab, parts=parts,
                        intact=intact, broken=broken))

(OUT/'manifest.json').write_text(json.dumps(dict(recipe='scripts/export_breakable_models.py',
    selected=['1A', '2A', '3A'], models=records,
    adaptations=['Uniform intact normalization; runtime fits the existing collision bounds',
                 'Four separated low debris sections cut from original mesh copies',
                 'Damage, fuse, collision and rewards remain Simulation-owned']), indent=2)+'\n')
