"""Run from the repo root. Measure the mesh independently of the model loader."""
from hashlib import sha256
import json
from pathlib import Path
import re
import struct

mesh = Path("assets/enemies/quarry/cart.glb")
blob = mesh.read_bytes()
print(mesh, sha256(blob).hexdigest())
end = 20 + int.from_bytes(blob[12:16], "little")
data = json.loads(blob[20:end])
assert all(not {"rotation", "matrix", "scale", "translation"}.intersection(node)
           for node in data["nodes"])
points = []
for m in data["meshes"]:
    for part in m["primitives"]:
        a = data["accessors"][part["attributes"]["POSITION"]]
        assert a["type"] == "VEC3" and a["componentType"] == 5126
        v = data["bufferViews"][a["bufferView"]]
        start = end + 8 + v.get("byteOffset", 0) + a.get("byteOffset", 0)
        points.extend(struct.unpack_from("<fff", blob, start + i * v.get("byteStride", 12))
                      for i in range(a["count"]))

code = Path("src/render/CanyonEnemyProps.hpp").read_text()
rail, tread = map(float, re.search(
    r"passengerScale\(\)\s*\{[^}]*return ([\d.]+)f/([\d.]+)f", code).groups())
scale = rail / tread
assert rail == 0.55
bottom = min(p[1] for p in points)
for front in (-1, 1):
    for side in (-1, 1):
        band = [(x, z) for x, y, z in points
                if x * side > 0 and z * front > 0 and y <= bottom + 1e-5]
        start, stop = min(x for x, _ in band), max(x for x, _ in band)
        centre = (start + stop) * 0.5
        axle = (min(z for _, z in band) + max(z for _, z in band)) * 0.5
        error = abs(centre * scale - side * rail)
        print(f"axle {axle:.6f}  tread {start:.6f} to {stop:.6f}  "
              f"centre after scaling {centre * scale:.7f}  error {error:.8f}")
        assert start < centre < stop and error < 1e-5
print("PASS all four straight-track contacts")
