from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import difflib,hashlib,json,shlex,subprocess
root=Path(__file__).resolve().parents[3]
report=Path(__file__).resolve().parent
baseline=root/'docs/reports/first-floor-performance'
build=root/'build'
work=Path('/tmp/deathward-first-floor-render-profile');work.mkdir(exist_ok=True)
# Reconstruct the exact committed baseline entry point without rebuilding or altering its evidence.
namespace={'__file__':str(baseline/'build_probe.py')}
builder=(baseline/'build_probe.py').read_text().split("(work/'main.cpp').write_text(source)")[0]
exec(compile(builder,str(baseline/'build_probe.py'),'exec'),namespace)
main=namespace['source']
originals={p:(root/p).read_text() for p in ['src/main.cpp','src/render/Renderer.cpp','src/render/SkinnedModel.cpp','src/render/WesternScene.cpp','src/render/CanyonScene.cpp','src/render/MissionLighting.cpp','src/render/PostProcess.cpp']}
sources={**originals,'src/main.cpp':main}

def change(path,old,new,expected=1):
 s=sources[path];assert s.count(old)==expected,(path,old[:90],s.count(old));sources[path]=s.replace(old,new)
def scope(path,signature,tag):change(path,signature,signature+'\n    floorProfile::Scope profile(floorProfile::'+tag+');')
def measure(path,expression,tag):change(path,expression,'floorProfile::measure(floorProfile::'+tag+', [&]{ return '+expression+'; })')

p='src/main.cpp'
change(p,'            const auto start = std::chrono::steady_clock::now();','            floorProfile::begin(frame);\n            const auto start = std::chrono::steady_clock::now();')
change(p,'            const auto end = std::chrono::steady_clock::now();','            const auto end = std::chrono::steady_clock::now();\n            floorProfile::finish();')
change(p,'                csv.close();if(!csv)throw std::runtime_error("Cannot write frame samples");','                csv.close();if(!csv)throw std::runtime_error("Cannot write frame samples");\n                floorProfile::write((std::string(floorPerfPath)+".profile.csv").c_str());')
p='src/render/Renderer.cpp'
scope(p,'Action Renderer::draw(const Game &game) {','Renderer')
scope(p,'void Renderer::drawWorld(const Simulation &run, const Camera3D &camera, bool collisions,\n                         EntityId hoveredEnemy, float deathTime, float sandstorm) {','World')
for expression,tag in [('playerModel_.update(run, deathTime)','PlayerUpdate'),('missionEffects_.prepareMission(run,camera,playerModel_.muzzlePosition(run.player),sandstorm)','ParticlesPrepare'),('enemyModels_.prepare(e)','EnemyPrepare'),('westernScene_.draw(run.player.position)','SceneColor'),('drawAssetEnemies(lighting.actorShader(), lighting.texture())','EnemyColor')]:measure(p,expression,tag)
# These exact calls also appear for hubs; scoped timers are harmless outside the measured expedition.
change(p,'    postProcess_.end();','    floorProfile::measure(floorProfile::PostComposite,[&]{postProcess_.end();});',expected=2)
change(p,'    westernScene_.drawOccluders();','    floorProfile::measure(floorProfile::SceneTransparent,[&]{westernScene_.drawOccluders();});')
p='src/render/WesternScene.cpp'
for signature,tag in [('bool WesternScene::load(const std::filesystem::path &directory) {','SceneLoad'),('void WesternScene::prepare(const Arena &arena) {','ScenePrepare'),('void WesternScene::generate(const Arena &arena) {','SceneGenerate'),('void WesternScene::generateRoomDecorations(const Arena &arena) {','RoomDecoration')]:scope(p,signature,tag)
measure(p,'ground_.prepare(arena, groundRocks)','GroundDetail')
p='src/render/CanyonScene.cpp';scope(p,'void WesternScene::generateCanyon(const Arena &arena) {','GenerateCanyon');measure(p,'buildCanyonAppearance(arena, parameters)','Appearance')
p='src/render/MissionLighting.cpp'
scope(p,'void MissionLighting::prepare(const Camera3D &camera, const std::function<void(Shader, Shader)> &scenery,\n                              const std::function<void(Shader, Shader)> &actors) {','Shadows')
measure(p,'scenery(instanceDepth_, meshDepth_)','StaticShadow');measure(p,'actors(meshDepth_, primitiveDepth_)','DynamicShadow')
p='src/render/PostProcess.cpp';scope(p,'void PostProcess::resize(int width, int height) {','PostResize')
# Find the signature without relying on multiline wrapping.
s=sources[p];start=s.index('void PostProcess::outlineOccluded(');end=s.index('{',start)+1;scope(p,s[start:end],'Outline')
p='src/render/SkinnedModel.cpp'
for prefix,tag in [('bool SkinnedModel::load(','ModelLoad'),('void SkinnedModel::correctAnimationScale(','FixAnimation'),('void SkinnedModel::applyPose(','Pose'),('bool SkinnedModel::pose(','PoseSampling'),('bool SkinnedModel::posePursuer(','PoseSampling'),('bool SkinnedModel::poseBlend(','PoseSampling'),('bool SkinnedModel::poseSequence(','PoseSampling'),('bool SkinnedModel::poseCinematic(','PoseSampling'),('void SkinnedModel::draw(','ModelDraw'),('Box SkinnedModel::bounds(','ModelBounds')]:
 s=sources[p];start=s.index(prefix);end=s.index('{',start)+1;scope(p,s[start:end],tag)
measure(p,'LoadModel(path.string().c_str())','ModelFile');measure(p,'LoadModelAnimations(path.string().c_str(), &count)','AnimationFile')
change(p,'    std::vector<Matrix> transforms(size_t(model.boneCount)), normals(size_t(model.boneCount));','    floorProfile::Scope bonesProfile(floorProfile::PoseBones);\n    std::vector<Matrix> transforms(size_t(model.boneCount)), normals(size_t(model.boneCount));')
change(p,'    for (int m = 0; m < model.meshCount; ++m) {','    bonesProfile.end();\n    for (int m = 0; m < model.meshCount; ++m) {')
change(p,'        for (int v = 0; v < mesh.vertexCount; ++v) {','        floorProfile::current.vertices+=mesh.vertexCount;\n        floorProfile::Scope verticesProfile(floorProfile::PoseVertices);\n        for (int v = 0; v < mesh.vertexCount; ++v) {')
change(p,'        rlUpdateVertexBuffer(mesh.vboId[0], mesh.animVertices, mesh.vertexCount*3*sizeof(float), 0);','        verticesProfile.end();\n        floorProfile::Scope uploadsProfile(floorProfile::PoseUpload);\n        floorProfile::current.uploadBytes+=mesh.vertexCount*3*sizeof(float)*(mesh.animNormals?2:1);\n        rlUpdateVertexBuffer(mesh.vboId[0], mesh.animVertices, mesh.vertexCount*3*sizeof(float), 0);')
# Split the first-draw stalls into resource compilation/allocation and geometry work.
p='src/render/PostProcess.cpp'
scope(p,'RenderTexture2D target(int width, int height, bool depth) {','PostTargets')
measure(p,'loadWorldShader(nullptr, Composite)','PostShader');measure(p,'loadWorldShader(nullptr, Filter)','PostShader')
measure(p,'loadWorldShader(SilhouetteVertex, Silhouette)','OutlineSilhouetteShader')
measure(p,'loadWorldShader(nullptr, Outline)','OutlineCompositeShader')
p='src/render/CanyonScene.cpp'
measure(p,'loadWorldShader(TerrainVertex, fragment.c_str())','TerrainShader')
measure(p,'water_.prepare(field,arena.rails?&arena.rails->bounds:nullptr)','WaterPrepare')
measure(p,'UploadMesh(&mesh, false)','TerrainUpload')
p='src/render/WesternScene.cpp'
measure(p,'loadWorldShader(VertexShader, fragment.c_str())','SceneShader')
measure(p,'LoadModel((directory / "western.glb").string().c_str())','SceneModel')
flags={line.split(' = ',1)[0]:shlex.split(line.split(' = ',1)[1]) for line in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in line}
objects={};diffs=[]
for path,source in sources.items():
 name=Path(path).stem
 source='#include "'+str(report/'Profile.hpp')+'"\n'+source
 target=work/(name+'.cpp');target.write_text(source);objects[path]=work/(name+'.o')
 diffs.extend(difflib.unified_diff(originals[path].splitlines(True),source.splitlines(True),fromfile=path,tofile='temporary/'+name+'.cpp'))
(report/'instrumentation.diff').write_text(''.join(diffs))
def compile_one(path):
 target=work/(Path(path).stem+'.cpp');obj=objects[path]
 with (report/(target.stem+'-build.log')).open('w') as log:
  subprocess.run(['/usr/bin/c++',*flags['CXX_DEFINES'],*flags['CXX_INCLUDES'],*flags['CXX_FLAGS'],'-c',str(target),'-o',str(obj)],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
with ThreadPoolExecutor(max_workers=3) as pool:list(pool.map(compile_one,sources))
link=shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text())
for path,obj in objects.items():
 original='CMakeFiles/deathward.dir/'+path+'.o'
 if original in link:link[link.index(original)]=str(obj)
 else:link.insert(link.index('libdeathward_core.a'),str(obj))
binary=work/'deathward-profile';link[link.index('-o')+1]=str(binary)
with (report/'link.log').open('w') as log:subprocess.run(link,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
manifest={'commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),'binary':str(binary),'binary_sha256':hashlib.sha256(binary.read_bytes()).hexdigest(),'production_binary_sha256':hashlib.sha256((build/'deathward').read_bytes()).hexdigest(),'source_sha256':{p:hashlib.sha256(s.encode()).hexdigest() for p,s in originals.items()},'link':link,'flags':flags}
(report/'build.json').write_text(json.dumps(manifest,indent=2)+'\n');print(binary)
