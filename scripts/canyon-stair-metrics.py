"""Separate changes to the west stair from the background and actor framing."""
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageFilter

root = Path(sys.argv[1])
platform = sys.argv[2]
def load(name):
    with Image.open(root / ('stairs-' + name + '.png')) as im:
        assert im.size == (1280, 800)
        return np.array(im.convert('RGB'))

def expand(mask, n):
    return np.array(Image.fromarray(mask).convert('L').filter(ImageFilter.MaxFilter(2*n+1))) > 0

def luma(rgb):
    return rgb @ np.array([.2126, .7152, .0722])

source, native = load('source'), load('roughshod')
for tag, photo in [('source', source), (platform, native)]:
    path = Path('docs/reports/dust-devils/glint') / ('stairs-' + tag + '.webp')
    with Image.open(path) as im:
        changes = np.count_nonzero(np.any(photo[190:590,320:960]!=np.array(im.convert('RGB')), axis=2))
    print(tag, 'changed pixels from Glint', changes)

labels = load('steps')
treads = labels[:,:,0] > 127
rails = labels[:,:,1] > 127
footprint = treads | rails
a, b = luma(source), luma(native)
p, q = (load(t+'-mask')[:,:,0] >= 128 for t in ('source','roughshod'))
clear = ~expand(p | q, 2)
def ring(body):
    return expand(body, 7) & ~body

print('sample                       pixels   source    native     delta   abs err')
def compare(name,mask):
    delta = (b-a)[mask]
    print(f'{name:28} {len(delta):6} {a[mask].mean():9.2f} {b[mask].mean():9.2f} {delta.mean():9.2f} {np.abs(delta).mean():9.2f}')
compare('tread interiors',clear & ~expand(~treads, 1))
compare('rail and post interiors',clear & ~expand(~rails, 1))
compare('visible stair footprint',clear & footprint)
shared = (ring(p)|ring(q)) & clear
compare('near player on stair',shared & footprint)
compare('near player outside stair',shared & ~footprint)
for name,body,img in [('source',p,a), (platform,q,b)]:
    area = ring(body)
    print(f'{name} body {img[body].mean():.3f}, surround {img[area].mean():.3f}, gap {img[area].mean()-img[body].mean():.3f}, stair fraction {footprint[area].mean():.3f}')


if platform == 'linux' and (root.parent/'fitted/views.json').exists():
    import json
    from scipy.spatial import cKDTree
    scene = root.parent/'fitted'
    print('survey                       peak vertex gap  rock pixels   background mean')
    area = shared & ~footprint
    for v in json.loads((scene/'views.json').read_text()):
        key=v['name']
        src, dst = [np.fromfile(path/(key+tag+'.xyz'),dtype='<f4').reshape(-1,3)
                    for path,tag in [(scene,'-dust-devils'),(root.parent/'audit','-roughshod')]]
        def worst(x,y):
            return cKDTree(x).query(y)[0].max()
        peak=max(worst(src,dst),worst(dst,src))
        with Image.open(scene/(key+'-dust-devils-mask.png')) as im:
            rock=np.asarray(im.convert('L'))>=128
        with Image.open(scene/(key+'-dust-devils.png')) as im:
            image=luma(np.asarray(im.convert('RGB')))
        print(f'{key:28} {peak:.8f}       {np.sum(area&rock):4}/{np.sum(area)}       {image[area].mean():.2f}')
        assert peak<.00005, key
