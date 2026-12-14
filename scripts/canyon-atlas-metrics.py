"""Compare actual SVG minimap and HTML atlas overlays with their native counterparts."""
import json
from pathlib import Path
import sys
import numpy as np
from PIL import Image

root=Path(sys.argv[1] if len(sys.argv)>1 else "build/map-review")
mini_only="--range" in sys.argv[2:]
reference=json.loads((root/"reference.json").read_text())
def pixels(name,mode='RGB'):
    with Image.open(root/(name+'.png')) as im:
        return np.asarray(im.convert(mode),dtype=np.float32)
def iou(a,b):
    return float((a & b).sum()/max(1,(a | b).sum()))

sizes=[]
inks=[]
fog=[]
boards=[]
for name,source in reference.items():
    data=json.loads((root/(name+'.json')).read_text())
    sizes.append(max(abs(a-b) for a,b in zip(source['box'],data['box'])))
    for back,bg in (('sand',(247,182,111)), ('dark',(60,28,40))):
        prefix=name+'-'+back+'-'
        a,b=[pixels(prefix+side) for side in ('source','roughshod')]
        assert a.shape==b.shape
        # Ignore the background. Include shadow and edge pixels of either drawing.
        am,bm=[np.abs(p-bg).max(axis=2)>12 for p in (a,b)]
        err=np.abs(a-b)
        inks.append((name,back,float(err[am|bm].mean()),iou(am,bm),float(err.mean())))
    if 'positions' in source:
        a,b=[pixels(name+suffix,'RGBA')[:,:,3] for suffix in ('-source-mask','-mask')]
        assert a.shape==b.shape==(992,1586)
        fog.append((name,float(np.abs(a-b).mean()),iou(a>=128,b>=128),float(np.abs(a-b).max())))
        a,b=[pixels(name+'-atlas-'+side) for side in ('source','roughshod')]
        # Retain actual world, route, pins and grid. Exclude localized panels,
        # developer FPS and the different title/control typefaces.
        y,x=np.indices(a.shape[:2])
        field=((x<1010)|(y>308))&(y>24)&(y<675)
        err=np.abs(a-b)
        boards.append((name,float(err[field].mean()),float(err.mean())))
for item in inks+fog+boards:print(*item)
projection=None if mini_only else max(r['delta'] for r in reference.values())
print('max viewport error',max(sizes),'projection',projection)
print('active ink MAE avg',np.mean([s[2] for s in inks]),'max',max(s[2] for s in inks),
      'min IoU',min(s[3] for s in inks),'whole crop MAE',np.mean([s[4] for s in inks]))
if not mini_only:
    print('max alpha MAE',max(s[1] for s in fog),'min IoU',min(s[2] for s in fog),
          'max board MAE',max(s[1] for s in boards))
(root/'metrics.json').write_text(json.dumps(dict(ink=inks,fog=fog,board=boards,viewport=max(sizes),
    projection=projection),indent=2)+'\n')
if mini_only:
    assert len(inks)==192 and not fog and not boards
else:
    assert len(inks)==20 and len(fog)==len(boards)==5 and projection<.002
# Guard against a missing trail, a shifted footprint or opaque fog. Small
# edge differences are expected between Chromium and the native rasterizer.
assert max(sizes)<.025
assert all(err<8 and overlap>.9 and crop<.8 for _,_,err,overlap,crop in inks)
assert all(err<.03 and overlap>.997 for _,err,overlap,_ in fog)
assert all(err<2.5 and full<7 for _,err,full in boards)
