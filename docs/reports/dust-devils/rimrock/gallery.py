"""Lossless matched crops selected from the browser mask alone."""
import csv
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageFilter

root, out = map(Path, sys.argv[1:3])
out.mkdir(parents=True, exist_ok=True)
scenes = ['mouth-110', 'shelves-110', 'bend-110-floor',
          'entrance-150-rooms15-seed879', 'floor-75-rooms14-seed49314']
with (out/'crops.tsv').open('w', newline='') as file:
    rows = csv.writer(file, delimiter='\t', lineterminator='\n')
    rows.writerow(['view','left','top','width','height'])
    for name in scenes:
        reference = root/'hardware'/(name+'-dust-devils')
        with Image.open(str(reference)+'-mask.png') as im:
            mask = im.convert('L')
        band = (np.asarray(mask.filter(ImageFilter.MaxFilter(3))) !=
                np.asarray(mask.filter(ImageFilter.MinFilter(3))))
        w, h = 448, 224
        area = np.pad(band, ((1,0),(1,0))).cumsum(0,dtype='int32').cumsum(1,dtype='int32')
        count = area[h:,w:] + area[:-h,:-w] - area[h:,:-w] - area[:-h,w:]
        y, x = np.unravel_index(count.argmax(),count.shape)
        rows.writerow([name,x,y,w,h])
        for os in ['hardware','reference','before-win','before-linux','result-win','result-linux']:
            path = root/os/(name+('-dust-devils' if os in ('hardware','reference') else '-roughshod'))
            for tag in ['', '-stone', '-coverage']:
                with Image.open(str(path)+tag+'.png') as im:
                    frame = im.crop((x,y,x+w,y+h)).convert('RGB')
                dest = out/(name+'-'+os+tag+'.webp')
                frame.save(dest,lossless=True)
                with Image.open(dest) as saved:
                    assert np.array_equal(frame,saved)
