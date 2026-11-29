#!/usr/bin/env python3
"""Compare the same three cut midpoints in the previous and revised movies."""
import json
from pathlib import Path
import imageio_ffmpeg
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).parent
REPORT = ROOT / 'docs/reports/trailer-fort-scenes-v2'
config = json.loads((HERE / 'edit.json').read_text())
old = json.loads((ROOT / 'trailer/vegetation-350/edit.json').read_text())
wanted = {}
start = 0
for shot in config['shots']:
    if 'scene' in shot:
        wanted[start + shot['frames'] // 2] = (len(wanted), shot['name'])
    start += shot['frames']
sheet = Image.new('RGB', (1280, 3 * 394), (20, 20, 20))
draw = ImageDraw.Draw(sheet)
font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 15)
for column, edit in enumerate((old, config)):
    reader = imageio_ffmpeg.read_frames(str(ROOT / edit['output']), pix_fmt='rgb24')
    meta = next(reader)
    for number, frame in enumerate(reader):
        if number in wanted:
            row, name = wanted[number]
            picture = Image.frombytes('RGB', tuple(meta['size']), frame)
            picture.thumbnail((640, 360))
            x, y = column * 640, row * 394
            sheet.paste(picture, (x, y))
            draw.text((x + 8, y + 366), ('BEFORE' if column == 0 else 'REVISED') + ' / ' + name,
                      font=font, fill='white')
        if number >= max(wanted):
            break
    reader.close()
sheet.save(REPORT / 'before-after.jpg', quality=93)
print(REPORT / 'before-after.jpg')
