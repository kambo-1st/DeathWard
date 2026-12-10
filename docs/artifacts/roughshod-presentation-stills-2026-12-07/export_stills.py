"""Extract exact selected video frames; never changes the source trailer."""
from pathlib import Path
import hashlib,json,subprocess,zipfile
from PIL import Image,ImageDraw,ImageFont
import imageio_ffmpeg
HERE=Path(__file__).resolve().parent;ROOT=HERE.parents[2]
cfg=json.loads((HERE/'selection.json').read_text());source=ROOT/cfg['source']
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(source)==cfg['source_sha256'],'Source trailer differs from the accepted version.'
stills=cfg['stills'];assert len(stills)==6 and len({s['frame'] for s in stills})==6
ordered=sorted(stills,key=lambda s:s['frame']);expression='+'.join(f'eq(n,{s["frame"]})' for s in ordered)
cmd=[imageio_ffmpeg.get_ffmpeg_exe(),'-hide_banner','-loglevel','error','-i',str(source),'-vf',f"select='{expression}'",'-fps_mode','vfr','-frames:v',str(len(ordered)),'-f','rawvideo','-pix_fmt','rgb24','pipe:1']
frame_bytes=cfg['width']*cfg['height']*3;records={}
with (HERE/'decode.log').open('w') as err:
 proc=subprocess.Popen(cmd,stdout=subprocess.PIPE,stderr=err)
 for item in ordered:
  raw=proc.stdout.read(frame_bytes);assert len(raw)==frame_bytes,(item['file'],len(raw))
  path=HERE/item['file'];assert path.parent==HERE
  im=Image.frombytes('RGB',(cfg['width'],cfg['height']),raw);im.save(path,compress_level=6)
  with Image.open(path) as check:assert check.size==(1920,1080) and check.mode=='RGB' and check.tobytes()==raw
  records[item['file']]={'frame':item['frame'],'seconds':item['frame']/cfg['fps'],'sha256':sha(path),'decoded_rgb_sha256':hashlib.sha256(raw).hexdigest(),'bytes':path.stat().st_size}
 assert proc.wait()==0,(HERE/'decode.log').read_text()
assert sha(source)==cfg['source_sha256'],'Source video changed during export.'
font=ImageFont.truetype(str(ROOT/'assets/ui/body.ttf'),20)
sheet=Image.new('RGB',(1920,2*394),(24,24,28));draw=ImageDraw.Draw(sheet)
for i,item in enumerate(stills):
 x=(i%3)*640;y=(i//3)*394
 with Image.open(HERE/item['file']) as im:sheet.paste(im.resize((640,360),Image.Resampling.LANCZOS),(x,y))
 draw.text((x+12,y+366),f'{i+1:02d} / {item["title"]} / {item["frame"]/cfg["fps"]:.2f}s',font=font,fill='white')
sheet.save(HERE/'contact-sheet.jpg',quality=94)
manifest={'source':cfg['source'],'source_sha256':cfg['source_sha256'],'resolution':[cfg['width'],cfg['height']],'exact_decoded_frame_match':True,'images':[dict(file=s['file'],**records[s['file']]) for s in stills]}
(HERE/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
archive=HERE/'roughshod-presentation-stills.zip'
with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=1) as z:
 for name in [s['file'] for s in stills]+['README.md','selection.json','manifest.json','contact-sheet.jpg']:z.write(HERE/name,arcname=name)
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 for item in stills:assert hashlib.sha256(z.read(item['file'])).hexdigest()==records[item['file']]['sha256']
print(f'Exported six exact 1920x1080 PNG frames; ZIP verified ({archive.stat().st_size/2**20:.2f} MiB).')
