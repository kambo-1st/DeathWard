"""Cross-check both native builds against real GPU and software WebGL captures."""
import csv
import json
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

root, out = map(Path, sys.argv[1:3])
out.mkdir(parents=True, exist_ok=True)
views = json.loads((root/'hardware/views.json').read_text())
assert len(views) == len({v['name'] for v in views}) == 42
refs = {'hardware': 2, 'reference': 4}
platforms = ['win', 'linux']
natives = {b+'-'+os: n for b,n in [('before',4),('result',2)] for os in platforms}
for folder in [*refs,*natives]:
    assert json.loads((root/folder/'views.json').read_text()) == views
for ext,num in [('xyz',28),('walls',19)]:
    files = list((root/'hardware').glob('*.'+ext))
    assert len(files) == num and all(f.read_bytes()==(root/'reference'/f.name).read_bytes() for f in files)
    print(num, ext, 'files identical between browsers',flush=True)

def read(folder, name, suffix=''):
    label = 'dust-devils' if folder in refs else 'roughshod'
    with Image.open(root/folder/(name+'-'+label+suffix+'.png')) as im:
        assert im.size == (1280,800)
        if suffix in ('-coverage','-uncut'):
            # Both targets encode area in one byte. Compare in quarters of
            # one pixel, accepting either rounding for a half-covered pixel.
            v = np.asarray(im.convert('L')).astype('int16')
            count = np.rint(v/63.75).astype('int16')
            assert np.max(abs(v-63.75*count)) <= .51
            n = {**refs,**natives}[folder]
            assert ((count*n)%4==0).all() and (count==4//n).any()
            return count
        if suffix == '-mask':
            return im.convert('L')
        return np.asarray(im.convert('RGB'),dtype='int16')

def compare(view):
    name = view['name']
    frames = {}
    for folder in [*refs,*natives]:
        frames[folder] = {suffix:read(folder,name,suffix) for suffix in ['-coverage','-mask','','-stone']}
    for os in platforms:
        assert np.array_equal(frames['before-'+os]['-mask'],frames['result-'+os]['-mask'])
    for ref in refs:
        f=frames[ref]
        mask=f['-mask']
        band=np.asarray(mask.filter(ImageFilter.MaxFilter(3)))!=np.asarray(mask.filter(ImageFilter.MinFilter(3)))
        rock=np.asarray(mask.filter(ImageFilter.MinFilter(7)))>0
        a=f['-coverage']
        assert 0<band.sum() and rock.any()
        for os in platforms:
            row=dict(name=name,reference=ref,band=band.sum(),rock=rock.sum())
            for phase in ['before','result']:
                folder=phase+'-'+os
                g=frames[folder]
                b=g['-coverage']
                diff=abs(a-b)
                values=dict(union=np.maximum(a,b).sum(),quarters=diff.sum(),pixels=np.count_nonzero(diff),
                            full_flip=np.count_nonzero(diff==4),outside=np.count_nonzero(diff[~band]),
                            overlap=round(1-diff.sum()/np.maximum(a,b).sum(),10))
                for key in ['normal','stone']:
                    suffix='' if key=='normal' else '-stone'
                    values[key]=round(abs(f[suffix][band]-g[suffix][band]).mean(),6)
                values['interior']=round(abs(f[''][rock]-g[''][rock]).mean(),6)
                if ref=='hardware' and not view['elevated']:
                    values['uncut_quarters']=abs(a-read(folder,name,'-uncut')).sum()
                else:
                    values['uncut_quarters']='-'
                row.update({phase+'_'+k:v for k,v in values.items()})
            yield os,row

rows={os:[] for os in platforms}
for view in views:
    for os,row in compare(view):
        rows[os].append(row)
for os in platforms:
    with (out/(os+'.tsv')).open('w',newline='') as stream:
        writer=csv.DictWriter(stream,fieldnames=rows[os][0].keys(),delimiter='\t',lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows[os])
    for ref in refs:
        part=[r for r in rows[os] if r['reference']==ref]
        print(os,ref,len(part),'views')
        def total(key):return sum(r[key] for r in part)
        assert len(part)==42
        for phase in ['before_','result_']:
            print(phase,'pixels, quarters, full flips, outside',*(total(phase+k) for k in ['pixels','quarters','full_flip','outside']),
                  'overall',round(100*(1-total(phase+'quarters')/total(phase+'union')),7),
                  'minimum',min((r[phase+'overlap'],r['name']) for r in part))
            if ref=='hardware':
                base=[r for r in part if r[phase+'uncut_quarters']!='-']
                assert len(base)==5
                print('flat basins / uncut',sum(r[phase+'quarters'] for r in base),sum(r[phase+'uncut_quarters'] for r in base))
        for key in ['normal','stone','interior','quarters']:
            weight='rock' if key=='interior' else 'band'
            delta=[r['result_'+key]-r['before_'+key] for r in part]
            print(key, *(round(sum(r[weight]*r[p+key] for r in part)/total(weight),6) for p in ['before_','result_']),
                  'improved',sum(d<0 for d in delta),'worse',sum(d>0 for d in delta))
