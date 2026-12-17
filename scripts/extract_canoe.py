"""Reproduce the Frontier canoe prop with its original material and embedded atlas."""
import argparse
import hashlib
import json
from extract_campfire import ROOT, extract_mesh


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    source = ROOT / 'assets/frontier/town.glb'
    label = 'SM_Prop_Canoe_01'
    node, = (line.split()[0] for line in source.with_suffix('.labels').read_text().splitlines()
             if line.endswith(' ' + label))
    model, triangles = extract_mesh(source, node, label, 'Roughshod Frontier canoe extraction')
    manifest = dict(source=source.relative_to(ROOT).as_posix(), source_node=node, label=label,
                    source_sha256=hashlib.sha256(source.read_bytes()).hexdigest(),
                    output_sha256=hashlib.sha256(model).hexdigest(), triangles=triangles)
    out = ROOT / 'assets/props/actor-models'
    for name, data in [('canoe.glb', model), ('canoe.manifest.json', (json.dumps(manifest, indent=2)+'\n').encode())]:
        if args.check:
            if (out/name).read_bytes() != data:
                raise ValueError(f'Out of date {name}')
        else:
            (out/name).write_bytes(data)
    print(label, node, triangles, 'triangles,', len(model), 'bytes')


if __name__ == '__main__':
    main()
