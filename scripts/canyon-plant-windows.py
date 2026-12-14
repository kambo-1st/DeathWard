#!/usr/bin/env python3
"""Measure the unmodified source site population and the production windows."""
import argparse
import csv
import json
from pathlib import Path
import numpy as np

seeds = (42, 1, 2, 3, 5, 10, 13, 22, 36, 52, 72, 73, 76, 129, 255, 879)
cols = ['passage', 'passage_scrub', 'camp', 'camp_grass', 'camp_scrub', 'central_grass', 'empty_camp', 'empty_passage']

def counts(points, center, camp):
    a = np.asarray(points, dtype=float)
    if a.shape[1] == 7:
        a = a[a[:,6] == 0]  # remove the native placement exclusions
    a = a[a[:,1] != 0]     # vegetation only
    x, z = a[:,3], a[:,4]
    lane = (abs(x) < 10) & (abs(z) < 9)
    near = np.hypot(x-camp[0], z-camp[1]) < 7
    inner = (abs(x-center[0]) < 12.4) & (abs(z-center[1]) < 8.7)
    grass, scrub = a[:,1] == 1, (a[:,1] == 2) & (a[:,2] == 1)
    return [int(np.count_nonzero(m)) for m in (lane, lane & scrub, near, near & grass, near & scrub, inner & grass)] + [
        int(not near.any()), int(not lane.any())]

def originals(folder):
    for seed in seeds:
        data = json.loads((folder / f'reference-{seed}.json').read_text())
        assert data['seed'] == seed
        x, z = data['home']
        yield ['source', seed, 'full', 100, *counts(data['points'], (x,z), (x-4,z-5.7))]

def native(path, version):
    case, points = None, []
    for line in path.read_text().splitlines() + ['room']:
        if not line.startswith('room'):
            points.append(list(map(float,line.split())))
            continue
        if case:
            yield [version, *case, *counts(points, center, camp)]
        if line == 'room':
            break
        _, seed, rooms, scale, x, z, fx, fz, *_ = line.split()
        case = int(seed), ('floor' if rooms != '0' else 'fixed'), int(scale)
        center, camp = (float(x),float(z)), (float(fx),float(fz))
        points = []

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('native', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--before', type=Path)
    args = parser.parse_args()
    rows = list(originals(args.source))
    if args.before:
        rows.extend(native(args.before,'previous'))
    rows.extend(native(args.native,'current'))
    with args.output.open('w') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow(['revision','seed','scene','scale',*cols])
        writer.writerows(rows)
    groups = {}
    for version,seed,scene,scale,*values in rows:
        groups.setdefault((version,scene,scale),{})[seed] = values
    assert len(groups) == (13 if args.before else 7)
    print('| Samples | Scale | Underpass | Foot shrubs there | Camp | Camp grass | Camp foot shrubs | Central grass | Empty camps | Empty underpasses |')
    print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
    for (version,scene,scale),by_seed in groups.items():
        assert sorted(by_seed) == sorted(seeds)
        a = np.array(list(by_seed.values()))
        label = 'Dust Devils' if version=='source' else version.title()+' '+scene
        zoom = 'original' if version=='source' else f'{scale}%'
        values = [f'{m:.2f}' for m in a[:,:6].mean(axis=0)]
        values += [f'{n}/16' for n in a[:,6:].sum(axis=0)]
        print('| '+' | '.join([label, zoom, *values])+' |')

if __name__ == '__main__':
    main()
