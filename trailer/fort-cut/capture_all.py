#!/usr/bin/env python3
"""Rebuild the separate capture tool and record the three original Fort Mercy views."""
import json,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[2]
subprocess.run(['python3','trailer/fort-cut/build_capture.py'],cwd=root,check=True,start_new_session=True)
for name in json.loads((root/'trailer/fort-cut/fort-shots.json').read_text())['shots']:
 subprocess.run(['python3','trailer/fort-cut/capture.py',name],cwd=root,check=True,start_new_session=True)
