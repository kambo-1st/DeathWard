#pragma once
#include "raylib.h"
#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>
namespace perf {
using Clock=std::chrono::steady_clock;
enum Tag {Update,Render,World,Player,Particles,ScenePrepare,Occlusion,Shadows,StaticShadow,DynamicShadow,SceneColor,EnemyPrepare,EnemyColor,PostComposite,Outline,PoseSampling,Pose,PoseBones,PoseVertices,PoseUpload,ModelDraw,ModelBounds,SceneTransparent,Present,Audio,Frame,Pick,CacheCapture,CacheRestore,Count};
inline constexpr const char *names[]{"update","renderer","world","player_update","particles","scene_prepare","terrain_occlusion","shadows","static_shadow","dynamic_shadow","scene_color","enemy_prepare","enemy_color","post_composite","outline","pose_sampling","pose","pose_bones","pose_vertices","pose_upload","model_draw","model_bounds","scene_transparent","present","audio","frame","pick","cache_capture","cache_restore"};
enum GpuTag {GpuFrame,GpuShadow,GpuPost,GpuCount};
inline constexpr const char *gpuNames[]{"gpu_frame_timeline","gpu_shadow_timeline","gpu_post_timeline"};
struct Value {double ms=0;uint64_t calls=0;};
struct Row {int frame=-1,active=0,assets=0,projectiles=0;float hp=0;std::array<Value,Count> values{};std::array<bool,GpuCount> gpu{};uint64_t vertices=0,bytes=0,cacheRequests=0,cacheHits=0,deformations=0,cacheBytes=0,considered=0,retained=0,skipped=0,shadowOnly=0;};
inline bool detailed=true,gpuEnabled=true;
inline Row current;
inline std::vector<Row> rows;
inline std::vector<unsigned> queries;
using Gen=void(*)(int,unsigned*);using Counter=void(*)(unsigned,unsigned);using Result=void(*)(unsigned,unsigned,uint64_t*);using Finish=void(*)();
inline Counter counter=nullptr;inline Result result=nullptr;inline Finish finishGpu=nullptr;
struct Scope {
    Tag tag;bool active,ended=false;Clock::time_point start;
    explicit Scope(Tag t,bool always=false):tag(t),active(current.frame>=0&&(detailed||always)){if(active)start=Clock::now();}
    void end(){if(active&&!ended){auto &v=current.values[tag];v.ms+=std::chrono::duration<double,std::milli>(Clock::now()-start).count();++v.calls;}ended=true;}
    ~Scope(){end();}
};
template<class F>decltype(auto) measure(Tag tag,F&& fn){Scope s(tag);return fn();}
struct GpuScope {
    GpuTag tag;bool active;
    explicit GpuScope(GpuTag t):tag(t),active(gpuEnabled&&current.frame>=0){if(active){counter(queries.at((current.frame*GpuCount+tag)*2),0x8E28);current.gpu[tag]=true;}}
    void end(){if(active){counter(queries.at((current.frame*GpuCount+tag)*2+1),0x8E28);active=false;}}
    ~GpuScope(){end();}
};
inline void initialize(int frames,bool profile,bool gpu) {
    detailed=profile;gpuEnabled=gpu;
    rows.reserve(frames);queries.resize(frames*GpuCount*2);
    if(!gpu)return;
    auto gen=reinterpret_cast<Gen>(glfwGetProcAddress("glGenQueries"));
    counter=reinterpret_cast<Counter>(glfwGetProcAddress("glQueryCounter"));
    result=reinterpret_cast<Result>(glfwGetProcAddress("glGetQueryObjectui64v"));
    finishGpu=reinterpret_cast<Finish>(glfwGetProcAddress("glFinish"));
    if(!gen||!counter||!result||!finishGpu)throw std::runtime_error("GPU timestamp queries unavailable");
    gen(int(queries.size()),queries.data());
}
inline void begin(int frame){current=Row{};current.frame=frame;}
inline void finish(){rows.push_back(current);current.frame=-1;}
inline void write(const std::string &path,int warmup){
    if(gpuEnabled)finishGpu(); // Resolve only after all timed samples; no per-frame GPU waits.
    std::ofstream out(path);out<<std::setprecision(10)<<"frame,phase,tag,calls,ms,active_enemies,asset_enemies,projectiles,hp,skin_vertices,upload_bytes,cache_requests,cache_hits,deformations,cache_bytes,considered,retained,skipped,shadow_only\n";
    for(const auto &r:rows){
        auto line=[&](const char *name,int calls,double ms){out<<r.frame<<','<<(r.frame<warmup?"warmup":"sample")<<','<<name<<','<<calls<<','<<ms<<','<<r.active<<','<<r.assets<<','<<r.projectiles<<','<<r.hp<<','<<r.vertices<<','<<r.bytes<<','<<r.cacheRequests<<','<<r.cacheHits<<','<<r.deformations<<','<<r.cacheBytes<<','<<r.considered<<','<<r.retained<<','<<r.skipped<<','<<r.shadowOnly<<'\n';};
        for(int i=0;i<Count;++i)line(names[i],int(r.values[i].calls),r.values[i].ms);
        for(int i=0;i<GpuCount;++i)if(r.gpu[i]){uint64_t a=0,b=0;result(queries[(r.frame*GpuCount+i)*2],0x8866,&a);result(queries[(r.frame*GpuCount+i)*2+1],0x8866,&b);line(gpuNames[i],1,double(b-a)/1e6);}
    }
    if(!out)throw std::runtime_error("Cannot write profiling CSV");
}
}
