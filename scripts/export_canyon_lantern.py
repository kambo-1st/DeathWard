"""Copy a Western lantern or Town prefab, retaining the original GLB mesh and atlas."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

root = Path(__file__).resolve().parents[1]
town_prefabs = {
    'wheel': 'Prefabs/Props/SM_Prop_CartWheel_01.prefab',
    'barrel-cactus': 'Prefabs/Environments/SM_Env_Cactus_09.prefab',
    'flower-cactus': 'Prefabs/Environments/SM_Env_Cactus_08.prefab',
    'rifle': 'Prefabs/Weapons/SM_Wep_Rifle_01.prefab',
}
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('part', nargs='?', choices=['lantern', *town_prefabs], default='lantern')
args = parser.parse_args()
target = root / 'assets/props/actor-models' / (args.part + '.glb')
if args.part in town_prefabs:
    src = root / 'assets/town/town.glb'
    manifest = json.loads(src.with_suffix('.manifest.json').read_text())
    prefab = town_prefabs[args.part]
    placements = [p for p in manifest['placements'] if p.get('prefab') == prefab]
    name, = {p['asset'] for p in placements if args.part != 'rifle' or p['name'] == Path(prefab).stem}
    count = 1
else:
    src = root / 'assets/western/western.glb'
    name, count = 'lantern', 2
original = src.read_bytes()
magic, version, length, size, kind = struct.unpack_from('<4sIII4s', original)
assert (magic, version, length, kind) == (b'glTF', 2, len(original), b'JSON')
doc = json.loads(original[20:20+size])
data = original[28+size:]
node, = [item for item in doc['nodes'] if item['name'] == name]
assert set(node) == {'name', 'mesh'}
mesh = doc['meshes'][node['mesh']]
node['mesh'] = 0
assert [p['material'] for p in mesh['primitives']] == list(range(count))
materials = doc['materials'][:count]
textures = doc['textures'][:count]
assert [m['pbrMetallicRoughness']['baseColorTexture']['index'] for m in materials] == list(range(count))
assert all(t == {'sampler': 0, 'source': 0} for t in textures)
binary = bytearray()
views = []
accessors = []


def copy_view(index):
    source = doc['bufferViews'][index]
    assert source['buffer'] == 0
    start = source.get('byteOffset', 0)
    views.append(dict(source, byteOffset=len(binary)))
    binary.extend(data[start:start+source['byteLength']])
    binary.extend(bytes(-len(binary) % 4))
    return len(views)-1


def copy_accessor(index):
    source = doc['accessors'][index]
    assert 'sparse' not in source
    accessors.append(dict(source, bufferView=copy_view(source['bufferView'])))
    return len(accessors)-1


offsets = {}
if args.part == 'rifle':
    # All five pieces share the receiver's orthonormal basis. Bake their
    # relative translations, without carrying the Town instance's rotation.
    receiver, = [p['transform'] for p in placements if p['asset'] == name]
    assert len(placements) == 5
    for placement in placements:
        if placement['asset'] == name:
            continue
        m = placement['transform']
        assert all(m[i] == receiver[i] for i in range(12) if i % 4 != 3)
        delta = [sum(receiver[i+j] * (m[i+3] - receiver[i+3]) for i in (0, 4, 8)) for j in range(3)]
        child, = [n for n in doc['nodes'] if n['name'] == placement['asset']]
        part, = doc['meshes'][child['mesh']]['primitives']
        assert part['material'] == 0
        offsets[part['attributes']['POSITION']] = delta
        mesh['primitives'].append(part)

for part in mesh['primitives']:
    delta = offsets.get(part['attributes']['POSITION'])
    part['indices'] = copy_accessor(part['indices'])
    part['attributes'] = {key: copy_accessor(value) for key, value in part['attributes'].items()}
    if delta is not None:
        positions = accessors[part['attributes']['POSITION']]
        view = views[positions['bufferView']]
        assert positions['componentType'] == 5126 and positions['type'] == 'VEC3'
        assert not positions.get('byteOffset') and view['byteLength'] == positions['count'] * 12
        for i in range(positions['count']):
            start = view['byteOffset'] + 12 * i
            point = struct.unpack_from('<3f', binary, start)
            struct.pack_into('<3f', binary, start, *(a+b for a, b in zip(point, delta)))
        for key in ('min', 'max'):
            positions[key] = [a+b for a, b in zip(positions[key], delta)]
image = doc['images'][0]
image['bufferView'] = copy_view(image['bufferView'])
export = dict(asset={'version': '2.0'}, scene=0, scenes=[{'nodes': [0]}], nodes=[node],
              meshes=[mesh], materials=materials, textures=textures, samplers=doc['samplers'][:1],
              images=[image], accessors=accessors, bufferViews=views, buffers=[{'byteLength': len(binary)}])
description = json.dumps(export, separators=(',', ':')).encode()
description += b' ' * (-len(description) % 4)
header = struct.pack('<4sIII4s', b'glTF', 2, 28+len(description)+len(binary), len(description), b'JSON')
target.write_bytes(header + description + struct.pack('<I4s', len(binary), b'BIN\0') + binary)
report = dict(source=str(src.relative_to(root)), source_sha256=hashlib.sha256(original).hexdigest(),
              node=node['name'], output=target.name, sha256=hashlib.sha256(target.read_bytes()).hexdigest(),
              triangles=sum(accessors[p['indices']]['count']//3 for p in mesh['primitives']))
if args.part in town_prefabs:
    report['prefab'] = prefab
if args.part == 'rifle':
    report['parts'] = {p['name']: p['asset'] for p in placements}
target.with_suffix('.manifest.json').write_text(json.dumps(report, indent=2)+'\n')
