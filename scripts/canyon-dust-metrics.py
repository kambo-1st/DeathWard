"""Compare matching dust readbacks at their original resolutions."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image
from scipy import ndimage

native=Path(sys.argv[1])
ref=Path(sys.argv[2]) if len(sys.argv)>2 else native

def load(directory,filename,size=(1280,800)):
    with Image.open(directory/(filename+'.png')) as frame:
        assert frame.size==size
        return np.array(frame.convert('L'),dtype=np.float64)

assert not load(native,'behind-roughshod').any(), 'Depth test leaked dust through a solid cube'
print('| View | Clusters | Source pixels | Native pixels | Source brightness | Native brightness | Max centre shift (px) | Peak pixel error | Absolute error / source |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
views={name:(1280,800) for name in ['start','breeze','wrap','shift','cover']}
views.update({f'width-{w}':(w,h) for w,h in [(853,533),(1368,768),(1920,1080)]})
failed=[]
coverage=[]
for name,size in views.items():
    a=load(ref,name+'-source',size)
    b=load(native,name+'-roughshod',size)
    labels,n=ndimage.label((a+b)>0,structure=np.ones((3,3)))
    ids=np.arange(1,n+1)
    # If even one cluster is missing on either side, centres alone
    # would hide the failure. Test it before doing any averaging.
    assert n>=90
    assert np.all(ndimage.sum(a,labels,ids)>0) and np.all(ndimage.sum(b,labels,ids)>0), name
    def centres(img):
        return np.array(ndimage.center_of_mass(img,labels,ids))
    shift=np.linalg.norm(centres(a)-centres(b),axis=1).max()
    diff=abs(a-b)
    # Equal counts can conceal a shifted footprint. Count each occupied
    # location once, including pixels lit on only one side of the comparison.
    lit=(a>0)|(b>0)
    coverage.append((name,int(lit.sum()),int(np.count_nonzero((a>0)^(b>0))),
                     int(np.count_nonzero(lit & (diff==0))),int((diff==1).sum()),int((diff>1).sum())))
    power=abs(b.sum()/a.sum()-1)
    print(f'| {name} | {n} | {(a>0).sum()} | {(b>0).sum()} | {a.sum()/255:.3f} | {b.sum()/255:.3f} | {shift:.4f} | {diff.max():.0f} | {diff.sum()/a.sum():.2%} |')
    if not (power<.01 and shift<.15 and diff.max()<12 and diff.sum()/a.sum()<.04):
        failed.append(name)
print()
print('| View | Lit on either side | Lit on one side only | Equal | Off by 1 | Off by more than 1 |')
print('| --- | ---: | ---: | ---: | ---: | ---: |')
for name,*counts in coverage:
    print('|',name,'|',' | '.join(map(str,counts)),'|')
totals=np.sum([row[1:] for row in coverage],axis=0)
print('| All views |',' | '.join(map(str,totals)),'|')
if failed:
    sys.exit('Outside dust tolerances: '+', '.join(failed))
