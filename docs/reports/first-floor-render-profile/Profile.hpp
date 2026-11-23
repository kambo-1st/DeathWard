#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <vector>
namespace floorProfile {
using Clock=std::chrono::steady_clock;
enum Tag {Renderer,World,PlayerUpdate,ParticlesPrepare,ScenePrepare,EnemyPrepare,Shadows,StaticShadow,DynamicShadow,SceneColor,EnemyColor,PostComposite,Outline,SceneTransparent,ModelLoad,ModelFile,AnimationFile,FixAnimation,PoseSampling,Pose,PoseBones,PoseVertices,PoseUpload,ModelDraw,ModelBounds,SceneLoad,SceneGenerate,RoomDecoration,GenerateCanyon,Appearance,GroundDetail,PostResize,PostShader,OutlineSilhouetteShader,OutlineCompositeShader,PostTargets,TerrainShader,WaterPrepare,TerrainUpload,SceneShader,SceneModel,Count};
inline constexpr const char* names[]{"renderer","world","player_update","particles_prepare","scene_prepare","enemy_prepare","shadows","static_shadow","dynamic_shadow","scene_color","enemy_color","post_composite","outline","scene_transparent","model_load","model_file","animation_file","fix_animation","pose_sampling","pose","pose_bones","pose_vertices","pose_upload","model_draw","model_bounds","scene_load","scene_generate","room_decoration","generate_canyon","appearance","ground_detail","post_resize","post_shader","outline_silhouette_shader","outline_composite_shader","post_targets","terrain_shader","water_prepare","terrain_upload","scene_shader","scene_model"};
struct Value{double ms=0;uint64_t calls=0;};
struct Frame{int number;std::array<Value,Count> values{};uint64_t vertices=0,uploadBytes=0;};
inline std::vector<Frame> frames;
inline Frame current{-1};
struct Scope {
 Tag tag;Clock::time_point start=Clock::now();bool ended=false;
 explicit Scope(Tag t):tag(t){}
 void end(){if(!ended){if(current.number>=0){auto &v=current.values[tag];v.ms+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();++v.calls;}ended=true;}}
 ~Scope(){end();}
};
template<class F> decltype(auto) measure(Tag tag,F&& fn){Scope scope(tag);return fn();}
inline void begin(int number){current=Frame{number};if(frames.empty())frames.reserve(480);}
inline void finish(){frames.push_back(current);current.number=-1;}
inline void write(const char *path){std::ofstream out(path);out<<std::setprecision(10)<<"frame,phase,tag,calls,ms,skin_vertices,upload_bytes\n";for(const auto &frame:frames)for(int i=0;i<Count;++i){const auto &v=frame.values[i];out<<frame.number<<','<<(frame.number<120?"warmup":"sample")<<','<<names[i]<<','<<v.calls<<','<<v.ms<<','<<frame.vertices<<','<<frame.uploadBytes<<'\n';}if(!out)throw std::runtime_error("profile write failed");}
}
