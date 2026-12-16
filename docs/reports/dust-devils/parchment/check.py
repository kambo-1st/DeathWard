"""Measure the four selected route previews and keep lossless full frames."""
import csv
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image

root = Path(sys.argv[1])
output = Path(sys.argv[2])
output.mkdir(parents=True, exist_ok=True)
rows = []
for system in ('linux', 'win'):
    work = root / ('after-' + system)
    reference = json.loads((work / 'inspect.json').read_text())
    assert set(reference) == {'combat', 'chute', 'descent', 'boss'}
    for case in [*reference, 'climb']:
        pair = []
        for game, suffix in [('source', '-source'), ('roughshod', '')]:
            path = work / f'{case}-atlas-{game}.png'
            name = output / f'{case}-{system}{suffix}.webp'
            with Image.open(path) as raw:
                rgb = raw.convert('RGB')
                assert rgb.size == (1280, 800)
                rgb.save(name, lossless=True, method=5)
                with Image.open(name) as packed:
                    assert packed.convert('RGB').tobytes() == rgb.tobytes()
                pair.append(np.array(rgb, dtype=np.int16))
        if case == 'climb':
            continue
        data = json.loads((work / f'{case}.json').read_text())
        ref = reference[case]
        assert len(data['route']) == ref['points'] > 1 and ref['delta'] < .002
        assert data['reveal'] == (case in ('boss', 'descent'))
        assert ref['disabled'] != data['reveal']
        # The same field exclusion as scripts/canyon-atlas-metrics.py.
        y, x = np.indices(pair[0].shape[:2])
        field = ((x < 1010) | (y > 308)) & (y > 24) & (y < 675)
        mae = np.abs(pair[0] - pair[1])[field].mean()
        rows.append([system, case, ref['status'], ref['disabled'], True,
                     ref['points'], f"{ref['delta']:.9f}", f'{mae:.6f}'])
    print(system, sum(row[5] for row in rows if row[0] == system), 'projected samples')
with (output / 'routes.tsv').open('w', newline='') as stream:
    writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
    writer.writerow(['System', 'Case', 'Dust Devils status', 'Source ride disabled',
                     'Native ride disabled', 'Points', 'Max offset px', 'Map RGB MAE'])
    writer.writerows(rows)
