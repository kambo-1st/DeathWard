from pathlib import Path
import json,hashlib,shutil
root=Path(__file__).resolve().parents[4]
rows=json.loads((root/'docs/reports/model-batch-15/candidates/provenance.json').read_text())
names={'suitcase-01':'survey-case','map':'story-map','evidence-revolver':'evidence-revolver','message-board':'mission-board'}
out=root/'assets/props/scene-models'
selected=[]
for row in rows:
 if row['name'] not in names:continue
 src=Path(row['output'])
 assert hashlib.sha256(src.read_bytes()).hexdigest()==row['sha256']
 dst=out/(names[row['name']]+'.glb');shutil.copy2(src,dst)
 row['runtime_path']=str(dst.relative_to(root));selected.append(row)
(out/'story-props.manifest.json').write_text(json.dumps({'selection':'A/A/A','candidate_meshes_byte_identical':True,'outputs':selected,'shared_runtime_dependency':{'path':'assets/props/scene-models/lantern-post.glb','sha256':hashlib.sha256((out/'lantern-post.glb').read_bytes()).hexdigest(),'role':'complete owned central mounting post, fitted to1.25m height/.24m footprint'}},indent=2)+'\n')
print('PASS four selected meshes staged')
