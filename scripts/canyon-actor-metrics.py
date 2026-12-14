"""Source and native silhouette measurements. Measure shape separately from pose height."""
import json
from pathlib import Path
import sys
import numpy as np
from PIL import Image, ImageFilter

root=Path(sys.argv[1] if len(sys.argv)>1 else 'build/actors')
views=json.loads((root/'actors.json').read_text())
assert len({v["name"] for v in views})==len(views), "duplicate cast capture"
ref=json.loads((root/'donor.json').read_text())
cargo=['powder-bee','volley-bee','flood-bee','bundle-bee','carrier','ore',
       'flood-buffalo','tar-buffalo','flank-buffalo']
masked=['bone','burst']
pursuers=['burning','olive','slate','brood','sage','rose']
summons=['summon','ink','spit','soul','mother','bulb','blood','tainted']
beetles=['husk','tar','blue-husk','brook']
lamps=['signal','lamp','double','cross','return']
spurs=['spurs','pitch','ring','cinder','ochre']
spiders=['stride','wide','shale','coal']
guards=['guard','runner','hinge','empty','mirror']
wings=['swoop','rust','escort','adult','satellite','twins']
mills=['watch','arc','fan','sweep','fixed','axes','diagonal','ember','draw','quake']
growths=['barrel','flower','nest','prickle','scuttle','skitter']
ranged=['sentinel','eagle','scarlet','indigo','hopper-cart','violet-cart','twin-cart']
coats=['mask-coat','bare-coat']
carriers=['pot-carrier','lamp-carrier','cask-carrier']
jumpers=['hare','snow-hare','spring-spider','red-bull']
hatches=['iron-hatch','copper-pot','stamp','rolling-hatch','rolling-pot','floating-hatch']
trailGround=["watchlamp","stonebud","roller","copper-roller","rush-roller","seam","lode","rust-lode"]
trailCoats=["fleeing","keeper","canal","double-red","double-black"]
trailAir=["drake","drake-cross","ivory-bee","swamp-bee","swift","snow-swift","swift-chick","rust-swift"]
trail=trailGround+trailCoats+['ash-hare']+trailAir
outpost=[
    'thorn-bee', 'russet', 'powder-runner', 'sky-bag', 'plum-bag', 'night-bull', 'mud-runner',
    'scout', 'tar-runner', 'ochre-runner', 'toxic-bee', 'cottontail', 'egg-spider', 'dust-hare',
    'reed-beetle', 'falconer', 'falcon', 'red-falconer', 'red-falcon', 'tumble', 'runaway-wheel',
    'ochre-digger', 'grey-digger', 'rose-digger', 'rose-lens', 'sun-lens', 'leveret', 'little-bee',
    'dust-jumper', 'burrow-train', 'hive-keeper', 'herd', 'field-mouse', 'lookout-lamp', 'canvas',
    'indigo-bag', 'gravel', 'coal-stack', 'red-runner', 'tremor', 'shale-stack', 'sand-mask',
    'blood-mask', 'pitaya', 'wall-bloom', 'green-pot', 'bone-runner', 'orbit-bundle',
]
outpostStanding=[
    'russet', 'powder-runner', 'sky-bag', 'plum-bag', 'mud-runner', 'scout', 'tar-runner',
    'ochre-runner', 'falconer', 'red-falconer', 'ochre-digger', 'grey-digger', 'rose-digger',
    'hive-keeper', 'canvas', 'indigo-bag', 'red-runner', 'sand-mask', 'blood-mask', 'green-pot',
    'bone-runner',
]
outpostAir=[
    'orbit-bundle', 'thorn-bee', 'toxic-bee', 'falcon', 'red-falcon', 'little-bee',
]
outpostScale={'night-bull':.5/.6,'dust-hare':.8/.6,'leveret':.45/.6,
              'field-mouse':.45/.6,'herd':.95/.6,'little-bee':.5/.55}
assert [v['name'] for v in views]==['pursuer','outlaw','stairs','deck','sentry','spider','buffalo','meerkat',
                                   'honeybee','bumblebee','boar','queen','lamp-miner','bandit','partner','rail-miner',
                                   'orbit-bee','green-spider','yellow-spider','cockroach','rat','small-rat']+cargo+masked+summons[:2]+pursuers+summons[2:]+beetles+lamps+spurs+spiders+guards+['spring']+wings+mills+growths+ranged+coats+['mask-spider']+hatches+carriers+jumpers+trail+outpost
assert len(views)==len(ref)

def measure(name,device):
    def load(suffix):
        return Image.open(root/f"{name}-{device}{suffix}.png")
    mask=load('-mask').convert('L').point(lambda x:255 if x>=128 else 0)
    x,y,X,Y=mask.getbbox()
    cut=(x-8,y-8,X+8,Y+8)
    mask=mask.crop(cut)
    body=np.asarray(mask)>0
    outside=(np.asarray(mask.filter(ImageFilter.MaxFilter(15)))>0)&~body
    c=np.asarray(load('').convert('RGB').crop(cut),float)
    lum=c@np.array([.2126,.7152,.0722])
    contrast=abs(lum[body].mean()-lum[outside].mean())
    turn=np.asarray(load('-turn').convert('L'))>=128
    assert turn.shape==(800,1280)
    counts=turn.reshape(2,400,4,320).sum(axis=(1,3)).reshape(8)
    assert np.min(counts)>60
    return (X-x,Y-y),body.sum(),contrast,counts

print("| View | Reference height | Native height | Reference pixels | Native pixels | Reference contrast | Native contrast | Eight views, native / reference | Factor |")
print("| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |")
for src,v in zip(ref,views):
    name=v['name']
    assert name==src['name'] and src['role']==v['role']
    assert abs(src['floor']-v['floor'])<.00005 and np.max(np.abs(np.subtract(v['feet'],src['feet'])))<.003
    sh,sarea,sl,syaw=measure(name,'source')
    nh,narea,nl,nyaw=measure(name,'roughshod')
    ratio=nyaw.sum()/syaw.sum()
    # For family variants keep the relative gameplay radius. The tar and
    # flank chargers are wider than the standard 0.6-radius body.
    target={'small-rat':.25,'tar-buffalo':(.65/.6)**2,'flank-buffalo':(.7/.6)**2,
            'mother':(.65/.5)**2,'bulb':(.45/.5)**2,'tainted':(.6/.5)**2,'ring':(.65/.6)**2,'adult':(1.05/.55)**2,
            'sweep':(.6/.7)**2,'snow-hare':(.65/.6)**2,'red-bull':(.75/.6)**2,'swift-chick':(.35/.55)**2}.get(name,1.)
    # Upright versions fit the donor's standing rig. Broad animal bodies and
    # the fixed sentry use the projected area of that role over eight yaws.
    if name in outpostScale:
        target=outpostScale[name]**2
    if name in coats+carriers+trailCoats+outpostStanding:
        assert abs(v['sole']-src['sole'])<.00005, name
        if name in ('bare-coat','cask-carrier'):
            assert 0<v['height']<src['height']*.9, name
        else:
            assert abs(v['height']-src['height'])<.00005, name
    elif name in guards:
        scale=.75/.7 if name=='mirror' else 1.
        assert abs(v['sole']-src['sole']*scale)<.00005, name
        if name=='empty':
            assert 0<v['height']<src['height']*.9, name
        else:
            assert abs(v['height']-src['height']*scale)<.00005, name
    elif name in masked+pursuers+lamps or name in ('sentinel','pursuer','outlaw','stairs','deck','meerkat','lamp-miner','bandit','partner','rail-miner','carrier'):
        assert abs(v['height']-src['height'])<.00005, name
        lift=v['sole']-src['sole']
        assert (0<lift<.35 if name=='stairs' else abs(lift)<.00005), name
    else:
        assert abs(ratio/target-1)<.01, (name,ratio)
    if name in ('cockroach','rat','small-rat'):
        assert abs(v['sole'])<.00001 and abs(nl-sl)<(5 if name=='small-rat' else 3), (name,nl,sl)
    if name in ('orbit-bee','green-spider','yellow-spider'):
        assert abs(nl-sl)<2, (name,nl,sl)
    if name=='meerkat':
        assert nl>35, nl
    if name in ('lamp-miner','bandit','partner','rail-miner'):
        assert abs(nl-sl)<8, (name,nl,sl)
    if name in cargo:
        assert abs(nl-sl)<(3 if name=='carrier' else 2), (name,nl,sl)
    if name in summons+pursuers+masked:
        assert abs(nl-sl)<(5 if name in masked else 3), (name,nl,sl)
    if name in beetles+spiders+spurs+mills+growths+ranged[4:]:
        # The Strider's controller holds it .8 units over the ground.
        assert abs(v['sole']-(.8 if name=='stride' else 0))<.00001, (name,v['sole'])
    if name in outpost and name not in outpostStanding+outpostAir+['night-bull','herd']:
        assert abs(v['sole'])<.00001, (name,v['sole'])
    if name in trailAir+outpostAir:
        assert v['sole']>0, (name,v['sole'])
    if name in hatches+['mask-spider']+jumpers[:-1]+trailGround+['ash-hare']:
        assert (.31<v['sole']<.47 if name=='floating-hatch' else abs(v['sole'])<.00001), name
    if name in beetles+spiders+lamps+spurs+guards+['spring']+wings+mills+growths+ranged+coats+['mask-spider']+hatches+carriers+jumpers+trail+outpost:
        assert abs(nl-sl)<3, (name,nl,sl)
    factor=(target/ratio)**.5
    print(f"| {name} | {src['height']:.5f} | {v['height']:.5f} | {sarea} | {narea} | {sl:.1f} | {nl:.1f} | {100*ratio:.2f}% | {factor:.6f} |")
