#!/usr/bin/env python3
"""Create a small final-movie contact sheet, including all three fort inserts."""
import json,math
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
import imageio_ffmpeg
ROOT=Path(__file__).resolve().parents[2];REPORT=ROOT/'docs/reports/trailer-fort-scenes-v2'
config=json.loads((Path(__file__).parent/'edit.json').read_text());wanted={};start=0
for i,s in enumerate(config['shots']):
 wanted[start+s['frames']//2]=(i,s['name'],start/30)
 start+=s['frames']
sheet=Image.new('RGB',(1440,294*math.ceil(len(wanted)/3)),(20,20,20));draw=ImageDraw.Draw(sheet)
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf',13)
reader=imageio_ffmpeg.read_frames(str(ROOT/config['output']),pix_fmt='rgb24');meta=next(reader)
for n,frame in enumerate(reader):
 if n not in wanted:continue
 i,name,at=wanted[n];pic=Image.frombytes('RGB',tuple(meta['size']),frame);pic.thumbnail((480,270))
 x=(i%3)*480;y=(i//3)*294;sheet.paste(pic,(x,y));draw.text((x+5,y+274),f'{i+1:02d}  {at:.2f}s  {name}',font=font,fill='white')
sheet.save(REPORT/'contact-sheet.jpg',quality=90)
print(REPORT/'contact-sheet.jpg')
