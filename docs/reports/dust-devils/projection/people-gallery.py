"""Display the three contrast reversals using original screenshots at native size."""
from pathlib import Path
import csv
import json
import shutil
import sys
from html import escape

root, out = map(Path, sys.argv[1:])
captures = out/'captures'
captures.mkdir(parents=True, exist_ok=True)
with Path(__file__).with_name('characters.tsv').open() as f:
    data = {row['name']:row for row in csv.DictReader(f, delimiter='\t')}
html = ['''<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Roughshod · Character contrast</title>
<style>
*{box-sizing:border-box}body{max-width:1280px;padding:12px 20px;margin:auto;background:#1a1918;color:#f2eade;font:16px/1.45 system-ui,sans-serif}
h1{font-size:1.55rem}h2{font-size:1.1rem;color:#ffc470;margin:1.2rem 0 .4rem}
section{display:flex;flex-wrap:wrap;gap:14px}a{color:inherit;text-decoration:none}
figure{margin:0}div{width:292px;height:176px;overflow:hidden}img{position:relative}
figcaption{padding:5px 0}
</style>
<h1>Three places to check in motion</h1>
<p>Each row shows the same pose on the original floor, then the same room and road dimensions in three renderers. Click a crop for the whole frame. A positive gap means the figure is darker than its surroundings. A negative gap means it is lighter.</p>''']
for name,title in (('east-end','East landing'),('top-mark','Top of the chute'),('coat-lamp','Outlaw beside the lantern')):
    row=data[name]
    group=row['group']
    base=root/'people-browser'/group
    source=next(v for v in json.loads((base/'donor.json').read_text()) if v['name']==name)
    x,y=map(round,source['feet'])
    html.append(f'<h2>{title}</h2><section>')
    for code,label,directory in [('original','Dust Devils',base),('fitted','Fitted Dust Devils',base/'survey'),
                                 ('win','Windows',root/'people-win'/group),('linux','Linux',root/'people-linux'/group)]:
        suffix = 'roughshod' if code in ('win','linux') else 'source-under' if source['alpha'] < 1 else 'source'
        path = directory/f'{name}-{suffix}.png'
        dest = captures/f'{name}-{code}.png'
        if dest.exists():
            assert dest.read_bytes()==path.read_bytes()
        else:
            shutil.copyfile(path,dest)
        url=escape(dest.relative_to(out).as_posix())
        gap=float(row[code+'_gap'])
        html.append(f'<a href="{url}"><figure><div><img src="{url}" width="1280" height="800" alt="{label} · {title}" '
                    f'style="left:{146-x}px;top:{119-y}px"></div><figcaption>{label} · Gap {gap:+.2f}</figcaption></figure></a>')
    html.append('</section>')
html.append('</html>')
(out/'Compare Characters.html').write_text('\n'.join(html)+'\n')
