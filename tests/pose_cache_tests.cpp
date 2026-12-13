#include "render/Renderer.hpp"
#include "render/MissionLighting.hpp"
#include "core/ExhibitionConfig.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "platform/Assets.hpp"
#include "rlgl.h"
#include <cstring>
#include <iostream>
#include <chrono>
using namespace dw;
namespace {
void check(bool value,const char *message){if(!value)throw std::runtime_error(message);}
bool same(const Box &a,const Box &b){return std::memcmp(&a,&b,sizeof(Box))==0;}
bool same(const SkinnedModel::PoseSnapshot &a,const SkinnedModel::PoseSnapshot &b){
    if(a.bones.size()!=b.bones.size()||a.meshes.size()!=b.meshes.size())return false;
    if(std::memcmp(a.bones.data(),b.bones.data(),a.bones.size()*sizeof(Transform)))return false;
    for(size_t i=0;i<a.meshes.size();++i)
        if(a.meshes[i].positions!=b.meshes[i].positions||a.meshes[i].normals!=b.meshes[i].normals)return false;
    return true;
}
std::vector<Color> pixels(const std::filesystem::path &path={}){
    rlDrawRenderBatchActive();Image image=LoadImageFromScreen();
    if(!path.empty())check(ExportImage(image,path.string().c_str()),"capture export");
    Color *data=LoadImageColors(image);std::vector<Color> out(data,data+image.width*image.height);
    UnloadImageColors(data);UnloadImage(image);return out;
}
void equalPixels(const std::vector<Color> &a,const std::vector<Color> &b){
    check(a.size()==b.size()&&std::memcmp(a.data(),b.data(),a.size()*sizeof(Color))==0,"cached and original render pixels differ");
}
void snapshots(){
    SkinnedModel model,other;const auto path=sourceAssetDirectory()/"enemies/western/thug.glb";
    check(model.load(path)&&other.load(path),"snapshot model load");
    model.posePursuer(.41,.21,1,.6);SkinnedModel::PoseSnapshot a,b,restored;check(model.capturePose(a),"capture A");
    const auto box=model.bounds({1,2,3},{1,0,1},2);
    const auto neck=model.jointPosition("Neck",{}, {},{0,0,1},1);check(neck.has_value(),"neck joint present");
    model.posePursuer(.84,.72,1,1);check(model.capturePose(b)&&!same(a,b),"distinct actor poses");
    auto invalid=a;invalid.meshes.back().normals.clear();
    check(!model.restorePose(invalid),"malformed snapshot rejected");model.capturePose(restored);check(same(b,restored),"failed restore is atomic");
    check(!other.restorePose(a),"other model cannot use snapshot");
    check(model.restorePose(a)&&model.capturePose(restored)&&same(a,restored),"bones vertices normals restored exactly");
    check(same(box,model.bounds({1,2,3},{1,0,1},2)),"exact picking bounds restored");
    const auto joint=model.jointPosition("Neck",{}, {},{0,0,1},1);check(joint&&std::memcmp(&*joint,&*neck,sizeof(Vector3))==0,"exact effect joint restored");
    model.unload();check(!model.restorePose(a),"unloaded snapshot rejected");
    check(model.load(path)&&!model.restorePose(a),"reloaded generation rejects snapshot");
    model.unload();other.unload();std::cout<<"PASS exact pose/bounds/effect joints; malformed/foreign/unloaded/reloaded rejection\n";
}
std::vector<Enemy> actors(){
    std::vector<Enemy> list;
    for(int type:{85,13,18,222,14,249,10,10,11,11,244,67,20,23})for(int copy=0;copy<2;++copy){
        Enemy e;e.id=EntityId(list.size()+1);e.kind=(type==67||type==20)?EnemyKind::Boss:EnemyKind::Monster;
        e.monster=monsterId(type,(type==10||type==11)?int(list.size()/2)%2:0);e.age=.17f+copy*.91f;
        e.position={float(int(list.size())%7-3)*3, .85f,float(int(list.size())/7-2)*3};
        e.facing=unit(Vector3{1,0,float(copy?1:-1)});e.velocity={float(copy+1),0,1};
        if(type==10){e.gaper.emplace();e.gaper->eyeOpenness=copy?.8f:.2f;e.gaper->walkPhase=copy?.7f:.2f;}
        if(type==11){e.headless.emplace();e.headless->animationTicks=copy+3;}
        if(type==244){e.roundWorm.emplace();e.roundWorm->phase=RoundWormPhase::DigOut;e.roundWorm->frame=copy?38:9;}
        if(type==67){e.duke.emplace();e.duke->state=copy?13:14;e.duke->frame=22;}
        if(type==20){e.monstro.emplace();e.monstro->action=copy?MonstroAction::Spit:MonstroAction::JumpDown;e.monstro->frame=22;e.lift=copy?0:1;}
        if(type==23)e.state=copy?EnemyState::Charging:EnemyState::Ready;
        if(copy){e.champion=3;e.championVisual=1.2f;e.championTint={190,135,210,255};e.statuses.emplace();e.statuses->slow=2;e.statuses->visualScale=.9f;}
        if(type==18&&copy)e.flash=.1f;
        list.push_back(e);
    }
    return list;
}
void enemyPasses(const std::filesystem::path &out){
    EnemyModels models;MissionLighting light;auto list=actors();
    const Camera3D camera{{23,30,27},{0,0,0},{0,1,0},32,CAMERA_ORTHOGRAPHIC};
    for(auto &e:list)check(models.prepare(e),"all eleven animated slots load");
    auto draw=[&](bool cached,const char *name){
        models.setPoseCacheEnabled(cached);
        BeginDrawing();ClearBackground({40,42,45,255});
        {
            auto scope=models.beginPoseFrame();
            light.prepare(camera,[](Shader,Shader){},[&](Shader shader,Shader){for(auto &e:list)models.draw(e,shader);});
            BeginMode3D(camera);
            for(auto &e:list)models.draw(e,light.actorShader(),light.texture());
            // Reverse ordering forces shared mesh restoration, including neck effects.
            for(auto it=list.rbegin();it!=list.rend();++it)models.drawEffects(*it);
            EndMode3D();
        }
        auto image=pixels(out/name);EndDrawing();return image;
    };
    for(int frame=0;frame<4;++frame){
        const auto plain=draw(false,"actors-control.png");const auto originalCalls=models.poseCacheStats().deformations;
        const auto cached=draw(true,"actors-cache.png");equalPixels(plain,cached);
        const auto stats=models.poseCacheStats();check(stats.deformations==list.size()&&stats.hits>0&&stats.deformations<originalCalls,"one deformation per actor across passes");
        std::vector<Box> reference;models.setPoseCacheEnabled(false);
        for(auto &e:list){auto b=models.bounds(e);check(b.has_value(),"actor picking bounds");reference.push_back(*b);}
        models.setPoseCacheEnabled(true);
        {auto scope=models.beginPoseFrame();for(int pass=0;pass<3;++pass)for(size_t i=0;i<list.size();++i)
            check(same(*models.bounds(list[i]),reference[i]),"exact cached picking bounds after shared-model overwrite");}
        // Same actor address and ID with changed pose on the next frame.
        for(auto &e:list){e.age+=.13f;e.velocity.x+=.1f;if(e.gaper)e.gaper->walkPhase+=.04f;if(e.monstro)++e.monstro->frame;if(e.duke)++e.duke->frame;}
    }
    // ID collisions at different addresses, overflow fallback and subsequent hit.
    std::vector<Enemy> crowded(EnemyModels::MaxCachedActors+3,list.front());
    for(size_t i=0;i<crowded.size();++i){crowded[i].age=float(i)*.09f;crowded[i].position.x=float(i);}
    std::vector<Box> reference;models.setPoseCacheEnabled(false);for(auto &e:crowded)reference.push_back(*models.bounds(e));
    models.setPoseCacheEnabled(true);
    {auto scope=models.beginPoseFrame();for(int pass=0;pass<2;++pass)for(size_t i=0;i<crowded.size();++i)
        check(same(reference[i],*models.bounds(crowded[i])),"overflow/duplicate ID bounds exact");}
    auto stats=models.poseCacheStats();check(stats.entries==EnemyModels::MaxCachedActors&&stats.bytes<=EnemyModels::MaxCachedPoseBytes&&stats.deformations==crowded.size()+3,"bounded cache with uncached overflow");
    models.unload();check(models.prepare(list.front()),"cache model reload");
    {auto scope=models.beginPoseFrame();check(models.bounds(list.front()).has_value(),"reloaded actor bounds");}
    check(models.poseCacheStats().deformations==1,"reload computes fresh pose");
    models.unload();light.unload();std::cout<<"PASS 28 actors/11 slots: exact lit pixels, shadow and colour poses, joints, picking, next-frame changes, duplicate IDs and overflow\n";
}
void gameplay(const std::filesystem::path &out){
    const auto temporary=std::filesystem::temp_directory_path()/("roughshod-cache-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Game game(temporary/"campaign.save");game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");game.seedText=exhibitionSeed();game.enableExhibition(false);game.perform(Action::ExhibitionPlay);
    check(game.run&&!game.run->godMode,"ordinary GDS fixture");Renderer renderer;
    auto state=[&](){return encodeExpedition(*game.run,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);};
    auto draw=[&](bool cached,const char *name){renderer.setEnemyPoseCacheEnabled(cached);BeginDrawing();renderer.draw(game);auto image=pixels(out/name);EndDrawing();return image;};
    for(int room:{0,2})for(bool helpers:{false,true}){
        game.run->jumpDebug(room);game.updateCamera(10);game.visualSettings.visualHelpers=helpers;
        // Warm resource loading and all render-owned effects, without stepping combat.
        for(int i=0;i<4;++i)draw(false,"warm.png");
        auto before=state();const auto control=draw(false,"game-control.png");const auto calls=renderer.enemyPoseCacheStats().deformations;
        equalPixels(control,draw(true,"game-cache.png"));auto stats=renderer.enemyPoseCacheStats();
        check(state()==before,"rendering preserves exact gameplay snapshot");
        check(stats.hits>0&&stats.deformations<calls,"actual renderer reuses poses");
        std::cout<<"PASS room="<<room+1<<" helpers="<<helpers<<" deformations="<<calls<<" -> "<<stats.deformations<<" hits="<<stats.hits<<" cache_bytes="<<stats.bytes<<" exact pixels/state\n";
    }
    game.visualSettings.visualHelpers=false;
    for(int sample=0;sample<12;++sample){
        for(int tick=0;tick<10;++tick)game.run->step(Input{});
        const auto before=state();draw(false,"moving-control-warm.png");
        const auto plain=draw(false,"moving-control.png");equalPixels(plain,draw(true,"moving-cache.png"));
        check(state()==before,"animated renders preserve simulation exactly");
    }
    std::cout<<"PASS 120 simulation steps with 12 exact moving-frame comparisons\n";
    renderer.unload();std::filesystem::remove_all(temporary);
}
}
int main(int argc,char **argv){try{
    const std::filesystem::path out=argc>1?argv[1]:"artifacts/pose-cache";std::filesystem::create_directories(out);
    SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Pose cache equivalence");SetTargetFPS(0);
    check(IsWindowReady(),"graphics available");snapshots();enemyPasses(out);gameplay(out);CloseWindow();return 0;
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';CloseWindow();return 1;}}
