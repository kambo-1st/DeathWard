from pathlib import Path
import subprocess,json
root=Path.cwd()
script=(root/'scripts/persistence/generate-fields.py').read_text().split('identity=hashlib')[0]
old=subprocess.check_output(['git','show','HEAD:src/combat/Simulation.hpp'],text=True)
header=str(root/'src/combat/Simulation.hpp')
prior=script.replace("unsaved_files=[('snapshot-fields.cpp',", "unsaved_files=[(header,old),('snapshot-fields.cpp',")
results=[]
for src in (prior,script):
    scope={'__file__':str(root/'scripts/persistence/generate-fields.py'),'header':header,'old':old}
    exec(src,scope);results.append(dict(scope['manifest']))
for name,fields in results[0].items():
    if fields!=results[1].get(name):print(name,[(a,b) for a,b in zip(fields,results[1][name]) if a!=b])
