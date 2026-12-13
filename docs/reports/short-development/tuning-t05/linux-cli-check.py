exec(open('/mnt/c/Users/bohus/AppData/Local/Roughshod/tuning-t05/linux-ui.py').read().split("if sys.argv[1]=='open':")[0])
pid=int((out/'linux-cli-pid.txt').read_text());e=x.find('Roughshod Game Tuning',pid);assert e
x.click(e,1000,103);time.sleep(.6);d=x.find('Save experiment',pid);assert d
field(d,280,x.geometry(d)[3]-59,str(out/'linux-cli-export.json'));x.press('Return')
for _ in range(60):
 if (out/'linux-cli-export.json').exists():break
 time.sleep(.2)
a=json.loads((out/'linux-view-experiment-r2.json').read_text());b=json.loads((out/'linux-cli-export.json').read_text());a['settings']['view']['fps_cap']=91;a['settings']['view']['style']='cel';assert a==b
(out/'linux-cli-result.txt').write_text('PASS fresh native CLI imports complete v3 file; explicit --fps-cap 91 and --style cel override only those selected fields; saved baseline and all other settings remain exact.\n');print('PASS Linux CLI precedence')
