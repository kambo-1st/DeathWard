"""Check plateau caps against the triangles exported by Dust Devils and Roughshod."""

from collections import Counter
from pathlib import Path
import sys

import numpy as np


def caps(path, sections):
    # The export skips buried points. Each mesa contributes the visible
    # part of its six wall bands, then all the triangles on its level cap.
    data = path.read_bytes()
    start = data.find(sections[0][0][sections[0][0, :, 1] > 0].tobytes())
    assert start >= 0 and start % 12 == 0, path
    xyz = np.frombuffer(data, "<f4", offset=start).reshape(-1, 3)
    for section in sections:
        wall = section[section[:, :, 1] > 0]
        assert np.array_equal(xyz[: len(wall)], wall)
        xyz = xyz[len(wall) :]
        height = section[0, 31, 1]
        end = next((i for i, p in enumerate(xyz) if p[1] != height), len(xyz))
        yield xyz[:end].reshape(-1, 3, 3)
        xyz = xyz[end:]
    assert not len(xyz)


def edges(face):
    return zip(face, [*face[1:], face[0]])


def check_split(ring, source, native):
    # Local indices follow the top of the wall. Source triangles wind
    # backwards around that ring. Only their outside edges may be split.
    index = {tuple(p): i for i, p in enumerate(ring)}
    assert len(index) == len(ring)
    faces = [[index[tuple(p)] for p in tri] for tri in source]
    corners = {v for face in faces for v in face}
    assert len(faces) == len(corners) - 2 and len(native) == len(ring) - 2
    positions = ring[:, [0, 2]].astype(float)

    def area(tri):
        a, b, c = positions[tri]
        x, z = b - a
        u, v = c - a
        return (z * u - x * v) / 2

    parts = [[index[tuple(p)] for p in tri] for tri in native]
    assert all(area(t) > 0 for t in parts)
    i = 0
    worst = offset = 0
    for face in faces:
        boundary = []
        for a, b in edges(face):
            boundary.append(a)
            j = (a - 1) % len(ring)
            intermediate = []
            while j not in corners:
                intermediate.append(j)
                j = (j - 1) % len(ring)
            if j == b and intermediate:
                boundary.extend(intermediate)
                # Independently rounded wall vertices deviate slightly from
                # the straight source edge between its original corners.
                u = positions[b] - positions[a]
                v = positions[intermediate] - positions[a]
                t = (v @ u) / (u @ u)
                assert np.all(np.diff([0, *t, 1]) > 0)
                offset = max(offset, np.linalg.norm(v - np.outer(t, u), axis=1).max())
        stop = i + len(boundary) - 2
        # Cancel interior edges in opposite pairs. Every original facet
        # must retain its diagonals and touch each intervening wall column.
        counts = Counter(e for t in parts[i:stop] for e in edges(t))
        assert all(n == 1 for n in counts.values())
        assert counts - Counter((b, a) for a, b in counts) == Counter(edges(boundary)), (
            face,
            boundary,
        )
        worst = max(worst, abs(sum(area(t) for t in parts[i:stop]) - area(face)))
        i = stop
    assert i == len(parts)
    return worst, offset


def check_render(ring, source, native):
    """Compare every original triangle, then account for every extra vertex."""
    assert np.array_equal(native[:len(source)], source), "source cap order or positions changed"
    index = {tuple(p): i for i, p in enumerate(ring)}
    assert len(index) == len(ring)
    faces = [[index[tuple(p)] for p in tri] for tri in native]
    original = faces[:len(source)]
    corners = sorted({i for face in original for i in face})
    assert corners[0] == 0 and len(corners) == len(original) + 2
    expected = []
    offset = 0
    positions = ring[:, [0, 2]].astype(float)
    for a, end in zip(corners, corners[1:] + [len(ring)]):
        if end == a + 1:
            continue
        # A fan only along this donor edge. All intermediate vertices must
        # be the actual wall positions, in monotone order along the edge.
        b = end % len(ring)
        expected.extend([a, (i + 1) % len(ring), i] for i in range(a + 1, end))
        u = positions[b] - positions[a]
        v = positions[a + 1:end] - positions[a]
        t = (v @ u) / (u @ u)
        assert np.all(np.diff([0, *t, 1]) > 0)
        offset = max(offset, np.linalg.norm(v - np.outer(t, u), axis=1).max())
    assert offset < .0001
    assert faces[len(source):] == expected, "missing or extraneous rim closure"
    # Each long edge of the source cap cancels with the strip. Only the
    # short edges opposed to the upper wall are allowed to remain.
    counts = Counter(e for face in faces for e in edges(face))
    assert all(n == 1 for n in counts.values())
    assert counts - Counter((b, a) for a, b in counts) == Counter(
        (i, (i - 1) % len(ring)) for i in range(len(ring))
    )
    return len(expected), offset


def measure(root, split=False):
    check = check_split if split else check_render
    detail = "Max facet area change" if split else "Rim stitches"
    print(
        f"Survey\tPlateaus\tWall joins\tSource triangles\tNative triangles\t{detail}\tMax edge offset"
    )
    total = np.zeros(4, dtype=int)
    largest = np.zeros(2)
    files = sorted(root.glob("*-dust-devils.walls"))
    assert len(files) == 19
    for file in files:
        name = file.name.removesuffix("-dust-devils.walls")
        wall = np.fromfile(file, "<f4").reshape(-1, 36, 3)
        assert np.array_equal(wall.ravel(), np.fromfile(root / f"{name}-roughshod.walls", "<f4"))
        # Vertices 31 and 32 are the two endpoints of the upper wall edge.
        cuts = np.flatnonzero(np.any(wall[:-1, 32] != wall[1:, 31], axis=1)) + 1
        sections = np.split(wall, cuts)
        source, native = [
            list(caps(root / f"{name}-{tag}.xyz", sections)) for tag in ("dust-devils", "roughshod")
        ]
        results = [check(s[:, 31], a, b) for s, a, b in zip(sections, source, native, strict=True)]
        change = np.max(results, axis=0)
        if not split:
            change[0] = sum(count for count, _ in results)
        values = [len(sections), len(wall), sum(map(len, source)), sum(map(len, native))]
        print(name, *values, f"{change[0]:.10f}" if split else int(change[0]), f"{change[1]:.10f}", sep="\t")
        total += values
        largest = np.maximum(largest, change)
    assert tuple(total) == (56, 2637, 840, 2525)
    print("Total", *total, f"{largest[0]:.10f}" if split else total[3]-total[2], f"{largest[1]:.10f}", sep="\t")


if __name__ == "__main__":
    measure(Path(sys.argv[1]), "--split" in sys.argv[2:])
