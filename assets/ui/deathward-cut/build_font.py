#!/usr/bin/env python3
"""DeathWard Cut: newly drawn angular letterforms, not traced reference masks.

Anton-derived DeathWard Rough supplies the OpenType shell and remaining glyphs.
Only the comparison renderer reads the archived traced candidate.
Dependencies: fonttools, pillow, shapely==2.1.2.
"""
from pathlib import Path
import hashlib
import json
import math
import random

from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
from fontTools.pens.t2CharStringPen import T2CharStringPen
from shapely import make_valid
from shapely.affinity import affine_transform, rotate
from shapely.geometry import Polygon, MultiPolygon, GeometryCollection, box
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

HERE = Path(__file__).resolve().parent
BASE = HERE.parent/'deathward-rough/DeathWardRough-Regular.otf'
PREVIOUS = HERE.parent/'deathward-block/DeathWardBlock-Regular.otf'
OUTPUT = HERE/'DeathWardCut-Regular.otf'
FAMILY = 'DeathWard Cut'
CAP_HEIGHT = 1760
GRID_HEIGHT = 1400
ROWS = ['ABCDEFGHIJKLMN', 'OPQRSTUVWXYZ', 'abcdefghijklmn', 'opqrstuvwxyz', '0123456789']


def poly(points):
    p = Polygon(points)
    assert p.is_valid, points
    return p


def cut_box(x0, y0, x1, y1, cut=70):
    return poly([(x0+cut,y0),(x1-cut,y0),(x1,y0+cut),(x1,y1-cut),
                 (x1-cut,y1),(x0+cut,y1),(x0,y1-cut),(x0,y0+cut)])


def pieces(shape):
    if isinstance(shape, Polygon):
        yield shape
    elif isinstance(shape, (MultiPolygon, GeometryCollection)):
        for p in shape.geoms:
            yield from pieces(p)


def alphabet():
    """Independent drawings on a 1400-unit cap grid. No source-image input."""
    g = {}
    g['A'] = poly([(0,0),(275,1400),(575,1400),(890,0),(640,0),(585,290),(290,290),(235,0)]).difference(
        poly([(345,520),(535,520),(440,1010)]))
    g['B'] = poly([(0,0),(0,1400),(610,1400),(800,1235),(800,885),(690,745),(850,585),(850,170),(670,0)]).difference(
        unary_union([poly([(255,1130),(515,1130),(555,1085),(555,925),(505,875),(255,875)]),
                     poly([(255,625),(535,625),(595,550),(595,330),(530,265),(255,265)])]))
    g['C'] = poly([(840,1400),(840,1100),(600,1100),(600,1160),(295,1160),(250,1115),
                   (250,290),(300,240),(600,240),(600,330),(840,330),(840,0),(165,0),(0,175),(0,1230),(165,1400)])
    g['D'] = poly([(0,0),(0,1400),(590,1400),(855,1150),(855,250),(590,0)]).difference(
        poly([(255,265),(500,265),(585,350),(585,1050),(500,1135),(255,1135)]))
    g['E'] = poly([(0,0),(0,1400),(730,1400),(820,1310),(820,1140),(270,1140),
                   (270,835),(710,835),(710,575),(270,575),(270,260),(840,260),(840,0)])
    g['F'] = poly([(0,0),(0,1400),(740,1400),(830,1310),(830,1140),(270,1140),
                   (270,830),(700,830),(700,570),(270,570),(270,0)])
    g['G'] = poly([(180,1400),(780,1400),(900,1270),(900,1050),(640,1050),(640,1130),
                   (300,1130),(260,1090),(260,310),(310,260),(640,260),(640,560),(465,560),
                   (465,805),(900,805),(900,170),(735,0),(165,0),(0,175),(0,1230)])
    g['H'] = unary_union([box(0,0,260,1400), box(660,0,920,1400), box(260,605,660,875)])
    g['I'] = unary_union([cut_box(0,1160,560,1400,35), box(140,230,420,1160), cut_box(0,0,560,230,35)])
    g['J'] = poly([(40,1400),(820,1400),(820,200),(620,0),(180,0),(0,180),
                   (0,460),(260,460),(260,270),(540,270),(540,1150),(40,1150)])
    g['K'] = unary_union([box(0,0,260,1400), poly([(210,625),(210,975),(610,1400),(950,1400)]),
                          poly([(230,690),(450,935),(970,0),(650,0)])])
    g['L'] = poly([(0,80),(0,1400),(270,1400),(270,260),(750,260),(750,0),(80,0)])
    g['M'] = poly([(0,0),(0,1400),(260,1400),(520,850),(780,1400),(1040,1400),
                   (1040,0),(780,0),(780,850),(605,490),(435,490),(260,850),(260,0)])
    g['N'] = unary_union([box(0,0,250,1400), box(680,0,930,1400), poly([(210,1400),(440,1400),(720,0),(490,0)])])
    g['O'] = cut_box(0,0,880,1400,160).difference(cut_box(265,260,615,1140,55))
    g['P'] = poly([(0,0),(0,1400),(620,1400),(840,1200),(840,810),(650,620),(270,620),(270,0)]).difference(
        poly([(270,870),(535,870),(585,930),(585,1095),(530,1150),(270,1150)]))
    g['Q'] = unary_union([g['O'], poly([(450,360),(705,360),(990,-90),(690,-90)])])
    g['R'] = unary_union([g['P'], poly([(430,660),(705,660),(970,0),(655,0)])])
    g['S'] = poly([(180,1400),(760,1400),(900,1260),(900,1040),(640,1040),(640,1140),
                   (285,1140),(260,1115),(260,895),(310,845),(725,690),(900,510),(900,180),
                   (720,0),(160,0),(0,160),(0,400),(260,400),(260,265),(610,265),(650,310),
                   (650,500),(595,550),(170,715),(0,885),(0,1220)])
    g['T'] = unary_union([poly([(0,1140),(0,1400),(920,1400),(1000,1320),(1000,1140)]), box(350,0,650,1140)])
    g['U'] = poly([(0,1400),(270,1400),(270,335),(345,265),(585,265),(660,335),
                   (660,1400),(930,1400),(930,200),(725,0),(200,0),(0,200)])
    g['V'] = poly([(0,1400),(280,1400),(485,430),(700,1400),(980,1400),(650,0),(320,0)])
    g['W'] = poly([(0,1400),(260,1400),(390,470),(560,1180),(780,1180),(955,470),
                   (1080,1400),(1340,1400),(1110,0),(845,0),(670,635),(495,0),(225,0)])
    g['X'] = unary_union([poly([(0,1400),(300,1400),(960,0),(660,0)]),
                          poly([(660,1400),(960,1400),(300,0),(0,0)])])
    g['Y'] = poly([(0,1400),(310,1400),(520,925),(735,1400),(1040,1400),(660,655),(660,0),(380,0),(380,655)])
    g['Z'] = poly([(0,1400),(900,1400),(900,1130),(320,270),(900,270),(900,0),(0,0),(0,270),(580,1130),(0,1130)])
    g['0'] = unary_union([cut_box(0,0,850,1400,150).difference(cut_box(265,260,585,1140,50)), box(372,640,478,755)])
    g['1'] = poly([(70,1090),(70,1290),(300,1400),(535,1400),(535,250),(720,250),(720,0),
                   (0,0),(0,250),(265,250),(265,1130)])
    g['2'] = poly([(165,1400),(725,1400),(900,1230),(900,900),(310,270),(900,270),(900,0),
                   (0,0),(0,265),(630,965),(630,1140),(270,1140),(270,965),(0,965),(0,1235)])
    g['3'] = poly([(0,1400),(715,1400),(885,1240),(885,920),(755,755),(910,595),(910,165),
                   (735,0),(0,0),(0,265),(600,265),(650,315),(650,570),(595,625),(245,625),
                   (245,875),(595,875),(635,925),(635,1095),(590,1140),(0,1140)])
    g['4'] = unary_union([box(575,0,845,1400), box(0,420,950,680),
                          poly([(0,680),(410,1400),(695,1400),(285,680)])])
    g['5'] = poly([(0,1400),(880,1400),(880,1140),(270,1140),(270,875),(705,875),(905,675),
                   (905,180),(730,0),(0,0),(0,270),(600,270),(645,315),(645,575),(590,630),(0,630)])
    g['6'] = cut_box(0,0,900,1400,160).difference(unary_union([
        cut_box(270,260,630,650,45), box(270,905,920,1140)]))
    g['7'] = unary_union([poly([(0,1400),(925,1400),(925,1135),(530,0),(225,0),(625,1140),(0,1140)]),
                          box(280,650,770,830)])
    g['8'] = poly([(190,1400),(725,1400),(900,1230),(900,925),(785,750),(940,570),(940,180),
                   (760,0),(180,0),(0,180),(0,570),(155,750),(40,925),(40,1230)]).difference(
                       unary_union([cut_box(280,900,650,1140,45),cut_box(260,260,680,610,60)]))
    g['9'] = rotate(g['6'],180,origin=(450,700))
    assert set(g)==set('ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789')
    assert all(p.is_valid and not p.is_empty for p in g.values())
    return g


def worn(shape, character):
    rng = random.Random(int.from_bytes(hashlib.sha256(('DeathWardCut-v1:'+character).encode()).digest()[:8], 'big'))
    phase = [rng.uniform(0,math.tau) for _ in range(4)]
    lean = rng.uniform(-.009,.009)
    width = rng.uniform(.985,1.015)
    center = (shape.bounds[0]+shape.bounds[2])/2
    def ring(coords):
        result = []
        for a,b in zip(coords,coords[1:]):
            steps = max(1,math.ceil(math.dist(a,b)/40))
            for i in range(steps):
                t=i/steps;x=a[0]*(1-t)+b[0]*t;y=a[1]*(1-t)+b[1]*t
                result.append((center+(x-center)*width+lean*(y-700)+5*math.sin(y/140+phase[0])+2.5*math.sin(y/43+phase[1]),
                               y+5*math.sin(x/165+phase[2])+2*math.sin(x/47+phase[3])))
        return result
    warped=make_valid(unary_union([Polygon(ring(list(p.exterior.coords)),[ring(list(h.coords)) for h in p.interiors]) for p in pieces(shape)]))
    contour=max(pieces(warped),key=lambda p:p.area).exterior
    cuts=[]
    for _ in range(rng.randint(2,4)):
        at=rng.uniform(0,contour.length);p=contour.interpolate(at)
        a=contour.interpolate((at-2)%contour.length);b=contour.interpolate((at+2)%contour.length)
        length=math.hypot(b.x-a.x,b.y-a.y)
        if length<.01:continue
        tx,ty=(b.x-a.x)/length,(b.y-a.y)/length;nx,ny=-ty,tx
        size=rng.uniform(5,10)
        def point(t,n):return p.x+t*tx+n*nx,p.y+t*ty+n*ny
        cuts.append(poly([point(-size*.5,-size),point(size*.7,-size*.3),point(size*.25,size),point(-size*.2,size*.6)]))
    result=make_valid(warped.difference(unary_union(cuts))).simplify(.6,preserve_topology=True)
    result=unary_union([p for p in pieces(result) if p.area>2])
    assert result.is_valid and not result.is_empty
    return result


def draw_geometry(shape,pen):
    points=0
    for p in pieces(shape):
        p=orient(p,sign=-1)
        for contour in [p.exterior,*p.interiors]:
            coords=[]
            for x,y in list(contour.coords)[:-1]:
                pt=(round(x),round(y))
                if not coords or coords[-1]!=pt:coords.append(pt)
            assert len(set(coords))>=3
            pen.moveTo(coords[0])
            for pt in coords[1:]:pen.lineTo(pt)
            pen.closePath();points+=len(coords)
    return points


def preview():
    im=Image.new('RGB',(2050,1490),'white');d=ImageDraw.Draw(im)
    for row,y in zip(ROWS,[40,285,530,775,1020]):
        size=245;f=ImageFont.truetype(str(OUTPUT),size)
        while d.textlength(row,font=f)>1960:
            size-=1;f=ImageFont.truetype(str(OUTPUT),size)
        bounds=d.textbbox((0,0),row,font=f);x=(2050-d.textlength(row,font=f))/2
        d.text((x,y-bounds[1]),row,font=f,fill='black')
    for text,y,size in [('DEATHWARD',1260,150),('FORT MERCY / INTO THE BADLANDS',1410,55)]:
        f=ImageFont.truetype(str(OUTPUT),size);bounds=d.textbbox((0,0),text,font=f)
        d.text(((2050-d.textlength(text,font=f))/2,y-bounds[1]),text,font=f,fill='black')
    im.save(HERE/'specimen.png')
    im=Image.new('RGB',(2000,870),'white');d=ImageDraw.Draw(im)
    label=ImageFont.truetype(str(HERE.parents[1]/'Anton-Regular.ttf'),27)
    text='BADLANDS  ABGRSW  02479';size=170
    while max(d.textlength(text,font=ImageFont.truetype(str(p),size)) for p in [PREVIOUS,OUTPUT])>1900:size-=1
    for y,path,title in [(35,PREVIOUS,'ARCHIVED: REFERENCE-TRACED BLOCK'),(450,OUTPUT,'NEW: DEATHWARD CUT — REDESIGNED LETTERFORMS')]:
        d.text((50,y),title,font=label,fill='#666666')
        f=ImageFont.truetype(str(path),size);d.text((50,y+70),text,font=f,fill='black',anchor='lt')
    im.save(HERE/'comparison.png')


def main():
    drawings=alphabet();font=TTFont(BASE);cmap=font.getBestCmap();order=font.getGlyphOrder()
    cff=font['CFF '].cff;top=cff.topDictIndex[0]
    details=[];factor=CAP_HEIGHT/GRID_HEIGHT
    for ch in 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789':
        original=drawings[ch.upper()]
        shape=worn(original,ch)
        shape=affine_transform(shape,[factor,0,0,factor,72-shape.bounds[0]*factor,0])
        advance=round(shape.bounds[2]+72);name=cmap[ord(ch)]
        pen=T2CharStringPen(advance,None);points=draw_geometry(shape,pen)
        top.CharStrings[name]=pen.getCharString(private=top.Private,globalSubrs=cff.GlobalSubrs)
        font['hmtx'][name]=(advance,72)
        details.append({'character':ch,'glyph':name,'advance':advance,'points':points,
                        'counters':sum(len(p.interiors) for p in pieces(shape))})
    for tag in ['GSUB','GPOS','GDEF']:
        if tag in font:del font[tag]
    names={1:FAMILY,2:'Regular',3:'DeathWardCut:Regular:1.000',4:FAMILY+' Regular',
           5:'Version 1.000',6:'DeathWardCut-Regular',16:FAMILY,17:'Regular',
           10:'Newly drawn angular A-Z and 0-9 with independent edge wear. Lowercase maps to cap variants. Anton-derived base supplies remaining glyphs.'}
    for record in font['name'].names:
        if record.nameID in names:record.string=names[record.nameID].encode(record.getEncoding())
    cff.fontNames=['DeathWardCut-Regular'];top.FamilyName=FAMILY;top.FullName=FAMILY+' Regular';top.version='1.000'
    font['hhea'].advanceWidthMax=max(w for w,_ in font['hmtx'].metrics.values())
    font['OS/2'].sCapHeight=CAP_HEIGHT;font['OS/2'].sxHeight=CAP_HEIGHT
    font['OS/2'].xAvgCharWidth=round(sum(w for w,_ in font['hmtx'].metrics.values())/len(order))
    font.recalcTimestamp=False;font.save(OUTPUT)
    checked=TTFont(OUTPUT,checkChecksums=2)
    assert checked.sfntVersion=='OTTO' and 'CFF ' in checked
    assert checked.getBestCmap()==cmap and checked.getGlyphOrder()==order
    for tag in checked.keys():
        if tag!='GlyphOrder':checked[tag]
    for size in [16,24,48,96,220]:
        ft=ImageFont.truetype(str(OUTPUT),size)
        for entry in details:assert ft.getmask(entry['character']).getbbox() is not None
    ft=ImageFont.truetype(str(OUTPUT),64)
    for cp in cmap:ft.getmask(chr(cp))
    preview()
    manifest={'family':FAMILY,'output':OUTPUT.name,'output_sha256':hashlib.sha256(OUTPUT.read_bytes()).hexdigest(),
              'base':'../deathward-rough/DeathWardRough-Regular.otf','base_sha256':hashlib.sha256(BASE.read_bytes()).hexdigest(),
              'previous_candidate_commit':'149fea6b','newly_drawn_base_shapes':len(drawings),'replaced_glyphs':len(details),
              'format':'OpenType CFF / OTTO','unicode_mappings':len(cmap),'glyph_count':len(order),
              'reference_tracing':False,'generation':'Hand-defined polygonal letter structures plus independently seeded vector edge wear. No reference image or traced glyphs are used to generate outlines.',
              'distinctive_changes':['new A aperture and crossbar','asymmetric B bowls without bracket feet','broad chamfered D/O','open G with short inset bar','new P/R counters and R leg','sloping S spine','diagonal W instead of upright three-stem shape','dotted zero','diagonal four','crossed seven'],
              'lowercase':'All-caps display variants, with independently generated edge wear',
              'other_glyphs':'Retained from Anton-derived Rough; not redesigned in this iteration',
              'validation':'All tables decompile, cmap/order retained, all 978 mapped characters rasterized, all 62 new glyphs rendered at 16/24/48/96/220 px',
              'human_visual_acceptance':False,'game_integrated':False,'glyphs':details}
    (HERE/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print('Built',OUTPUT,'with',len(drawings),'newly drawn structures and',len(details),'glyph variants.')
    print('All',len(cmap),'mapped characters load and rasterize.')


if __name__=='__main__':main()
