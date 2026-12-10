#!/usr/bin/env python3
"""Subtle, local refinements to the preferred DeathWard Block silhouette.

Preserve the proportions, glyph structures, advance widths, upright W, stepped
S/G, bracketed B/D and slashed zero. Move selected details by only a few pixels
at the reference's cap height. Requirements: fonttools, shapely==2.1.2, pillow.
"""
from pathlib import Path
import hashlib
import json
import math
import random

from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
from fontTools.pens.t2CharStringPen import T2CharStringPen
from PIL import Image, ImageDraw, ImageFont
from shapely import make_valid
from shapely.geometry import Polygon, MultiPolygon, GeometryCollection
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

HERE=Path(__file__).resolve().parent
BASE=HERE.parent/'deathward-block/DeathWardBlock-Regular.otf'
OUTPUT=HERE/'DeathWardBlockRefined-Regular.otf'
FAMILY='DeathWard Block Refined'
CHARS='ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789'
ROWS=['ABCDEFGHIJKLMN','OPQRSTUVWXYZ','abcdefghijklmn','opqrstuvwxyz','0123456789']

# (normalized x, normalized y, dx, dy) in font units. Displacements are local,
# not a replacement skeleton. At 220px cap height, 24 units is about 3px.
DETAILS={
 'A':[(.5,.23,0,24),(.48,.57,10,0)],
 'B':[(.88,.49,-20,15),(.5,.77,8,-12)],
 'C':[(.7,.86,0,-18),(.76,.12,-10,12)],
 'D':[(.89,.88,-16,18),(.86,.12,10,-10)],
 'E':[(.65,.52,-12,20),(.9,.95,-12,0)],
 'F':[(.68,.52,-12,-18),(.88,.95,-10,0)],
 'G':[(.64,.50,0,22),(.98,.44,-16,0)],
 'H':[(.5,.51,0,20),(.83,.23,-10,0)],
 'I':[(.1,.95,13,0),(.9,.06,-14,0)],
 'J':[(.38,.15,0,18),(.95,.55,-10,0)],
 'K':[(.43,.50,15,-14),(.87,.89,-10,-16)],
 'L':[(.92,.12,-18,8),(.1,.1,8,9)],
 'M':[(.5,.68,0,-22),(.75,.91,-10,9)],
 'N':[(.5,.5,15,-8),(.2,.85,8,0)],
 'O':[(.51,.74,13,0),(.49,.25,-8,9)],
 'P':[(.51,.77,-8,-16),(.94,.81,-12,0)],
 'Q':[(.5,.35,9,0),(.82,.08,-12,9)],
 'R':[(.54,.48,-16,18),(.86,.08,-12,0)],
 'S':[(.55,.82,0,16),(.52,.48,0,-20)],
 'T':[(.5,.78,10,-12),(.5,.17,-10,0)],
 'U':[(.5,.19,0,18),(.87,.93,0,-8)],
 'V':[(.5,.08,15,0),(.66,.55,-8,0)],
 'W':[(.5,.6,-14,0),(.23,.13,0,14)],
 'X':[(.5,.5,10,-12),(.85,.9,-9,0)],
 'Y':[(.5,.63,0,22),(.5,.2,8,0)],
 'Z':[(.5,.5,16,0),(.88,.91,-10,0)],
 '0':[(.5,.5,14,-10),(.5,.84,-8,0)],
 '1':[(.24,.91,-12,15),(.8,.08,-10,0)],
 '2':[(.89,.9,-16,-8),(.5,.51,14,0)],
 '3':[(.94,.53,-15,18),(.37,.75,8,0)],
 '4':[(.55,.43,0,20),(.82,.12,-9,0)],
 '5':[(.55,.9,0,-16),(.13,.6,10,8)],
 '6':[(.5,.42,0,21),(.89,.85,-10,0)],
 '7':[(.91,.88,-18,-10),(.5,.32,10,0)],
 '8':[(.5,.54,0,20),(.5,.8,-11,0)],
 '9':[(.5,.5,0,-18),(.55,.12,0,10)],
}


class OutlinePen(BasePen):
    def __init__(self,glyphs):
        super().__init__(glyphs);self.contours=[];self.current=[]
    def _moveTo(self,p):self.current=[p]
    def _lineTo(self,p):self.current.append(p)
    def _closePath(self):
        if len(self.current)>=3:self.contours.append(self.current)
        self.current=[]
    def _endPath(self):self._closePath()


def pieces(shape):
    if isinstance(shape,Polygon):yield shape
    elif isinstance(shape,(MultiPolygon,GeometryCollection)):
        for child in shape.geoms:yield from pieces(child)


def area(points):
    return sum(a[0]*b[1]-b[0]*a[1] for a,b in zip(points,points[1:]+points[:1]))/2


def geometry(glyph,glyphs):
    pen=OutlinePen(glyphs);glyph.draw(pen)
    outside=unary_union([Polygon(p) for p in pen.contours if area(p)<0])
    inside=unary_union([Polygon(p) for p in pen.contours if area(p)>0])
    result=make_valid(outside.difference(inside))
    assert result.is_valid and not result.is_empty
    return result


def counters(shape):return sum(len(p.interiors) for p in pieces(shape))


def refine(original,ch):
    rng=random.Random(int.from_bytes(hashlib.sha256(('BlockRefined-v1:'+ch).encode()).digest()[:8],'big'))
    phase=[rng.uniform(0,math.tau) for _ in range(4)]
    left,bottom,right,top=original.bounds;width=right-left;height=top-bottom
    details=DETAILS[ch.upper()]
    def warp(x,y):
        u,v=(x-left)/width,(y-bottom)/height
        dx=3.2*math.sin(y/138+phase[0])+1.6*math.sin(y/45+phase[1])
        dy=3.2*math.sin(x/158+phase[2])+1.6*math.sin(x/49+phase[3])
        for at_x,at_y,shift_x,shift_y in details:
            influence=math.exp(-.5*(((u-at_x)/.18)**2+((v-at_y)/.14)**2))
            dx+=shift_x*influence;dy+=shift_y*influence
        return x+dx,y+dy
    def ring(coords):
        points=[]
        for a,b in zip(coords,coords[1:]):
            steps=max(1,math.ceil(math.dist(a,b)/35))
            for i in range(steps):
                t=i/steps;points.append(warp(a[0]*(1-t)+b[0]*t,a[1]*(1-t)+b[1]*t))
        return points
    # Close only sub-pixel nicks before adding the new light wear. Large cuts,
    # straight shoulders and the character-defining bracket ends remain intact.
    smoothed=original.buffer(3.2,join_style=2).buffer(-3.2,join_style=2)
    if counters(smoothed)!=counters(original):smoothed=original
    changed=make_valid(unary_union([Polygon(ring(list(p.exterior.coords)),
                       [ring(list(h.coords)) for h in p.interiors]) for p in pieces(smoothed)]))
    boundary=max(pieces(changed),key=lambda p:p.area).exterior
    chips=[]
    for _ in range(3):
        along=rng.random()*boundary.length;p=boundary.interpolate(along)
        a=boundary.interpolate((along-2)%boundary.length);b=boundary.interpolate((along+2)%boundary.length)
        length=math.hypot(b.x-a.x,b.y-a.y)
        if length<.01:continue
        tx,ty=(b.x-a.x)/length,(b.y-a.y)/length;nx,ny=-ty,tx
        size=rng.uniform(5,11)
        def at(t,n):return p.x+t*tx+n*nx,p.y+t*ty+n*ny
        chips.append(Polygon([at(-size*.5,-size),at(size*.65,-size*.25),at(size*.15,size),at(-size*.25,size*.5)]))
    worn=make_valid(changed.difference(unary_union(chips))).simplify(.65,preserve_topology=True)
    worn=unary_union([p for p in pieces(worn) if p.area>3])
    assert worn.is_valid and not worn.is_empty
    assert counters(worn)==counters(original),(ch,counters(original),counters(worn))
    return worn


def draw_geometry(shape,pen):
    for p in pieces(shape):
        p=orient(p,sign=-1)
        for contour in [p.exterior,*p.interiors]:
            points=[]
            for x,y in list(contour.coords)[:-1]:
                at=(round(x),round(y))
                if not points or at!=points[-1]:points.append(at)
            assert len(set(points))>=3
            pen.moveTo(points[0])
            for at in points[1:]:pen.lineTo(at)
            pen.closePath()


def preview():
    im=Image.new('RGB',(2230,1550),'white');d=ImageDraw.Draw(im)
    for row,y in zip(ROWS,[40,305,570,835,1100]):
        size=257;f=ImageFont.truetype(str(OUTPUT),size)
        while d.textlength(row,font=f)>2160:
            size-=1;f=ImageFont.truetype(str(OUTPUT),size)
        bounds=d.textbbox((0,0),row,font=f);x=(2230-d.textlength(row,font=f))/2
        d.text((x,y-bounds[1]),row,font=f,fill='black')
    text='DEATHWARD / FORT MERCY / BADLANDS';f=ImageFont.truetype(str(OUTPUT),106)
    bounds=d.textbbox((0,0),text,font=f)
    d.text(((2230-d.textlength(text,font=f))/2,1400-bounds[1]),text,font=f,fill='black')
    im.save(HERE/'specimen.png')
    im=Image.new('RGB',(2100,830),'white');d=ImageDraw.Draw(im)
    label=ImageFont.truetype(str(HERE.parents[1]/'Anton-Regular.ttf'),26)
    text='BADLANDS  ABGRSW  02479';size=190
    while max(d.textlength(text,font=ImageFont.truetype(str(p),size)) for p in [BASE,OUTPUT])>2000:size-=1
    for y,path,title in [(30,BASE,'PREFERRED STYLE: DEATHWARD BLOCK'),
                          (435,OUTPUT,'SUBTLE REFINEMENT: SAME SILHOUETTES, SMALL DETAIL CHANGES')]:
        d.text((50,y),title,font=label,fill='#666666')
        f=ImageFont.truetype(str(path),size);d.text((50,y+65),text,font=f,fill='black',anchor='lt')
    im.save(HERE/'comparison.png')


def main():
    font=TTFont(BASE);cmap=font.getBestCmap();order=font.getGlyphOrder();glyphs=font.getGlyphSet()
    originals={ch:geometry(glyphs[cmap[ord(ch)]],glyphs) for ch in CHARS}
    cff=font['CFF '].cff;top=cff.topDictIndex[0];details=[]
    for ch in CHARS:
        original=originals[ch];changed=refine(original,ch);name=cmap[ord(ch)]
        advance=font['hmtx'][name][0] # Exactly the preferred spacing/width metrics.
        pen=T2CharStringPen(advance,None);draw_geometry(changed,pen)
        top.CharStrings[name]=pen.getCharString(private=top.Private,globalSubrs=cff.GlobalSubrs)
        font['hmtx'][name]=(advance,math.floor(changed.bounds[0]))
        iou=original.intersection(changed).area/original.union(changed).area
        assert .93<iou<.9999,(ch,iou) # A small refinement, not the rejected redesign.
        details.append({'character':ch,'glyph':name,'advance_preserved':advance,'silhouette_iou':iou,
                        'counters_preserved':counters(changed),'local_edits':DETAILS[ch.upper()]})
    names={1:FAMILY,2:'Regular',3:'DeathWardBlockRefined:Regular:1.000',4:FAMILY+' Regular',
           5:'Version 1.000',6:'DeathWardBlockRefined-Regular',16:FAMILY,17:'Regular',
           10:'Subtle letter-specific refinement of DeathWard Block: preferred silhouettes and spacing retained, small shifts to details and fresh light edge wear.'}
    for record in font['name'].names:
        if record.nameID in names:record.string=names[record.nameID].encode(record.getEncoding())
    cff.fontNames=['DeathWardBlockRefined-Regular'];top.FamilyName=FAMILY;top.FullName=FAMILY+' Regular';top.version='1.000'
    font.recalcTimestamp=False;font.save(OUTPUT)
    checked=TTFont(OUTPUT,checkChecksums=2)
    assert checked.sfntVersion=='OTTO' and 'CFF ' in checked
    assert checked.getBestCmap()==cmap and checked.getGlyphOrder()==order
    for tag in checked.keys():
        if tag!='GlyphOrder':checked[tag]
    for size in [16,24,48,96,220]:
        ft=ImageFont.truetype(str(OUTPUT),size)
        for ch in CHARS:assert ft.getmask(ch).getbbox()
    ft=ImageFont.truetype(str(OUTPUT),64)
    for cp in cmap:ft.getmask(chr(cp))
    preview()
    manifest={'family':FAMILY,'output':OUTPUT.name,'output_sha256':hashlib.sha256(OUTPUT.read_bytes()).hexdigest(),
              'base':'../deathward-block/DeathWardBlock-Regular.otf','base_commit':'149fea6b',
              'base_sha256':hashlib.sha256(BASE.read_bytes()).hexdigest(),'rejected_direction':'DeathWard Cut — changed too much',
              'scope':'Keep the preferred Block style extremely close; change only localized details and edge wear.',
              'retained':['all advance widths','overall proportions','stepped S and G','bracketed B and D','upright three-stem W','slashed zero','all-caps alternate lowercase'],
              'glyphs_edited':len(details),'unicode_mappings':len(cmap),'glyph_count':len(order),
              'minimum_silhouette_iou':min(x['silhouette_iou'] for x in details),
              'maximum_silhouette_iou':max(x['silhouette_iou'] for x in details),
              'metric_note':'Shape overlap is a regression bound for the requested small visual change, not an originality or legal claim.',
              'validation':'CFF reload; all tables decompile; cmap/order preserved; all 978 mapped characters rasterize; all 62 edited glyphs render at 16/24/48/96/220 px; counters and advance widths preserved.',
              'human_visual_acceptance':False,'game_integrated':False,'glyphs':details}
    (HERE/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
    print('Built',OUTPUT)
    print('Silhouette overlap:',manifest['minimum_silhouette_iou'], 'to',manifest['maximum_silhouette_iou'])
    print('All advance widths and counters retained; 62 glyphs locally edited.')


if __name__=='__main__':main()
