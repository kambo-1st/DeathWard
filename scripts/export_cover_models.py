"""Bake the three breakable-cover styles with Blender 4.5 in background mode.

Run blender --background --python scripts/export_cover_models.py from the checkout.
The GLB nodes are in stage-major, variation-minor order for BreakableModels.
Use a single vertex-coloured primitive per node so each visible pile needs only
one draw per pass. X/Z are fractions of the existing footprint. Y is height.
"""

import json
import random
import struct
from math import cos, pi, sin, sqrt
from pathlib import Path

import bpy
import numpy as np

assets = Path(__file__).resolve().parents[1] / "assets"
output = assets / "props/breakable-models"


def load_prefab(pack, name):
    """Import once per source model. Convert Blender Z-up to the game's Y-up."""
    path = assets / pack / "source/Models" / (name + ".fbx")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(path), use_anim=False)
    vertices, triangles = [], []
    for obj in bpy.context.scene.objects:
        if obj.type != "MESH":
            continue
        data = obj.data
        data.calc_loop_triangles()
        offset = len(vertices)
        for vertex in data.vertices:
            x, y, z = obj.matrix_world @ vertex.co
            vertices.append([x, z, -y])
        triangles.extend([[offset + i for i in f.vertices] for f in data.loop_triangles])
    points = np.array(vertices)
    extent = np.ptp(points, axis=0)
    points = (points - (points.min(axis=0) + extent / 2)) / extent
    return points[np.array(triangles)]


raw = {
    "Prop_Tumbleweed_01": load_prefab("town", "SM_Prop_Tumbleweed_01"),
    "Prop_Stick_01": load_prefab("western", "SM_Prop_Stick_01"),
    "Prop_Stick_02": load_prefab("town", "SM_Prop_Stick_02"),
    "Prop_Bottle_Broken_01": load_prefab("town", "SM_Prop_Bottle_Broken_01"),
    "Grass_03": load_prefab("town", "SM_Env_Grass_03"),
    "DustPile_Small_01": load_prefab("town", "SM_Env_DustPile_Small_01"),
    "DustPile_Small_02": load_prefab("town", "SM_Env_DustPile_Small_02"),
}


def rgb(h):
    return np.array([int(h[n : n + 2], 16) for n in (0, 2, 4)], float)


def Y(a):
    return np.array([[cos(a), 0, sin(a)], [0, 1, 0], [-sin(a), 0, cos(a)]])


def X(a):
    return np.array([[1, 0, 0], [0, cos(a), -sin(a)], [0, sin(a), cos(a)]])


def Z(a):
    return np.array([[cos(a), -sin(a), 0], [sin(a), cos(a), 0], [0, 0, 1]])


def v(a):
    return np.array([cos(a), 0, sin(a)])


def y(n):
    return np.array([0, n, 0])


def unit(p):
    return p / np.linalg.norm(p)


def make(t, c):
    t = np.array(t)
    c = rgb(c) if isinstance(c, str) else np.array(c)
    result.append((t, np.broadcast_to(c, (len(t), 3))))


def model(name, ctr, size, col, rot=None, shade=0):
    t = raw[name] * np.array(size)
    if rot is not None:
        t = t @ rot.T
    c = rgb(col) if isinstance(col, str) else col
    if shade:
        c = c * (1 + shade * (t.mean(axis=1)[:, 1:2] / size[1]))
    make(t + ctr, c)


def along(start, end):
    w = unit(end - start)
    s = unit(np.cross(w, [0.01, 1, 0.01]))
    u = np.cross(s, w)
    return np.column_stack((s, w, u))


def stick(a, b, r, c, kind=1, spin=None):
    if spin is None:
        spin = rng.random() * 2 * pi
    model(
        "Prop_Stick_0" + str(kind),
        (a + b) / 2,
        [r * 4.9, np.linalg.norm(b - a), r * 3.4],
        c,
        along(a, b) @ Y(spin),
        0.2,
    )


def tube(a, b, r, s, c, n=5):
    axis = along(a, b)

    def ring(p, t):
        return np.array([p + axis @ (v(i * 2 * pi / n) * t) for i in range(n)])

    lo = ring(a, r)
    hi = ring(b, s)
    sides = []
    ends = []
    for i in range(n):
        j = (i + 1) % n
        sides.extend([(lo[i], hi[i], lo[j]), (hi[i], hi[j], lo[j])])
        ends.extend([(b, hi[j], hi[i]), (a, lo[i], lo[j])])
    make(sides, c)
    make(ends, (rgb(c) if isinstance(c, str) else c) * 1.20)


def pebble(p, r, h, c):
    model("DustPile_Small_02", p + y(h * 0.41), [r, h, r * 0.95], c, Y(rng.random() * 5), 0.44)


def blades(p, sz, c, yaw):
    model("Grass_03", p + y(sz[1] * 0.45), sz, c, Y(yaw), 0.66)


def drystem(a, b, r, c):
    mid = 0.54 * a + 0.46 * b + np.array([rng.uniform(-0.02, 0.02), 0.02, rng.uniform(-0.02, 0.02)])
    tube(a, mid, r, r * 0.75, c, 4)
    tube(mid, b, r * 0.75, r * 0.21, c, 4)


def nest(stage, n):
    if stage == 2:
        for i in range(10):
            u = rng.random() * pi * 2
            at = v(u) * rng.uniform(0.02, 0.225) + y(0.009)
            stick(
                at,
                at + v(u + 1.8) * rng.uniform(0.07, 0.18) + y(0.009),
                rng.uniform(0.008, 0.015),
                rng.choice(["885533", "a16b3a", "61361f"]),
            )
        for i in range(9):
            pebble(v(i * 2.39) * rng.uniform(0.04, 0.25), 0.086, 0.04, "603622")
        return
    full = stage == 0
    m = 1 if full else 0.51
    phase = n * 0.57
    # Tightly packed centre, with a depression lined with dark grass.
    model("DustPile_Small_01", y(0.213 * m), [0.82, 0.53 * m, 0.82], "503323", Y(phase), 0.5)
    model("Prop_Tumbleweed_01", y(0.29 * m), [0.84, 0.53 * m, 0.84], "a06634", Y(phase), 0.48)
    for k in range(9):
        a = k * 2 * pi / 9 + phase
        blades(
            v(a) * 0.333 + y(-0.038), [0.21, 0.35 * m, 0.22], rng.choice(["ac7939", "ad7038", "c99249"]), a
        )
    for ring in range(4 if full else 2):
        rad = [0.352, 0.331, 0.276, 0.214][ring]
        for i in range(9):
            a = (i + 0.47 * ring) * 2 * pi / 9 + phase + rng.uniform(-0.11, 0.11)
            if not full and i == 5:
                continue
            at = v(a) * rad + y(0.115 + 0.169 * ring + rng.uniform(-0.045, 0.04))
            end = v(a + pi / 2) * rng.uniform(0.158, 0.24) + y(rng.uniform(-0.115, 0.115))
            if ring == 3:
                end *= 0.78
            r = rng.uniform(0.021, 0.034)
            branch = rng.choice(
                ["75452a", "a76537", "925332", "613821", "a96b35", "b67a46", "794222", "a3663a"]
            )
            stick(at - end, at + end, r, branch, (i % 2) + 1)
            if i % 2 == 1:
                tube(at - end, at + end, r * 0.73, r * 0.65, rgb(branch) * 0.83)
    # A few long, clearly readable rails across the tangle.
    for i in range(9 if full else 5):
        a = i * 2 * pi / (9 if full else 5) + phase
        at = v(a) * 0.36 + y(0.075)
        tip = v(a + 0.78) * 0.24 + y(rng.uniform(0.53, 0.87) * m)
        stick(at, tip, 0.029, rng.choice(["ad723f", "70442d", "bf8245", "85552e"]), 2)
        if i % 3 == 0:
            tube(0.59 * at + 0.41 * tip, tip + v(a) * 0.105, 0.019, 0.008, "a9703a")
    if full:
        for i in range(10):
            a = i * 2 * pi / 10 + phase
            start = v(a) * 0.163 + y(0.70)
            end = v(a + 0.6) * 0.18 + y(rng.uniform(0.76, 0.86))
            tube(start, end, 0.035, 0.033, rng.choice(["ad753c", "925327", "c18548"]))
            for j in range(2):
                at = v(a) * 0.18 + y(0.63)
                drystem(
                    at,
                    at + v(a + rng.uniform(-1.6, 1.6)) * 0.102 + y(rng.uniform(0.08, 0.27)),
                    0.011,
                    "d5a657",
                )
        # A faded teal bottle and a dull tin scrap tucked into the nest.
        a = 1.44 + n * 0.3
        center = v(a) * 0.32 + y(0.457)
        if n != 1:
            model(
                "Prop_Bottle_Broken_01",
                center,
                [0.115, 0.35, 0.118],
                ["696449", "706754", "89563c", "43747a"][n],
                Y(-a) @ Z(-0.64),
                0.45,
            )
        a = -0.21 + n * 0.22
        tube(v(a) * 0.306 + y(0.31), v(a) * 0.37 + y(0.44), 0.059, 0.060, "5d3d28", 8)
        tube(v(a) * 0.365 + y(0.427), v(a) * 0.37 + y(0.45), 0.061, 0.061, "483423", 8)
    for i in range(16):
        a = i * 2.39
        at = v(a) * rng.uniform(0.26, 0.39) + y(0.05)
        drystem(at, at + v(a + 1.32) * 0.19 + y(rng.uniform(0.07, 0.37) * m), 0.013, "d89e59")


def tumble(stage, n):
    if stage == 2:
        for i in range(13):
            a = 2.4 * i
            at = v(a) * rng.uniform(0.02, 0.225) + y(0.006)
            drystem(
                at,
                at + v(a + 1.97) * rng.uniform(0.05, 0.155) + y(0.003),
                0.010,
                rng.choice(["ab683b", "c7904b", "794321"]),
            )
        for i in range(4):
            blades(v(i * 1.83) * 0.131, [0.072, 0.081, 0.075], "bd8142", i)
        return
    full = stage == 0
    phase = 0.32 * n
    specs = [(-0.161, -0.05, 0.597, 0.98), (0.137, 0.139, 0.513, 0.72), (0.18, -0.187, 0.4, 0.615)]
    for j, (cx, cz, w, h) in enumerate(specs):
        if not full and j == 1:
            continue
        if not full:
            h *= 0.57
        p = Y(phase) @ np.array([cx, h * 0.439, cz])
        low = ["a06128", "b77832", "955727"][j]
        hi = ["bd8640", "c99a47", "bc7837"][j]
        model("Prop_Tumbleweed_01", p, [w, h, w * 0.93], low, Y(0.26 + phase * j), 0.72)
        model("Prop_Tumbleweed_01", p, [w * 0.88, h * 0.94, w * 0.925], hi, Y(-0.7 + phase) @ X(0.14), 0.65)
        # A few long radiating forked stems cross the fine mesh.
        for i in range(23):
            a = i * 2.39 + phase
            r = v(a)
            z = v(a + pi / 2)
            level = rng.uniform(-0.57, 0.96)
            t = 1 - level * level
            d = r * w * 0.49 * sqrt(t) + y(level * 0.51 * h)
            b = p + d * 0.73 + z * rng.uniform(-0.08, 0.08) * w
            end = p + d * rng.uniform(1, 1.18) + z * rng.uniform(-0.17, 0.13) * w
            col = rng.choice(["824721", "aa692e", "bd7836", "dca151"])
            tube(p + 0.2 * d, b, w * 0.032, w * 0.020, col, 4)
            tube(b, end, w * 0.018, w * 0.006, hi, 4)
            tube(b, end - z * (w * 0.112) - y(0.06 * h), w * 0.016, 0.002, hi, 4)
        for i in range(5):
            a = i * 2.39 + phase
            tick = v(a + 1.57) * w * 0.15
            q = p + v(a) * 0.37 * w + y(h * 0.18)
            stick(
                q - tick - y(0.17 * h),
                q + tick + y(0.15 * h),
                w * 0.017,
                rng.choice(["cc8947", "bf7238", "8e531f"]),
                2,
            )
    for i in range(7):
        a = i * 1.94 + phase
        blades(
            v(a) * 0.277 - y(0.01),
            [0.209, 0.21 if full else 0.174, 0.22],
            rng.choice(["ba7f3b", "935727", "cc9042"]),
            a,
        )
    for i in range(6):
        a = i * 2.4
        b = v(a) * 0.23 + y(0.028)
        drystem(b, b + v(a + 1.2) * 0.185 + y(rng.uniform(0.018, 0.056)), 0.012, "a66328")


def clip(poly, v1, u):
    q = []
    for i, p in enumerate(poly):
        r = poly[(i + 1) % len(poly)]
        s = p @ v1 - u
        t = r @ v1 - u
        if s <= 0:
            q.append(p)
        if (s <= 0) != (t <= 0):
            q.append(p + (r - p) * s / (s - t))
    return q


def pat(stage, n):
    if stage == 2:
        for i in range(11):
            a = i * 2.39
            w = rng.uniform(0.052, 0.126)
            pebble(
                v(a) * rng.uniform(0.04, 0.246),
                w,
                0.6 * w,
                rng.choice(["482b1d", "563222", "69422e", "87512e"]),
            )
        return
    full = stage == 0

    # Dried, overlapping pats. Irregular edge, concave centre, dark split under each sunlit flake.
    def clod(x, z, w, d, b, h, count, ang):
        col = rgb(rng.choice(["744834", "68442c", "775035", "744b30", "67412a"]))
        origin = np.array([x, b, z])
        rot = Y(ang)

        def surf(r, u):
            return (
                0.58
                + 0.33 * min(1, r * 2.7)
                - 0.32 * r**5
                + 0.05 * sin(3 * u + ang) * r
                + 0.032 * sin(9 * u + ang)
            )

        def at(p, k):
            u = np.arctan2(p[1], p[0])
            f = 1 + 0.088 * sin(3 * u + ang) + 0.045 * cos(6 * u + ang) + 0.035 * sin(11 * u + ang)
            return origin + rot @ np.array([p[0] * w * f, h * k, p[1] * d * f])

        bound = [np.array([cos(a * 0.25 * pi / 4), sin(a * 0.25 * pi / 4)]) for a in range(32)]
        pts = []
        for i in range(count):
            for j in range(16):
                theta = rng.random() * pi * 2
                delta = sqrt(rng.random()) * 0.97
                q = np.array([cos(theta), sin(theta)]) * delta
                if all(np.linalg.norm(q - t) > 0.2 for t in pts):
                    break
            pts.append(q)
        for j, q in enumerate(pts):
            poly = bound
            for other in pts:
                if q is not other:
                    poly = clip(poly, other - q, (other @ other - q @ q) / 2)
            if len(poly) < 3:
                continue
            cen = np.mean(poly, axis=0)
            contrast = rng.uniform(0.85, 1.05)
            offset = rng.uniform(-0.041, 0.051)

            def top(p, offset=offset):
                return surf(np.linalg.norm(p), np.arctan2(p[1], p[0])) + offset

            rings = []
            for amt, f, k in [(1, 0.81, -0.19), (0.999, 1.006, 0.39), (0.991, 1, 0.75), (0.926, 0.968, 0.96)]:
                line = []
                for p in poly:
                    t = (cen + (p - cen) * amt) * f
                    line.append(at(t, top(t) * k))
                rings.append(line)
            c = at(cen, top(cen) + 0.01)
            tone = col * contrast
            for i in range(len(poly)):
                r = (i + 1) % len(poly)
                for layer in range(3):
                    a, e, f, g = rings[layer][i], rings[layer][r], rings[layer + 1][i], rings[layer + 1][r]
                    make([(a, f, e), (e, f, g)], tone * [0.52, 0.715, 0.88][layer])
                make([(c, rings[-1][r], rings[-1][i])], tone)
            if rng.random() < 0.54:
                k = rng.randrange(len(poly))
                e = rings[-1][k]
                f = rings[-1][(k + 1) % len(poly)]
                t = e * 0.62 + f * 0.23 + c * 0.15
                tube(
                    0.05 * t + 0.95 * c + y(0.002),
                    t + y(0.003),
                    0.005,
                    0.003,
                    rng.choice(["ae8156", "ac8140", "ba8a48"]),
                    4,
                )
        model("DustPile_Small_02", origin + y(0.19 * h), [1.89 * w, 0.6 * h, 1.89 * d], "42291a", rot, 0.29)

    phase = 0.48 * n
    for a, r, k, t in [(0.42, 0.192, 0.317, 0.442), (2.42, 0.235, 0.256, 0.395), (4.65, 0.21, 0.272, 0.52)]:
        if not full and a == 0.42:
            continue
        p = v(a + phase) * r
        clod(p[0], p[2], k, k * 0.88, 0, t if full else t * 0.83, 12, a + phase)
    if full:
        clod(-0.024, 0.012, 0.293, 0.276, 0.24, 0.592, 18, phase + 0.7)
    for i in range(24):
        a = 2.39 * i
        w = rng.uniform(0.049, 0.139)
        pebble(v(a) * rng.uniform(0.341, 0.472), w, w * 0.86, rng.choice(["4c2b21", "6c4331", "603823"]))


def make_mesh(builder, seed, stage, variation):
    global rng, result
    result = []
    rng = random.Random(seed + variation * 1021)
    builder(stage, variation)
    triangles, colors = map(np.concatenate, zip(*result))
    # Fit whole clusters inside the native footprint. Keep roots below the sand.
    for axis in (0, 2):
        extent = np.abs(triangles[:, :, axis]).max()
        if extent > 0.498:
            triangles[:, :, axis] *= 0.498 / extent
    height = triangles[:, :, 1].max()
    if height > 1:
        triangles[:, :, 1] *= 0.997 / height
    if stage == 2:
        triangles[:, :, 1] -= 0.009
    normals = np.cross(triangles[:, 1] - triangles[:, 0], triangles[:, 2] - triangles[:, 0])
    length = np.linalg.norm(normals, axis=1)
    visible = (length > 1e-9) & (triangles[:, :, 1].max(axis=1) > 0)
    normals = normals[visible] / length[visible, None]
    colors = np.clip(colors[visible], 0, 255).astype("u1")
    rgba = np.column_stack([colors, np.full(len(colors), 255, dtype="u1")])
    return (
        triangles[visible].reshape(-1, 3).astype("<f4"),
        np.repeat(normals.astype("<f4"), 3, axis=0),
        np.repeat(rgba, 3, axis=0),
    )


def export(name, builder, seed):
    # Write the GLB directly to preserve face colours, node order and unit bounds.
    data = bytearray()
    document = {
        "asset": {"version": "2.0", "generator": "Roughshod cover exporter"},
        "scene": 0,
        "scenes": [{"nodes": []}],
        "nodes": [],
        "meshes": [],
        "accessors": [],
        "bufferViews": [],
    }

    def attribute(values, **extra):
        index = len(document["accessors"])
        document["bufferViews"].append(
            {"buffer": 0, "byteOffset": len(data), "byteLength": values.nbytes, "target": 34962}
        )
        document["accessors"].append(
            {
                "bufferView": index,
                "componentType": 5121 if values.dtype == np.uint8 else 5126,
                "count": len(values),
                "type": "VEC" + str(values.shape[1]),
                **extra,
            }
        )
        data.extend(values.tobytes())
        return index

    for stage, label in enumerate(("intact", "damaged", "debris")):
        for index in range(4):
            pos, norm, col = make_mesh(builder, seed, stage, index)
            attrs = {
                "POSITION": attribute(pos, min=pos.min(axis=0).tolist(), max=pos.max(axis=0).tolist()),
                "NORMAL": attribute(norm),
                "COLOR_0": attribute(col, normalized=True),
            }
            mesh = len(document["meshes"])
            document["scenes"][0]["nodes"].append(mesh)
            document["nodes"].append({"name": f"{label}-{index}", "mesh": mesh})
            document["meshes"].append({"primitives": [{"attributes": attrs}]})
    document["buffers"] = [{"byteLength": len(data)}]
    header = json.dumps(document, separators=(",", ":")).encode()
    header += b" " * (-len(header) % 4)
    output.mkdir(exist_ok=True, parents=True)
    with (output / (name + ".glb")).open("wb") as file:
        file.write(struct.pack("<4sII", b"glTF", 2, 28 + len(header) + len(data)))
        for tag, body in [(b"JSON", header), (b"BIN\0", data)]:
            file.write(struct.pack("<I4s", len(body), tag))
            file.write(body)


export("pack-rat-nest", nest, 310)
export("tumbleweed-cluster", tumble, 620)
export("dried-buffalo-dung", pat, 930)
