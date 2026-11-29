#!/usr/bin/env python3
"""Rebuild the isolated capture tool and record the editable source takes."""
import json,subprocess,sys
from pathlib import Path
here=Path(__file__).resolve().parent
config=json.loads((here/'takes.json').read_text())
subprocess.run([sys.executable,str(here/'build_capture.py')],check=True)
for take in config['takes']:
 cmd=[sys.executable,str(here/'capture.py'),take['name'],'--fps',str(config['fps']),'--width',str(config['resolution'][0]),'--height',str(config['resolution'][1])]
 for key in ('seed','room','mode','seconds','zoom','stage','yaw'):cmd += ['--'+key,str(take[key])]
 subprocess.run(cmd,check=True,start_new_session=True)
