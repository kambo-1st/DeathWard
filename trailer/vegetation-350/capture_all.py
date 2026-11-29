#!/usr/bin/env python3
import json,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
if not Path('/tmp/roughshod-weather-trailer/capture').exists():
 subprocess.run(['python3','trailer/weather-cut/build_capture.py'],cwd=ROOT,check=True,start_new_session=True)
for take in json.loads((Path(__file__).parent/'takes.json').read_text())['takes']:
 cmd=['python3','trailer/vegetation-350/capture.py',take['name']]
 for k,v in take.items():
  if k!='name':cmd+=['--'+k,str(v)]
 subprocess.run(cmd,cwd=ROOT,check=True,start_new_session=True)
