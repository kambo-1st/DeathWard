"""Build Windows-only profiling/control binaries from current accepted objects.
Only copies under LocalAppData/Roughshod/short-dev-visibility are instrumented.
"""
from pathlib import Path
import difflib,hashlib,json,shutil,subprocess,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[4]
report=Path(__file__).resolve().parent
work=Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/short-dev-visibility')
cache=Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/gds-build/cmake')
stage=cache.parent/'source'
work.mkdir(exist_ok=True)
def win(path):return 'C:'+str(path).removeprefix('/mnt/c').replace('/','\\')
paths=['src/render/Renderer.cpp','src/render/WesternScene.cpp','src/render/CanyonScene.cpp','src/render/MissionLighting.cpp','src/render/PostProcess.cpp','src/render/SkinnedModel.cpp']
originals={p:(root/p).read_text() for p in paths}
sources=dict(originals)
def change(p,a,b,n=1):
    assert sources[p].count(a)==n,(p,a[:90],sources[p].count(a))
    sources[p]=sources[p].replace(a,b)
def scope(p,prefix,tag,gpu=None):
    s=sources[p];start=s.index(prefix);end=s.index('{',start)+1;signature=s[start:end]
    extra='\n    perf::Scope profile(perf::'+tag+');'
    if gpu:extra+='\n    perf::GpuScope gpuProfile(perf::'+gpu+');'
    change(p,signature,signature+extra)
def measure(p,expression,tag):change(p,expression,'perf::measure(perf::'+tag+', [&]{return '+expression+';})')
p='src/render/Renderer.cpp';scope(p,'void Renderer::drawWorld(','World')
for exp,tag in [('playerModel_.update(run, deathTime)','Player'),('missionEffects_.prepareMission(run,camera,playerModel_.muzzlePosition(run.player),sandstorm)','Particles'),('enemyModels_.prepare(e)','EnemyPrepare'),('drawAssetEnemies(lighting.actorShader(), lighting.texture())','EnemyColor'),('westernScene_.drawOccluders()','SceneTransparent')]:measure(p,exp,tag)
change(p,'    const auto drawAssetEnemies = [&](Shader shader, Texture2D shadowMap) {','    perf::current.assets=int(assetEnemies.size());\n    const auto drawAssetEnemies = [&](Shader shader, Texture2D shadowMap) {')
p='src/render/WesternScene.cpp';scope(p,'void WesternScene::prepare(const Arena &arena)','ScenePrepare');scope(p,'void WesternScene::draw(Vector3 focus)','SceneColor')
p='src/render/CanyonScene.cpp';scope(p,'void WesternScene::updateTerrainOcclusion()','Occlusion')
p='src/render/MissionLighting.cpp';scope(p,'void MissionLighting::prepare(','Shadows','GpuShadow');measure(p,'scenery(instanceDepth_, meshDepth_)','StaticShadow');measure(p,'actors(meshDepth_, primitiveDepth_)','DynamicShadow')
p='src/render/PostProcess.cpp';scope(p,'void PostProcess::end()','PostComposite','GpuPost');scope(p,'void PostProcess::outlineOccluded(','Outline')
p='src/render/SkinnedModel.cpp'
for prefix,tag in [('bool SkinnedModel::capturePose(','CacheCapture'),('bool SkinnedModel::restorePose(','CacheRestore'),('void SkinnedModel::applyPose(','Pose'),('bool SkinnedModel::pose(','PoseSampling'),('bool SkinnedModel::posePursuer(','PoseSampling'),('bool SkinnedModel::poseBlend(','PoseSampling'),('bool SkinnedModel::poseSequence(','PoseSampling'),('bool SkinnedModel::poseCinematic(','PoseSampling'),('void SkinnedModel::draw(','ModelDraw'),('Box SkinnedModel::bounds(','ModelBounds')]:scope(p,prefix,tag)
change(p,'    std::vector<Matrix> transforms(size_t(model.boneCount)), normals(size_t(model.boneCount));','    perf::Scope bones(perf::PoseBones);\n    std::vector<Matrix> transforms(size_t(model.boneCount)), normals(size_t(model.boneCount));')
change(p,'    for (int m = 0; m < model.meshCount; ++m) {','    bones.end();\n    for (int m = 0; m < model.meshCount; ++m) {')
change(p,'        for (int v = 0; v < mesh.vertexCount; ++v) {','        perf::current.vertices+=mesh.vertexCount;\n        perf::Scope vertices(perf::PoseVertices);\n        for (int v = 0; v < mesh.vertexCount; ++v) {')
change(p,'        rlUpdateVertexBuffer(mesh.vboId[0], mesh.animVertices, mesh.vertexCount*3*sizeof(float), 0);','        vertices.end();\n        perf::Scope uploads(perf::PoseUpload);\n        perf::current.bytes+=mesh.vertexCount*3*sizeof(float)*(mesh.animNormals?2:1);\n        rlUpdateVertexBuffer(mesh.vboId[0], mesh.animVertices, mesh.vertexCount*3*sizeof(float), 0);')
change(p,'    asset_.world=snapshot.bones;','    perf::current.bytes+=poseByteSize()-asset_.world.size()*sizeof(Transform);\n    asset_.world=snapshot.bones;')
diff=[]
for p,s in sources.items():
    s='#include "Profile.hpp"\n'+s
    (work/Path(p).name).write_text(s)
    diff.extend(difflib.unified_diff(originals[p].splitlines(True),s.splitlines(True),fromfile=p,tofile='profile-only/'+Path(p).name))
(report/'instrumentation.diff').write_text(''.join(diff))
for name in ('Profile.hpp','main.cpp'):shutil.copyfile(report/name,work/name)
ns={'m':'http://schemas.microsoft.com/developer/msbuild/2003'}
project=ET.parse(cache/'deathward_pose_cache_tests.vcxproj').getroot()
group=next(g for g in project.findall('m:ItemDefinitionGroup',ns) if 'Release' in g.attrib.get('Condition',''))
deps=group.find('m:Link/m:AdditionalDependencies',ns).text.split(';')
args=['/nologo','/c','/O2','/Ob2','/DNDEBUG','/MT','/EHsc','/std:c++20','/utf-8','/MP3','/DWIN32','/D_WINDOWS','/DPLATFORM_DESKTOP','/DGRAPHICS_API_OPENGL_33','/DDEATHWARD_PACKAGED_ASSETS','/DDEATHWARD_ASSET_DIR="'+win(stage/'assets').replace('\\','/')+'"','/I'+win(stage/'src'),'/I'+win(cache/'_deps/raylib-src/src'),'/I'+win(cache/'_deps/raylib-src/src/external/glfw/include'),'/I'+win(work)]
args += ['main.cpp']+[Path(p).name for p in paths]
(work/'compile.rsp').write_text(subprocess.list2cmdline(args))
base=[p for p in (cache/'deathward_pose_cache_tests.dir/Release').glob('*.obj') if p.name!='pose_cache_tests.obj']
base += [cache/'deathward.dir/Release/AudioSystem.obj',cache/'deathward.dir/Release/MusicDirector.obj']
for mode in ('control','profile'):
    objs=['main.obj']
    replaced={Path(p).stem for p in paths}
    for obj in base:objs.append((obj.stem+'.obj') if mode=='profile' and obj.stem in replaced else win(obj))
    if mode=='profile':objs+=['SkinnedModel.obj','MissionLighting.obj']
    libs=[win(cache/d.replace('\\','/')) if '\\' in d else d for d in deps]
    link=['/NOLOGO','/MACHINE:X64','/SUBSYSTEM:CONSOLE','/OUT:'+mode+'.exe',*objs,*libs]
    (work/(mode+'.rsp')).write_text(subprocess.list2cmdline(link))
batch='@echo off\r\ncall "C:\\Program Files\\Microsoft Visual Studio\\2022\\Community\\VC\\Auxiliary\\Build\\vcvars64.bat"\r\ncd /d "'+win(work)+'"\r\ncl.exe @compile.rsp > compile.log 2>&1\r\nif errorlevel 1 exit /b 1\r\nlink.exe @control.rsp > control-link.log 2>&1\r\nif errorlevel 1 exit /b 2\r\nlink.exe @profile.rsp > profile-link.log 2>&1\r\nif errorlevel 1 exit /b 3\r\n'
(work/'build.cmd').write_bytes(batch.encode())
manifest={'source_sha256':{p:hashlib.sha256((root/p).read_bytes()).hexdigest() for p in paths+['src/render/ActorVisibility.hpp','src/render/EnemyModels.hpp','src/render/SkinnedModel.hpp','src/render/Renderer.hpp','src/core/Game.cpp','src/core/Game.hpp','src/main.cpp']},'protected_executable_sha256':hashlib.sha256((cache/'Release/deathward.exe').read_bytes()).hexdigest(),'original_objects':{str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in base},'compile':args}
(report/'build.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(work)
