"""Export the game's existing lettering as portable vector artwork and transparent PNG."""
from pathlib import Path
import hashlib,json,math,html
import cairo
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.cairoPen import CairoPen

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
cfg=json.loads((HERE/'settings.json').read_text())
font_path=ROOT/cfg['font']
assert hashlib.sha256(font_path.read_bytes()).hexdigest()==cfg['font_sha256']
font=TTFont(font_path);glyphs=font.getGlyphSet();cmap=font.getBestCmap()
letters=[];cursor=0
for char in cfg['text']:
 glyph=glyphs[cmap[ord(char)]]
 bounds=BoundsPen(glyphs);glyph.draw(bounds)
 path=SVGPathPen(glyphs);glyph.draw(path)
 if bounds.bounds:
  x0,y0,x1,y1=bounds.bounds
  letters.append((char,glyph,cursor,(cursor+x0,y0,cursor+x1,y1),path.getCommands()))
 cursor+=glyph.width
x0=min(x[3][0] for x in letters);y0=min(x[3][1] for x in letters)
x1=max(x[3][2] for x in letters);y1=max(x[3][3] for x in letters)
pad=cfg['padding'];dx,dy=cfg['shadow_offset']
assert dx>=0 and dy>=0
width=x1-x0+dx+2*pad;height=y1-y0+dy+2*pad
png_width=cfg['png_width'];scale=png_width/width;png_height=math.ceil(height*scale)
# Named paths preserve individual editable letters; SVG has no font dependency.
paths=[]
for i,(char,glyph,x,bounds,commands) in enumerate(letters):
 paths.append(f'<path id="letter-{i+1}-{char}" transform="translate({x-x0+pad} {y1+pad}) scale(1 -1)" d="{commands}"/>')
shadow='\n'.join(f'<use href="#lettering" transform="translate({dx*t/12:g} {dy*t/12:g})"/>' for t in range(12,0,-1))
svg=f'''<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="{png_width}" height="{png_height}" viewBox="0 0 {width} {height}">
<title>{html.escape(cfg['text'])} wordmark</title>
<desc>Existing DeathWard Display glyphs, cream face and dark extrusion. Transparent background. Edit settings.json and rebuild to change text or colours.</desc>
<defs><g id="lettering">{''.join(paths)}</g></defs>
<g id="shadow" fill="{cfg['shadow']}">{shadow}</g>
<use id="face" href="#lettering" fill="{cfg['face']}"/>
</svg>
'''
# xlink also supports vector applications that implement SVG 1.1.
svg=svg.replace('href="#lettering"','href="#lettering" xlink:href="#lettering"')
(HERE/'roughshod-logo.svg').write_text(svg)
surface=cairo.ImageSurface(cairo.FORMAT_ARGB32,png_width,png_height)
ctx=cairo.Context(surface);ctx.scale(scale,scale)
def color(hex_color):return tuple(int(hex_color[i:i+2],16)/255 for i in (1,3,5))
def draw_layer(offset_x,offset_y,fill):
 ctx.set_source_rgb(*color(fill))
 for char,glyph,x,bounds,commands in letters:
  ctx.save();ctx.translate(x-x0+pad+offset_x,y1+pad+offset_y);ctx.scale(1,-1)
  glyph.draw(CairoPen(glyphs,ctx));ctx.fill();ctx.restore()
for t in range(12,0,-1):draw_layer(dx*t/12,dy*t/12,cfg['shadow'])
draw_layer(0,0,cfg['face'])
surface.write_to_png(str(HERE/'roughshod-logo.png'))
print(f'Exported outlined SVG and transparent {png_width}x{png_height} PNG.')
