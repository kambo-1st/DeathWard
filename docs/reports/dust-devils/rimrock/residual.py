"""Locate residual hardware samples using the Cornice wall projection."""
import csv
import json
from pathlib import Path
import re
import sys
import numpy as np
from PIL import Image


def rim_distances(view, points):
    # Secondary cameras reuse the primary camera's exported wall buffer.
    name = re.sub("^(perch|temple|bend)-", "ridge-", view["name"])
    name = re.sub("^east-", "west-", name)
    name = re.sub("^entrance-", "floor-", name)
    walls = np.fromfile(reference / f"{name}-dust-devils.walls", "<f4").reshape(-1, 36, 3)
    target = np.float32(view["target"]).astype(float)
    back = np.float32(view["eye"]).astype(float) - target
    back /= np.linalg.norm(back)
    right = np.cross([0, 1, 0], back)
    right /= np.linalg.norm(right)
    up = np.cross(back, right)
    screen = (walls - target) @ np.column_stack([right, -up]) * (800 / 21.6) + [640, 400]
    a, b = screen[:, 31], screen[:, 32]
    edge = b - a
    relative = points[:, None] - a
    t = np.clip((relative * edge).sum(2) / (edge * edge).sum(1), 0, 1)
    return np.linalg.norm(relative - edge * t[:, :, None], axis=2).min(axis=1)


root = Path(sys.argv[1])
reference = root / 'hardware'
views = json.loads((reference/'views.json').read_text())
writer = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
writer.writerow(['view','x','y','source samples','native samples','nearest possible rim distance in px'])
for view in views:
    name = view['name']
    def counts(p):
        with Image.open(p) as frame:
            return np.rint(np.asarray(frame.convert('L')) / 127.5).astype(int)
    a = counts(reference/(name+'-dust-devils-coverage.png'))
    b = counts(root/'result-win'/(name+'-roughshod-coverage.png'))
    assert np.array_equal(b, counts(root/'result-linux'/(name+'-roughshod-coverage.png')))
    y, x = np.where(a != b)
    if not len(y):
        continue
    points = np.column_stack([x,y])
    distance = ['-']*len(y)
    if view['elevated']:
        # A resolved pixel tells us the count, not the sample identity.
        # Either of the two observed locations could have changed.
        near = np.minimum(*(rim_distances(view, points+offset)
                            for offset in [[.75,.25],[.25,.75]]))
        distance = [round(d,6) for d in near]
    for i, (col,row) in enumerate(points):
        writer.writerow([name, col, row, a[row,col], b[row,col], distance[i]])
