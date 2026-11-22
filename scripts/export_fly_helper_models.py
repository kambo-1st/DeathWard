"""Create isolated ally material variants of the owned animated insect meshes.

Read the flat source UV palette into vertex colors; remap warm body/bands to
mint (defense) or blue (attack). No image, source mesh, skin or animation edits.
The original GLB binary remains an exact prefix; only COLOR_0 is appended.
"""
from pathlib import Path
from PIL import Image
import hashlib, io, json, struct

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'assets/familiars/fly-helpers'
OUT.mkdir(parents=True, exist_ok=True)
records = []
for name, role, bright, dark in [
    ('bumblebee', 'defensive-bumblebee', (104, 224, 176), (35, 77, 69)),
    ('honeybee', 'blue-honeybee', (65, 158, 245), (30, 60, 103)),
]:
    source = ROOT / f'assets/animals/{name}.glb'
    original = source.read_bytes()
    size = struct.unpack_from('<I', original, 12)[0]
    data = json.loads(original[20:20 + size])
    binary = bytearray(original[28 + size:])
    prefix = bytes(binary)
    def accessor(index):
        a = data['accessors'][index]; v = data['bufferViews'][a['bufferView']]
        fmt = {5123: 'H', 5125: 'I', 5126: 'f'}[a['componentType']]
        width = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]
        stride = v.get('byteStride', struct.calcsize('<' + fmt * width))
        offset = v.get('byteOffset', 0) + a.get('byteOffset', 0)
        return [struct.unpack_from('<' + fmt * width, binary, offset + i * stride) for i in range(a['count'])]
    def palette(rgb):
        r, g, b = rgb[:3]
        if r > g * 1.15 and g > b * 1.2:
            return bright if r > 150 else dark
        # Pale wings distinguish allies while retaining dark eyes/body seams.
        return (140, 170, 183) if max(r, g, b) >= 25 else (22, 30, 38)
    vertices = 0
    for mesh in data['meshes']:
        for primitive in mesh['primitives']:
            material = data['materials'][primitive['material']]
            texture = data['textures'][material['pbrMetallicRoughness']['baseColorTexture']['index']]
            v = data['bufferViews'][data['images'][texture['source']]['bufferView']]
            image = Image.open(io.BytesIO(binary[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']])).convert('RGB')
            uv = accessor(primitive['attributes']['TEXCOORD_0'])
            indices = [i[0] for i in accessor(primitive['indices'])]
            colors = [[] for _ in uv]
            for k in range(0, len(indices), 3):
                triangle = indices[k:k + 3]
                u, w = [sum(uv[i][axis] for i in triangle) / 3 for axis in range(2)]
                rgb = image.getpixel((min(image.width - 1, max(0, int(u * image.width))), min(image.height - 1, max(0, int(w * image.height)))))
                color = palette(rgb)
                for i in triangle: colors[i].append(color)
            values = bytes(component for cs in colors for component in (*[round(sum(c[j] for c in cs) / len(cs)) if cs else 255 for j in range(3)], 255))
            while len(binary) % 4: binary.append(0)
            view = len(data['bufferViews']); data['bufferViews'].append(dict(buffer=0, byteOffset=len(binary), byteLength=len(values), target=34962))
            binary.extend(values)
            primitive['attributes']['COLOR_0'] = len(data['accessors'])
            data['accessors'].append(dict(bufferView=view, componentType=5121, count=len(uv), type='VEC4', normalized=True))
            vertices += len(uv)
    for material in data['materials']:
        material['name'] = role
        material['pbrMetallicRoughness'].pop('baseColorTexture')
        material['pbrMetallicRoughness']['baseColorFactor'] = [1, 1, 1, 1]
    assert binary[:len(prefix)] == prefix
    while len(binary) % 4: binary.append(0)
    data['buffers'][0]['byteLength'] = len(binary)
    encoded = json.dumps(data, separators=(',', ':')).encode()
    encoded += b' ' * (-len(encoded) % 4)
    result = struct.pack('<III', 0x46546c67, 2, 28 + len(encoded) + len(binary)) + struct.pack('<II', len(encoded), 0x4e4f534a) + encoded + struct.pack('<II', len(binary), 0x004e4942) + binary
    target = OUT / (role + '.glb'); target.write_bytes(result)
    records.append(dict(source=str(source.relative_to(ROOT)), source_sha256=hashlib.sha256(original).hexdigest(), file=target.name, sha256=hashlib.sha256(result).hexdigest(), source_binary_prefix_preserved=True, vertex_colors=vertices, joints=len(data['skins'][0]['joints']), clips=[a['name'] for a in data['animations']], band_rgb=bright, body_rgb=dark))
(OUT / 'manifest.json').write_text(json.dumps(dict(recipe='scripts/export_fly_helper_models.py', assets=records, adaptation='Isolated vertex-color material palette; original positions/normals/UV/indices/skin/animation bytes retained'), indent=2) + '\n')
print('Exported two isolated ally material variants; all source geometry/animation bytes preserved.')
