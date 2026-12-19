#pragma once
#include "canyon_frame_checks.hpp"
#ifndef __EMSCRIPTEN__
#include "external/glad.h"
#endif
#include "combat/CanyonCampfire.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "render/CanyonFordMesh.hpp"
#include <fstream>
#include <cstring>
#include <iomanip>

namespace junction {
struct CastView {
    std::string name;
    int type,variant,role;
    float x,z,playerX,playerZ;
    bool deck=false;
    int subtype=0;
};
inline Enemy castMember(const MechanicsLibrary &content,const CastView &v) {
    Enemy e;
    e.id=31; // The idle phase offset wraps every 31 actors.
    e.kind=v.role==3?EnemyKind::Boss:EnemyKind::Monster;
    e.monster=monsterId(v.type,v.variant,v.subtype);
    e.facing={0,0,1};
    const auto *d=content.monster(e.monster);
    require(d!=nullptr,"cast member");
    e.radius=d->radius;
    if(v.type==10&&v.variant==3)e.rottenGaper.emplace();
    else if(v.type==10)e.gaper.emplace();
    if(v.type==11)e.headless.emplace();
    if(v.type==244){e.roundWorm.emplace();e.roundWorm->phase=RoundWormPhase::DigOut;e.roundWorm->frame=17;}
    if(v.type==41) {
        e.knight.emplace();
        if(content.maskArmor(e.monster))e.maskArmor.emplace();
    }
    if(v.type==278)e.blackGlobin.emplace();
    if(v.type==279)e.brain.emplace();
    if(v.type==280)e.headless.emplace();
    if(content.host(e.monster))e.host.emplace();
    if(v.type==16||v.type==22||v.type==817||v.type==205)e.evader.emplace();
    if(v.type==35)e.linkedHead.emplace();
    if(v.type==820)e.danny.emplace();
    if(v.type==826)e.hardy.emplace();
    if(v.type==827)e.faceless.emplace();
    if(v.type==822||v.type==823||v.type==874||v.type==889)e.creature.emplace();
    if(v.type==862)e.memBrain.emplace();
    if(v.type==38)e.baby.emplace();
    if(v.type==40)e.guts.emplace();
    if(v.type==53)e.mirror.emplace();
    if(v.type==54)e.targetHop.emplace();
    if(v.type==57)e.memBrain.emplace();
    if(v.type==300)e.mushroom.emplace();
    if(v.type==56)e.lump.emplace();
    if(v.type==26)e.maw.emplace();
    if(v.type==31||v.type==243)e.spitty.emplace();
    if(v.type==30||v.type==88) {
        e.sack.emplace();
        e.hp=e.maxHp=d->hp;
    }
    if(v.type==235||v.type==236)e.statuePullActive=true;
    if(v.type==840||v.type==34||v.type==29||v.type==77||v.type==86)e.targetHop.emplace();
    if(v.type==34)e.leaper.emplace();
    if(v.type==87||v.type==238)e.lob.emplace();
    if(v.type==55)e.leech.emplace();
    if(v.type==854)e.adultLeech.emplace();
    if(v.type==14&&v.variant==1)e.buzz.emplace();
    if(v.type==808)e.willo.emplace();
    if(v.type==206||v.type==207)e.longLegs.emplace();
    if(v.type==884)e.swarmSpider.emplace();
    if(v.type==217)e.slide.emplace();
    if(v.type==220||v.type==870||v.type==871)e.slide.emplace();
    if(v.type==39) {
        if(v.variant==22)e.returningBody.emplace();
        else e.vis.emplace();
    }
    if(v.type==818){auto &r=e.rockSpider.emplace();r.phase=RockSpiderPhase::Skitter;}
    if(v.type==94)e.spider.emplace();
    if(v.type==814){e.strider.emplace();e.lift=content.strider(e.monster)->hover;}
    if(v.type==21)e.cardinalWalker.emplace();
    if(v.type==310) {
        if(v.variant)e.leperFlesh.emplace();
        else e.leper.emplace();
    }
    if(v.type==853)e.smallMaggot.emplace();
    if(v.type==20)e.monstro.emplace();
    if(v.type==67)e.duke.emplace();
    if(v.type==69&&v.variant)e.bossHalf=1;
    if(v.type==906){e.kind=EnemyKind::Boss;e.phase=1;}
    return e;
}
} // namespace junction

namespace dw {
struct CanyonActorChecks {
    using Section=CanyonCrossing::Section;
    static void boarGuide(Game &game,Renderer &renderer,Enemy &e) {
        using junction::require;
        const auto original=e;
        require(!game.visualSettings.visualHelpers,"default boar helpers");
        e.bossKind=BossKind::Isaac;
        e.bossAttack=1;
        e.monstro->action=MonstroAction::Spit;
        auto fallback=std::make_unique<EnemyModels>();
        fallback->setCanyonPresentation(true);
        require(!fallback->playsBoarVolley(e),"unloaded boar needs warning");
        require(fallback->prepare(e) && fallback->playsBoarVolley(e),"animated canyon volley");
        fallback->setCanyonPresentation(false);
        require(!fallback->playsBoarVolley(e),"retain ordinary boss warning");
        // Keep the frame comparison independent of the FPS number, which
        // can change between draws of the exact same simulation tick.
        const bool development=game.shortDevelopment();
        game.exhibition->development=false;
        // The animation uses the controller frame. Vary only the generic
        // warning state, so outlines and other enabled helpers cancel out.
        unsigned primitives=0;
        auto render=[&](EnemyState state) {
            e.state=state;
            BeginDrawing();
#ifndef __EMSCRIPTEN__
            unsigned query=0;
            glGenQueries(1,&query);
            glBeginQuery(GL_PRIMITIVES_GENERATED,query);
#endif
            renderer.draw(game);
            rlDrawRenderBatchActive();
#ifndef __EMSCRIPTEN__
            glEndQuery(GL_PRIMITIVES_GENERATED);
            glGetQueryObjectuiv(query,GL_QUERY_RESULT,&primitives);
            glDeleteQueries(1,&query);
            require(primitives>0,"world primitive query");
#endif
            auto image=LoadImageFromScreen();
            auto *pixels=LoadImageColors(image);
            std::vector<Color> copy(pixels,pixels+image.width*image.height);
            UnloadImageColors(pixels);UnloadImage(image);EndDrawing();
            return copy;
        };
        for(int frame:{10,35})for(bool helpers:{false,true}) {
            e.monstro->frame=frame;
            e.monstro->fired=frame>=21;
            game.visualSettings.visualHelpers=helpers;
            const auto control=render(EnemyState::Ready);
            const auto readyCount=primitives;
            const auto actual=render(EnemyState::Windup);
#ifndef __EMSCRIPTEN__
            std::cout<<"BOAR primitives "<<readyCount<<" -> "<<primitives<<std::endl;
            require(helpers?primitives>readyCount:primitives==readyCount,"boar guide geometry");
#endif
            require(control.size()==actual.size(),"boar guide frame dimensions");
            int drawn=0,x0=GetRenderWidth(),y0=GetRenderHeight(),x1=0,y1=0;
            for(size_t i=0;i<actual.size();++i)if(ColorToInt(actual[i])!=ColorToInt(control[i])) {
                const int x=int(i)%GetRenderWidth(),y=int(i)/GetRenderWidth();
                x0=std::min(x0,x);y0=std::min(y0,y);
                x1=std::max(x1,x);y1=std::max(y1,y);
                ++drawn;
            }
            if(!helpers && drawn) {
                std::cout<<"BOAR verifying "<<drawn<<" disputed pixels"<<std::endl;
                junction::verifyBackground(control,actual,[&](bool warning,int){
                    auto pixels=render(warning?EnemyState::Windup:EnemyState::Ready);
                    require(primitives==readyCount,"boar control geometry");
                    return pixels;
                },[](size_t){return false;});
            }
            std::cout<<"BOAR frame "<<frame<<" helpers "<<helpers<<" different pixels "<<drawn<<std::endl;
            if(drawn)std::cout<<"BOAR bounds "<<x0<<","<<y0<<" to "<<x1<<","<<y1<<std::endl;
            if(helpers)require(drawn>20,"visible boar guide");
        }
        game.exhibition->development=development;
        e=original;
        game.visualSettings.visualHelpers=false;
    }
    static void guides(const Simulation &s,const Enemy &e,bool signalling=true) {
        using junction::require;
        const Camera3D camera{add(e.position,{10,20,10}),e.position,{0,1,0},32,CAMERA_ORTHOGRAPHIC};
        for(bool helpers:{false,true}) {
            BeginDrawing();ClearBackground(BLACK);BeginMode3D(camera);
            drawMonsterWarning(e,s,helpers);
            EndMode3D();rlDrawRenderBatchActive();
            Image shot=LoadImageFromScreen();
            Color *pixels=LoadImageColors(shot);
            int drawn=0;
            for(int n=0;n<shot.width*shot.height;++n)if(pixels[n].r||pixels[n].g||pixels[n].b)++drawn;
            UnloadImageColors(pixels);UnloadImage(shot);EndDrawing();
            require(helpers&&signalling?drawn>20:drawn==0,"canyon helpers on/off");
            std::cout<<"GUIDE "<<e.monster.type<<"."<<e.monster.variant<<" helpers "<<helpers<<" pixels "<<drawn<<std::endl;
        }
    }
    static void canyonOutlaws(const Simulation &s,EnemyModels &models) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int count=0;
        const Camera3D cam{add(s.player.position,{10,20,10}),s.player.position,{0,1,0},32,CAMERA_ORTHOGRAPHIC};
        ParticleEffects fx;
        require(fx.load(),"pursuer fire assets");
        auto exercise=[&](int type,int variant,int subtype=0) {
            auto e=junction::castMember(*s.content,{"new",type,variant,1,0,0,0,0,false,subtype});
            if(type==11)e.visualOrigin=monsterId(10,2);
            const auto choice=models.appearance(e);
            require(!models.selection(e)&&choice&&models.prepare(e)&&models.ready(e),"canyon variant rig");
            const bool throws=CanyonEnemyProps::thrower(e);
            for(int t=0;t<48;++t) {
                auto frame=models.beginPoseFrame();
                e.age=t/30.f;
                e.position=s.player.position;
                e.facing=rotateY({0,0,1},2*Pi*t/24);
                e.velocity=mul(e.facing,t%16<4?0.f:3.f);
                e.target=add(e.position,{6,0,0});
                if(e.gaper)e.gaper->walkPhase=(t%24)/24.f;
                if(e.rottenGaper)e.rottenGaper->walkPhase=(t%22)/22.f;
                if(throws) {
                    const bool wind=t%16<4;
                    e.behavior.state=wind?1:t%16<13?2:0;
                    e.state=wind?EnemyState::Windup:EnemyState::Ready;
                    e.stateTime=wind?(4-t%16)/30.f:.3f-(t%16-4)/30.f;
                }
                if(t==24){e.champion=3;e.championVisual=1.2f;}
                if(t==36){e.statuses.emplace();e.statuses->unshrunkRadius=e.radius;e.radius*=.5f;e.statuses->visualScale=.5f;}
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"outlaw bounds");
                for(Vector3 point:{box->min,box->max})
                    require(point.x>=outer->min.x && point.x<=outer->max.x && point.y>=outer->min.y &&
                            point.y<=outer->max.y && point.z>=outer->min.z && point.z<=outer->max.z,
                            "outlaw geometry outside visibility envelope");
                const auto neck=models.flameAnchor(e);
                require(bool(neck)==(type==10&&variant==2),"flame removed on transformation");
                if(neck&&t==0) {
                    fx.prepareMission(s,cam,{});
                    const auto base=fx.count("flame");
                    fx.prepareMission(s,cam,{},0,{{*neck,.64f,31}});
                    require(fx.count("flame")>base,"missing flame particles");
                    fx.prepareMission(s,cam,{});
                    require(fx.count("flame")==base,"fire survived release");
                }
                if(throws) {
                    const auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    const auto facing=CanyonEnemyProps::facing(e);
                    const auto hand=asset.model.jointPosition("Hand_R",{},pos,facing,scale);
                    const auto collar=asset.model.jointPosition("Neck",{},pos,facing,scale);
                    const bool raised=e.state==EnemyState::Windup;
                    require(hand&&collar,"throwing joints");
                    if(raised)require(facing.x>.99f&&hand->y>collar->y,"windup pose and orientation");
                    int pieces=0;
                    models.props_.attachments(e,asset.model,pos,scale,[&](auto part,Matrix matrix,Color tint){
                        Box b{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                        models.props_.include(b)(part,matrix,tint);
                        if(++pieces==2)require(distance(*hand,mul(add(b.min,b.max),.5f))<.00001f,"bone left hand");
                    });
                    require(pieces==(raised?2:1),"bone must leave at release");
                    if(t==0)guides(s,e);
                }
                ++count;
            }
        };
        for(int variant=0;variant<=7;++variant)exercise(61,variant);
        for(int type:{227,277})exercise(type,0);
        exercise(10,2);
        for(int form=0;form<=5;++form)exercise(10,3,form);
        for(int form:{0,1})exercise(11,form);
        std::cout<<"PASS "<<count<<" poses, throw, release, summons, fire and transformations"<<std::endl;
    }
    static void insects(const Simulation &s,EnemyModels &models) {
        using junction::require;
        models.setCanyonPresentation(true);
        int checked=0;
        for(int type:{808,206,207,884})for(int variant=0;variant<(type==206||type==207?2:1);++variant) {
            auto e=junction::castMember(*s.content,{"insect",type,variant,1,0,0,0,0});
            e.position=s.player.position;
            e.target=add(e.position,{6,0,0});
            require(!models.selection(e) && models.prepare(e) && models.ready(e),"canyon-only insect rig");
            const auto &asset=models.assets_[models.appearance(e)->slot];
            const auto &body=asset.model;
            const auto *legs=s.content->longLegs(e.monster);
            const auto *orbit=s.content->willo(e.monster);
            const int duration=legs?legs->attackFrames:orbit?orbit->attackFrames:30;
            require(body.clipDuration("Attack")>0 && body.clipDuration(orbit?"Fly":"Idle")>0,
                    "insect clips");
            if(legs)require(duration==45&&legs->eventFrame==(type==206?26:22),"spider pose events");
            if(orbit)require(duration==36&&orbit->shootFrame==24,"orbit pose event");
            SkinnedModel::PoseSnapshot rest;
            for(int t=-1;t<duration;++t) {
                e.state=t<0?EnemyState::Ready:EnemyState::Windup;
                if(e.willo) {
                    e.willo->attackFrame=t;
                    e.willo->warning=t>=orbit->warnFrame&&t<orbit->shootFrame;
                }
                if(e.longLegs)e.longLegs->frame=t;
                if(e.swarmSpider) {
                    e.lift=t<0?0:std::sin(float(t)*Pi/duration);
                    e.swarmSpider->airborne=e.lift>0;
                }
                auto visible=models.bounds(e),outer=models.conservativeBounds(e);
                require(visible&&outer,"insect bounds");
                for(Vector3 point:{visible->min,visible->max})
                    require(point.x>=outer->min.x && point.x<=outer->max.x && point.y>=outer->min.y &&
                            point.y<=outer->max.y && point.z>=outer->min.z && point.z<=outer->max.z,
                            "attack inside visibility envelope");
                if(t<0)require(body.capturePose(rest)&&!rest.meshes.empty(),"insect idle pose");
                if((orbit&&t==orbit->shootFrame)||(legs&&t==legs->eventFrame)) {
                    SkinnedModel::PoseSnapshot strike;
                    require(body.capturePose(strike)&&strike.meshes.front().positions!=rest.meshes.front().positions,
                            "attack animation sampled on release");
                }
                ++checked;
            }
            guides(s,e);
        }
        std::cout<<"PASS "<<checked<<" bee and spider animation bounds, attack clips and guide toggle"<<std::endl;
    }
    static void groundAnimals(const MechanicsLibrary &content,EnemyModels &models) {
        using junction::require;
        models.setCanyonPresentation(true);
        int checked=0;
        float maxError=0;
        for(int type:{853,21,217})for(int variant=0;variant<(type==217?4:1);++variant) {
            auto e=junction::castMember(content,{"ground",type,variant,1,0,0,0,0});
            e.position={-3,4.85f,8};
            const auto choice=models.appearance(e);
            require(!models.selection(e) && choice && choice->scurrying && models.prepare(e) && models.ready(e),
                    "canyon ground animal");
            const auto &body=models.assets_[choice->slot].model;
            require(body.clipDuration("Idle")>0&&body.clipDuration("Walk")>0&&body.clipDuration("Run")>0,
                    "ground locomotion clips");
            SkinnedModel::PoseSnapshot rest;
            for(int i=0;i<120;++i) {
                e.age=i/60.f;
                e.facing={std::sin(e.age*Pi),0,std::cos(e.age*Pi)};
                e.velocity=mul(e.facing,i<20?0.f:i<50?1.5f:i<70?3.f:5.4f);
                e.lift=i>=80&&i<90?.4f:0;
                if(i==90){e.champion=3;e.championVisual=1.2f;}
                if(i==105){e.statuses.emplace();e.statuses->unshrunkRadius=e.radius;e.radius*=.5f;e.statuses->visualScale=.5f;}
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"ground animal bounds");
                const float error=std::abs(box->min.y-(4+e.lift));
                maxError=std::max(maxError,error);
                require(error<.00001f,"ground animal sole");
                for(Vector3 point:{box->min,box->max})
                    require(point.x>=outer->min.x && point.x<=outer->max.x && point.y>=outer->min.y &&
                            point.y<=outer->max.y && point.z>=outer->min.z && point.z<=outer->max.z,
                            "ground animal inside visibility envelope");
                if(!i)require(body.capturePose(rest)&&!rest.meshes.empty(),"animal rest pose");
                if(i==35||i==75) {
                    SkinnedModel::PoseSnapshot pose;
                    require(body.capturePose(pose)&&pose.meshes.front().positions!=rest.meshes.front().positions,
                            "moving animal pose");
                }
                ++checked;
            }
        }
        std::cout<<"PASS "<<checked<<" ground animal poses and visibility bounds, max sole error "<<maxError<<std::endl;
    }
    static void loadedActors(const Simulation &s,EnemyModels &models,std::span<const junction::CastView> views) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int cases=0,poses=0;
        for(const auto &v:views) {
            if(v.type!=220&&v.type!=870&&v.type!=871&&v.type!=39&&v.type!=15&&
               v.type!=872&&v.type!=94&&v.type!=814&&v.type!=818&&v.type!=41&&v.type!=840&&
               v.type!=55&&v.type!=854&&v.type!=96&&!(v.type==14&&v.variant==1))continue;
            auto e=junction::castMember(*s.content,v);
            require(!EnemyModels::selection(e),"changed legacy body");
            ++cases;
            const auto nominal=e.radius;
            for(int i=0;i<48;++i) {
                auto scope=models.beginPoseFrame();
                const int t=i%16;
                e.age=i/30.f;
                e.facing=rotateY({0,0,1},Pi*t/8);
                e.velocity=mul(e.facing,t<3?0.f:3.f);
                e.position={-1.f,1.35f,4.f};
                e.state=t<8?EnemyState::Windup:EnemyState::Ready;
                if(i==16){e.champion=3;e.championVisual=1.2f;}
                if(i==32){e.statuses.emplace();e.statuses->unshrunkRadius=nominal;e.radius=nominal*.5f;e.statuses->visualScale=.5f;}
                if(e.rockSpider) {
                    e.rockSpider->phase=t<4?RockSpiderPhase::Rock:t<8?RockSpiderPhase::Appearing:RockSpiderPhase::Skitter;
                    e.lift=t>3?std::sin((t-4)*Pi/12):0;
                }
                if(e.vis) {
                    const auto *def=s.content->vis(e.monster);
                    const int frame=def->shootFrame-8+t;
                    e.vis->attackFrame=frame;
                    e.vis->fired=t>=8;
                    e.vis->heading=rotateY({0,0,1},Pi*(t%4)/2);
                    e.stateTime=std::max(0,def->shootFrame-frame)/30.f;
                }
                if(e.slide) {
                    const auto *def=s.content->slide(e.monster);
                    e.slide->phase=t<8&&def->targeted?1:2;
                    e.slide->frame=std::max(0,def->launchFrame-8+t);
                    e.stateTime=std::max(0,def->attackFrames-e.slide->frame)/30.f;
                }
                if(e.knight) {
                    e.facing=rotateY({0,0,1},Pi*.5f*(t%4));
                    e.knight->walkFrame=t%s.content->knight(e.monster)->walkFrames;
                    e.knight->charging=t<8;
                    e.knight->recovery=t>12?3:0;
                    e.lift=t>12?.36f:0;
                    if(e.maskArmor)e.maskArmor->turnGrace=t<4?.1f:0;
                }
                if(e.targetHop) {
                    e.targetHop->airborne=t>3;
                    e.position.y+=t>3?1.4f*std::sin((t-4)*Pi/12):0;
                }
                if(e.leech) {
                    e.leech->chargeDirection={1,0,0};
                    e.leech->charging=t>7;
                    if(t>7)require(CanyonEnemyProps::facing(e).x>.999f,"committed vulture heading");
                }
                if(e.adultLeech) {
                    e.adultLeech->visibility=0;
                    require(!models.bounds(e),"buried scavenger visible");
                    e.adultLeech->visibility=t<3?.65f:1;
                    e.lift=t>12?1.5f*(16-t):0;
                }
                if(e.buzz) {
                    e.buzz->attackFrame=2*t;
                    e.target=add(e.position,{4,0,0});
                    if(!i)guides(s,e);
                }
                const auto choice=models.appearance(e);
                require(choice&&models.prepare(e)&&models.ready(e),"prepare "+std::string(v.name));
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"missing bounds "+std::string(v.name));
                for(auto point:{box->min,box->max})
                    require(point.x>=outer->min.x && point.x<=outer->max.x && point.y>=outer->min.y &&
                            point.y<=outer->max.y && point.z>=outer->min.z && point.z<=outer->max.z,
                            "carried prop outside visibility bounds "+std::string(v.name));
                if(e.leech||e.buzz||e.adultLeech)
                    require(box->min.y>=e.position.y-.85f-.001f,"wing below floor "+std::string(v.name));
                int parts=0;
                std::vector<Vector3> offsets;
                auto inspect=[&](auto part,Matrix matrix,Color tint){
                    Box b{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                    models.props_.include(b)(part,matrix,tint);
                    require(b.min.y>=e.position.y-.85f-.001f,"buried prop "+std::string(v.name));
                    if(CanyonEnemyProps::spurred(e)&&parts>0) {
                        const bool bright=tint.r==255&&tint.g==201&&tint.b==87;
                        require(bright==(e.state==EnemyState::Windup),"winding up without lit stones");
                    }
                    if(e.monster==monsterId(41,4)&&!parts)
                        require((tint.r==105)==(e.maskArmor->turnGrace<=0),"reflection grace colour");
                    offsets.push_back(mul(add(b.min,b.max),.5f));
                    ++parts;
                };
                if(choice->propOnly)models.props_.visit(e,inspect);
                else if(choice->attached()) {
                    auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    models.props_.attachments(e,asset.model,pos,scale,inspect);
                    if(e.vis) {
                        const auto neck=asset.model.jointPosition("Neck",{},pos,CanyonEnemyProps::facing(e),scale);
                        const int count=e.vis->fired?0:std::max(1,s.content->vis(e.monster)->beams);
                        require(neck&&parts==2+count,"lamp or direction count");
                        const auto h=e.vis->heading;
                        const Vector3 axes[]{h,mul(h,-1),{-h.z,0,h.x},{h.z,0,-h.x}};
                        for(int n=0;n<count;++n)
                            require(Vector3DotProduct(unit(horizontal(sub(offsets[n+2],*neck))),axes[n])>.9999f,
                                    "lamp pointed away from committed lane");
                    }
                }
                if(CanyonEnemyProps::husk(e))require(parts==2,"missing case on split parent");
                if(CanyonEnemyProps::spurred(e)) {
                    if(i==0)guides(s,e);
                    const auto attack=s.content->monster(e.monster)->attack;
                    const int count=attack==MonsterAttack::Ring?8:4;
                    const float offset=attack==MonsterAttack::Diagonal?Pi/4:v.variant==3?.12f:0.f;
                    require(parts==count+1,"missing shot directions");
                    for(int n=0;n<count;++n) {
                        const auto axis=rotateY({1,0,0},offset+2*Pi*n/count);
                        require(std::any_of(offsets.begin()+1,offsets.end(),[&](Vector3 p){
                            return Vector3DotProduct(unit(horizontal(sub(p,offsets.front()))),axis)>.9999f;
                        }),"stone missed shot direction");
                    }
                }
                if(e.knight) {
                    require(parts==2,"missing front or rear kit");
                    const auto axis=unit(horizontal(sub(offsets.front(),offsets.back())));
                    require(Vector3DotProduct(axis,e.facing)>.999f,"plate on vulnerable side");
                }
                if(e.targetHop)require(parts==1&&std::abs(box->min.y-(e.position.y-.835f))<.0001f,
                                       "detached ore must follow jump height once");
                if(e.returningBody)require(choice->propOnly&&parts==3,"returning cart and light");
                if(e.rockSpider)require(parts==1&&choice->propOnly==(t<4),"rock spider disguise");
                ++poses;
            }
        }
        require(cases==30,"loaded actor coverage");
        std::cout<<"PASS "<<cases<<" canyon actors, "<<poses<<" poses, attachments, lanes and bounds"<<std::endl;
    }
    static void ranged(const Simulation &s,EnemyModels &models,std::span<const junction::CastView> views) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int count=0;
        for(const auto &view:views) {
            if(view.type!=56&&view.type!=26&&view.type!=31&&view.type!=243)continue;
            auto e=junction::castMember(*s.content,view);
            const auto choice=models.appearance(e);
            const auto *p=models.props_.rangedRule(e.monster);
            const bool bird=bool(e.maw),red=bird&&view.variant==1,cart=bool(e.spitty);
            require(choice&&p&&!EnemyModels::selection(e)&&choice->propOnly==cart&&
                    models.prepare(e)&&models.ready(e),"ranged model load");
            const auto *sentry=s.content->lump(e.monster);
            const auto *fly=s.content->maw(e.monster);
            const auto *wagon=s.content->spitty(e.monster);
            const auto fire=cart?wagon->shootFrame:bird?fly->shot.shootFrame:sentry->shot.shootFrame;
            require(p->event==fire&&p->paired==(view.type==243),"controller event");
            e.position={0,4.85f,12};
            for(int i=0;i<96;++i) {
                auto scope=models.beginPoseFrame();
                if(i==32){e.champion=3;e.championVisual=1.2f;}
                if(i==64) {
                    e.statuses.emplace();
                    e.statuses->unshrunkRadius=e.radius;
                    e.statuses->visualScale=.5f;
                    e.radius*=.5f;
                }
                e.age=.073f*i;
                e.facing=rotateY({0,0,1},Pi*i/8.f);
                e.target=add(e.position,mul(e.facing,8));
                const int t=i%16;
                const bool attack=!red&&t<12,held=attack&&t>=4&&t<6;
                const int frame=!attack?-1:t<4?fire-4+t:t<7?fire:fire+((t-6)*(p->end-fire-1))/5;
                const bool fired=attack&&t>=6;
                e.state=attack?EnemyState::Windup:EnemyState::Ready;
                if(e.maw) {
                    e.maw->cast.attackFrame=frame;
                    e.maw->cast.fired=fired;
                    e.maw->cast.clock=.016f;
                } else if(cart) {
                    e.spitty->attackDirection=rotateY(e.facing,Pi*.5f);
                    e.spitty->attackFrame=frame;
                    e.spitty->fired=fired;
                    e.spitty->walkFrame=attack?0:t-9;
                    e.spitty->pendingBurst=!attack&&view.variant&&t==15?3:0;
                    e.spitty->clock=.016f;
                    e.velocity=mul(e.facing,4.f);
                } else {
                    auto &r=*e.lump;
                    r.phase=attack?LumpPhase::Spitting:t==12?LumpPhase::Hiding:t==13?LumpPhase::Hidden:
                            t==14?LumpPhase::Appearing:LumpPhase::Ready;
                    r.frame=attack?frame:0;r.fired=fired;
                    r.visibility=t==12?.5f:t==13?0:t==14?.08f:1;
                    if(t==13) {
                        e.state=EnemyState::Buried;
                        require(!models.bounds(e),"hidden body");
                        ++count;
                        continue;
                    }
                    if(t<15)e.state=EnemyState::Windup;
                }
                const auto shot=models.props_.cast(e);
                require(shot.active==attack&&(shot.charge()>0)==(attack&&!fired),"windup or recovery");
                if(held)require(shot.charge()==1&&shot.recovery==0,"held shot must stay charged");
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"ranged bounds "+std::string(view.name));
                if(bird)require(box->min.y>4,"wing below ground");
                else require(std::abs(box->min.y-4)<.001f,"lifted ground actor");
                for(auto point:{box->min,box->max})
                    require(point.x>=outer->min.x&&point.x<=outer->max.x&&point.y>=outer->min.y&&
                            point.y<=outer->max.y&&point.z>=outer->min.z&&point.z<=outer->max.z,
                            "ranged envelope "+std::string(view.name));
                int parts=0;
                if(cart) {
                    const auto axis=attack?e.spitty->attackDirection:e.facing;
                    models.props_.visit(e,[&](auto part,Matrix matrix,Color color) {
                        if(++parts<=2)return;
                        Box b{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                        models.props_.include(b)(part,matrix,color);
                        const auto offset=sub(mul(add(b.min,b.max),.5f),e.position);
                        require(dot(offset,axis)*(parts==3?1:-1)>.05f,"cargo facing");
                        if(held)require(color.r==255&&color.g==249,"held ore signal");
                    });
                    require(parts==(p->paired?4:3),"one or two loaded ends");
                } else if(choice->carries) {
                    const auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    models.props_.attachments(e,asset.model,pos,scale,[&](auto,Matrix,Color){++parts;});
                    require(parts==(attack&&!fired?(bird?1:3):0),"head cue count");
                }
                if(i==4||i==6||i==12)guides(s,e,attack&&!fired);
                ++count;
            }
        }
        require(count==672,"ranged pose coverage");
        std::cout<<"PASS 7 ranged actors, "<<count<<" states, elevation, burial, shot capacity, cargo and bounds"<<std::endl;
    }
    static void freight(const Simulation &s,EnemyModels &models) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        require(models.preparePassengerCarts(),"quarry cart ready");
        auto &props=models.props_;
        int loads=0,coals=0,empty=0;
        for(int i=0;i<32;++i) {
            RailCartRuntime cart;
            cart.id=730;cart.intact=true;cart.visible=true;
            cart.position={2,.12f+float(i%2)*4.f,-3};
            cart.direction=rotateY({0,0,1},2*Pi*i/32);
            const Vector3 right{cart.direction.z,0,-cart.direction.x};
            Box vehicle{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
            props.passengerCart(cart,[&](auto part,Matrix matrix,Color tint) {
                ++empty; // An empty car remains visible until its removal tick.
                props.include(vehicle)(part,matrix,tint);
                for(float x:{-.35455f,.35455f})for(float z:{-.289f,.289f}) {
                    const auto wheel=Vector3Transform({x,0,z},matrix);
                    const auto offset=sub(wheel,cart.position);
                    require(std::abs(std::abs(dot(right,offset))-.55f)<.00001f&&std::abs(offset.y-.07f)<.00001f,
                            "wheel contact with straight rail");
                }
            });
            for(int type:{33,292}) {
                auto e=junction::castMember(*s.content,{"cargo",type,0,1,0,0,0,0});
                e.environment.emplace();e.railCarrier=cart.id;e.facing=cart.direction;
                e.position=add(cart.position,{0,e.radius+.25f,0});e.maxHp=e.hp=type==33?5.f:4.f;
                const auto choice=models.appearance(e);
                require(!models.selection(e)&&choice&&choice->propOnly&&models.prepare(e)&&models.ready(e),"cargo loaded");
                e.state=EnemyState::Teleporting;
                require(!models.bounds(e)&&!models.flameAnchor(e),"gate hides load and flame");
                e.state=EnemyState::Ready;
                for(int state=0;state<2;++state) {
                    if(state)e.hp=type==33?1.f:2.f;
                    e.environment->spent=type==33&&state;
                    const auto b=models.bounds(e),outer=models.conservativeBounds(e);
                    const auto flame=models.flameAnchor(e);
                    require(b&&outer&&distance(b->min,outer->min)==0&&distance(b->max,outer->max)==0,
                            "cargo inside culling bounds");
                    require(std::abs((vehicle.max.y-b->min.y)-(type==33?.12f:.08f))<.0001f&&
                            b->max.y>vehicle.max.y,"cargo sits inside rim");
                    require(bool(flame)==(type==33&&!state),"spent fire cannot glow");
                    if(flame)require(flame->y>vehicle.max.y&&flame->y<=b->max.y,"flame seated in ring");
                    ++loads;
                }
                e.railCarrier=0;e.position.y=.85f;
                if(type==33) {
                    require(!models.appearance(e)&&CampfireModel::supports(e),"ordinary ground fire unchanged");
                } else for(bool spent:{false,true}) {
                    e.environment->spent=spent;
                    const auto b=models.bounds(e);
                    require(b&&std::abs(b->min.y)<.0001f&&!models.flameAnchor(e),"intact and broken ground crate");
                    ++loads;
                }
            }
            for(int t=0;t<2;++t) {
                cart.visible=t==1;cart.intact=t==0;
                props.passengerCart(cart,[&](auto,Matrix,Color){require(false,"hidden or removed wagon drawn");});
            }
            for(int shape=0;shape<4;++shape) {
                auto e=junction::castMember(*s.content,{"coal",33,11,1,0,0,0,0,false,shape});
                e.environment.emplace();e.position={0,4.85f,0};e.maxHp=15;e.hp=float(15-i%14);
                e.lift=.59f*std::sin(Pi*i/32);e.facing=cart.direction;
                const auto b=models.bounds(e),outer=models.conservativeBounds(e);
                const auto anchor=models.flameAnchor(e);
                require(b&&outer&&anchor&&distance(b->min,outer->min)==0&&distance(b->max,outer->max)==0&&
                        std::abs(b->min.y-4-e.lift)<.0001f&&anchor->y>b->min.y&&anchor->y<b->max.y,
                        "coal body and ember follow height");
                e.alive=false;
                require(!models.flameAnchor(e)&&!models.bounds(e),"removed coal hidden");
                ++coals;
            }
        }
        require(empty==32&&loads==192&&coals==128,"freight coverage");
        models.setCanyonPresentation(false);
        require(!models.preparePassengerCarts(),"legacy cart unchanged");
        std::cout<<"PASS 32 empty carts, 128 wheel contacts, 192 cargo states and 128 coal states"<<std::endl;
    }
    static void outpost(const Simulation &s,EnemyModels &models,std::span<const junction::CastView> views) {
        using junction::require;
        using canyonCast::Gear;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        std::set<MonsterId> seen;
        size_t poses=0;
        for(const auto &view:views) {
            const auto id=monsterId(view.type,view.variant,view.subtype);
            const auto *outfit=canyonCast::outfit(id);
            if(!outfit)continue;
            const auto name=std::string(view.name);
            require(seen.insert(id).second&&s.content->monster(id),"unique canyon appearance "+name);
            auto copy=s;
            copy.enemies.clear();
            const auto key=copy.spawnMonster(id,copy.player.position);
            const auto *born=key?copy.findEnemy(key):nullptr;
            require(born&&born->monster==id&&std::abs(born->radius-outfit->radius)<.00001f,"spawned controller "+name);
            require(!models.selection(*born)&&models.prepare(*born)&&models.ready(*born),"pack selection "+name);
            for(int angle=0;angle<8;++angle)for(int stage=0;stage<8;++stage) {
                auto e=*born;
                // Both of these controllers allocate on their first active update.
                if(s.content->evader(id)&&!e.evader)e.evader.emplace();
                if(s.content->creatureCycle(id)&&!e.creature)e.creature.emplace();
                const float floor=angle*.5f;
                e.position={5,.85f+floor,-3};
                e.facing=rotateY({0,0,1},angle*Pi*.25f);
                e.target=add(e.position,mul(e.facing,5));
                e.state=stage==0?EnemyState::Ready:stage<5?EnemyState::Windup:EnemyState::Charging;
                e.age=.23f*stage;
                e.velocity=mul(e.facing,stage<5?0.f:3.f);
                e.stateTime=1-stage/7.f;
                if(id.type==889||id.type==24) {
                    if(stage==6)e.state=EnemyState::Collapsed;
                }
                if(e.linkedHead&&outfit->gear==Gear::Chain) {
                    auto &h=*e.linkedHead;
                    h.neckCount=stage==0?0:8;
                    for(int i=0;i<h.neckCount;++i)
                        h.neckPoints[i]=add(e.position,mul(e.facing,float(i-8)));
                    e.lift=.65f;
                }
                if(e.targetHop) {
                    e.targetHop->arc=stage/7.f;
                    e.targetHop->airborne=stage>0&&stage<7;
                    e.position.y+=1.8f*std::sin(e.targetHop->arc*Pi);
                }
                if(e.evader&&id.type!=16) {
                    const auto *def=s.content->evader(id);
                    require(def&&def->shootFrame>0,"controller signal "+name);
                    e.evader->attackFrame=def->shootFrame;
                    e.evader->fired=stage>=4;
                    const auto cue=models.props_.trailCast(e);
                    if(stage==3)require(cue.charge()==1&&!cue.fired,"hold at capacity "+name);
                    if(stage==4)require(cue.charge()==0&&cue.fired,"release after birth "+name);
                }
                if(e.hardy) {
                    e.hardy->impacts=stage/3;
                    e.hardy->frame=stage*5;
                    e.hardy->phase=stage>5?2:1;
                }
                if(e.danny){e.danny->frame=stage*4;e.danny->fired=stage>=4;}
                if(e.faceless){e.faceless->frame=stage*4;e.faceless->fired=stage>=4;}
                if(e.creature)e.creature->inflated=stage>=4;
                if(id.type==823)e.lift=3*std::sin(stage*Pi/7);
                const auto choice=models.appearance(e);
                require(choice&&models.prepare(e)&&models.ready(e),"pose loaded "+name);
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"pose bounds "+name);
                for(auto p:{box->min,box->max})
                    require(p.x>=outer->min.x&&p.x<=outer->max.x&&p.y>=outer->min.y&&p.y<=outer->max.y&&
                            p.z>=outer->min.z&&p.z<=outer->max.z,"camera and shadow bounds "+name);
                if(CanyonEnemyProps::collapsed(e))require(choice->propOnly&&box->max.y-floor<1.6f,"fallen load "+name);
                else if(choice->propOnly||choice->scurrying)
                    require(std::abs(box->min.y-CanyonEnemyProps::ground(e))<.0001f,"ground and lift "+name);
                if(choice->carries) {
                    auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    int n=0;
                    models.props_.attachments(e,asset.model,pos,scale,[&](auto,Matrix,Color){++n;});
                    const int expected=outfit->gear==Gear::Chain?e.linkedHead->neckCount:
                        outfit->gear==Gear::Eggs?3:outfit->gear==Gear::Bones?2:
                        (outfit->gear==Gear::Hive||outfit->gear==Gear::Sack)&&id.type!=16?
                            1+!models.props_.trailCast(e).fired:1;
                    require(n==expected,"pack props "+name+" "+std::to_string(n)+" expected "+std::to_string(expected));
                }
                if(choice->burrower) {
                    e.state=EnemyState::Buried;
                    // Culling envelopes can still cover invisible animations.
                    // Check the draw predicate and the exact posed geometry.
                    require(!models.visible(e)&&!models.bounds(e),"hidden digger "+name);
                }
                ++poses;
            }
        }
        require(seen.size()==std::size(canyonCast::roster),"missing canyon comparison");
        // This variant can only exist in a group. Check real owner-created
        // children as well as the separate silhouette sample and pose loop.
        auto orbit=s;
        orbit.enemies.clear();
        const auto child=monsterId(819,1);
        require(!orbit.spawnMonster(child,orbit.player.position),"independent orbiter rejected");
        EntityId owner=0;
        const auto center=orbit.arena.rooms[orbit.room].center;
        for(int z=-6;!owner&&z<=6;++z)for(int x=-6;!owner&&x<=6;++x)
            owner=orbit.spawnBombFlyHost(child,add(center,{float(x),.85f,float(z)}));
        require(owner&&orbit.enemies.size()==4,"spawn three orbiters and owner");
        for(const auto &actor:orbit.enemies) {
            require(actor.id==owner||(actor.monster==child&&actor.componentOwner==owner),"group ownership");
            require(models.prepare(actor)&&models.ready(actor)&&models.bounds(actor)&&models.conservativeBounds(actor),
                    "orbiting cargo visible");
        }
        std::cout<<"PASS armed fly group, owner and three attached orbiters"<<std::endl;
        std::cout<<"PASS "<<seen.size()<<" outpost models, "<<poses<<" poses, visibility, tether, gear and lift"<<std::endl;
    }
    static void trailActors(const Simulation &s,EnemyModels &models,std::span<const junction::CastView> views) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int count=0;
        for(const auto &view:views) {
            const auto actor=junction::castMember(*s.content,view);
            const auto id=actor.monster;
            if(canyonCast::outfit(id))continue;
            const bool insect=id.type==25&&id.variant>=3&&id.variant<=5;
            if(!insect&&!actor.mirror&&!actor.baby&&!actor.evader&&id.type!=54&&!CanyonEnemyProps::trailProp(id))continue;
            const auto name=std::string(view.name);
            auto copy=actor;
            const auto choice=models.appearance(copy);
            require(choice&&!EnemyModels::selection(copy)&&models.prepare(copy)&&models.ready(copy),"trail body "+name);
            for(int angle=0;angle<8;++angle)for(int stage=0;stage<8;++stage) {
                auto e=actor;
                const auto floor=angle*.5f;
                e.position={6,.85f+floor,-5};
                e.facing=rotateY({0,0,1},angle*Pi*.25f);
                e.target=add(e.position,mul(e.facing,5));
                e.state=stage==0||stage==7?EnemyState::Ready:EnemyState::Windup;
                e.stateTime=1-stage/7.f;
                const auto signal=[&](auto &state,const auto &rule) {
                    const int f[]{-1,0,rule.shootFrame-1,rule.shootFrame,rule.shootFrame,
                                  rule.shootFrame+1,rule.attackFrames-1,-1};
                    state.attackFrame=f[stage];
                    state.fired=stage>=4&&stage<7;
                    const auto cue=models.props_.trailCast(e);
                    if(stage==3)require(cue.charge()==1&&!cue.fired,"hold at capacity "+name);
                    if(stage==4)require(cue.charge()==0&&cue.fired,"release before recovery "+name);
                };
                if(e.baby)signal(*e.baby,s.content->baby(id)->shot);
                if(e.evader&&id.type==22)signal(*e.evader,*s.content->evader(id));
                if(e.memBrain) {
                    signal(*e.memBrain,*s.content->memBrain(id));
                    e.lift=stage==3?1.09f:0;
                    e.memBrain->walkPhase=stage/8.f;
                }
                if(e.mirror)e.mirror->shootFrame=stage%4;
                if(e.guts) {
                    e.guts->rollPhase=stage/8.f;
                    e.guts->windup=stage==1?3:-1;
                    e.guts->chargeDirection=e.facing;
                    e.guts->charging=stage==2;
                }
                if(e.mushroom) {
                    e.mushroom->phase=stage==0?MushroomPhase::Blocking:MushroomPhase::Reveal;
                    e.mushroom->opening=stage/7.f;
                    e.mushroom->diagonal=angle%2;
                }
                if(e.targetHop) {
                    e.targetHop->arc=stage/7.f;
                    e.targetHop->airborne=stage>0&&stage<7;
                    e.position.y+=1.8f*std::sin(e.targetHop->arc*Pi);
                }
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"trail pose "+name);
                for(auto p:{box->min,box->max})
                    require(p.x>=outer->min.x&&p.x<=outer->max.x&&p.y>=outer->min.y&&p.y<=outer->max.y&&
                            p.z>=outer->min.z&&p.z<=outer->max.z,"camera and shadow bounds "+name);
                if(choice->propOnly||e.targetHop)
                    require(std::abs(box->min.y-CanyonEnemyProps::ground(e))<.00001f,"ground and lift "+name);
                if(e.targetHop) {
                    const auto fire=models.flameAnchor(e);
                    require(fire&&fire->y>=box->min.y&&fire->y<=box->max.y,"flame follows jumping body");
                }
                if(choice->carries) {
                    auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    int n=0;
                    models.props_.attachments(e,asset.model,pos,scale,[&](auto,Matrix,Color){++n;});
                    const int expected=insect?(id.variant==3?4:1):e.baby?int(stage>0&&stage<4):
                                       e.mirror?int(e.mirror->shootFrame>0):id.type==16?1:1+!e.evader->fired;
                    require(n==expected,"attachment count "+name+" "+std::to_string(n));
                    if(e.baby) {
                        e.state=EnemyState::Teleporting;
                        e.baby->visibility=.5f;
                        const auto half=models.placement(asset,e,*choice);
                        require(models.bounds(e)&&std::abs(half.second*2-scale)<.00001f,"partial teleport "+name);
                        e.baby->visibility=0;
                        require(!models.bounds(e),"fully vanished "+name);
                    }
                }
                ++count;
            }
        }
        require(count==1408,"trail actor coverage");
        std::cout<<"PASS 22 trail actors, "<<count<<" poses, attack holds, teleport, cargo, lift and shadows"<<std::endl;
    }
    static void jumpersAndCarriers(const Simulation &s,EnemyModels &models,std::span<const junction::CastView> views) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int count=0;
        for(const auto &view:views) {
            if(view.type!=87&&view.type!=238&&view.type!=34&&view.type!=855&&
               !(view.type==29&&view.variant==1))continue;
            auto e=junction::castMember(*s.content,view);
            const auto tag=std::string(view.name);
            const auto choice=models.appearance(e);
            require(choice&&!EnemyModels::selection(e)&&models.prepare(e)&&models.ready(e),"canyon model "+tag);
            auto &asset=models.assets_[size_t(choice->slot)];
            if(e.targetHop||view.type==87) {
                e.position={0,.85f,0};e.target={2,.85f,0};e.state=EnemyState::Windup;
                guides(s,e);
                if(e.leaper) {
                    e.leaper->target=e.target;e.leaper->phase=2;e.targetHop->airborne=true;
                    guides(s,e);
                    e.leaper->phase=0;
                }
            }
            if(e.targetHop)require(asset.model.clipDuration(view.type==34?"RabbitJumpUp":"Attack")>0,
                                   "missing jump clip "+tag);
            SkinnedModel::PoseSnapshot rest;
            for(int i=0;i<64;i++) {
                const int phase=i%8;
                if(i==32) {
                    e.statuses.emplace();e.statuses->unshrunkRadius=e.radius;
                    e.statuses->visualScale=.5f;e.radius*=.5f;
                }
                e.age=.073f*i;
                e.position={-1,4.85f,4};e.facing=rotateY({0,0,1},Pi*(i/8)/4);
                e.velocity=mul(e.facing,phase?3.f:0.f);
                if(e.targetHop) {
                    auto &h=*e.targetHop;
                    h.airborne=phase>0&&phase<7;
                    h.arc=h.airborne?float(phase)/7:0;
                    e.position.y+=(view.type==34?6.f:1.f)*std::sin(Pi*h.arc);
                    e.state=h.airborne?EnemyState::Jumping:EnemyState::Ready;
                } else if(view.type==87) {
                    const auto *p=s.content->lobWalker(e.monster);
                    const int frames[]{-1,0,p->shootFrame-1,p->shootFrame,p->shootFrame,
                                       p->shootFrame+1,p->attackFrames-1,-1};
                    e.lob->attackFrame=frames[phase];e.lob->fired=phase>=4&&phase<7;
                    e.state=e.lob->attackFrame<0?EnemyState::Ready:EnemyState::Windup;
                    if(phase==3||phase==4)require(models.props_.armLift(e)==1,"queue hold "+tag);
                } else if(view.type==855)e.state=phase>2?EnemyState::Charging:EnemyState::Ready;
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"actor bounds "+tag);
                for(auto point:{box->min,box->max})
                    require(point.x>=outer->min.x&&point.x<=outer->max.x&&point.y>=outer->min.y&&
                            point.y<=outer->max.y&&point.z>=outer->min.z&&point.z<=outer->max.z,
                            "camera or shadow clipping "+tag);
                if(e.targetHop) {
                    require(std::abs(box->min.y-(e.position.y-.85f))<.00001f,"doubled leap or drifting sole "+tag);
                    require(box->min.x<=e.position.x&&box->max.x>=e.position.x&&
                            box->min.z<=e.position.z&&box->max.z>=e.position.z,"jump left collision center "+tag);
                }
                if(e.lob) {
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    int vessels=0;
                    models.props_.attachments(e,asset.model,pos,scale,[&](auto part,Matrix matrix,Color color) {
                        ++vessels;
                        Box piece{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                        models.props_.include(piece)(part,matrix,color);
                        const auto palm=asset.model.jointPosition("Hand_R",{},pos,e.facing,scale);
                        require(palm&&distance(*palm,mul(add(piece.min,piece.max),.5f))<.001f&&piece.min.y>4,
                                "vessel lost hand or hit ground "+tag);
                    });
                    require(vessels==int(!e.lob->fired),"release before accepted shot "+tag);
                }
                if(!i)require(asset.model.capturePose(rest)&&!rest.meshes.empty(),"rest pose "+tag);
                if(i==4) {
                    SkinnedModel::PoseSnapshot pose;
                    require(asset.model.capturePose(pose)&&pose.meshes.front().positions!=rest.meshes.front().positions,
                            "unchanged active pose "+tag);
                }
                ++count;
            }
        }
        require(count==448,"coverage for jumpers, carriers and bull");
        std::cout<<"PASS 7 jumping, throwing and charging actors, "<<count<<" states, joints, release, arcs and bounds"<<std::endl;
    }
    static void shells(const Simulation &s,EnemyModels &models,std::span<const junction::CastView> views) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int count=0;
        for(const auto &view:views) {
            const auto *rule=s.content->host(monsterId(view.type,view.variant));
            if(!rule&&(view.type<278||view.type>280))continue;
            auto e=junction::castMember(*s.content,view);
            const auto choice=models.appearance(e);
            const auto tag=std::string(view.name);
            require(choice&&!EnemyModels::selection(e)&&models.prepare(e)&&models.ready(e),"canyon selection "+tag);
            for(int i=0;i<64;i++) {
                e.position={-1,4.85f,4};e.age=.073f*i;
                e.facing=rotateY({0,0,1},Pi*i/8.f);
                e.velocity=mul(e.facing,3);
                e.target=add(e.position,mul(e.facing,5));
                e.flash=i%8==6?.15f:0;
                if(i==32) {
                    e.statuses.emplace();e.statuses->unshrunkRadius=e.radius;
                    e.statuses->visualScale=.5f;e.radius*=.5f;
                }
                if(rule) {
                    auto &h=*e.host;
                    const int frames[]{-1,0,rule->openFrame-1,rule->openFrame,
                                       rule->shootFrame-1,rule->shootFrame,rule->shootFrame,
                                       rule->closeFrame-1,rule->closeFrame,rule->frames-1};
                    h.frame=frames[i%10];
                    h.fired=h.frame>rule->shootFrame||(h.frame==rule->shootFrame&&i%10!=5);
                    h.exposed=h.frame>=rule->openFrame&&h.frame<rule->closeFrame;
                    h.shake=h.frame<0&&i>0;
                    h.clock=.016f;
                    e.state=h.frame<0?EnemyState::Ready:h.exposed?EnemyState::Exposed:EnemyState::Windup;
                    const auto a=CanyonEnemyProps::hatchPose(e,*rule);
                    const bool armed=h.frame>=0&&!h.fired;
                    require(a.vulnerable==(!rule->armored||h.exposed)&&armed==(a.charge>0),"armour or charge "+tag);
                    if(i%10==5)require(a.charge==1,"held volley or slam "+tag);
                    const bool mobile=rule->motion==HostMotion::Walk;
                    int pieces=0,hot=0;
                    const auto signal=ColorLerp({235,98,33,255},{255,244,119,255},a.charge);
                    bool red=false,blue=false;
                    float marker=-100,roof=-100;
                    models.props_.visit(e,[&](auto part,Matrix matrix,Color c) {
                        ++pieces;
                        const bool exposed=c.r==255&&c.g==63;
                        const bool shielded=c.r==92&&c.b==221;
                        red|=exposed;
                        blue|=shielded;
                        Box b{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                        models.props_.include(b)(part,matrix,c);
                        if(ColorToInt(c)==ColorToInt(signal))++hot;
                        else if(exposed||shielded)marker=b.max.y;
                        else roof=std::max(roof,b.max.y);
                    });
                    const int ports=armed?(rule->slam?1:int(rule->volley.size())):0;
                    require(marker>roof,"latch hidden by housing "+tag);
                    require(red==a.vulnerable&&blue!=red&&pieces==3+2*mobile+int(bool(rule->slam))+a.vulnerable+ports
                            &&hot==ports,"armour latch and loaded ports "+tag);
                    if(i==5||i==6||i==0)guides(s,e,armed);
                } else if(e.blackGlobin)e.blackGlobin->walkPhase=float(i%22)/22;
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"actor bounds "+tag);
                for(auto point:{box->min,box->max})
                    require(point.x>=outer->min.x&&point.x<=outer->max.x&&point.y>=outer->min.y&&
                            point.y<=outer->max.y&&point.z>=outer->min.z&&point.z<=outer->max.z,
                            "camera or shadow clipping "+tag);
                const bool floating=rule&&rule->motion==HostMotion::Float;
                // The inherited Frontier stride lifts and plants the boot.
                // Keep its travel below one reference pixel and test the
                // exact standing sole separately in the matched view.
                const float error=std::abs(box->min.y-4-(floating?CanyonEnemyProps::hover(e):0.f));
                require(error<(choice->humanoid?.025f:.001f),"lift or sole "+tag);
                if(!rule) {
                    const bool bare=e.monster.type==280;
                    require(choice->carries!=bare,"mask ownership");
                    auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    int masks=0;
                    if(!bare)models.props_.attachments(e,asset.model,pos,scale,[&](auto part,Matrix matrix,Color color) {
                        ++masks;
                        Box piece{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                        models.props_.include(piece)(part,matrix,color);
                        const auto skin=asset.model.bounds(pos,e.facing,scale);
                        require(piece.min.y>=4&&piece.min.y<=skin.max.y&&piece.max.y>skin.min.y&&
                                color.g>color.r&&color.b>color.r,"disconnected mask "+tag);
                    });
                    require(masks==int(!bare),"mask joint "+tag);
                }
                ++count;
            }
        }
        require(count==576,"split and hatch coverage");
        std::cout<<"PASS 9 split and hatch actors, "<<count<<" states, armour, queue holds, split attachments and bounds"<<std::endl;
    }
    static void growths(const Simulation &s,EnemyModels &models) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int count=0;
        for(int type:{30,88})for(int v=0;v<3;++v) {
            auto e=junction::castMember(*s.content,{"growth",type,v,2,0,0,0,0});
            const bool walking=type==88;
            const auto *def=s.content->boil(e.monster);
            const auto &cycle=def?def->cycle:*s.content->sack(e.monster);
            const auto choice=models.appearance(e);
            require(choice&&!EnemyModels::selection(e)&&choice->propOnly!=walking&&
                    choice->carries==walking&&models.prepare(e)&&models.ready(e),"growth selection");
            e.position={0,.85f,12};
            const float idle=length(sub(models.bounds(e)->max,models.bounds(e)->min));
            e.hp=e.maxHp*.25f;
            const auto hurt=*models.bounds(e);
            const float ratio=length(sub(hurt.max,hurt.min))/idle;
            require(std::abs(ratio-(walking?1.f:.6625f))<.0001f,"health and growth scale");
            e.hp=e.maxHp;
            for(int i=0;i<64;++i) {
                auto scope=models.beginPoseFrame();
                const int t=i%16;
                if(i==32) {
                    e.statuses.emplace();
                    e.statuses->unshrunkRadius=e.radius;
                    e.statuses->visualScale=.5f;
                    e.radius*=.5f;
                }
                e.age=.073f*i;
                e.facing=rotateY({0,0,1},Pi*i/8.f);
                e.velocity=mul(e.facing,walking&&t>=12?5.f:0.f);
                auto &a=*e.sack;
                a.shake=v==2&&!walking&&i<16;
                a.frame=t>=12?-1:(t>=6?cycle.eventFrame:cycle.eventFrame-1);
                a.fired=!a.shake&&t>=8&&t<12;
                e.state=t<12?EnemyState::Windup:EnemyState::Ready;
                auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer&&std::abs(box->min.y)<.00001f,"growth grounding");
                for(auto p:{box->min,box->max})
                    require(p.x>=outer->min.x&&p.x<=outer->max.x&&p.y>=outer->min.y&&p.y<=outer->max.y&&
                            p.z>=outer->min.z&&p.z<=outer->max.z,"growth shadow bounds");
                int pieces=0;
                Box body{};
                auto inspect=[&](auto part,Matrix matrix,Color color) {
                    Box piece{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                    models.props_.include(piece)(part,matrix,color);
                    if(!pieces++)body=piece;
                    else {
                        require(piece.min.y<body.max.y&&piece.max.y>body.min.y,"floating bud");
                        const bool bright=color.g>205&&color.r>230;
                        require(bright==(!a.shake&&!a.fired&&t<12),"release or shake changed charge");
                    }
                };
                if(walking) {
                    auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [pos,scale]=models.placement(asset,e,*choice);
                    models.props_.attachments(e,asset.model,pos,scale,inspect);
                    const auto rig=asset.model.bounds(pos,e.facing,scale);
                    require(body.min.y>rig.min.y&&body.min.y<rig.max.y,"growth left walking carrier");
                } else models.props_.visit(e,inspect);
                require(pieces==(v==0?5:v==1?2:4),"growth pieces");
                if(i==16||i==8||i==0)guides(s,e,!a.shake&&!a.fired);
                ++count;
            }
        }
        require(count==384,"growth pose coverage");
        std::cout<<"PASS 6 growths, "<<count<<" poses, health, carry, shake, charge, release and visibility"<<std::endl;
    }
    static void mills(const Simulation &s,EnemyModels &models) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        // Include modes absent from the sample campaigns and both phases of
        // the alternating pattern. Derive expected axes independently of draw.
        int checked=0;
        for(auto id:{monsterId(42),monsterId(42,1),monsterId(42,2),monsterId(201),monsterId(202),
                     monsterId(202,10),monsterId(202,10,1),monsterId(202,11),monsterId(202,11,1),
                     monsterId(203),monsterId(235),monsterId(236),monsterId(804),monsterId(804,0,1),
                     monsterId(804,0,2),monsterId(804,0,3)}) {
            auto e=junction::castMember(*s.content,{"stone",id.type,id.variant,2,0,0,0,0,false,id.subtype});
            const auto *def=s.content->statue(id);
            require(def&&!EnemyModels::selection(e)&&models.prepare(e)&&models.ready(e),"stone actor selection");
            const auto mode=def->attack;
            const bool quake=mode==StatueAttack::Quake,pull=mode==StatueAttack::Attraction;
            for(int i=0;i<32;++i) {
                e.position={-1,1.35f,4};
                e.age=.0375f*i;
                e.target=add(e.position,{3,0,5});
                e.facing=quake?rotateY({-1,0,0},-Pi*.5f*id.subtype):rotateY({0,0,1},Pi*(i/2)/8);
                e.statueVolley=i;
                e.statueDisabled=def->clear!=StatueClear::Never&&i%8>=6;
                e.statuePullActive=!e.statueDisabled&&(id.type==235||i%4<2);
                bool warn=!e.statueDisabled&&(quake||def->windup>0)&&i%4<2;
                e.state=warn?EnemyState::Windup:EnemyState::Ready;
                e.stateTime=warn?(quake?def->hopSeconds:def->windup)*.5f:0;
                e.lift=warn&&quake?def->hopHeight:0;
                if(i==16){e.statuses.emplace();e.statuses->unshrunkRadius=e.radius;e.radius*=.5f;e.statuses->visualScale=.5f;}
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer&&length(sub(box->min,outer->min))<.00001f&&length(sub(box->max,outer->max))<.00001f,
                        "stone camera/shadow bounds");
                const float ground=e.position.y-.85f+e.lift;
                require(std::abs(box->min.y-ground)<.00001f,"stone floor and wave hop height");
                std::vector<Vector3> offsets;
                models.props_.visit(e,[&](auto part,Matrix matrix,Color tint){
                    Box b{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                    models.props_.include(b)(part,matrix,tint);
                    require(b.min.y>=ground-.00001f,"buried wheel attachment");
                    offsets.push_back(unit(horizontal(sub(mul(add(b.min,b.max),.5f),e.position))));
                });
                if(e.statueDisabled)require(offsets.size()==2,"disabled mill still signals");
                else if(pull)require(offsets.size()==(e.statuePullActive?7:3),"wrong suction phase");
                else {
                    int count=mode==StatueAttack::Triple?3:mode==StatueAttack::Cross?4:1;
                    require(int(offsets.size())==3+count+int(warn),"wrong number of lane or charge cues");
                    for(int n=0;n<count;++n) {
                        auto expected=e.facing;
                        if(count==4)expected=rotateY({1,0,0},def->angle+(i%2+2*n)*Pi/4);
                        if(count==3)expected=rotateY(e.facing,(n-1)*def->spread);
                        require(Vector3DotProduct(expected,offsets[offsets.size()-count+n])>.9999f,
                                "wheel stone fails to point along the next attack");
                    }
                }
                if(!i&&warn) {
                    // The quake clips its chevrons at the active room boundary.
                    // Exercise it on the south floor, away from the underpass.
                    e.position={0,.85f,12};
                    require(s.arena.roomAt(e.position)==s.room,"guide fixture outside active room");
                    guides(s,e);
                }
                ++checked;
            }
        }
        require(checked==512,"stone mode coverage");
        std::cout<<"PASS 16 stone hazards, "<<checked<<" poses, lanes, pull, shutdown, hop and visibility"<<std::endl;
    }
    static void carriers(const Simulation &s,EnemyModels &models) {
        using junction::require;
        models.setCanyonPresentation(true,nullptr,s.content.get());
        int count=0;
        float maximum=0;
        auto inspect=[&](MonsterId id,int expected) {
            auto e=junction::castMember(*s.content,{"loaded",id.type,id.variant,1,0,0,0,0});
            e.monster=id;
            const auto choice=models.appearance(e);
            require(!models.selection(e) && choice && models.prepare(e) && models.ready(e),"canyon-only carrier");
            for(int t=0;t<72;++t) {
                auto frame=models.beginPoseFrame();
                e.age=t/30.f;
                e.position={4,.85f,-9};
                e.facing=rotateY({0,0,1},2*Pi*t/36);
                e.state=t<18?EnemyState::Ready:EnemyState::Charging;
                e.velocity=mul(e.facing,t<9?0.f:t<18?1.5f:11.f);
                if(e.leper){e.leper->walkPhase=(t%24)/24.f;e.leper->transition=t%15;}
                if(e.leperFlesh){e.leperFlesh->animation=(t%24)/24.f;e.leperFlesh->flip=t%2;e.leperFlesh->shape=t%4;}
                if(t==36){e.champion=3;e.championVisual=1.2f;}
                if(t==54){e.statuses.emplace();e.statuses->unshrunkRadius=e.radius;e.radius*=.5f;e.statuses->visualScale=.5f;}
                const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"carrier visibility bounds");
                for(Vector3 point:{box->min,box->max})
                    require(point.x>=outer->min.x && point.x<=outer->max.x && point.y>=outer->min.y &&
                            point.y<=outer->max.y && point.z>=outer->min.z && point.z<=outer->max.z,
                            "carrier inside visibility bounds");
                int pieces=0;
                auto inspectPart=[&](auto part,Matrix matrix,Color color) {
                    Box piece{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
                    models.props_.include(piece)(part,matrix,color);
                    const auto center=mul(add(piece.min,piece.max),.5f);
                    if(id==monsterId(23,3)) {
                        const auto *c=s.content->charge(id);
                        const auto tail=sub(e.position,mul(unit(horizontal(e.facing)),c->tailOffset*e.radius));
                        const float error=distance(center,tail);
                        maximum=std::max(maximum,error);
                        require(error<.00001f,"flank stone follows charge hit position");
                    }
                    if(id.type==25||id.type==819)
                        require(piece.min.y>=0&&distance(center,e.position)<1.9f,"cargo above ground and near flyer");
                    if(e.leperFlesh)require(distance(center,e.position)<.00001f,"released stone follows controller");
                    ++pieces;
                };
                if(choice->propOnly)models.props_.visit(e,inspectPart);
                if(choice->attached()) {
                    auto &asset=models.assets_[size_t(choice->slot)];
                    const auto [at,scale]=models.placement(asset,e,*choice);
                    models.props_.attachments(e,asset.model,at,scale,inspectPart);
                }
                require(pieces==expected,"number of carried pieces "+monsterIdText(id));
                ++count;
            }
        };
        for(int variant:{0,1,2})inspect(monsterId(25,variant),variant==1?0:1);
        inspect(monsterId(819),1);
        inspect(monsterId(819,1),1);
        for(int subtype=0;subtype<4;++subtype)inspect(monsterId(310,0,subtype),4-subtype);
        inspect(monsterId(310,1),1);
        for(int variant:{1,2,3})inspect(monsterId(23,variant),variant==3?1:0);
        std::cout<<"PASS "<<count<<" carrier poses, cargo counts, released pieces, max tail error "<<maximum<<std::endl;
    }
    static void quarry(const MechanicsLibrary &content,EnemyModels &models) {
        using junction::require;
        auto member=[&](int type,int variant) {
            auto e=junction::castMember(content,{"quarry",type,variant,3,0,0,0,0});
            e.position={0,.85f,0};
            if(type==19){e.segmentedEncounter=1;e.segmentArmor=1;}
            if(type==906){e.phase=0;e.position.y=.12f+e.radius+.25f;}
            if(type==68||type==69)e.position.y=e.radius+.05f;
            models.setCanyonPresentation(false);
            require(!models.appearance(e),"ordinary mode unchanged");
            models.setCanyonPresentation(true);
            require(models.prepare(e)&&models.ready(e),"quarry models");
            return e;
        };
        auto pieces=[&](const Enemy &e,int statics,int attachments) {
            auto frame=models.beginPoseFrame();
            auto box=models.bounds(e),outer=models.conservativeBounds(e);
            require(box&&outer,"quarry bounds");
            for(Vector3 point:{box->min,box->max})
                require(point.x>=outer->min.x && point.x<=outer->max.x && point.y>=outer->min.y &&
                        point.y<=outer->max.y && point.z>=outer->min.z && point.z<=outer->max.z,
                        "quarry visibility bounds");
            const auto choice=*models.appearance(e);
            int bodies=0,hands=0;
            if(choice.propOnly||models.props_.riding(e))
                models.props_.visit(e,[&](auto,Matrix,Color){++bodies;});
            if(choice.quarryActor) {
                auto &asset=models.assets_[size_t(choice.slot)];
                const auto [at,scale]=models.placement(asset,e,choice);
                models.props_.attachments(e,asset.model,at,scale,[&](auto,Matrix,Color){++hands;});
            }
            require(bodies==statics&&hands==attachments,"quarry attachments "+std::to_string(e.monster.type));
            return *box;
        };
        for(int variant:{2,3}) {
            auto e=member(19,variant);
            const auto full=pieces(e,2,0);
            e.segmentArmor=0;
            const auto empty=pieces(e,1,0);
            require(std::abs(empty.min.y-full.min.y)<.00001f&&empty.max.y<full.max.y,"ore removed in place");
            e.segmentHead=true;
            pieces(e,1,0);
        }
        pieces(member(809,0),2,0);
        for(int variant:{0,1}) {
            auto miner=member(68,variant);
            pieces(miner,0,2);
            miner.bossParts=1;
            pieces(miner,0,1);
            miner.bossParts=3;
            pieces(miner,0,0);
            pieces(member(68,10+variant),1,0);
            auto bandit=member(69,variant);
            pieces(bandit,0,0);
            bandit.state=EnemyState::Teleporting;
            require(!models.bounds(bandit),"hidden bandit");
            auto rider=member(906,variant);
            rider.state=EnemyState::Windup;
            const auto mounted=pieces(rider,1,variant?0:1);
            require(std::abs(mounted.min.y-.19f)<.0001f,"wheels touch rail heads");
            rider.state=EnemyState::Teleporting;
            require(!models.bounds(rider),"hidden cart");
            if(!variant) {
                rider.state=EnemyState::Ready;
                rider.phase=1;rider.position.y=.85f;
                require(std::abs(pieces(rider,0,0).min.y-.000286425f)<.00005f,"boots on ground");
            }
        }
        std::cout<<"PASS quarry armor, lamps, teleport, rider, decoy and bounds\n";
    }

    // Compare the same actor twice so visibility, motion and pose caching
    // can't conceal a change to the original rig, normals or bone transforms.
    static void poses(const MechanicsLibrary &content,EnemyModels &models) {
        using junction::require;
        int checked=0;
        for(int type:{10,11,13,14,18,23,85,222,244,249,20,67})for(int variant=0;variant<(type==10||type==11?2:1);++variant) {
            auto e=junction::castMember(content,{"pose",type,variant,(type==20||type==67)?3:1,0,0,0,0});
            const auto choice=*models.selection(e);
            auto &asset=models.assets_[size_t(choice.slot)];
            float low=100,high=-100;
            for(int i=0;i<60;++i) {
                e.age=i/30.f;
                e.position={-15,4.2f,-4};
                e.facing={std::sin(e.age*3),0,std::cos(e.age*3)};
                e.velocity=mul(e.facing,i<12?0.f:3.f);
                if(e.gaper){e.gaper->walkPhase=(i%24)/24.f;e.gaper->eyeOpenness=i/60.f;}
                if(e.headless)e.headless->animationTicks=i;
                if(e.roundWorm)e.roundWorm->frame=i<13?17:i;
                if(e.duke){e.duke->state=i<40?13:0;e.duke->frame=i;}
                if(e.monstro){e.monstro->action=i<30?MonstroAction::JumpDown:MonstroAction::Spit;e.monstro->frame=i%30;e.lift=std::max(0.f,1.f-i/30.f);}
                if(type==23)e.state=i<30?EnemyState::Ready:EnemyState::Charging;
                if(i==45){e.champion=3;e.championVisual=1.2f;}
                if(i==52){e.statuses.emplace();e.statuses->unshrunkRadius=e.radius;e.radius*=.5f;e.statuses->visualScale=.5f;}
                models.setCanyonPresentation(false);
                require(models.bounds(e).has_value(),"legacy actor bounds");
                SkinnedModel::PoseSnapshot old,next;
                require(asset.model.capturePose(old),"first skeleton");
                models.setCanyonPresentation(true);
                auto box=models.bounds(e),outer=models.conservativeBounds(e);
                require(box&&outer,"canyon bound");
                for(Vector3 point:{box->min,box->max})
                    require(point.x>=outer->min.x && point.x<=outer->max.x && point.y>=outer->min.y &&
                            point.y<=outer->max.y && point.z>=outer->min.z && point.z<=outer->max.z,
                            "conservative animated fit "+std::to_string(type));
                require(asset.model.capturePose(next) && next.meshes.size()==old.meshes.size() &&
                        old.bones.size()==next.bones.size() && !old.bones.empty() &&
                        !std::memcmp(old.bones.data(),next.bones.data(),old.bones.size()*sizeof(Transform)),"actor bones");
                for(size_t j=0;j<next.meshes.size();++j)
                    require(old.meshes[j].positions==next.meshes[j].positions && old.meshes[j].normals==next.meshes[j].normals,
                            "local deformed actor mesh");
                const float bottom=box->min.y-(e.position.y-.85f);
                low=std::min(low,bottom);
                high=std::max(high,bottom);
                ++checked;
            }
            require(low>=(choice.flying?0.f:-.1f),"lower animation envelope "+std::to_string(type));
            std::cout<<"POSE "<<type<<"."<<variant<<" "<<choice.asset<<" min/max bottom "<<low<<" / "<<high<<std::endl;
        }
        std::cout<<"PASS "<<checked<<" exact actor poses and conservative camera/shadow bounds"<<std::endl;
    }
    // Cast straight down through all sole vertices. The raised leg can
    // leave the boards. Check the supporting foot against the actual mesh.
    static float boots(const Model &model,Vector3 position,float yaw,float scale,const Section &section,bool chute=false) {
        const auto matrix=MatrixMultiply(model.transform,MatrixMultiply(MatrixMultiply(
            MatrixScale(scale,scale,scale),MatrixRotateY(yaw)),MatrixTranslate(position.x,position.y,position.z)));
        return boots(model,matrix,position.y,section,chute);
    }
    static float boots(const Model &model,const Matrix &matrix,float rootY,const Section &section,bool chute=false) {
        float closest=100;
        for(int i=0;i<model.meshCount;++i) {
            const auto &m=model.meshes[i];
            const auto *v=m.animVertices?m.animVertices:m.vertices;
            for(int j=0;j<m.vertexCount;++j,v+=3) {
                const auto p=Vector3Transform({v[0],v[1],v[2]},matrix);
                if(p.y>rootY+.54f)continue;
                float top=-100;
                for(float offset:{0.f,-.02f,.02f}) {
                    // Across a longitudinal chute seam, the neighbouring
                    // board is at the same z. A diagonal retry looks uphill.
                    Ray ray{{p.x+offset,8,p.z+(chute?0:offset)},{0,-1,0}};
                    for(const auto &f:section.triangles) {
                        if((f[0].z>ray.position.z && f[1].z>ray.position.z && f[2].z>ray.position.z) ||
                           (f[0].z<ray.position.z && f[1].z<ray.position.z && f[2].z<ray.position.z) ||
                           (f[0].x>ray.position.x && f[1].x>ray.position.x && f[2].x>ray.position.x) ||
                           (f[0].x<ray.position.x && f[1].x<ray.position.x && f[2].x<ray.position.x))continue;
                        const auto hit=GetRayCollisionTriangle(ray,f[0],f[1],f[2]);
                        if(hit.hit)top=std::max(top,hit.point.y);
                    }
                    if(top> -10)break;
                }
                if(top> -10)closest=std::min(closest,p.y-top);
            }
        }
        return closest;
    }
    // Unlike the fixed-pose survey, drive the ordinary controller at its real
    // pace. The dodge clips include both an airborne roll and a ground slide.
    static bool riverStride(const Simulation &start,const Section &boards,const std::string &name) {
        using junction::require;
        const auto &ford=*start.arena.canyon->basin()->ford;
        enum Motion { Run, Diagonal, Strafe, SlideOnto, SlideAcross, SlideOff, Roll };
        int samples=0,air=0,dodges=0;
        float step=0,clearance=1,airError=0,travelError=0;
        PlayerModel actor;
        for(float sign:{-1.f,1.f})for(auto motion:{Run,Diagonal,Strafe,SlideOnto,SlideAcross,SlideOff,Roll}) {
            auto trial=std::make_unique<Simulation>(start);
            auto &p=trial->player;
            const auto forward=mul(ford.across,sign),side=ford.tangent();
            const float edge=ford.halfSpan+1;
            const float lane=motion==Diagonal?1.2f:0;
            const auto direction=unit(add(forward,mul(side,lane/edge)));
            p.position=ford.at(-lane,-sign*edge);
            p.position.y=.85f;
            p.facing=forward;
            p.velocity={};
            actor.update(*trial);
            auto along=[&]{return dot(sub(p.position,ford.centre),forward);};
            int boosted=0;
            float previous=actor.floorOffset_-actor.canyonFit_.floorOffset;
            for(int i=0;i<360 && along()<edge;++i) {
                Input in;
                in.movement=direction;
                in.fire=motion==Strafe;
                in.aimDirection=in.fire?side:forward;
                in.aim=add(p.position,mul(*in.aimDirection,4));
                if(!boosted && (motion==SlideOnto || motion==Roll ||
                    (motion==SlideAcross && along()>-2.2f) || (motion==SlideOff && along()>ford.halfSpan-2))) {
                    in.dodge=true;
                    if(motion==Roll)in.movement={};
                    ++dodges;
                }
                const bool dash=in.dodge || p.dodge>0;
                const auto before=p.position;
                trial->step(in);
                actor.update(*trial);
                if(dash) {
                    ++boosted;
                    const auto expected=mul(forward,6.f*3.4f*Tick);
                    travelError=std::max(travelError,length(sub(sub(p.position,before),expected)));
                }
                const float lift=actor.floorOffset_-actor.canyonFit_.floorOffset;
                if(motion<SlideOnto)step=std::max(step,std::abs(lift-previous));
                previous=lift;
                // During the standing dodge the entire rig clears the deck.
                // Compare the translation of that pose with its dry origin.
                if(motion==Roll && p.dodge>0 && std::abs(along())<ford.halfSpan-.55f) {
                    float low=100;
                    for(int j=0;j<actor.model_.meshCount;++j) {
                        const auto &mesh=actor.model_.meshes[j];
                        for(int k=0;k<mesh.vertexCount;++k)
                            low=std::min(low,actor.canyonFit_.floorOffset+actor.scale_*mesh.animVertices[3*k+1]);
                    }
                    if(low>.123f) {
                        ++air;
                        airError=std::max(airError,std::abs(lift-.123f));
                    }
                }
                // A sole may miss the wood entirely on the banks or in the air.
                const float contact=boots(actor.model_,add(p.position,{0,actor.floorOffset_-.85f,0}),
                                          actor.yaw_,actor.scale_,boards);
                if(contact<10)clearance=std::min(clearance,contact);
                ++samples;
            }
            require(along()>=edge && trial->room==start.room,"river motion stopped short "+name);
            require((motion>=SlideOnto?boosted>=9:!boosted) && (motion!=Strafe || trial->stats.shots>start.stats.shots),
                    "river input ignored "+name);
        }
        std::cout<<"RIVER STRIDE "<<name<<" poses "<<samples<<" dodges "<<dodges<<" air "<<air
                 <<" lost height "<<airError<<" run step "<<step<<" clearance "<<clearance
                 <<" dodge travel error "<<travelError<<std::endl;
        return air>0 && dodges==8 && airError<.00001f && step<.05f &&
               clearance>-.001f && clearance<.001f && travelError<.0001f;
    }
    // Sample both directions against the fitted Synty planks, independently
    // of the player/monster render offsets and of the wading collision plane.
    static bool riverFooting(Simulation &sim,const std::string &name) {
        using junction::require;
        const auto &basin=*sim.arena.canyon->basin();
        const auto &crossing=*basin.crossing;
        const auto &ford=*basin.ford;
        const auto parts=crossingArt::load(sourceAssetDirectory()/"western/crossing.mesh",crossing,sim.arena.visualSeed);
        const auto mesh=crossingArt::fordMesh(parts,{},basin,sim.arena.visualSeed,[](Vector3,float){});
        Section planks;
        for(size_t i=0;i<mesh.triangles.size();++i) {
            const auto c=mesh.colors[i];
            const int rgb=(c.r<<16)|(c.g<<8)|c.b;
            if(rgb==0xbd733a || rgb==0x9e5731) {
                const auto &face=mesh.triangles[i];
                if(face[0].y<.2f)planks.triangles.push_back(face);
            }
        }
        const size_t boards=21+6*(int(ford.landing())+int(ford.leftPier)+int(ford.rightPier));
        require(planks.triangles.size()==boards*parts.tread.triangles.size(),"all fitted bridge and pier planks");
        PlayerModel actor;
        EnemyModels models;
        // A ground rig keeps the same pose and relative hop height. An
        // airborne rig and actors on a different level ignore the boards.
        for(int type:{85,13})for(float y:{.85f,4.f}) {
            auto walker=junction::castMember(*sim.content,{"ford",type,0,1,0,0,0,0});
            walker.position=ford.centre;
            walker.position.y=y;
            walker.lift=.2f;
            models.setCanyonPresentation(true,&crossing,sim.content.get());
            const auto before=models.bounds(walker);
            models.setCanyonPresentation(true,&crossing,sim.content.get(),&ford);
            const auto after=models.bounds(walker),outer=models.conservativeBounds(walker);
            const float dy=type==85 && y<1?.123f:0;
            require(before && after && outer && std::abs(after->min.y-before->min.y-dy)<.00001f &&
                    std::abs(after->max.y-before->max.y-dy)<.00001f &&
                    after->min.y>=outer->min.y && after->max.y<=outer->max.y,"river rig and visibility");
        }
        models.setCanyonPresentation(true,&crossing,sim.content.get(),&ford);
        auto e=junction::castMember(*sim.content,{"feet",10,1,1,0,0,0,0});
        const auto choice=*models.selection(e);
        auto &asset=models.assets_[size_t(choice.slot)];
        auto &p=sim.player;
        const auto original=p;
        const double time=sim.stats.duration;
        float minP=100,maxP=-100,minE=100,maxE=-100,stepP=0,stepE=0;
        int samples=0;
        for(float sign:{-1.f,1.f}) {
            float prevP=0,prevE=0;
            const float near=-ford.halfSpan-1, far=ford.halfSpan+1+(ford.landing()?2.7f:0);
            const int frames=int(std::ceil((far-near)*60/5));
            for(int i=0;i<=frames;++i) {
                const float along=std::lerp(near,far,float(sign>0?i:frames-i)/frames);
                auto point=ford.at(0,along);
                point.y=.85f;
                p.position=e.position=point;
                p.facing=e.facing=mul(ford.across,sign);
                p.velocity=e.velocity=mul(p.facing,5);
                sim.stats.duration=e.age=i/60.f;
                actor.update(sim);
                e.gaper->walkPhase=(i%42)/42.f;
                const auto bounds=models.bounds(e),outer=models.conservativeBounds(e);
                require(bounds && outer && bounds->min.y>=outer->min.y && bounds->max.y<=outer->max.y,
                        "river walker and visibility");
                auto [at,scale]=models.placement(asset,e,choice);
                const float extraP=actor.floorOffset_-actor.canyonFit_.floorOffset;
                if(i) {
                    stepP=std::max(stepP,std::abs(extraP-prevP));
                    stepE=std::max(stepE,std::abs(at.y-prevE));
                }
                prevP=extraP;prevE=at.y;
                if(i==0 || i==frames) {
                    const float dry=asset.canyon.offset*e.radius;
                    require(std::abs(extraP)<.001f&&std::abs(at.y-dry)<.001f,
                            "dry landing "+std::to_string(extraP)+" / "+std::to_string(at.y-dry));
                }
                if(along<near+1.55f || along>far-1.55f)continue;
                const auto &skin=asset.model.asset_;
                at.y+=skin.floor*scale;
                const auto hero=boots(actor.model_,add(p.position,{0,actor.floorOffset_-.85f,0}),actor.yaw_,actor.scale_,planks);
                const auto foe=boots(skin.model,at,std::atan2(e.facing.x,e.facing.z),scale,planks);
                minP=std::min(minP,hero);maxP=std::max(maxP,hero);
                minE=std::min(minE,foe);maxE=std::max(maxE,foe);
                ++samples;
            }
        }
        p=original;
        sim.stats.duration=time;
        std::cout<<"RIVER BOOTS "<<name<<" samples "<<samples<<" player "<<minP<<" / "<<maxP
                 <<" enemy "<<minE<<" / "<<maxE<<" largest lift change "<<stepP<<" / "<<stepE<<std::endl;
        require(std::max(stepP,stepE)<.05f,"river landing discontinuity "+name);
        return riverStride(sim,planks,name) && samples>100 && std::min(minP,minE)>-.015f && std::max(maxP,maxE)<.11f;
    }
    // Test each timber separately. A single ray through both rails would
    // count the air between them as solid.
    struct StairMesh {
        const Section &mesh;
        Section treads;
        std::vector<std::pair<size_t,size_t>> rails;
        StairMesh(const Section &boards,const crossingArt::Parts &parts,bool lookout):mesh(boards) {
            const auto beam=parts.tread.triangles.size();
            size_t end=(lookout?CanyonFooting::LookoutSteps+1:CanyonFooting::WestSteps)*beam;
            junction::require(end<=mesh.triangles.size(),"missing stair treads");
            treads.triangles.assign(mesh.triangles.begin(),mesh.triangles.begin()+end);
            auto piece=[&](size_t size){rails.emplace_back(end,end+size);end+=size;};
            for(int side=0;side<2;++side) {
                for(int post=0;post<(lookout?3:4);++post) {
                    piece(parts.post.triangles.size());
                    if(!lookout)piece(beam); // post cap
                }
                piece(beam);
                piece(beam);
            }
            junction::require(end==mesh.triangles.size(),"stair timber count");
        }
        bool clipped(const Model &model,Matrix transform,const CanyonCrossing::Rise *rise) const {
            for(int i=0;i<model.meshCount;++i) {
                const auto &m=model.meshes[i];
                const auto *v=m.animVertices?m.animVertices:m.vertices;
                for(int j=0;j<m.vertexCount;++j,v+=3) {
                    const auto p=Vector3Transform({v[0],v[1],v[2]},transform);
                    const float x=rise?rise->local(p).x:p.x+CanyonCrossing::Offset;
                    if(std::abs(std::abs(x)-(rise?CanyonCrossing::Rise::HalfWidth:1.62f))>.12f)continue;
                    for(auto [first,last]:rails) {
                        float low=100,high=-100;
                        for(auto k=first;k<last;++k) {
                            const auto &f=mesh.triangles[k];
                            const auto hit=GetRayCollisionTriangle({{p.x,8,p.z},{0,-1,0}},f[0],f[1],f[2]);
                            if(hit.hit) {
                                low=std::min(low,hit.point.y);
                                high=std::max(high,hit.point.y);
                            }
                        }
                        if(low+.001f<p.y && p.y<high-.001f)return true;
                    }
                }
            }
            return false;
        }
    };
    // The fixed-pose survey below misses both ends of a stair. Walk through
    // them at gameplay speed with the original mixer and collision ramp.
    static void stairStrides(Game &game,const std::filesystem::path &out) {
        using junction::require;
        using C=CanyonCrossing;
        auto start=std::move(game.run);
        const auto &c=*start->arena.canyon->basin()->crossing;
        const auto parts=crossingArt::load(sourceAssetDirectory()/"western/crossing.mesh",c,start->arena.visualSeed);
        std::ofstream trace,diagonals;
        if(!out.empty()) {
            std::filesystem::create_directories(out);
            trace.open(out/"treads.tsv");
            trace<<"route\tsign\tinput\ttick\tx\ty\tz\tdodge\tphase\trun\tlift\tgap\n"<<std::setprecision(9);
            diagonals.open(out/"diagonal.tsv");
            diagonals<<"route\tsign\tinput\ttick\tx\ty\tz\tdodge\tphase\trun\tlift\tgap\tside\tlateral\tshift\n"
                     <<std::setprecision(9);
        }
        enum Motion { Run, Strafe, SlideIn, SlideOut, Roll };
        int samples=0,angled=0,misses=0,rigChecks=0;
        float stretch=0;
        for(int route=0;route<=int(c.rises.size());++route) {
            const auto *rise=route?&c.rises[route-1]:nullptr;
            const auto boards=rise?crossingArt::approach(parts,c,rise):parts.stairs;
            const StairMesh timbers(boards,parts,rise!=nullptr);
            const auto foot=rise?rise->world(0,.85f,C::Rise::Foot):Vector3{-C::Offset,.85f,-C::Foot};
            const auto up=!rise?Vector3{0,0,1}:rise->turn()?Vector3{-1,0,0}:Vector3{0,0,-1};
            const auto length=rise?C::Rise::Run:C::Run;
            const auto bottom=rise?rise->parent:start->arena.passages.at(C::Stairs).rooms[0];
            const int top=rise?rise->room:C::West;
            // Slide on flat ground just past the last step. Exercise both
            // sides of the broadened support region and reverse direction.
            const Vector3 across{up.z,0,-up.x};
            {
                auto flat=std::make_unique<Simulation>(*start);
                PlayerModel actor;
                auto &p=flat->player;
                for(int dir:{1,-1})for(int tick=0;tick<13;++tick) {
                    p.position=add(add(foot,mul(up,-1.25f)),mul(across,dir*(tick-6)*.4f));
                    p.dodgeMoving=true;
                    p.dodge=.22f-(tick+1)*Tick;
                    p.facing=p.dodgeDirection=mul(across,float(dir));
                    flat->stats.duration+=Tick;
                    actor.update(*flat);
                    require(!actor.stairTilt_ && actor.floorOffset_==actor.canyonFit_.floorOffset &&
                            actor.current_==PlayerAnimation::DodgeSlide,"flat slide caught a stair");
                    ++misses;
                }
            }
            for(int sign:{1,-1})for(auto [motion,side]:std::array<std::pair<Motion,int>,9>{{
                {Run,0},{Strafe,0},{SlideIn,0},{SlideOut,0},{Roll,0},
                {SlideIn,-1},{SlideIn,1},{SlideOut,-1},{SlideOut,1}}}) {
                game.run=std::make_unique<Simulation>(*start);
                auto &s=*game.run;
                for(int room:{sign==1?top:bottom,sign==1?bottom:top}) {
                    s.jumpDebug(room);
                    if(!s.roomClear)s.clearRoomDebug();
                }
                const auto forward=mul(up,float(sign));
                auto &p=s.player;
                p.position=add(foot,mul(up,sign==1?-1.25f:length+1.25f));
                p.position.y+=c.floor(p.position,0).value();
                p.velocity={};p.facing=forward;
                auto along=[&]{return dot(sub(p.position,foot),up);};
                auto progress=[&]{return sign==1?along():length-along();};
                PlayerModel actor;
                actor.update(s);
                float prev=actor.floorOffset_-actor.canyonFit_.floorOffset;
                float low=100,high=-100,step=0,peak=0,dodgePeak=0;
                int contacts=0,tilted=0,dodgeTicks=0;
                bool fired=false;
                const auto label=std::to_string(route)+(sign==1?"-up-":"-down-")+std::to_string(motion)
                    +(side==0?"":side>0?"-right":"-left");
                float previousShift=0;
                std::unique_ptr<Renderer> renderer;
                const bool capture=side?side==1 && ((route==0 && sign==1 && motion==SlideIn) ||
                                                   (route==1 && sign==-1 && motion==SlideOut)):
                    (route==0||route==2) && (motion==Run || (sign==1 && motion==SlideIn));
                if(!out.empty() && capture) {
                    renderer=std::make_unique<Renderer>();
                    game.updateCamera(10);
                    BeginDrawing();renderer->draw(game);EndDrawing();
                }
                for(int i=0;i<180 && progress()<length+1;++i) {
                    Input in;
                    in.movement=forward;
                    in.fire=motion==Strafe;
                    in.aimDirection=in.fire?Vector3{forward.z,0,-forward.x}:forward;
                    in.aim=add(p.position,mul(*in.aimDirection,4));
                    if(!fired && motion>=SlideIn && progress()>(motion==SlideOut?length-2:-1.f)) {
                        in.dodge=fired=true;
                        if(motion==Roll)in.movement={};
                        if(side)in.movement=unit(add(forward,mul(across,float(side*sign))));
                    }
                    s.step(in);
                    actor.update(s);
                    if(p.dodge>0)++dodgeTicks;
                    const float lift=actor.floorOffset_-actor.canyonFit_.floorOffset;
                    const auto transform=actor.drawTransform(p);
                    // The procedural foot placement may bend knees, but
                    // the animated skeleton must retain its authored lengths.
                    for(int j=0;j<actor.model_.boneCount;++j) {
                        const int parent=actor.model_.bones[j].parent;
                        if(parent<0)continue;
                        const auto &joint=actor.worldPose_[j],&base=actor.worldPose_[parent];
                        const float authored=dw::length(Vector3Multiply(actor.pose_[j].translation,base.scale));
                        const float posed=distance(joint.translation,base.translation);
                        require(std::isfinite(posed) && std::abs(posed-authored)<.0001f,"leg stretch "+label);
                        stretch=std::max(stretch,std::abs(posed-authored));
                        ++rigChecks;
                    }
                    if(p.dodge>0)dodgePeak=std::max(dodgePeak,lift);
                    const float gap=boots(actor.model_,transform,p.position.y+actor.floorOffset_-.85f,timbers.treads);
                    const float shift=dot(sub({transform.m12,0,transform.m14},p.position),across);
                    if(side) {
                        ++angled;
                        require(!timbers.clipped(actor.model_,transform,rise),"rail overlap "+label+" "+std::to_string(i));
                        require(std::abs(shift)<=.551f && std::abs(shift-previousShift)<.30f,"rail shift "+label);
                        previousShift=shift;
                    }
                    if(actor.stairTilt_) {
                        ++tilted;
                        require(p.dodge>0 && p.dodgeMoving,"unexpected tilt "+label);
                        for (int wrist : {actor.right_.hand, actor.left_.hand}) {
                            require(wrist>=0,"missing rifle hand "+label);
                            const auto hand=actor.worldPose_[size_t(wrist)].translation;
                            require(distance(Vector3Transform(hand,transform),actor.worldPoint(hand,p))<.0001f,
                                    "hand detached during stair slide "+label);
                        }
                    }
                    if(gap<10) {
                        ++contacts;
                        low=std::min(low,gap);high=std::max(high,gap);
                    }
                    step=std::max(step,std::abs(lift-prev));prev=lift;peak=std::max(peak,lift);
                    ++samples;
                    auto &log=side?diagonals:trace;
                    if(log.is_open()) {
                        log<<route<<'\t'<<sign<<'\t'<<motion<<'\t'<<i<<'\t'<<p.position.x<<'\t'
                           <<p.position.y<<'\t'<<p.position.z<<'\t'<<p.dodge<<'\t'<<actor.animationTime()<<'\t'
                           <<along()<<'\t'<<lift<<'\t'<<gap;
                        if(side)log<<'\t'<<side<<'\t'<<dot(sub(p.position,foot),across)<<'\t'<<shift;
                        log<<'\n';
                    }
                    if(renderer) {
                        game.updateCamera(10);
                        BeginDrawing();renderer->draw(game);
                        if((motion==Run && (i==10||i==14||i==39||i==64||i==69||i==73)) ||
                           (motion==SlideIn && i>=3 && i<=14) || (motion==SlideOut && i>=60 && i<=71))
                            CanyonCliffCapture::frame(out/(label+"-"+std::to_string(i)+".png"));
                        else EndDrawing();
                        // Sample both sides of the rails at the same tick.
                        // The normal camera resumes before the next input.
                        if(side==1 && ((motion==SlideIn && i==10) || (motion==SlideOut && i==69))) {
                            const auto camera=game.camera;
                            const auto eye=sub(camera.position,camera.target);
                            for(int turn:{1,2,3}) {
                                game.camera.position=add(camera.target,rotateY(eye,turn*Pi*.5f));
                                BeginDrawing();renderer->draw(game);
                                CanyonCliffCapture::frame(out/(label+"-"+std::to_string(i)+"-turn"+
                                                               std::to_string(turn)+".png"));
                            }
                            game.camera=camera;
                        }
                    }
                }
                std::cout<<"TREAD "<<label<<" contacts "<<contacts<<" min "<<low<<" max "<<high
                         <<" change "<<step<<" lift "<<peak<<" end "<<progress()<<std::endl;
                // Room admission happens farther inside the gate than the
                // landing. Check the physical height here in either direction.
                const auto expected=sign==1?(rise?rise->profile.height:c.height(C::West)):0.f;
                require(progress()>=length+1 && contacts>10 && std::abs(p.position.y-.85f-expected)<.001f &&
                        (motion<SlideIn?dodgeTicks==0:dodgeTicks>=9),"stair traversal "+label);
                const bool slide=motion==SlideIn || motion==SlideOut;
                require(slide?tilted>0:tilted==0,"slide pitch outside its clip "+label);
                require(low>=-.001f && peak<CanyonFooting::MaxLift && step<.30f,
                        "stair boot contact or discontinuity "+label);
                require(!slide || dodgePeak<.54f,"excessive slide lift "+label);
            }
        }
        game.run=std::move(start);
        require(rigChecks>samples,"empty skeleton check");
        std::cout<<"PASS stair bones "<<rigChecks<<" max length change "<<stretch<<std::endl;
        std::cout<<"PASS diagonal stair poses "<<angled<<" flat passes "<<misses<<std::endl;
        std::cout<<"PASS stair inputs "<<samples<<" poses"<<std::endl;
    }
    // Measure both complete and cropped Synty rigs with the real linked
    // pose buffers. A second actor occupies the same slot between passes.
    static void enemySteps(const Simulation &sim,EnemyModels &models) {
        using junction::require;
        using C=CanyonCrossing;
        const auto &c=*sim.arena.canyon->basin()->crossing;
        const auto parts=crossingArt::load(sourceAssetDirectory()/"western/crossing.mesh",c,sim.arena.visualSeed);
        int samples=0,corrected=0,restores=0,bones=0;
        float stretch=0,lowest=0,peak=0;
        for(int route=0;route<=int(c.rises.size());++route) {
            const auto *rise=route?&c.rises[route-1]:nullptr;
            const auto boards=rise?crossingArt::approach(parts,c,rise):parts.stairs;
            const StairMesh timbers(boards,parts,rise!=nullptr);
            const auto foot=rise?rise->world(0,.85f,C::Rise::Foot):Vector3{-C::Offset,.85f,-C::Foot};
            const auto up=!rise?Vector3{0,0,1}:rise->turn()?Vector3{-1,0,0}:Vector3{0,0,-1};
            const auto span=rise?C::Rise::Run:C::Run;
            for(int type:{10,11})for(int variant:{0,1}) {
                auto e=junction::castMember(*sim.content,{"boots",type,variant,1,0,0,0,0});
                const auto choice=*models.selection(e);
                auto &asset=models.assets_[size_t(choice.slot)];
                auto &skin=asset.model.asset_;
                float old=0,current=0,change=0;
                int clipped=0,misses=0;
                for(int sign:{1,-1}) {
                    float previous=0;
                    for(int i=0;i<=72;++i) {
                        const float t=(sign==1?i:72-i)/72.f;
                        e.position=add(foot,mul(up,(span+1.2f)*t-.6f));
                        const auto y=c.floor(e.position,0);
                        require(y.has_value(),"enemy stair path");
                        e.position.y=*y+.85f;
                        e.facing=mul(up,float(sign));
                        e.velocity=mul(e.facing,3);
                        e.age=i/30.f;
                        if(e.gaper)e.gaper->walkPhase=float(i%32)/32;
                        const float yaw=std::atan2(e.facing.x,e.facing.z);
                        models.setCanyonPresentation(true,nullptr,sim.content.get());
                        require(bool(models.bounds(e)),"unadjusted walker");
                        const auto authored=skin.world;
                        auto [base,scale]=models.placement(asset,e,choice);
                        base.y+=skin.floor*scale;
                        const auto support=CanyonFooting::at(&c,e.position);
                        base.y+=support.lift(skin.model,base,yaw,scale);
                        const float before=boots(skin.model,base,yaw,scale,timbers.treads);
                        old=std::min(old,before);
                        clipped+=before<-.001f;

                        models.setCanyonPresentation(true,&c,sim.content.get());
                        const auto frame=models.beginPoseFrame();
                        const auto box=models.bounds(e),outer=models.conservativeBounds(e);
                        require(box && outer && box->min.y>=outer->min.y && box->max.y<=outer->max.y,
                                "stair pose outside animation envelope");
                        auto [at,scale2]=models.placement(asset,e,choice);
                        require(scale==scale2 && at.x==base.x && at.z==base.z,"stair scale and centre");
                        at.y+=skin.floor*scale;
                        const float gap=boots(skin.model,at,yaw,scale,timbers.treads);
                        if(gap==100)++misses;
                        current=std::min(current,gap);
                        if(i)change=std::max(change,std::abs(asset.treadLift-previous));
                        previous=asset.treadLift;
                        for(int j=0;j<skin.model.boneCount;++j) {
                            const int parent=skin.model.bones[j].parent;
                            if(parent<0)continue;
                            auto size=[&](const auto &pose){
                                return length(sub(pose[j].translation,pose[parent].translation));
                            };
                            const float delta=std::abs(size(authored)-size(skin.world));
                            require(std::isfinite(delta) && delta<.0001f,"enemy leg stretch");
                            stretch=std::max(stretch,delta);
                            ++bones;
                        }
                        if(before<-.001f) {
                            require(std::memcmp(authored.data(),skin.world.data(),authored.size()*sizeof(Transform))!=0,
                                    "enemy feet still rigid");
                            ++corrected;
                        }
                        if(i%9==0) {
                            auto other=e;
                            ++other.id;
                            other.position=add(foot,mul(up,-2.f));
                            const auto flat=models.bounds(other);
                            require(flat && asset.treadLift==0,"another actor inherited stair lift");
                            const auto again=models.bounds(e);
                            require(again && models.poseCacheStats().hits==1 && asset.treadLift==previous &&
                                    length(sub(again->min,box->min))==0 && length(sub(again->max,box->max))==0,
                                    "cached stair pose or lift lost");
                            ++restores;
                        }
                        ++samples;
                    }
                }
                lowest=std::min(lowest,current);peak=std::max(peak,change);
                std::cout<<"PURSUIT "<<route<<" "<<choice.asset<<" before "<<old<<" overlap "<<clipped
                         <<" after "<<current<<" outside "<<misses<<" change "<<change<<std::endl;
                require(clipped>0 && misses<32 && current>=-.001f && change<.30f,"enemy stair contact");
            }
        }
        std::cout<<"PASS enemy stair poses "<<samples<<" corrected "<<corrected<<" lowest "<<lowest
                 <<" change "<<peak<<" restores "<<restores<<" bones "<<bones<<" stretch "<<stretch<<std::endl;
    }
    // Sample the mesh independently of the equations used to support a boot.
    // Include both edges of each plank, the fastener caps and all six arms
    // of the yellow markings. Omit the handrails and their supports.
    static void inclinedBoards(const Simulation &sim,const crossingArt::Parts &mesh) {
        using junction::require;
        using C=CanyonCrossing;
        const auto &c=*sim.arena.canyon->basin()->crossing;
        auto deck=mesh.deck;
        deck.triangles.resize(30*(mesh.tread.triangles.size()+2*mesh.bolt.triangles.size()));
        crossingArt::Guards rails;
        const auto chute=crossingArt::approach(mesh,c,nullptr,true,&rails);
        const canyonBoards::DeckSurface fitted(c);
        require(chute.triangles.size()==13*mesh.tread.triangles.size(),"slide timbers and marks");
        for(bool bridge:{true,false}) {
            const auto &wood=bridge?deck:chute;
            float worst=0;
            int samples=0;
            for(const auto &f:wood.triangles)for(int i=0;i<=4;++i)for(int j=0;j<=4-i;++j) {
                const auto p=add(f[0],add(mul(sub(f[1],f[0]),i*.25f),mul(sub(f[2],f[0]),j*.25f)));
                const auto y=bridge?fitted.topAt(p):canyonBoards::chuteTop(p,c.height(C::East));
                worst=std::max(worst,p.y-y);
                ++samples;
            }
            std::cout<<"TIMBERS "<<(bridge?"deck":"chute")<<" samples "<<samples<<" penetration "<<worst<<std::endl;
            require(worst<.00001f,"mesh above sole support");
        }
        for(int i=-60;i<=60;++i) {
            const float x=i*.1f;
            require(!CanyonFooting::at(&c,{x,.85f,0}) && CanyonFooting::at(&c,{x,c.deck(x)+.85f,0}).span==&c,
                    "overlapping road and bridge");
        }
        // The chute is one-way. Only the span can be crossed in reverse.
        for(int route:{1,-1,0})for(int mode=0;mode<4;++mode) {
            auto trial=std::make_unique<Simulation>(sim);
            auto &s=*trial;
            const bool bridge=route!=0;
            const int from=route==1?C::West:C::East;
            const int to=bridge?(route==1?C::East:C::West):s.arena.passages[C::Chute].rooms[1];
            for(int room:{to,from}) {
                s.jumpDebug(room);
                if(!s.roomClear)s.clearRoomDebug();
            }
            auto &p=s.player;
            const Vector3 forward=bridge?Vector3{float(route),0,0}:Vector3{0,0,1};
            const float side=mode==1?.8f:mode==2?-.8f:0;
            p.position=bridge?Vector3{-6.6f*route,c.height(from)+.85f,side}:
                              Vector3{C::Offset+side,c.height(from)+.85f,C::Ledge-.7f};
            p.velocity={};
            p.facing=forward;
            s.stopClickMovement();
            PlayerModel actor;
            actor.update(s);
            auto progress=[&]{return bridge?p.position.x*route:p.position.z-C::Ledge;};
            const float end=bridge?6.6f:C::Run+.6f;
            int hits=0,boosted=0;
            float low=100,peak=0,step=0,previous=0;
            for(int i=0;i<270 && progress()<end;++i) {
                Input in;
                in.movement=forward;
                in.fire=mode==1;
                in.aimDirection=in.fire?Vector3{forward.z,0,-forward.x}:forward;
                in.aim=add(p.position,mul(*in.aimDirection,4));
                if(mode>=2 && !boosted && progress()>(bridge?-2.f:.45f)) {
                    in.dodge=true;
                    if(mode==3)in.movement={};
                }
                s.step(in);
                actor.update(s);
                if(p.dodge>0)++boosted;
                const float lift=actor.floorOffset_-actor.canyonFit_.floorOffset;
                const auto gap=boots(actor.model_,actor.drawTransform(p),p.position.y+actor.floorOffset_-.85f,
                                     bridge?deck:chute,!bridge);
                if(gap<10) {
                    ++hits;
                    low=std::min(low,gap);
                }
                peak=std::max(peak,lift);
                if(i)step=std::max(step,std::abs(lift-previous));
                previous=lift;
            }
            std::cout<<"SPAN "<<route<<" mode "<<mode<<" travel "<<progress()<<" poses "<<hits<<" lowest "<<low
                     <<" peak "<<peak<<" change "<<step<<" dodge "<<boosted<<std::endl;
            require(progress()>=end && hits>=20 && (mode<2?!boosted:boosted>=9),"span input or motion stopped");
            require(low>=-.001f && peak<CanyonFooting::MaxLift,"boots through fitted boards");
        }
    }
    static void footing(Simulation &sim,EnemyModels &models) {
        const auto &crossing=*sim.arena.canyon->basin()->crossing;
        const auto mesh=crossingArt::load(sourceAssetDirectory()/"western/crossing.mesh",crossing,sim.arena.visualSeed);
        inclinedBoards(sim,mesh);
        auto e=junction::castMember(*sim.content,{"feet",10,1,1,0,0,0,0});
        const auto choice=*models.selection(e);
        auto &asset=models.assets_[size_t(choice.slot)];
        models.setCanyonPresentation(true,&crossing,sim.content.get());
        PlayerModel actor;
        auto &p=sim.player;
        for(int route=0;route<4+int(crossing.rises.size());++route) {
            const auto *rise=route>=4?&crossing.rises[route-4]:nullptr;
            const auto boards=rise?crossingArt::approach(mesh,crossing,rise):Section{};
            const auto &surface=rise?boards:route==1?mesh.deck:route==3?mesh.chute:mesh.stairs;
            float minP=100,maxP=-100,minE=100,maxE=-100,prevP=0,prevE=0,stepP=0,stepE=0;
            for(int f=0;f<=120;++f) {
                const float t=f/120.f;
                const bool deck=route==1;
                Vector3 point=deck?Vector3{-5+10*t,4,0}:Vector3{-15,.85f,-11.2f+4.6f*(route?1-t:t)};
                if(route==3)point={15,.85f,6.6f+t*4.6f};
                if(rise)point=rise->world(0,.85f,13.4f-t*4.8f);
                const auto y=crossing.floor(point,0);
                junction::require(bool(y),"walking height");
                point.y=*y+.85f;
                p.position=e.position=point;
                p.facing=e.facing=deck?Vector3{1,0,0}:Vector3{0,0,route?-1.f:1.f};
                if(route==3)p.facing=e.facing={0,0,1};
                if(rise)p.facing=e.facing=rise->turn()?Vector3{-1,0,0}:Vector3{0,0,-1};
                p.velocity=e.velocity=mul(p.facing,deck?5.f:2.3f);
                sim.stats.duration=e.age=f/60.f;
                actor.update(sim);
                e.gaper->walkPhase=(f%42)/42.f;
                const auto b=models.bounds(e);
                junction::require(bool(b),"walker");
                auto [at,scale]=models.placement(asset,e,choice);
                const float extraP=actor.floorOffset_-actor.canyonFit_.floorOffset,extraE=at.y+(.85f-point.y);
                if(f) {
                    stepP=std::max(stepP,std::abs(extraP-prevP));
                    stepE=std::max(stepE,std::abs(extraE-prevE));
                }
                prevP=extraP;prevE=extraE;
                const auto &skin=asset.model.asset_;
                at.y+=skin.floor*scale;
                const auto hero=boots(actor.model_,add(p.position,{0,actor.floorOffset_-.85f,0}),actor.yaw_,actor.scale_,surface,route==3);
                const auto foe=boots(skin.model,at,std::atan2(e.facing.x,e.facing.z),scale,surface,route==3);
                minP=std::min(minP,hero);maxP=std::max(maxP,hero);
                minE=std::min(minE,foe);maxE=std::max(maxE,foe);
            }
            // A rigid sole on a smooth ramp crosses a tread by at most
            // half a riser, plus a small seam allowance. No per-step snaps.
            const float allowed=rise?rise->profile.height/(2*CanyonFooting::LookoutSteps)+.01f:
                route==1?.11f:route==3?.08f:crossing.height(CanyonCrossing::West)/(2*CanyonFooting::WestSteps)+.01f;
            junction::require(std::max({-minP,maxP,-minE,maxE})<allowed,"boot contact "+std::to_string(route));
            junction::require(std::max(stepP,stepE)<.10f,"boot discontinuity "+std::to_string(route));
            std::cout<<"SUPPORT "<<route<<" player "<<minP<<" / "<<maxP<<" enemy "<<minE<<" / "<<maxE<<" largest lift change "<<stepP<<" / "<<stepE<<std::endl;
            junction::require(std::min(minP,minE)>=-.001f,"boot below fitted timber");
        }
    }
};
} // namespace dw

namespace junction {
inline void stairReview(const std::filesystem::path &directory,const std::filesystem::path &out={}) {
    Game floor(directory/"actors-floor.save");
    floor.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    floor.rememberBalancePreset();
    floor.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    floor.seedText="42";
    floor.enableExhibition(true,0,true,true,true);
    auto draft=floor.currentOverrides();
    draft.setValue("canyon.rooms",15);
    floor.exhibition->overrides=draft;
    floor.restartExhibition(false);
    floor.update(Tick);
    require(floor.run && floor.run->arena.roomCount()==15 &&
            floor.run->arena.canyon->basin()->crossing->rises.size()==3,"all three lookouts");
    EnemyModels models;
    CanyonActorChecks::enemySteps(*floor.run,models);
    CanyonActorChecks::stairStrides(floor,out);
    CanyonActorChecks::footing(*floor.run,models);
    models.unload();
}
enum class CastReview { All, Visibility, Firelight, Outlaw, SecondOutlaw, Wildlife, Pursuit, Span, Underpass };
inline void castReview(const std::filesystem::path &directory,const std::filesystem::path &out,CastReview mode,
                       bool expedition=false) {
    Game game(directory/"actors.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="42";
    if(expedition)game.enableCanyonExpedition(true,0);
    else game.enableExhibition(true,0,true,true);
    auto &s=*game.run;
    if(expedition) {
        require(game.canyonExpedition() && s.arena.isCanyonFloor() && s.arena.roomCount()==9 &&
                s.expedition.seed==42 && s.floor==0,"seed 42 opening expedition");
        if(!out.empty()) {
            std::filesystem::create_directories(out);
            std::ofstream survey(out/"floor.json");
            const auto &grid=s.arena.canyon->basin()->surface;
            survey<<"{\"seed\":"<<s.arena.visualSeed<<",\"grid\":["
                  <<std::lround(grid.x/grid.step)<<","<<std::lround(grid.z/grid.step)<<","
                  <<grid.width-1<<","<<grid.depth-1<<"]";
            CanyonCliffCapture::survey(survey,s);
            survey<<"}\n";
            require(survey.good(),"expedition survey inputs");
        }
    }
    const auto &crossing=*s.arena.canyon->basin()->crossing;
    Renderer renderer;
    EnemyModels models;
    models.setCanyonPresentation(true,&crossing,s.content.get());
    const CastView fullCast[]={
        {"pursuer",10,1,1,3,7,-1,9},
        {"outlaw",10,0,1,3,-4,-1,-3},
        {"stairs",10,1,1,-15,-8.2f,-15,-11.2f},
        {"deck",10,0,1,2.1f,0,-2.1f,0,true},
        {"sentry",12,0,2,-11,-2,-15,-3},
        {"spider",85,0,1,3,8,0,11},
        {"buffalo",23,0,1,1,12,-2,15},
        {"meerkat",244,0,2,2,10,-1,12},
        {"honeybee",18,0,1,-1,13,-4,16},
        {"bumblebee",14,0,2,-2,9,-5,12},
        {"boar",20,0,3,3,12,-1,16},
        {"queen",67,0,3,2,11,-2,15},
        {"lamp-miner",68,0,3,3,12,-1,16},
        {"bandit",69,0,3,2,11,-2,15},
        {"partner",69,1,3,3,12,-1,16},
        {"rail-miner",906,0,2,2,11,-2,15},
        {"orbit-bee",808,0,2,-2,9,-5,12},
        {"green-spider",207,0,1,3,8,0,11},
        {"yellow-spider",206,0,1,3,8,0,11},
        {"cockroach",217,0,1,3,8,0,11},
        {"rat",21,0,1,3,8,0,11},
        {"small-rat",853,0,1,3,8,0,11},
        {"powder-bee",25,0,1,3,8,0,11},
        {"volley-bee",25,1,1,3,8,0,11},
        {"flood-bee",25,2,1,3,8,0,11},
        {"bundle-bee",819,0,1,3,8,0,11},
        {"carrier",310,0,1,3,8,0,11},
        {"ore",310,1,1,3,8,0,11},
        {"flood-buffalo",23,1,1,3,8,0,11},
        {"tar-buffalo",23,2,1,3,8,0,11},
        {"flank-buffalo",23,3,1,3,8,0,11},
        {"bone",227,0,2,3,8,0,11},
        {"burst",277,0,2,3,8,0,11},
        {"summon",61,0,1,3,8,0,11},
        {"ink",61,3,1,3,8,0,11},
        {"burning",10,2,1,3,8,0,11},
        {"olive",10,3,1,3,8,0,11,false,1},
        {"slate",10,3,1,3,8,0,11,false,2},
        {"brood",10,3,1,3,8,0,11,false,3},
        {"sage",10,3,1,3,8,0,11,false,4},
        {"rose",10,3,1,3,8,0,11,false,5},
        {"spit",61,1,1,3,8,0,11},
        {"soul",61,2,1,3,8,0,11},
        {"mother",61,4,1,3,8,0,11},
        {"bulb",61,5,1,3,8,0,11},
        {"blood",61,6,1,3,8,0,11},
        {"tainted",61,7,1,3,8,0,11},
        {"husk",220,0,1,3,8,0,11},
        {"tar",220,1,1,3,8,0,11},
        {"blue-husk",871,0,1,3,8,0,11},
        {"brook",870,0,1,3,8,0,11},
        {"signal",39,2,2,3,8,0,11},
        {"lamp",39,0,2,3,8,0,11},
        {"double",39,1,2,3,8,0,11},
        {"cross",39,3,2,3,8,0,11},
        {"return",39,22,2,3,8,0,11},
        {"spurs",15,0,2,3,8,0,11},
        {"pitch",15,1,2,3,8,0,11},
        {"ring",15,2,2,3,8,0,11},
        {"cinder",15,3,2,3,8,0,11},
        {"ochre",872,0,2,3,8,0,11},
        {"stride",814,0,1,3,8,0,11},
        {"wide",94,0,1,3,8,0,11},
        {"shale",818,0,1,3,8,0,11,false,1},
        {"coal",818,2,1,3,8,0,11,false,2},
        {"guard",41,0,1,3,8,0,11},
        {"runner",41,1,1,3,8,0,11},
        {"hinge",41,2,1,3,8,0,11},
        {"empty",41,3,1,3,8,0,11},
        {"mirror",41,4,1,3,8,0,11},
        {"spring",840,0,1,3,8,0,11},
        {"swoop",55,0,1,3,8,0,11},
        {"rust",55,1,1,3,8,0,11},
        {"escort",55,2,1,3,8,0,11},
        {"adult",854,0,1,3,8,0,11},
        {"satellite",96,0,1,3,8,0,11},
        {"twins",14,1,2,3,8,0,11},
        {"watch",42,0,2,3,8,0,11},
        {"arc",42,1,2,3,8,0,11},
        {"fan",42,2,2,3,8,0,11},
        {"sweep",201,0,2,3,8,0,11},
        {"fixed",202,0,2,3,8,0,11},
        {"axes",202,10,2,3,8,0,11},
        {"diagonal",202,10,2,3,8,0,11,false,1},
        {"ember",203,0,2,3,8,0,11},
        {"draw",236,0,2,3,8,0,11},
        {"quake",804,0,2,3,8,0,11,false,2},
        {"barrel",30,0,2,3,8,0,11},
        {"flower",30,1,2,3,8,0,11},
        {"nest",30,2,2,3,8,0,11},
        {"prickle",88,0,2,3,8,0,11},
        {"scuttle",88,1,2,3,8,0,11},
        {"skitter",88,2,2,3,8,0,11},
        {"sentinel",56,0,2,3,8,0,11},
        {"eagle",26,0,2,3,8,0,11},
        {"scarlet",26,1,1,3,8,0,11},
        {"indigo",26,2,2,3,8,0,11},
        {"hopper-cart",31,0,2,3,8,0,11},
        {"violet-cart",31,1,2,3,8,0,11},
        {"twin-cart",243,0,2,3,8,0,11},
        {"mask-coat",278,0,1,3,8,0,11},
        {"bare-coat",280,0,1,3,8,0,11},
        {"mask-spider",279,0,1,3,8,0,11},
        {"iron-hatch",27,0,2,3,8,0,11},
        {"copper-pot",27,1,2,3,8,0,11},
        {"stamp",27,3,2,3,8,0,11},
        {"rolling-hatch",204,0,2,3,8,0,11},
        {"rolling-pot",247,0,2,3,8,0,11},
        {"floating-hatch",859,0,2,3,8,0,11},
        {"pot-carrier",87,0,2,3,8,0,11},
        {"lamp-carrier",87,1,2,3,8,0,11},
        {"cask-carrier",238,0,2,3,8,0,11},
        {"hare",34,0,1,3,8,0,11},
        {"snow-hare",34,1,1,3,8,0,11},
        {"spring-spider",29,1,1,3,8,0,11},
        {"red-bull",855,0,1,3,8,0,11},
        {"watchlamp",60,0,2,3,8,0,11},
        {"stonebud",300,0,2,3,8,0,11},
        {"roller",40,0,1,3,8,0,11},
        {"copper-roller",40,1,1,3,8,0,11},
        {"rush-roller",40,2,1,3,8,0,11},
        {"seam",57,0,2,3,8,0,11},
        {"lode",57,1,2,3,8,0,11},
        {"rust-lode",57,2,2,3,8,0,11},
        {"fleeing",16,0,1,3,8,0,11},
        {"keeper",22,0,1,3,8,0,11},
        {"canal",22,1,1,3,8,0,11},
        {"double-red",53,0,1,3,8,0,11},
        {"double-black",53,1,1,3,8,0,11},
        {"ash-hare",54,0,1,3,8,0,11},
        {"drake",25,3,1,3,8,0,11},
        {"drake-cross",25,3,1,3,8,0,11,false,1},
        {"ivory-bee",25,4,1,3,8,0,11},
        {"swamp-bee",25,5,1,3,8,0,11},
        {"swift",38,0,2,3,8,0,11},
        {"snow-swift",38,1,2,3,8,0,11},
        {"swift-chick",38,1,2,3,8,0,11,false,1},
        {"rust-swift",38,3,2,3,8,0,11},
        {"thorn-bee",14,2,2,3,8,0,11},
        {"russet",16,1,1,3,8,0,11},
        {"powder-runner",16,2,1,3,8,0,11},
        {"sky-bag",22,2,1,3,8,0,11},
        {"plum-bag",22,3,1,3,8,0,11},
        {"night-bull",23,0,1,3,8,0,11,false,1},
        {"mud-runner",24,0,1,3,8,0,11},
        {"scout",24,1,1,3,8,0,11},
        {"tar-runner",24,2,1,3,8,0,11},
        {"ochre-runner",24,3,1,3,8,0,11},
        {"toxic-bee",25,6,1,3,8,0,11},
        {"cottontail",29,0,1,3,8,0,11},
        {"egg-spider",29,2,1,3,8,0,11},
        {"dust-hare",29,3,1,3,8,0,11},
        {"reed-beetle",32,0,1,3,8,0,11},
        {"falconer",35,0,1,3,8,0,11},
        {"falcon",35,1,1,3,8,0,11},
        {"red-falconer",35,2,1,3,8,0,11},
        {"red-falcon",35,3,1,3,8,0,11},
        {"tumble",44,0,1,3,8,0,11},
        {"runaway-wheel",44,1,1,3,8,0,11},
        {"ochre-digger",58,0,2,3,8,0,11},
        {"grey-digger",58,1,2,3,8,0,11},
        {"rose-digger",59,0,2,3,8,0,11},
        {"rose-lens",60,1,2,3,8,0,11},
        {"sun-lens",60,2,2,3,8,0,11},
        {"leveret",77,0,1,3,8,0,11},
        {"little-bee",80,0,1,3,8,0,11},
        {"dust-jumper",86,0,2,3,8,0,11},
        {"burrow-train",89,0,1,3,8,0,11},
        {"hive-keeper",205,0,1,3,8,0,11},
        {"herd",223,0,1,3,8,0,11},
        {"field-mouse",810,0,1,3,8,0,11},
        {"lookout-lamp",812,0,2,3,8,0,11},
        {"canvas",817,0,1,3,8,0,11},
        {"indigo-bag",817,1,1,3,8,0,11},
        {"gravel",820,0,1,3,8,0,11},
        {"coal-stack",820,1,1,3,8,0,11},
        {"red-runner",822,0,1,3,8,0,11},
        {"tremor",823,0,1,3,8,0,11},
        {"shale-stack",826,0,1,3,8,0,11},
        {"sand-mask",827,0,1,3,8,0,11},
        {"blood-mask",827,1,1,3,8,0,11},
        {"pitaya",861,0,2,3,8,0,11},
        {"wall-bloom",862,0,2,3,8,0,11},
        {"green-pot",874,0,1,3,8,0,11},
        {"bone-runner",889,0,1,3,8,0,11},
        {"orbit-bundle",819,1,1,3,8,0,11}
    };
    // Repeat the same model on several surfaces. A contrast fix at a single
    // lamp must also work away from the pool of light and on the upper road.
    const CastView contrastViews[]={
        {"coat-track",10,0,1,3,7,-1,9}, {"coat-open",10,0,1,3,8,0,11},
        {"coat-lamp",10,0,1,3,-4,-1,-3}, {"coat-deck",10,0,1,2.1f,0,-2.1f,0,true},
        {"coat-west",10,0,1,-11,-2,-15,-3}, {"coat-step",10,0,1,-15,-8.2f,-15,-11.2f},
        {"coat-camp",10,0,1,-2,9,-5,12}, {"coat-sand",10,0,1,3,12,-1,16},
        {"bee-track",14,0,2,3,7,-1,9}, {"bee-open",14,0,2,3,8,0,11},
        {"bee-lamp",14,0,2,3,-4,-1,-3}, {"bee-deck",14,0,2,2.1f,0,-2.1f,0,true},
        {"bee-west",14,0,2,-11,-2,-15,-3}, {"bee-step",14,0,2,-15,-8.2f,-15,-11.2f},
        {"bee-camp",14,0,2,-2,9,-5,12}, {"bee-sand",14,0,2,3,12,-1,16},
    };
    // Keep the original bridge-relative measurements. In this additional
    // series both actors and the camera move with the actual entrance ring.
    // The first offset reproduces the donor's original (-2,9) sample.
    constexpr float x=1.546456f,z=-.550511f;
    const CastView fireViews[]={
        {"coat-near",10,0,1,x,z,x-3,z+3}, {"bee-near",14,0,2,x,z,x-3,z+3},
        {"coat-side",10,0,1,.6f,1.8f,-2.4f,4.8f}, {"bee-side",14,0,2,.6f,1.8f,-2.4f,4.8f},
        {"coat-middle",10,0,1,3.2f,z,.2f,z+3}, {"bee-middle",14,0,2,3.2f,z,.2f,z+3},
        {"coat-edge",10,0,1,5.1f,z,2.1f,z+3}, {"bee-edge",14,0,2,5.1f,z,2.1f,z+3},
        {"coat-far",10,0,1,7.5f,z,4.5f,z+3}, {"bee-far",14,0,2,7.5f,z,4.5f,z+3},
    };
    const bool firelight=mode==CastReview::Firelight;
    const bool secondOutlaw=mode==CastReview::SecondOutlaw;
    const bool outlaw=mode==CastReview::Outlaw || secondOutlaw;
    const bool pursuit=mode==CastReview::Pursuit;
    const bool span=mode==CastReview::Span;
    const bool underpass=mode==CastReview::Underpass;
    const bool wildlife=mode==CastReview::Wildlife;
    // Same actor, lens and spot for every heading, then exercise the
    // shared jacket mesh with flash, champion and status colours.
    constexpr const char *turnNames[]{
        "idle-0","idle-1","idle-2","idle-3","idle-4","idle-5","idle-6","idle-7",
        "walk-0","walk-1","walk-2","walk-3","walk-4","walk-5","walk-6","walk-7",
        "hit","champion","poison","restored"
    };
    std::array<CastView,std::size(turnNames)> turns{};
    for(size_t i=0;i<turns.size();++i)turns[i]={turnNames[i],10,secondOutlaw?1:0,1,3,7,-1,9};
    std::span<const CastView> views=fullCast;
    // Sample all five undyed animals at the same eight spots, each with a
    // different heading. The boar and queen serve as unchanged controls.
    constexpr size_t spots=std::size(contrastViews)/2;
    static_assert(spots==8);
    std::vector<CastView> animals;
    if(wildlife) {
        for(const auto &model:fullCast) {
            const auto &name=model.name;
            if(name!="buffalo" && name!="honeybee" && name!="bumblebee" && name!="boar" && name!="queen")continue;
            for(size_t i=0;i<spots;++i) {
                auto v=contrastViews[i];
                v.name=name+v.name.substr(v.name.find('-'));
                v.type=model.type;
                v.role=model.role;
                animals.push_back(v);
            }
        }
        require(animals.size()==5*spots,"wildlife cast");
        views=animals;
    }
    if(outlaw)views=turns;
    // Sample both Western rigs on the west flight. Keep an unmodified pose
    // on either flat as a control for the shared animation and render passes.
    const CastView stairViews[]={
        {"lower",10,0,1,-15,-13,-15,-16}, {"ascent",10,1,1,-15,-10.65f,-15,-13.65f},
        {"stride",10,0,1,-15,-9.6f,-15,-12.6f}, {"turn",10,1,1,-15,-8.2f,-15,-11.2f},
        {"upper",10,1,1,-15,-4.25f,-15,-7.25f}, {"descent",10,0,1,-15,-7.35f,-15,-10.35f},
        {"return",10,1,1,-15,-9.2f,-15,-12.2f}, {"last",10,0,1,-15,-11.42f,-15,-14.42f}
    };
    if(pursuit)views=stairViews;
    // Sample both slopes of the elevated span and the three raised marks
    // on the one-way chute. The road below must never pick up deck support.
    const CastView spanViews[]={
        {"west-end",10,0,1,-5.24f,0,-2.24f,0,true}, {"west-span",10,1,1,-2.1f,0,.9f,0,true},
        {"east-span",10,0,1,2.1f,0,-.9f,0,true}, {"east-end",10,1,1,5.24f,0,2.24f,0,true},
        {"top-mark",10,0,1,15.28f,7.276f,15,10.276f}, {"mid-mark",10,1,1,15.34f,8.668f,15,11.668f},
        {"low-mark",10,0,1,15.32f,10.06f,15,13.06f}, {"beneath",10,1,1,2.1f,0,-.9f,0}
    };
    if(span)views=spanViews;
    // Both sides of the fade interval with eight walking poses in between.
    // Stop at the original lantern offset (3,-4) on the fourth exposure.
    std::array<CastView,10> road{};
    if(underpass) {
        for(int i=0;i<10;++i) {
            const float z=float(i)-7-(i>=8?.5f:0.f);
            road[i]={"pass-"+std::to_string(i),10,0,1,3,z,-1,z+1};
        }
        views=road;
    }
    if(mode==CastReview::Visibility)views=contrastViews;
    if(firelight)views=fireViews;
    if(mode!=CastReview::All && mode!=CastReview::Visibility && !firelight)
        require(!out.empty(),"comparison needs output");
    Vector3 origin{};
    if(firelight) {
        const auto &camp=s.arena.canyon->basin()->camp;
        require(camp && s.room==CanyonCrossing::South && game.canyonSceneTime==0,"lit start");
        origin=camp->ring;
        std::cout<<"FIXED ring "<<origin.x<<" "<<origin.z<<std::endl;
    }
    std::set<std::string> captureNames;
    for(const auto &view:views)
        require(captureNames.emplace(view.name).second,std::string("duplicate cast capture ")+view.name);
    const auto *campActor=entranceFire(s);
    const auto hearth=campActor ? std::make_optional(*campActor) : std::nullopt;
    for(auto &room:s.rooms)room.residents.clear();
    s.stats.duration=0;
    s.player.velocity={};s.player.facing={0,0,1};
    const Shader white=LoadShaderFromMemory(nullptr,"#version 330\nout vec4 color; void main(){color=vec4(1.);}");
    std::ofstream manifest;
    if(!out.empty()) {
        std::filesystem::create_directories(out);
        manifest.open(out/"actors.json");
        manifest<<std::setprecision(10)<<std::boolalpha<<"[\n";
    }
    for(const auto &v:views) {
        const std::string name=v.name;
        auto at=[&](float x,float z) {
            x+=origin.x;z+=origin.z;
            auto h=crossing.floor({x,v.deck?4.f:.85f,z},0.f);
            require(bool(h),"standing surface "+name);
            return Vector3{x,*h+.85f,z};
        };
        s.enemies={castMember(*s.content,v)};
        if(hearth)s.enemies.push_back(*hearth);
        auto &e=s.enemies.front();
        s.player.position=at(v.playerX,v.playerZ);
        e.position=at(v.x,v.z);
        const auto floor=e.position.y-.85f;
        const bool late=v.type==68||v.type==69||v.type==906;
        if(v.type==68||v.type==69)e.position.y=floor+e.radius+.05f;
        e.target=add(e.position,{0,0,1});
        game.updateCamera(10);
        const auto &cam=game.camera;
        const auto feet=GetWorldToScreen({e.position.x,floor,e.position.z},cam);
        const auto b=models.bounds(e);
        require(bool(b),"load "+name);
        const auto size=sub(b->max,b->min);
        const float bottom=b->min.y-floor;
        if(late)require(std::abs(size.y-(v.role==3?4.22329064f:2.31468335f))<.00005f&&
                        std::abs(bottom-(v.role==3?.000507026f:.000286425f))<.00005f,
                        "late upright height and sole "+name+" "+std::to_string(size.y)+" "+std::to_string(bottom));
        if(v.type==41) {
            const float factor=e.radius/.7f;
            require(std::abs(bottom-.000286425f*factor)<.00005f,"armour sole "+name);
            if(v.variant==3)require(size.y<1.8f,"cropped guard grew a head");
            else require(std::abs(size.y-2.01292566f*factor)<.00005f,"guard height "+name);
        }
        if(v.type==10 || v.type==244 || v.type==278 || v.type==56 || v.type==39 || CanyonEnemyProps::thrower(e)) {
            const auto support=CanyonFooting::at(&crossing,e.position);
            float upright=size.y;
            if(support.fitsLegs()) {
                // Both stairs and chute marks bend the supporting knee.
                // Check the upright rig independently of the fitted pose.
                models.setCanyonPresentation(true,nullptr,s.content.get());
                const auto flat=models.bounds(e);
                require(bool(flat),"unadjusted standing pose "+name);
                upright=flat->max.y-flat->min.y;
                models.setCanyonPresentation(true,&crossing,s.content.get());
            }
            require(std::abs(upright-(v.role==2?2.31468335f:2.01292566f))<.00005f,"upright height "+name);
            require(support ? bottom>0 && bottom<.35f : std::abs(bottom-.000286425f)<.00005f,
                    "upright sole "+name);
        }
        if(v.role==3)require(std::max({size.x,size.y,size.z})>4,"boss extent "+name);
        models.setCanyonPresentation(false);
        const auto original=models.bounds(e);
        models.setCanyonPresentation(true,&crossing,s.content.get());
        const auto fitted=models.bounds(e);
        models.setCanyonPresentation(false);
        const auto restored=models.bounds(e);
        if(!EnemyModels::selection(e))require(!original&&!restored&&fitted&&length(sub(b->min,fitted->min))==0,"canyon-only "+name);
        else require(original && fitted && restored && length(sub(original->min,restored->min))==0 &&
                length(sub(original->max,restored->max))==0 && length(sub(b->min,fitted->min))==0 &&
                length(sub(b->max,fitted->max))==0,"switching presentation "+name);
        models.setCanyonPresentation(true,&crossing,s.content.get());
        std::cout<<"CAST "<<name<<" size "<<size.x<<","<<size.y<<","<<size.z<<" sole "<<bottom<<std::endl;
        const auto turn=&v-views.data();
        const float yaw=span ? (turn<2?Pi*.5f:turn<4?-Pi*.5f:0.f) :
            pursuit ? (turn<4?0.f:Pi) : wildlife || (outlaw && turn<16) ? float(turn%8)*Pi/4 : 0;
        const bool moving=pursuit || span || underpass || (outlaw && turn>=8 && turn<16);
        if(outlaw || wildlife || moving) {
            e.facing={std::sin(yaw),0,std::cos(yaw)};
            if(moving) {
                e.velocity=mul(e.facing,3);
                e.gaper->eyeOpenness=1;
                e.gaper->walkPhase=float(turn%8)/8;
            }
            if(name=="hit")e.flash=.1f;
            if(name=="champion"){e.champion=3;e.championTint={98,145,197,255};}
            if(name=="poison")e.statuses.emplace().poison.frames=30;
        }
        const auto snapshot=[&]{
            const auto save=directory/"actors-state.save";
            saveCrossing(save,s,game.balancePreset);
            std::ifstream bytes(save,std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(bytes),{});
        };
        auto before=snapshot();
        BeginDrawing();
        renderer.draw(game);
        if(!out.empty())CanyonCliffCapture::frame(out/(name+"-roughshod.png"));
        else EndDrawing();
        require(snapshot()==before,"rendering changed simulation "+name);
        if(name=="boar") {
            CanyonActorChecks::boarGuide(game,renderer,e);
            require(snapshot()==before,"boar guide control leaked");
        }
        if(firelight) {
            // Inactive-room control at precisely the same pose and time.
            // No simulation step. The visible camp and halo must remain.
            const auto start=s.room;
            if(hearth)s.rooms[0].residents.push_back(*hearth);
            s.room=CanyonCrossing::North;
            const auto inactive=snapshot();
            BeginDrawing();
            renderer.draw(game);
            if(!out.empty())CanyonCliffCapture::frame(out/(name+"-roughshod-away.png"));
            else EndDrawing();
            require(snapshot()==inactive && game.canyonSceneTime==0,"inactive control changed state");
            s.room=start;
            s.rooms[0].residents.clear();
            require(snapshot()==before,"room control leaked");
        }
        if(out.empty())continue;
        auto isolate=[&](const std::string &suffix,const auto &draw) {
            BeginDrawing();ClearBackground(BLACK);BeginMode3D(cam);
            draw();
            EndMode3D();
            CanyonCliffCapture::frame(out/(name+"-roughshod-"+suffix+".png"));
        };
        isolate("mask",[&]{models.draw(e,white);});
        isolate("turn",[&]{
            Enemy sample=e;
            for(int i=0;i<8;++i) {
                const float a=i*Pi/4,u=(i%4-1.5f)*8,w=i<4?-6.f:6.f;
                sample.position=add(cam.target,{(u+w)*.70710678f,0,(w-u)*.70710678f});
                sample.facing={std::sin(a),0,std::cos(a)};
                models.draw(sample,white);
            }
        });
        if(&v!=views.data())manifest<<",\n";
        manifest<<"{\"name\":\""<<name<<"\"";
        if(outlaw || wildlife || moving)manifest<<",\"yaw\":"<<yaw<<",\"moving\":"<<moving;
        if(firelight)manifest<<",\"ring\":["<<origin.x<<','<<origin.z<<']';
        manifest<<",\"role\":"<<v.role<<",\"x\":"<<v.x<<",\"z\":"<<v.z
                <<",\"playerX\":"<<v.playerX<<",\"playerZ\":"<<v.playerZ<<",\"deck\":"<<v.deck
                <<",\"floor\":"<<floor<<",\"height\":"<<size.y<<",\"sole\":"<<bottom
                <<",\"feet\":["<<feet.x<<","<<feet.y<<"]}";
    }
    if(!out.empty())manifest<<"\n]\n";
    if(mode!=CastReview::All) {
        if(!out.empty())require(manifest.good(),"visibility capture failed");
        models.unload();UnloadShader(white);
        std::cout<<(underpass?"PASS ten underpass poses including the lantern\n":
                    span?"PASS deck, chute and road under the span\n":
                    pursuit?"PASS two Western pursuers on stairs and flats\n":
                    wildlife?"PASS five animals at eight locations and headings each\n":
                    outlaw?"PASS eight idle and walking headings, three colour controls and recovery\n":
                    firelight?"PASS two actors at five camp offsets, active and inactive\n":
                            "PASS two actors in eight locations each\n");
        return;
    }
    CanyonActorChecks::insects(s,models);
    CanyonActorChecks::groundAnimals(*s.content,models);
    CanyonActorChecks::loadedActors(s,models,views);
    CanyonActorChecks::mills(s,models);
    CanyonActorChecks::freight(s,models);
    CanyonActorChecks::trailActors(s,models,views);
    CanyonActorChecks::outpost(s,models,views);
    CanyonActorChecks::jumpersAndCarriers(s,models,views);
    CanyonActorChecks::shells(s,models,views);
    CanyonActorChecks::growths(s,models);
    CanyonActorChecks::ranged(s,models,views);
    CanyonActorChecks::carriers(s,models);
    CanyonActorChecks::canyonOutlaws(s,models);
    CanyonActorChecks::quarry(*s.content,models);
    CanyonActorChecks::poses(*s.content,models);
    models.unload();UnloadShader(white);
    stairReview(directory);
}
} // namespace junction
