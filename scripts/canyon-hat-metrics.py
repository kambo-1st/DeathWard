"""Compare the crossing outfits with a matching layout control on the west stair."""
from pathlib import Path
import json
import sys
import numpy as np
from PIL import Image, ImageFilter

reference, current = [Path(p) for p in sys.argv[1:]]
views = json.loads((reference/'camera.json').read_text())
assert len(views) == 8
for left,right in zip(views,json.loads((current/'camera.json').read_text()),strict=True):
    assert left['name'] == right['name'] and left['deck'] == right['deck']
    for key in ('x','z','floor','eye','width','span','alpha','height','sole'):
        assert np.linalg.norm(np.subtract(left[key],right[key])) < .00005
    assert np.linalg.norm(np.subtract(left['feet'],right['feet'])) < .003

def read(file):
    with Image.open(file) as img:
        assert img.size == (1280,800)
        return np.asarray(img.convert('RGB').crop((565,318,715,458)),dtype=float)

def stats(tag,file,maskfile):
    img = read(file)
    mask = read(maskfile)[:,:,0] >= 128
    y = img @ [.2126,.7152,.0722]
    assert mask.sum() > 1000 and not (mask[:8].any() or mask[-8:].any()
                                      or mask[:,:8].any() or mask[:,-8:].any())
    outer = (np.array(Image.fromarray(mask).convert('L').filter(ImageFilter.MaxFilter(15))) > 0) & ~mask
    top = mask & (np.indices(mask.shape)[0] < np.where(mask)[0].min()+20)
    diffs = []
    for axis in (0,1):
        for step in (-3,3):
            inside = top & ~np.roll(mask,step,axis=axis)
            diffs.extend(abs(y-np.roll(y,step,axis=axis))[inside])
    values = np.array([y[mask].mean(),y[outer].mean(),y[outer].mean()-y[mask].mean(),
                       y[top].mean(),y[top].std(),np.mean(diffs),*img[top].mean(0)])
    print(tag,*('%.3f' % v for v in values),sep='\t')
    return values

def errors(group,rows,baseline):
    a = np.array(rows)
    for i,tag in [(1,baseline),(2,'after')]:
        print(group+'-MAE-'+tag,*('%.3f' % x for x in abs(a[:,i]-a[:,0]).mean(0)),sep='\t')

print('sample\tbody\tsurround\tgap\ttop\ttop-sd\tedge\tred\tgreen\tblue')
rows = []
for v in views:
    n=v['name']
    suffix = '-under' if v['alpha'] < 1 else ''
    rows.append([stats(n+'-'+tag,p/(n+'-'+kind+end+'.png'),p/(n+'-'+kind+'-mask.png'))
                 for tag,p,kind,end in [('source',reference,'source',suffix),
                     ('before',reference,'roughshod',''),('after',current,'roughshod','')]])
errors('camera',rows,'before')
controls = sorted(reference.glob('stairs-control-*.png'))
assert len(controls)==5
for file in controls:
    stats(file.stem,file,reference/'stairs-source-mask.png')

rows = []
for i in range(8):
    n='turn-'+str(i)+'-'
    rows.append([stats(n+tag,p/(n+tag+'.png'),p/(n+mask+'.png'))
                 for tag,p,mask in [('source',reference,'source-mask'),
                        ('plain',current,'mask'),('trim',current,'mask')]])
errors('fitted',rows,'plain')
