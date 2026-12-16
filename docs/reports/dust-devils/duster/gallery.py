"""Pack the matching full-resolution views and a native-sized comparison for a playtest."""
from pathlib import Path
import csv
import json
import shutil
import sys

here = Path(__file__).resolve().parent
root, out = map(Path, sys.argv[1:])
captures = out/'characters'
captures.mkdir(parents=True, exist_ok=True)
data = {}
for os in ('win','linux'):
    with (here/(os+'-measurements.tsv')).open() as f:
        data[os] = {(r['group'],r['name']):r for r in csv.DictReader(f, delimiter='\t') if r['fire_off']=='0'}

html = ['''<!doctype html>
<html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Roughshod · Comparing the outlaws</title>
<style>
*{box-sizing:border-box}body{max-width:1280px;padding:12px 20px;margin:auto;background:#1a1918;color:#f2eade;font:16px/1.45 system-ui,sans-serif}
h1{font-size:1.55rem}h2{font-size:1.1rem;color:#ffc470;margin:1.2rem 0 .4rem}
section{display:flex;flex-wrap:wrap;gap:14px}a{color:inherit;text-decoration:none}
figure{margin:0}div{width:292px;height:176px;overflow:hidden}img{position:relative}
figcaption{padding:5px 0;font-variant-numeric:tabular-nums}
</style>
<h1>The outlaws in light and shadow</h1>
<p>Click a crop to open the full frame. The first column uses Dust Devils with Roughshod’s room sizes and roads.
The number compares brightness in the seven pixels around the figure with the figure itself. Positive means a darker outlaw.
Values near zero need a look in motion.</p>''']
for group,name,title in [
        ('span','east-end','East landing'), ('span','top-mark','Top of the chute'),
        ('visibility','coat-lamp','Beside the lantern'), ('visibility','coat-deck','Standing on the deck'),
        ('firelight','coat-near','Beside each game’s actual campfire'),
        ('visibility','coat-camp','Same distance from the bridge · the camp moves with the room layout'),
        ('underpass','pass-5','Walking under the bridge'),
        ('outlaw','walk-2','First outfit in profile'), ('outlaw-second','walk-2','Second outfit in profile')]:
    base = root/'people-browser'/('outlaw' if group=='outlaw-second' else group)/'survey'
    source = next(v for v in json.loads((base/'donor.json').read_text()) if v['name']==name)
    x,y = map(round,source['feet'])
    html.append(f'<h2>{title}</h2><section>')
    for code,label,directory,os in [('source','Dust Devils',base,'win'),
                                    ('before','Previous Windows',root/'base-win'/group,'win'),
                                    ('after','New Windows',root/'people-win'/group,'win'),
                                    ('after','New Linux',root/'people-linux'/group,'linux')]:
        suffix = 'roughshod' if code!='source' else 'source-under' if source['alpha']<1 else 'source'
        path = directory/f'{name}-{suffix}.png'
        dest = captures/f'{group}-{name}-{os}-{code}.png'
        if dest.exists():
            assert dest.read_bytes()==path.read_bytes()
        else:
            shutil.copyfile(path,dest)
        url = dest.relative_to(out).as_posix()
        gap = float(data[os][group,name][code+'_gap'])
        html.append(f'<a href="{url}"><figure><div><img src="{url}" width="1280" height="800" alt="{label} · {title}" '
                    f'style="left:{146-x}px;top:{119-y}px"></div><figcaption>{label} &nbsp; {gap:+.3f}</figcaption></figure></a>')
    html.append('</section>')
html.append('</html>')
(out/'Compare Characters.html').write_text('\n'.join(html)+'\n')
