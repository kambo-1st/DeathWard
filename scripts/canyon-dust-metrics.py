"""Compare dust coverage before the lens, in the same 1280 by 800 frame."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image
from scipy import ndimage

native=Path(sys.argv[1])
ref=Path(sys.argv[2]) if len(sys.argv)>2 else native

def load(directory,filename):
    with Image.open(directory/(filename+'.png')) as frame:
        assert frame.size==(1280,800)
        return np.array(frame.convert('L'),dtype=np.float64)

assert not load(native,'behind-roughshod').any(), 'Depth test leaked dust through a solid cube'
print('| View | Clusters | Source pixels | Native pixels | Source brightness | Native brightness | Max centre shift (px) | Peak pixel error | Absolute error / source |')
print('| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |')
for name in ['start','breeze','wrap','shift']:
    a=load(ref,name+'-source')
    b=load(native,name+'-roughshod')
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
    power=abs(b.sum()/a.sum()-1)
    print(f'| {name} | {n} | {(a>0).sum()} | {(b>0).sum()} | {a.sum()/255:.3f} | {b.sum()/255:.3f} | {shift:.4f} | {diff.max():.0f} | {diff.sum()/a.sum():.2%} |')
    assert power<.01 and shift<.5 and diff.max()<20, name
