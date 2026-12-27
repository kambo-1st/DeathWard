#include "render/TownScene.hpp"
#include "render/PostProcess.hpp"
#include "raymath.h"
#include "combat/Simulation.hpp"
#include <iostream>
#include <stdexcept>
using namespace dw;
void check(bool ok, const char *message) { if (!ok) throw std::runtime_error(message); }
int changed(Image a, Image b) {
    auto ca = LoadImageColors(a), cb = LoadImageColors(b);
    int count = 0;
    for (int i=0;i<a.width*a.height;++i)
        if (std::abs(int(ca[i].r)-cb[i].r)+std::abs(int(ca[i].g)-cb[i].g)+std::abs(int(ca[i].b)-cb[i].b)>12) ++count;
    UnloadImageColors(ca); UnloadImageColors(cb);
    return count;
}
int main() {
    try {
        SetTraceLogLevel(LOG_WARNING);
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(960,720,"Particle verification");
        TownScene scene;
        check(scene.load(),"Town and effects load");
        check(scene.effects().loaded() && scene.effects().attachmentCount() >= 5,"Campfire props have effects");
        auto document=scene.document();
        auto found=std::find_if(document.assets.begin(),document.assets.end(),[](const auto &a){return a.label=="SM_Env_CampFire_01";});
        check(found!=document.assets.end(),"Original stone-ring fireplace found");
        const auto asset=size_t(found-document.assets.begin());
        document.instances.clear();document.groups.clear();document.paths.clear();
        document.instances.push_back({asset,MatrixIdentity(),"fire-test"});
        scene.applyDocument(document);
        check(scene.effects().attachmentCount()==5,"Exactly five layers attached to one fire");
        ObjectAnimationSystem clock;
        clock.reset(document);
        Camera3D camera{{2.7f,2.3f,3.4f},{0,.5f,0},{0,1,0},38,CAMERA_PERSPECTIVE};
        PostProcess post;
        const auto render=[&](bool effects,bool wall,bool graded=false){
            scene.applyAnimation(clock);
            scene.prepareLighting(camera);
            BeginDrawing();
            if(graded)post.begin({43,48,55,255},distance(camera.position,camera.target));
            else ClearBackground({43,48,55,255});
            BeginMode3D(camera);
            DrawPlane({0,-.11f,0},{30,30},{110,89,66,255});
            scene.draw(camera.target);
            if(wall)DrawCube({0,1,1.4f},12,6,.3f,{65,74,82,255});
            if(effects)scene.drawEffects(camera);
            EndMode3D();
            if(graded)post.end();
            auto image=LoadImageFromScreen();
            EndDrawing();return image;
        };
        auto off=render(false,false),on=render(true,false);
        check(scene.effects().particleCount()>20 && scene.effects().particleCount()<150,"Expected fire population");
        check(changed(off,on)>200,"Imported flames and textured layers actually render");
        auto repeated=render(true,false);
        check(changed(on,repeated)==0,"Paused particle render is identical");
        auto hiddenOff=render(false,true),hiddenOn=render(true,true);
        check(changed(hiddenOff,hiddenOn)==0,"Opaque geometry fully hides particles");
        for(int i=0;i<45;++i)clock.update(1.f/60,[](Vector3){return 0.f;});
        auto moved=render(true,false);
        check(changed(on,moved)>150,"Fire visibly animates without needing player interaction");
        auto graded=render(true,false,true);
        std::filesystem::create_directories("artifacts");
        ExportImage(graded,"artifacts/fireplace-poc-closeup.png");
        ExportImage(on,"artifacts/fireplace-poc-raw.png");
        for(auto image:{off,on,repeated,hiddenOff,hiddenOn,moved,graded})UnloadImage(image);
        document.instances[0].transform=MatrixMultiply(MatrixScale(1.5f,1.5f,1.5f),MatrixTranslate(4,0,2));
        scene.applyDocument(document);clock.reset(document);scene.applyAnimation(clock);scene.prepareLighting(camera);
        auto light=scene.effects().lights().front();
        check(distance(light.position,{3.805f,.66f,2})<.001f && std::abs(light.range-6)<.001f,
              "Particle attachment and light follow editor translation and scale");
        document.instances.push_back({asset,MatrixTranslate(-3,0,0),"fire-copy"});scene.applyDocument(document);
        check(scene.effects().attachmentCount()==10,"Editor duplication duplicates effects");
        document.instances.erase(document.instances.begin());scene.applyDocument(document);
        check(scene.effects().attachmentCount()==5,"Editor deletion removes effects");
        check(scene.load(TownScene::assetDirectory(HubKind::Frontier)),"Frontier effects load on hub switch");
        check(scene.effects().attachmentCount()==22,"Six Frontier campfires bind once each; cooking pots add no duplicate fire");
        ParticleEffects effects;
        check(effects.load(),"All imported combat textures and meshes load");
        Simulation mission(1866,1,{});
        mission.arena=Arena{};mission.player.position={0,.85f,8};
        Camera3D combatCamera{{9,10,14},{0,1,0},{0,1,0},38,CAMERA_PERSPECTIVE};
        const auto combatRender=[&](bool draw,bool wall){
            effects.prepareMission(mission,combatCamera,{0,1,0});
            BeginDrawing();ClearBackground({43,48,55,255});BeginMode3D(combatCamera);
            DrawPlane({0,0,0},{40,40},{130,103,72,255});
            if(wall)DrawCube({0,3,4},30,15,.4f,{65,74,82,255});
            if(draw)effects.draw(combatCamera);
            EndMode3D();auto result=LoadImageFromScreen();EndDrawing();return result;
        };
        mission.particleEffect(ParticleEffect::Explosion,{0,.2f,0});
        mission.particleBursts.back().age=.18f;
        auto plain=combatRender(false,false),blast=combatRender(true,false);
        check(effects.count("blastfire")>0 && effects.count("blastsmoke")>0 && effects.count("blastrock")>0,
              "Explosion contains fire, smoke and imported debris layers");
        check(changed(plain,blast)>100,"Layered dynamite effect actually renders");
        ExportImage(blast,"artifacts/particle-explosion.png");
        auto blastRepeat=combatRender(true,false);
        check(changed(blast,blastRepeat)==0,"A paused combat effect renders identically");
        auto coverOff=combatRender(false,true),coverOn=combatRender(true,true);
        check(changed(coverOff,coverOn)==0,"Combat particles obey opaque depth");
        mission.particleBursts.clear();
        for(int n=0;n<5;++n) {
            mission.particleEffect(ParticleEffect(int(ParticleEffect::Stone)+n),{float(n-2)*2,1,0},{0,1,0});
            mission.particleBursts.back().age=.14f;
        }
        auto impacts=combatRender(true,false);
        check(effects.count("woodchip")>0 && effects.count("spark")>0 && effects.count("flesh")>0,
              "Wood atlas, sparks and enemy hit puffs render");
        ExportImage(impacts,"artifacts/particle-impacts.png");
        for(auto picture:{blast,blastRepeat,coverOff,coverOn,impacts})UnloadImage(picture);
        mission.particleBursts.clear();effects.prepareMission(mission,combatCamera,{0,1,0});
        check(effects.count("canyondust")==0,"Mine has no canyon weather");
        const Vector3 at{0,.85f,0},contact{.3f,.85f,0};
        mission.combatBursts={{CombatBurst::Dodge,at,at,1,.08f,true},
                              {CombatBurst::Hit,contact,contact,2,.08f},
                              {CombatBurst::Death,at,contact,3,.08f}};
        auto visible=combatRender(true,false),again=combatRender(true,false);
        check(changed(visible,again)==0,"Effects render deterministically");
        check(changed(visible,plain)>100,"Combat effects are visible");
        check(effects.count("dodge-dust")==1 && effects.count("dodge-fleck")==2 &&
              effects.count("hit-glow")==1 && effects.count("hit-spark")==6 &&
              effects.count("death-glow")==1 && effects.count("death-debris")==16,"Combat burst counts");
        check(distance(effects.bounds("hit-glow")->min,{.3f,1.25f,0})<1e-5f &&
              distance(effects.bounds("death-glow")->min,effects.bounds("hit-glow")->min)<1e-5f,
              "Killing blow keeps both flashes at the contact point");
        auto hidden=combatRender(true,true),wall=combatRender(false,true);
        check(changed(hidden,wall)==0,"Wall occludes all combat effects");
        effects.combatSettings.dodge.intensity=effects.combatSettings.hit.intensity=effects.combatSettings.death.intensity=0;
        auto disabled=combatRender(true,false);
        check(changed(plain,disabled)==0 && !effects.particleCount(),"Zero intensity removes all three layers");
        for(auto image:{plain,visible,again,hidden,wall,disabled})UnloadImage(image);
        effects.combatSettings={};
        const auto prepareAge=[&](float age){
            for(auto &b:mission.combatBursts)b.age=age;
            effects.prepareMission(mission,combatCamera,{0,1,0});
        };
        prepareAge(.181f);
        check(!effects.count("hit-glow") && effects.count("death-glow")==1,"Short hit flash expires first");
        prepareAge(.341f);
        check(!effects.count("death-glow") && effects.count("dodge-dust")==1,"Dust outlives death flash");
        prepareAge(.481f);
        check(!effects.particleCount(),"All standard bursts have expired");
        effects.combatSettings.hit={12,100,150,200};
        prepareAge(.22f);
        check(effects.count("hit-glow")==1 && effects.count("hit-spark")==12,"Live count and lifetime changes");
        effects.combatSettings={};
        const auto coverTest=[&](BreakableCover style,const char *label) {
            effects.coverStyle=style;
            mission.combatBursts={{CombatBurst::CoverHit,at,contact,17,.08f,false,{1,0,0}}};
            auto base=combatRender(false,false),hit=combatRender(true,false),repeat=combatRender(true,false);
            check(changed(base,hit)>20 && !changed(hit,repeat),"visible cover hit is stable when paused");
            check(effects.count(label)==6 && effects.count("cover-hit-glow")==1 &&
                  effects.count("cover-dust")==1 && !effects.count("cover-break-glow"),"material-specific contact burst");
            const auto forward=effects.bounds(label);
            mission.combatBursts.front().direction.x=-1;
            prepareAge(.08f);
            const auto back=effects.bounds(label);
            check(forward && back && forward->min.x-back->min.x>.35f,"fragments follow incoming shot direction");
            mission.combatBursts.front().kind=CombatBurst::CoverBreak;
            auto broken=combatRender(true,false);
            check(changed(hit,broken)>20 && effects.count(label)==22 && effects.count("cover-hit-glow")==1 &&
                  effects.count("cover-break-glow")==1,"finishing hit adds a distinct debris burst");
            for(auto image:{base,hit,repeat,broken})UnloadImage(image);
            prepareAge(.481f);
            check(!effects.particleCount(),"cover burst expires");
            effects.combatSettings.hit.intensity=0;
            prepareAge(.08f);
            check(effects.count(label)==16 && !effects.count("cover-hit-glow"),"contact can be muted independently");
            effects.combatSettings.death.intensity=0;
            prepareAge(.08f);
            check(!effects.particleCount(),"both cover layers follow the combat effects controls");
            effects.combatSettings={};
        };
        check(effects.coverStyle==BreakableCover::BuffaloDung,"unconfigured cover scatters dung crumbs");
        coverTest(BreakableCover::PackRatNest,"nest-splinter");
        coverTest(BreakableCover::Tumbleweeds,"tumbleweed-straw");
        coverTest(BreakableCover::BuffaloDung,"dung-crumb");
        effects.coverStyle=DefaultBreakableCover;
        // Player injury is independent of the enemy spark and glow styles.
        effects.combatSettings.hit.intensity=0;
        mission.combatBursts={{CombatBurst::PlayerHurt,at,at,731,0}};
        prepareAge(0);
        const auto torso=effects.bounds("player-hurt");
        check(torso && distance(torso->min,{0,1,0})<1e-5f && distance(torso->max,torso->min)<1e-5f,
              "Player fragments originate at the torso");
        for(float t:{.1f,.14f,.22f,.34f,.42f}) {
            prepareAge(t);
            Random rng(731);
            size_t alive=0;
            Vector3 lo{9,9,9},hi{-9,-9,-9};
            for(int i=0;i<13;++i) {
                Vector3 p{0,1,0},v{rng.real(-4,4),rng.real(0,5),rng.real(-4,4)};
                if(t>=rng.real(.14f,.42f))continue;
                ++alive;
                p=add(p,mul(v,t));
                p.y-=7*t*(t+Tick);
                lo=Vector3Min(lo,p);hi=Vector3Max(hi,p);
            }
            const auto box=effects.bounds("player-hurt");
            check(effects.particleCount()==alive && effects.count("player-hurt")==alive,
                  "Only the 13 injury fragments, no glow or ring");
            if(alive)check(box && distance(box->min,lo)<1e-5f && distance(box->max,hi)<1e-5f,
                           "Player fragment velocity, gravity and lifetime");
        }
        effects.combatSettings={};
        mission.combatBursts.clear();
        Simulation canyon(1866,1,{},MissionTheme::Canyon);
        auto canyonCamera=combatCamera;canyonCamera.target=canyon.player.position;
        canyonCamera.position=add(canyon.player.position,{9,10,14});
        effects.prepareMission(canyon,canyonCamera,canyon.player.position);
        check(effects.count("canyondust")>0,"Seeded canyon dust is visible on walkable ground");
        const auto dust=effects.bounds("canyondust");
        effects.prepareMission(canyon,canyonCamera,canyon.player.position);
        check(distance(dust->min,effects.bounds("canyondust")->min)==0,
              "Canyon dust remains identical on redraw");
        TownDocument train;
        train.assets.push_back({"stack","SM_Veh_Train_01_Alt_Smokestack",0,1,0,{{-1,0,-1},{1,6,1}}});
        train.instances.push_back({0,MatrixIdentity(),"engine",{},"locomotive"});
        TownMotionPath rail{"rail",4,3,0,{}};
        for(int x=0;x<100;x+=10)rail.points.push_back({float(x),0,0});
        for(int z=0;z<30;z+=10)rail.points.push_back({100,0,float(z)});
        for(int x=100;x>0;x-=10)rail.points.push_back({float(x),0,30});
        for(int z=30;z>0;z-=10)rail.points.push_back({0,0,float(z)});
        train.paths.push_back(rail);
        train.groups.push_back({"locomotive","rail",0,0});
        effects.bind(train);ObjectAnimationSystem trainClock;trainClock.reset(train);
        for(int n=0;n<180;++n){trainClock.update(Tick,{});effects.animate(trainClock);}
        const auto stack=Vector3Transform({0,5.8f,3.12f},trainClock.poses()[0].transform);
        Camera3D trainCamera{add(stack,{8,6,12}),stack,{0,1,0},38,CAMERA_PERSPECTIVE};
        effects.prepare(trainCamera);
        check(effects.attachmentCount()==1 && effects.count("steam")>5,"One plume per engine stack");
        const auto plume=effects.bounds("steam");
        check(plume && plume->min.y>stack.y && plume->min.x<stack.x-2,
              "Steam rises above the stack and leaves a world-space trail behind the moving engine");
        effects.animate(trainClock);effects.prepare(trainCamera);
        check(distance(plume->min,effects.bounds("steam")->min)==0,"Paused steam history does not move");
        trainClock.reset(train);effects.animate(trainClock);effects.prepare(combatCamera);
        check(effects.bounds("steam")->max.x<1,"Reset removes the previous train trail");
        train.instances.push_back({0,MatrixTranslate(4,0,0),"copy"});effects.bind(train);
        check(effects.attachmentCount()==2,"Editor duplicates carry their own steam emitter");
        effects.unload();
        scene.unload();post.unload();CloseWindow();
        std::cout<<"PASS fire, textured combat/debris, depth, pause, seeded canyon dust, train trails, reset and editor attachments\n";
    }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
