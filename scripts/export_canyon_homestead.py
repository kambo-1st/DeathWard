"""Bake the distant canyon settlement from the two existing Synty packs.

Run with Python, NumPy and Pillow. Use the same triangle swatches as the
crossing. Only positions and flat colours are needed in the sandstone batch.
"""
from io import BytesIO
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image

assets = Path(__file__).resolve().parents[1] / "assets"


class Pack:
    def __init__(self, path):
        data = (assets / path).read_bytes()
        length = struct.unpack_from("<I", data, 12)[0]
        self.doc = json.loads(data[20:20+length])
        self.blob = data[28+length:]
        self.images = {}
        self.meshes = {node["name"]: node["mesh"] for node in self.doc["nodes"]}

    def view(self, index):
        view = self.doc["bufferViews"][index]
        assert "byteStride" not in view
        start = view.get("byteOffset", 0)
        return self.blob[start:start + view["byteLength"]]

    def array(self, index, stride):
        a = self.doc["accessors"][index]
        dtype = {5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        return np.frombuffer(self.view(a["bufferView"]), dtype, a["count"] * stride,
                             a.get("byteOffset", 0)).reshape(-1, stride)

    def mesh(self, name, matrix):
        primitive, = self.doc["meshes"][self.meshes[name]]["primitives"]
        vertices = self.array(primitive["attributes"]["POSITION"], 3)
        faces = self.array(primitive["indices"], 1).reshape(-1, 3)
        mat = self.doc["materials"][primitive["material"]]["pbrMetallicRoughness"]
        factor = np.array(mat["baseColorFactor"][:3])
        if "baseColorTexture" in mat:
            tex = self.doc["textures"][mat["baseColorTexture"]["index"]]["source"]
            if tex not in self.images:
                png = self.view(self.doc["images"][tex]["bufferView"])
                self.images[tex] = np.asarray(Image.open(BytesIO(png)).convert("RGB"))
            image = self.images[tex]
            uv = self.array(primitive["attributes"]["TEXCOORD_0"], 2)[faces].mean(axis=1)
            x, y = ((uv % 1) * image.shape[1::-1]).astype(int).T
            colours = image[y, x] * factor
        else:
            # Solid shaded glass at this distance. Keep the window geometry.
            colours = np.tile(factor * 100, (len(faces), 1))
        points = vertices @ matrix[:3, :3].T + matrix[:3, 3]
        return points[faces], np.rint(colours).astype(int)


def building(ids, instances=None):
    # Undo the root's move and rotation, preserving windows and doors.
    # Part origins can be offset, so select the authored instances by index.
    matrices = {}
    for line in (assets / "frontier/town.scene").read_text().splitlines():
        if line.startswith("instance "):
            _, index, *values = line.split()
            if int(index) in ids:
                matrices.setdefault(int(index), []).append(np.array(values, float).reshape(4, 4))

    def part(index):
        return matrices[index][instances.get(index, 0) if instances else 0]

    root = part(ids[0])
    inverse = np.linalg.inv(root)
    for index in ids:
        yield frontier.mesh(f"part_{index:04}", inverse @ part(index))


frontier = Pack("frontier/town.glb")
western = Pack("western/western.glb")
models = {"cabin": building(range(199, 202)), "barn": building(range(318, 323))}
for prop in ("fence", "woodpile", "barrel", "water_tower", "cactus_a", "bush",
             "green_bush", "desert_grass", "desert_tree"):
    models[prop] = [western.mesh(prop, np.eye(4))]


def write_mesh(filename, models):
    lines = ["HOMESTEAD 1"]
    for name, parts in models.items():
        vertices, swatches = map(np.concatenate, zip(*parts))
        # Weld duplicate face corners to a common millimetre grid.
        points, indices = np.unique(np.rint(vertices.reshape(-1, 3) * 1000).astype(int),
                                    axis=0, return_inverse=True)
        faces = indices.reshape(-1, 3)
        lines.append(f"{name} {len(points)} {len(faces)}")
        lines.extend(f"{x} {y} {z}" for x, y, z in points)
        for (a, b, c), (r, g, blue) in zip(faces, swatches):
            lines.append(f"{a} {b} {c} {(r << 16) + (g << 8) + blue}")
        print(name, len(faces), "faces", points.min(axis=0), points.max(axis=0))

    (assets / "western" / filename).write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")


write_mesh("homestead.mesh", models)
# Existing Frontier quarry, mining and riparian prefabs in town.scene.
# The shed includes the glass from the same instance.
overlook = {"boards": [253], "headframe": [192], "shed": [59, 58],
            "timbers": [188], "crate": [42], "dead_tree": [176], "reeds": [7],
            "desert_tree_b": [113], "sapling": [126]}
# The third entrance has a matching cut rock surround. Keep both in the
# authored alignment so the boards never stand free of the terrain.
frame, (wall, swatches) = building([100, 195], instances={100: 2})
# The quarry is grey-brown in Frontier. Match the surrounding sandstone
# while preserving the original face variation and the timber colours.
sandstone = np.rint(swatches * [1.50, 1.13, .86]).clip(0, 255).astype(int)
pieces = {"portal": [frame, (wall, sandstone)]}
pieces.update({name: building(ids) for name, ids in overlook.items()})
write_mesh("overlook.mesh", pieces)
