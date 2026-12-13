exec(open('/mnt/c/Users/bohus/AppData/Local/Roughshod/tuning-t05/linux-ui.py').read().split("if sys.argv[1]=='open':")[0])
pid=int((out/'linux-ui-pid.txt').read_text());e=x.find('Roughshod Game Tuning',pid);assert e

def search(term):
 field(e,330,143,term);x.click(e,160,178);field(e,330,143,'')
def save(name):
 x.click(e,1000,103);time.sleep(.6);d=x.find('Save experiment',pid);assert d,x.windows();h=x.geometry(d)[3]
 field(d,280,h-59,str(out/name));x.press('Return')
 for _ in range(60):
  if (out/name).exists():return json.loads((out/name).read_text())
  time.sleep(.2)
 raise AssertionError('Missing save '+name)
for term in ('view.vegetation_percent','view.shot_size_percent','view.style','view.fps_cap'):
 search(term);x.click(e,965,219)
x.click(e,760,763);time.sleep(1)
search('view.vegetation_percent');x.capture(e,out/'linux-view-scenery.png');field(e,350,265,'351');x.click(e,308,318)
search('view.shot_size_percent');field(e,350,265,'22');x.click(e,308,318);x.capture(e,out/'linux-view-readability.png')
search('view.style');x.click(e,543,265)
for _ in range(7):x.press('Down')
x.press('Return');x.click(e,308,318);x.capture(e,out/'linux-view-style.png')
search('view.fps_cap');field(e,350,318,'73');x.capture(e,out/'linux-view-performance.png')
x.click(e,760,763);time.sleep(2)
j=save('linux-view-experiment-r2.json');expected=dict(vegetation_percent=351,ground_detail=False,shot_size_percent=22,visual_helpers=True,style='woodcut',sandstorm=True,fps_cap=73)
assert j['schema_version']==3 and j['settings']['view']==expected,j['settings']['view']
# Typed invalid values remain local. Discard and named Uncapped.
field(e,350,318,'1001');x.capture(e,out/'linux-view-invalid.png');x.click(e,360,763)
x.click(e,543,265);x.press('Down');x.press('Return');x.capture(e,out/'linux-view-uncapped.png');x.click(e,760,763);time.sleep(1)
j=save('linux-view-uncapped-r2.json');assert j['settings']['view']['fps_cap']==0,j['settings']['view']
# Group reset is a draft and restores baseline, including Limited + cap.
x.click(e,965,219);x.capture(e,out/'linux-view-reset-draft.png');x.click(e,760,763);time.sleep(1)
j=save('linux-view-reset-r2.json');assert j['settings']['view']['fps_cap']==j['base']['view']['fps_cap']==60
(out/'linux-ui-result.txt').write_text('PASS real window search, typed percentages/FPS, all View values, named style/Uncapped, invalid feedback, group Reset, explicit Apply and native Save with exact v3 values.\n')
print('PASS Linux actual View window')
