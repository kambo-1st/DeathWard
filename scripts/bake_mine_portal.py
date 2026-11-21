#!/usr/bin/env python3
"""Extract the owned Frontier mine entrance, retaining its mesh, UVs and material."""
from pathlib import Path
import copy,hashlib,json,struct
ROOT=Path(__file__).resolve().parents[1];SOURCE=ROOT/'assets/frontier/town.glb';OUT=ROOT/'assets/props/mine-portal'
raw=SOURCE.read_bytes();size=struct.unpack_from('<I',raw,12)[0];doc=json.loads(raw[20:20+size]);binary=raw[28+size:]
manifest=json.loads((ROOT/'assets/frontier/town.manifest.json').read_text())
part=next(p['asset'] for p in manifest['placements'] if p.get('prefab')=='Prefabs/Environments/SM_Env_Mine_Entrance_01.prefab')
node=next(n for n in doc['nodes'] if n.get('name')==part);assert set(node)=={'name','mesh'}
def view(i):
 v=doc['bufferViews'][i];a=v.get('byteOffset',0);return binary[a:a+v['byteLength']]
def accessor(i):
 a=doc['accessors'][i];v=doc['bufferViews'][a['bufferView']];fmt='<'+{5126:'f',5123:'H',5125:'I'}[a['componentType']]*{'SCALAR':1,'VEC2':2,'VEC3':3}[a['type']];stride=v.get('byteStride',struct.calcsize(fmt));data=view(a['bufferView']);return [struct.unpack_from(fmt,data,a.get('byteOffset',0)+n*stride) for n in range(a['count'])]
parts=[];points=[]
for p in doc['meshes'][node['mesh']]['primitives']:
 pos=accessor(p['attributes']['POSITION']);points+=pos;parts.append((pos,accessor(p['attributes']['NORMAL']),accessor(p['attributes']['TEXCOORD_0']),accessor(p['indices']),p['material']))
lo=[min(p[i] for p in points) for i in range(3)];hi=[max(p[i] for p in points) for i in range(3)];scale=2.8/(hi[0]-lo[0]);center=[(lo[0]+hi[0])/2,lo[1],(lo[2]+hi[2])/2]
blob=bytearray();views=[];accessors=[];materials=[];images=[];textures=[];mats={};prims=[]
def append(data):
 blob.extend(b'\0'*(-len(blob)%4));views.append({'buffer':0,'byteOffset':len(blob),'byteLength':len(data)});blob.extend(data);return len(views)-1
def attribute(rows,kind):
 a={'bufferView':append(struct.pack('<'+'f'*sum(len(r) for r in rows),*(x for r in rows for x in r))),'componentType':5126,'count':len(rows),'type':kind}
 if kind=='VEC3':a.update(min=[min(r[i] for r in rows) for i in range(3)],max=[max(r[i] for r in rows) for i in range(3)])
 accessors.append(a);return len(accessors)-1
for pos,norm,uv,idx,mat in parts:
 if mat not in mats:
  mats[mat]=len(materials);m=copy.deepcopy(doc['materials'][mat]);m['doubleSided']=True;t=m['pbrMetallicRoughness']['baseColorTexture'];im=doc['images'][doc['textures'][t['index']]['source']];images.append({'bufferView':append(view(im['bufferView'])),'mimeType':im['mimeType']});t['index']=len(textures);textures.append({'source':len(images)-1});materials.append(m)
 pos=[[(p[i]-center[i])*scale for i in range(3)] for p in pos]
 attrs={'POSITION':attribute(pos,'VEC3'),'NORMAL':attribute(norm,'VEC3'),'TEXCOORD_0':attribute(uv,'VEC2')}
 accessors.append({'bufferView':append(struct.pack('<'+'I'*len(idx),*(i[0] for i in idx))),'componentType':5125,'count':len(idx),'type':'SCALAR'});prims.append({'attributes':attrs,'indices':len(accessors)-1,'material':mats[mat]})
# A dark recessed opening makes this an entrance instead of a freestanding timber frame.
# The authored frame remains intact; this small portal surface is new game geometry.
recess=[(-.92,.04,.04),(.92,.04,.04),(.92,1.88,.04),(-.92,1.88,.04)]
attrs={'POSITION':attribute(recess,'VEC3'),'NORMAL':attribute([(0,0,1)]*4,'VEC3')}
accessors.append({'bufferView':append(struct.pack('<6I',0,1,2,0,2,3)),'componentType':5125,'count':6,'type':'SCALAR'})
prims.append({'attributes':attrs,'indices':len(accessors)-1,'material':len(materials)})
materials.append({'name':'Mine darkness','doubleSided':True,'pbrMetallicRoughness':{'baseColorFactor':[.018,.014,.012,1],'roughnessFactor':1,'metallicFactor':0}})
out={'asset':{'version':'2.0','generator':'DeathWard owned Frontier mine entrance extraction'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'name':'old_mine','mesh':0}],'meshes':[{'primitives':prims}],'materials':materials,'textures':textures,'images':images,'buffers':[{'byteLength':len(blob)}],'bufferViews':views,'accessors':accessors}
encoded=json.dumps(out,separators=(',',':')).encode();encoded+=b' '*(-len(encoded)%4);blob+=b'\0'*(-len(blob)%4);glb=struct.pack('<III',0x46546c67,2,28+len(encoded)+len(blob))+struct.pack('<II',len(encoded),0x4e4f534a)+encoded+struct.pack('<II',len(blob),0x004e4942)+blob
OUT.mkdir(parents=True,exist_ok=True);(OUT/'mine-portal.glb').write_bytes(glb)
record={'source':str(SOURCE.relative_to(ROOT)),'source_sha256':hashlib.sha256(raw).hexdigest(),'source_prefab':'SM_Env_Mine_Entrance_01','asset':part,'source_bounds':[lo,hi],'dimensions':[(hi[i]-lo[i])*scale for i in range(3)],'scale':scale,'triangles':sum(len(p[3])//3 for p in parts)+2,'output_sha256':hashlib.sha256(glb).hexdigest(),'adaptation':'Uniform width2.8; centered XZ and grounded. Original authored frame mesh/material/UVs retained; two new untextured triangles provide a dark opening inside the timber, just ahead of the cliff contour.'}
(OUT/'manifest.json').write_text(json.dumps(record,indent=2)+'\n');print(json.dumps(record,indent=2))
