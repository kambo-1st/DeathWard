"""Generate or check the disposable two-process override fixture for Rimrock."""
import argparse
import hashlib
import json
from pathlib import Path
import re


def experiment(folder):
    preset = json.loads((folder / 'presets/42-9-111.json').read_text())
    preset['name'] = 'Rimrock saved settings'
    settings = preset['settings']
    settings.update({'canyon.rooms': 11, 'canyon.growth': False,
                     'canyon.mine_map': False, 'canyon.river': False,
                     'canyon.population': 2, 'room_clear.extra_dynamite_chance': 17.25})
    settings['view'].update(fps_cap=45, vegetation_percent=173, shot_size_percent=44,
                            ground_detail=False, sandstorm=True)
    return preset


def read_profile(save):
    # The campaign quotes its embedded binary expedition. Decode just this
    # fixture's JSON record without assuming an offset in the binary payload.
    data = save.read_bytes()
    marker = b'{\n  \\"base\\":'
    if data.count(marker) != 1:
        raise ValueError(f'Expected one experiment in {save}')
    payload = data[data.index(marker):].replace(b'\\"', b'"')
    return json.JSONDecoder().raw_decode(payload.decode('utf-8', 'replace'))[0]


def check(profile, folder):
    stats = []
    for i, name in enumerate(('initial.save', 'campaign.save')):
        log = (folder / f'log{i}.txt').read_text()
        resumed = 'Resumed saved canyon and tuning on floor 1.' in log
        if resumed != bool(i):
            raise ValueError(f'Unexpected startup path in log{i}.txt')
        record = re.search(r'CANYON_RENDER: enabled=1 triangles=\d+ chunks=\d+ instances=\d+ vegetation=\d+ density=173\b', log)
        if not record:
            raise ValueError('Missing expected vegetation setting in renderer')
        if read_profile(folder / name) != profile:
            raise ValueError(f'Applied experiment differs from the original in {name}')
        stats.append(record[0])
        print(name, 'resumed' if resumed else 'fresh', record[0])
    if stats[0] != stats[1]:
        raise ValueError('Initial render counts changed after reload')
    print('PASS matching settings on both starts', hashlib.sha256(json.dumps(profile, sort_keys=True).encode()).hexdigest())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--write', type=Path, help='Create a new test experiment JSON')
    mode.add_argument('--check', type=Path, help='Read a directory of saved checkpoints and logs')
    args = parser.parse_args()
    profile = experiment(args.build)
    if args.write:
        with args.write.open('x') as stream:
            json.dump(profile, stream, indent=2)
    else:
        check(profile, args.check)
