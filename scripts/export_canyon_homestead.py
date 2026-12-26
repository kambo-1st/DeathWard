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


# Roofless false front. Build from the original modular Town parts. Keep
# the window and door frames empty, then salvage rails to board them up.
town = Pack("town/town.glb")


def piece(index, offset=(0, 0, 0), yaw=0, lean=0, selection=slice(None)):
    t, c = town.mesh(f"part_{index:04}", np.eye(4))
    t = t[selection]
    a, b = np.cos(yaw), np.sin(yaw)
    s, h = np.sin(lean), np.cos(lean)
    rot = np.array([[a, 0, b], [0, 1, 0], [-b, 0, a]]) @ np.array([[h, -s, 0], [s, h, 0], [0, 0, 1]])
    return t @ rot.T + offset, c[selection]


def ruin(index, plane):
    # Clip each affected triangle to a half-space, retaining face winding
    # and atlas colour. The two sides break off at different lengths.
    triangles, colours = piece(index)
    out, swatches = [], []
    for tri, tint in zip(triangles, colours):
        poly = []
        for a, b in zip(tri, np.roll(tri, -1, axis=0)):
            da, db = plane(*a), plane(*b)
            if da >= 0:
                poly.append(a)
            if (da >= 0) != (db >= 0):
                poly.append(a + da / (da - db) * (b - a))
        for j in range(2, len(poly)):
            out.append((poly[0], poly[j-1], poly[j]))
            swatches.append(tint)
    return np.array(out), np.array(swatches)


def storefront():
    yield piece(48)  # Open window frames and door jambs.
    yield piece(15)  # Stepped false front.
    yield ruin(49, lambda x, y, z: 2.45 + z - .48*y - .19*x)
    deck, colours = piece(357)
    deck[:, :, 1] = np.where(deck[:, :, 1] < -.5, -.72, deck[:, :, 1])
    yield deck, colours
    # Match the porch sill to the deeper posts using a salvaged fence rail.
    sill, colours = piece(21, selection=slice(44))
    sill[:, :, 0] = (sill[:, :, 0] - 1.51) * 1.55
    sill[:, :, 1] = (sill[:, :, 1] - 1.02) * 3.35 - .11
    yield sill + [0, 0, 1.78], colours
    # The left support survives. The canopy and its beam have sheared
    # away from the missing post at the other end.
    roof, colours = ruin(92, lambda x, y, z: .13 - x + .32*z)
    roof[:, :, 1] -= np.maximum(0, roof[:, :, 0] + 2.45) * roof[:, :, 2] * .18
    yield roof, colours
    # Each of the first three 44-face groups in Town fence 02 is a rail.
    for x, y, slope, length, rail in [(-2.31, .48, .18, .86, 0), (-2.21, 1.65, -.21, .78, 1),
                                       (.59, .54, .38, .56, 0), (.48, 1.18, -.4, .61, 2)]:
        plank, colours = piece(21, selection=slice(44*rail, 44*(rail+1)))
        plank[:, :, 0] *= length
        plank[:, :, 1] += y + slope*plank[:, :, 0]
        yield plank + [x, 0, .21 + .07*(slope > 0)], colours
    yield piece(98, (-1.35, -.03, .44), yaw=1.36, lean=.18)
    yield piece(167, (.44, -.045, 1.19), yaw=-.19)


def yard():
    yield piece(224)
    # A sagging length of fence still attached to its post.
    yield piece(21, (-1.12, -.18, -.58), yaw=2.98, lean=-.26)


def solid(parts):
    # Discard zero-area remnants after welding, before computing normals.
    for t, c in parts:
        a, b, d = np.rint(t * 1000).astype(int).transpose(1, 0, 2)
        keep = np.any(np.cross(b - a, d - a), axis=1)
        yield t[keep], c[keep]


write_mesh("settlement.mesh", {"storefront": solid(storefront()), "well": solid(yard())})
