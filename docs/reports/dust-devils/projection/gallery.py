"""Stage the raw captures for compare.html. No image processing."""
from pathlib import Path
import shutil
import sys
import csv

root, out = map(Path, sys.argv[1:3])
full = '--full' in sys.argv
folder = out/'captures'
folder.mkdir(exist_ok=True, parents=True)
here = Path(__file__).parent
records = {}
for os in ('win','linux'):
    with (here/(os+'.tsv')).open() as f:
        records[os] = {r['name']:r for r in csv.DictReader(f, delimiter='\t')}
if full:
    shutil.copyfile(here/'compare.html', out/'Compare Cliffs.html')
for view in ('east-110-seed72','west-111','floor-110-rooms9-seed42'):
    print(view, records['win'][view]['before_pixels'],
          *(records[os][view]['result_pixels'] for os in ('win','linux')))
    for build in ('source','before-win','result-win','result-linux'):
        label = 'dust-devils' if build=='source' else 'roughshod'
        for suffix in (('-coverage','','-stone') if full else ('-coverage',)):
            src=root/build/f'{view}-{label}{suffix}.png'
            dest=folder/f'{view}-{build}{suffix}.png'
            if dest.exists():
                assert dest.read_bytes()==src.read_bytes()
            else:
                shutil.copyfile(src,dest)
