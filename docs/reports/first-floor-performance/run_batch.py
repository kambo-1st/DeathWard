from pathlib import Path
import subprocess,sys
report=Path(__file__).resolve().parent
# Run serially; rotate order so each scene occupies each position once.
for name,repeat in [('crowded',1),('entrance',1),('ordinary',1),('ordinary',2),('crowded',2),('entrance',2),('entrance',3),('ordinary',3),('crowded',3)]:
 print(f'MEASURING {name} repeat {repeat}',flush=True)
 subprocess.run([sys.executable,str(report/'run_probe.py'),name,str(repeat)],check=True)
 print(f'FINISHED {name} repeat {repeat}',flush=True)
