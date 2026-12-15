"""Report geometry separately from native character shape and local contrast."""
import json
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter

root = Path(sys.argv[1] if len(sys.argv)>1 else 'build/camera')
native = json.loads((root/'camera.json').read_text())
source = json.loads((root/'donor.json').read_text())
assert len(source) == len(native) == 8

def measure(name, engine, faded):
    mask = Image.open(root/f"{name}-{engine}-mask.png").convert("L").point(lambda x: 255 if x >= 128 else 0)
    x1, y1, x2, y2 = mask.getbbox()
    area=(x1-8,y1-8,x2+8,y2+8)
    mask=mask.crop(area)
    selected = np.asarray(mask) != 0
    outside = (np.asarray(mask.filter(ImageFilter.MaxFilter(15))) != 0) & ~selected
    # Retain both source frames. Use the first draw under the deck to measure
    # visibility with the donor's intended material (see camera report).
    suffix = "-under" if faded and engine=="source" else ""
    frame = Image.open(root/f"{name}-{engine}{suffix}.png").convert("RGB")
    assert frame.size == (1280,800)
    frame=frame.crop(area)
    luma = np.asarray(frame) @ np.asarray([.2126,.7152,.0722])
    return (x2-x1, y2-y1, int(selected.sum()), abs(luma[outside].mean()-luma[selected].mean()))

print("| View | Dust Devils bounds | Roughshod bounds | Source contrast | Native contrast |")
print("| --- | --- | --- | ---: | ---: |")
for a, b in zip(source,native):
    assert a["name"]==b["name"] and a["depthWrite"]==b["depthWrite"]
    name=a["name"]
    dims=[]
    for engine in ['source','roughshod']:
        dims.append(measure(name,engine,a["alpha"]<1))
    (w,h,n,c),(W,H,N,C)=dims
    print(f"| {name} | {w} × {h}, {n} px | {W} × {H}, {N} px | {c:.1f} | {C:.1f} |")
    # Proportions are deliberately retained. Detect lost or badly scaled models.
    assert 0.9 < H/h < 1.1 and min(n,N)>1000
print()
for key in ["height","sole","floor","eye","span","width","alpha","feet"]:
    error = max(float(np.max(abs(np.asarray(a[key])-np.asarray(b[key])))) for a,b in zip(source,native))
    print(f"- Maximum absolute difference in {key} was {error:.8f}.")
    if key=="sole":
        for a,b in zip(source,native):
            lift=b.get("boardLift",0)
            knee=b.get("kneeLift",0)
            assert 0<=lift<.35 and (not lift or b["name"] in ("stairs","chute","deck"))
            assert -.00001<=knee<.09 and (not knee or b["name"]=="chute")
            assert abs(a[key]-(b[key]-lift-knee))<.00005
            if lift: print(f"  - {b['name']} includes {lift:.6f} units of body lift and {knee:.6f} units of boot adjustment.")
    elif key=="height":
        assert all(abs(a[key]-b[key]-b.get("kneeLift",0))<.00005 for a,b in zip(source,native))
    else:
        assert error < (.003 if key=="feet" else .00005)
