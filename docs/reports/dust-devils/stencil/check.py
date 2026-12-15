"""Recalculate the summary from the two desktop captures and list each lost mask match."""
import csv
from pathlib import Path
from statistics import mean

ROOT = Path(__file__).parent
POINTS = {'climb': 159, 'drop': 43, 'return': 102}


def read(name, sizes):
    with (ROOT / (name + '.tsv')).open() as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    data = {row['View']: row for row in rows}
    assert len(rows) == len(data) == 15
    for route, count in POINTS.items():
        for width in sizes:
            row = data[f'{route}-{width}']
            assert int(row['Points']) == count
            assert 0 <= float(row['Projection error']) < .002
    return data


def compare(name, current, previous=None):
    print(name)
    for field in ('Mean RGB error', 'Overlap', 'Light overlap'):
        new, old = {}, {}
        for key, row in current.items():
            if 'Current overlap' in row:
                new[key] = float(row['Current ' + field[0].lower() + field[1:]])
                old[key] = float(row['Previous ' + field[0].lower() + field[1:]])
                assert row['Previous background error'] == row['Current background error']
            else:
                new[key] = float(row[field])
                if previous:
                    old[key] = float(previous[key][field])
        print(f'  {field} mean {mean(new.values()):.6f}, range {min(new.values()):.6f} to {max(new.values()):.6f}')
        if field == 'Mean RGB error':
            assert min(new.values()) >= 0
            if old:
                assert all(new[k] < old[k] for k in new)
        else:
            assert 0 < min(new.values()) <= max(new.values()) <= 1
            if old:
                print('    Lower overlap', [k for k in new if new[k] < old[k]])
                assert mean(new.values()) > mean(old.values())
                assert min(new.values()) > min(old.values())


for system in ('linux', 'win'):
    compare(system, read(system + '-routes', (640, 1024, 1280, 1368, 1920)))
    extra = (1280, 1366, 1440, 2560, 3840)
    before = read('previous-linux-displays', extra) if system == 'linux' else None
    compare(system + ' additional', read(system + '-displays', extra), before)
