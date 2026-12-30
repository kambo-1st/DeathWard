#include "render/BendMarkers.hpp"
#include "blind_bend_checks.hpp"
#include "combat/Navigation.hpp"
#include "core/FrontEnd.hpp"
#include "editor/CinematicEditor.hpp"
#include "render/Renderer.hpp"
#include "world/plateau/Surface.hpp"
#include "rlgl.h"
#include <chrono>
#include <iostream>
#include <fstream>

namespace dw {
struct CanyonCameraChecks {
    static bool faded(const WesternScene &scene,Box b) {
        return std::any_of(scene.occluders_.begin(),scene.occluders_.end(),[&](const auto *p){
            return distance(p->bounds.min,b.min)<.01f;
        });
    }
    static const PlayerModel &player(Renderer &renderer) { return renderer.playerModel_; }
    static bool revolver(const PlayerModel &model) {return model.sidearm()&&model.revolver_.meshCount()==4;}
    static size_t gusts(const Renderer &renderer) { return renderer.missionEffects_.count("sandstorm"); }
    static WesternScene &scene(Renderer &renderer) { return renderer.westernScene_; }
    static bool scenery(const WesternScene &scene,PassageScenery mode,const CreekStyles &styles) {
        return scene.passageScenery_==mode && scene.creekStyles_==styles;
    }
    // Include the live buffer IDs as well as coordinates so an unnecessary
    // rebuild of the same canyon also fails the comparison.
    static std::string geometry(const WesternScene &scene) {
        std::string bytes;
        auto add=[&](const auto &v){bytes.append(reinterpret_cast<const char*>(&v),sizeof(v));};
        auto mesh=[&](const Mesh &m) {
            add(m.vaoId);
            add(m.vertexCount);
            if(m.vertexCount)bytes.append(reinterpret_cast<const char*>(m.vertices),3*m.vertexCount*sizeof(float));
        };
        mesh(scene.terrainBase_);
        for(const auto &chunk:scene.terrain_)mesh(chunk.mesh);
        for(const auto &p:scene.placements_) {
            add(p.asset);add(p.bounds.min);add(p.bounds.max);add(p.yaw);add(p.naturalScale);
        }
        return bytes;
    }
};
}
namespace {
using namespace dw;
using Path = std::filesystem::path;
void check(bool value, const std::string &why) {
    if (!value) throw std::runtime_error(why);
}
void capture(const Path &path) {
    rlDrawRenderBatchActive();
    auto image = LoadImageFromScreen();
    const bool saved = ExportImage(image, path.string().c_str());
    UnloadImage(image);
    check(saved, "capture failed");
}
void draw(Game &game, Renderer &renderer, const Path &path) {
    game.updateCamera(10);
    BeginDrawing();
    renderer.draw(game);
    capture(path);
    EndDrawing();
}
void talk(Game &game) {
    auto marker = game.questMarker();
    check(bool(marker),"missing quest marker");
    std::cout << marker->action << std::endl;
    game.perform(Action::QuestAction);
    for(int i=0;i<2000 && !game.questDialogueOpen();++i) game.update(.1f);
    check(game.questDialogueOpen(),"walk to marker: "+game.error);
    for(int i=0;i<32 && game.questDialogueOpen();++i)game.perform(Action::QuestNext);
    check(!game.questDialogueOpen(),"dialogue did not complete: "+game.error);
    for(int i=0;i<80 && game.sleeping();++i) game.update(.1f);
    check(game.error.empty(),game.error);
}
void walk(Simulation &s,Vector3 target) {
    for(int t=0;t<5000;t++) {
        if(!s.roomClear)s.clearRoomDebug();
        if(distance(s.player.position,target)<.7f) {
            s.stopClickMovement();
            std::cout<<"walked to room "<<s.room<<" ticks "<<t<<std::endl;
            return;
        }
        if(!s.moveDestination()) {
            s.walkWithoutInteraction(target);
            check(bool(s.moveDestination()),"path to goal from room "+std::to_string(s.room));
        }
        s.step({});
    }
    check(false,"walk timeout "+std::to_string(s.room));
}
void leave(Game &game,bool foot=false) {
    auto &s=*game.run;
    if(foot)walk(s,s.arena.exit);
    else {s.jumpDebug(s.finalRoom());s.clearRoomDebug();s.player.position=s.arena.exit;}
    s.interact();
    check(s.finished || s.floorExitRequested,"exit");
    game.advanceRun(0,{});
}
// End-to-end chapter gates and challenge exits on disposable copies.
// Combat is cleared with the existing review tools. The normal interaction,
// evidence, oil and descent logic must still work with every rider.
void talesReview(const Path &dir,const Path &signal,const Path &drain,const Path &signedFile) {
    auto renderer=std::make_unique<Renderer>();
    const auto fresh=dir/"fresh.save";
    CampaignStore(fresh).startJourney(Journey::Signal);
    auto g=std::make_unique<Game>(fresh,HubKind::Redstone);
    g->perform(Action::TallTales);
    check(!g->tales.open,"books before first rescue");
    auto key=[&](int k) {
        for(unsigned type:{2u,1u}) {
            PlayAutomationEvent({0,type,{k}});
            g->update(0);
            BeginDrawing();EndDrawing();
        }
    };
    auto click=[&](int x,int y,Action expected) {
        PlayAutomationEvent({0,7,{x,y}});
        PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT}});
        g->update(0);
        BeginDrawing();renderer->draw(*g);EndDrawing();
        PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT}});
        g->update(0);
        BeginDrawing();
        const auto action=renderer->draw(*g);
        EndDrawing();
        check(action==expected,"shelf click "+std::to_string(int(expected)));
        g->perform(action);
    };
    for(int stage=1;stage<=3;++stage) {
        const auto src=stage==1?signal:stage==2?drain:signedFile;
        const auto file=dir/("story"+std::to_string(stage)+".save");
        std::filesystem::copy_file(src,file);
        g=std::make_unique<Game>(file,HubKind::Redstone);
        auto intact=[&] {
            std::ifstream a(file,std::ios::binary),b(src,std::ios::binary);
            check(a && b && std::equal(std::istreambuf_iterator<char>(a),{},std::istreambuf_iterator<char>(b),{}),
                  "campaign bytes changed");
            check(!g->campaign.data().pending && g->campaign.data().liveExpedition.empty(),"campaign snapshot");
        };
        if(stage==3) {
            draw(*g,*renderer,dir/"station.png");
            click(1140,730,Action::TallTales);
        } else key(KEY_B);
        check(g->tales.open,"shelf not available at stage "+std::to_string(stage));
        for(int book=0;book<3;++book)for(int hero=0;hero<4;++hero)
            check(g->taleUnlocked(book,hero)==(stage==3?hero<3:book==hero&&book<stage),"book locks");
        draw(*g,*renderer,dir/("shelf"+std::to_string(stage)+".png"));
        if(stage<3) {
            key(KEY_THREE);key(KEY_E);
            check(g->tales.book==0 && g->tales.hero==0,"locked selection");
            key(stage==1?KEY_ONE:KEY_TWO);
            g->tales.seed="13";
            key(KEY_ENTER);
            check(g->run && g->tales.active && g->tales.hero==stage-1,"original replay");
            g->perform(Action::Retreat);
            key(KEY_ESCAPE);
            check(!g->tales.open && g->canBrowseTales(),"back to fort");
            intact();
            const auto follow=dir/("resume"+std::to_string(stage)+".save");
            std::filesystem::copy_file(file,follow);
            g=std::make_unique<Game>(follow,HubKind::Redstone);
            talk(*g);
            check(g->arrivalStage()==(stage==1?ArrivalStage::DrainGate:ArrivalStage::WheelGate),"story handover after replay");
            continue;
        }
        const auto storySeed=g->seedText;
        const auto originalFlags=g->campaign.data().world.flags;
        key(KEY_N);
        g->tales.seed="13";
        click(720,494,Action::TaleEdition);
        click(1046,212,Action::TaleWheel);
        click(824,355,Action::TaleEleanor);
        draw(*g,*renderer,dir/"special.png");
        click(975,684,Action::TalePlay);
        check(g->run && g->run->shopBombPrice==10 && g->tales.hero==1,"Price of Lead");
        g->run->dead=true;
        g->perform(Action::RetryExpedition);
        check(g->run && !g->run->dead && g->tales.active && g->run->shopBombPrice==10 &&
              g->run->expedition.seed==13 && g->tales.hero==1,"challenge retry");
        g->perform(Action::Retreat);
        intact();
        key(KEY_TAB);
        for(int book=0;book<3;++book)for(int rider=0;rider<3;++rider) {
            const std::string id=std::to_string(book)+"-"+std::to_string(rider);
            key(KEY_ONE+book);
            key(rider==0?KEY_Q:rider==1?KEY_W:KEY_E);
            check(g->tales.book==book && g->tales.hero==rider,"selection "+id);
            std::cout<<"Starting "<<id<<std::endl;
            key(KEY_ENTER);
            check(g->run && g->tales.active && g->hubCanyon() && g->journalEntries().empty(),
                  "launch "+id+" "+g->tales.result);
            auto &s=*g->run;
            const auto floors=s.expedition.floorCount;
            check(s.expedition.account==WitnessAccount(1+book) && s.expedition.seed==13 &&
                  floors>=4 && floors<=8 && s.shopBombPrice==5 && s.money()==0,"book and economy "+id);
            const auto speed=g->balancePreset.playerSpeed*(rider==0?1.f:rider==1?1.1f:.9f);
            check(s.itemStacks(ItemId::Ricochet)==(rider==0) && s.itemStacks(ItemId::Rail)==(rider==2) &&
                  !s.itemStacks(ItemId::Scatter) && std::abs(s.player.attributes.speed-speed)<.001f,"kit "+id);
            if(rider==(book+1)%3) {
                draw(*g,*renderer,dir/("ride"+id+".png"));
                const auto &player=CanyonCameraChecks::player(*renderer);
                check(player.eleanor==(rider==1) && player.guide==(rider==0) && !player.passenger &&
                      CanyonCameraChecks::scene(*renderer).lighting().storyLead()==s.expedition.account,"model and light "+id);
            }
            int sites=0;
            for(int level=0;level<floors;++level) {
                check(g->run && s.floor==level,"descent "+id);
                const int room=s.storyRoomIndex();
                if(room>=0) {
                    const auto site=s.arena.rooms[room].story;
                    check(int(site)==int(StoryRoom::SignalCamp)+4*book+sites,"site schedule "+id);
                    s.jumpDebug(room);s.clearRoomDebug();
                    s.player.position=s.arena.rooms[room].objective;
                    s.interact();
                    check(s.storyOpen==site,"read "+std::string(storyRoomName(site)));
                    if(site==StoryRoom::OilFreight) {
                        check(s.awaitingOilOrder(),"oil required");
                        g->perform(rider==2?Action::SaveOil:Action::SpendOil);
                        g->perform(Action::ConfirmOil);
                        check(spentOil(s.oilOrder)==(rider!=2),"oil decision "+id);
                    }
                    ++sites;
                    check(s.storySeen() && g->journalEntries().size()==size_t(sites),"evidence "+id);
                    if(site==StoryRoom::BlindBend && rider==1)draw(*g,*renderer,dir/"guest-bend.png");
                    g->perform(Action::CloseJournal);
                }
                leave(*g);
                intact();
            }
            check(sites==4 && !g->run && g->tales.open && g->tales.wins[0][3*book+rider]==1 &&
                  g->seedText==storySeed && g->campaign.data().world.flags==originalFlags,"challenge settlement "+id);
            std::cout<<"PASS "<<id<<" 4 sites, exit, stamp, unchanged story"<<std::endl;
        }
        g=std::make_unique<Game>(file,HubKind::Redstone);
        key(KEY_B);
        for(int i=0;i<9;++i)check(g->tales.wins[0][i]==1 && !g->tales.wins[1][i],"separate editions on reload");
        draw(*g,*renderer,dir/"collection.png");
        key(KEY_ENTER);
        check(g->tales.active,"replay after reload");
        g->close();
        intact();
    }
}
// Enter through the actual handovers. Only the disposable probe is moved for photos.
void viewsReview(const Path &dir,const std::string &seed,const Path &drain,const Path &wheel) {
    using Lead=WitnessAccount;
    for(auto lead:{Lead::Rourke,Lead::Eleanor,Lead::Mercer}) {
        const std::string name=lead==Lead::Rourke?"Rourke":lead==Lead::Eleanor?"Eleanor":"Mercer";
        const auto folder=dir/name;
        std::filesystem::create_directories(folder);
        const auto file=SaveSlots(folder).path(0);
        if(lead==Lead::Rourke)SaveSlots(folder).start(0,Journey::Signal);
        else std::filesystem::copy_file(lead==Lead::Eleanor?drain:wheel,file);
        auto g=std::make_unique<Game>(file,HubKind::Redstone);
        g->seedText=seed;
        const bool storm=lead==Lead::Rourke;
        for(int i=0;i<(storm?4:2);++i) {
            talk(*g);
            check(g->sandstorm==storm,name+" handover weather");
        }
        check(g->run && g->hubCanyon() && g->run->expedition.account==lead &&
              std::to_string(g->run->expedition.seed)==seed,name+" entrance");
        g->close();
        g.reset();
        const auto probe=folder/"probe.save";
        std::filesystem::copy_file(file,probe);
        g=std::make_unique<Game>(probe,HubKind::Redstone);
        g->developerMap=true;
        g->actVisuals=true;
        check(g->run && g->paused && g->storyVisuals(),name+" launcher");
        check(g->sandstorm==storm,name+" restored weather");
        g->perform(Action::Resume);
        g->update(0);
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=CanyonCameraChecks::scene(*renderer);
        auto &s=*g->run;
        auto toggle=[&] {
            for(unsigned type:{2u,1u}) {
                PlayAutomationEvent({0,type,{KEY_F8}});
                g->update(0);
                BeginDrawing();EndDrawing();
            }
        };
        // Exercise the emitter after its zero-age frame in the disposable probe.
        s.stats.duration=6;
        renderer->setSandstormStrength(storm?1.f:0.f);
        auto compare=[&](std::string location) {
            // Complete any debug travel checkpoint before the F8 baseline.
            g->update(0);
            g->updateCamera(10);
            const auto before=bendChecks::encode(s);
            const auto settings=g->visualSettings;
            draw(*g,*renderer,folder/(location+"-on.png"));
            const auto geometry=CanyonCameraChecks::geometry(scene);
            const auto &light=scene.lighting();
            const auto height=lead==Lead::Rourke?11:lead==Lead::Eleanor?9:23;
            check(scene.loaded() && scene.terrainReady() && light.storyLead()==lead &&
                  light.canyonSunOffset().y==height,name+" light");
            for(bool enabled:{false,true}) {
                toggle();
                draw(*g,*renderer,folder/(location+(enabled?"-again.png":"-off.png")));
                check(g->storyVisuals()==enabled && light.storyLead()==(enabled?lead:Lead::None) &&
                      light.canyonSunOffset().y==(enabled?height:16),name+" F8");
                check(g->sandstorm==storm && (CanyonCameraChecks::gusts(*renderer)>0)==storm,name+" F8 weather");
                check(geometry==CanyonCameraChecks::geometry(scene),name+" terrain or placements changed");
                check(settings==g->visualSettings,name+" settings changed");
                check(before==bendChecks::encode(s),name+" simulation changed");
            }
            std::cout<<"PASS "<<name<<" "<<location<<" F8, terrain, placements, settings, state, gusts="<<CanyonCameraChecks::gusts(*renderer)<<std::endl;
        };
        compare("entrance");
        if(s.arena.isCanyonCrossing()) {
            const auto &crossing=*s.arena.canyon->basin()->crossing;
            s.player.position={0,crossing.deck(0)+.85f,0};
            compare("bridge");
        }
        s.jumpDebug(s.storyRoomIndex());
        compare("site");
    }
}
void campReview(const Path &dir,const std::string &seed) {
    auto slot=SaveSlots(dir).start(0,Journey::Signal);
    auto g=std::make_unique<Game>(slot.file,HubKind::Redstone);
    g->seedText=seed;
    for(int i=0;i<4;++i)talk(*g);
    check(g->run && g->run->floor==0 && std::to_string(g->run->expedition.seed)==seed,"fresh camp floor");
    g->close();
    // Keep the fresh entrance separate from the teleport test checkpoint.
    const auto probe=dir/"probe.save";
    std::filesystem::copy_file(slot.file,probe);
    g=std::make_unique<Game>(probe,HubKind::Redstone);
    check(g->run && g->paused,"camp profile reopens paused");
    g->perform(Action::Resume);
    g->update(0); // Let the resume input guard observe released keys before M.
    auto renderer=std::make_unique<Renderer>();
    auto frame=[&](unsigned type,int a,int b=0) {
        PlayAutomationEvent({0,type,{a,b}});
        g->update(0);
        BeginDrawing();EndDrawing();
    };
    auto key=[&](int k) {frame(2,k);frame(1,k);};
    auto click=[&](Rectangle r) {
        frame(7,int(r.x+r.width*.5f),int(r.y+r.height*.5f));
        frame(6,MOUSE_BUTTON_LEFT);frame(5,MOUSE_BUTTON_LEFT);
    };
    const auto &s=*g->run;
    const auto ui=CanyonMap::controls(s.arena,1280,800,false);
    const int camp=s.storyRoomIndex();
    const auto &map=g->canyonMap;
    check(camp>0 && !CanyonMap::seen(s,camp),"unvisited camp");
    key(KEY_F8);
    check(!g->exhibition->compareStoryView && !s.finished,"F8 inactive outside developer review");
    key(KEY_M);click(ui.showCamp());
    check(map.open && g->surveyCampTarget()<0 && map.markedCamp<0 && !map.visible(s,camp),"ordinary map unchanged");
    key(KEY_M);
    g->developerMap=true;
    const auto original=g->visualSettings;
    const auto before=bendChecks::encode(s);
    const auto &scene=CanyonCameraChecks::scene(*renderer);
    draw(*g,*renderer,dir/"before.png");
    check(scene.loaded() && scene.terrainReady() && CanyonCameraChecks::scenery(scene,original.passageScenery,original.creekStyles),
          "original scenery by default");
    const auto geometry=CanyonCameraChecks::geometry(scene);
    key(KEY_F8);
    draw(*g,*renderer,dir/"preview.png");
    check(CanyonCameraChecks::scenery(scene,original.passageScenery,original.creekStyles) &&
          geometry==CanyonCameraChecks::geometry(scene) &&
          scene.lighting().storyProgress()==0 && scene.lighting().canyonSunOffset().y==11 &&
          g->visualSettings==original && before==bendChecks::encode(s),"preview preserves settings and expedition");
    key(KEY_F8);
    draw(*g,*renderer,dir/"after.png");
    check(CanyonCameraChecks::scenery(scene,original.passageScenery,original.creekStyles) &&
          geometry==CanyonCameraChecks::geometry(scene) &&
          scene.lighting().storyProgress()<0 && scene.lighting().canyonSunOffset().y==16 &&
          g->visualSettings==original && before==bendChecks::encode(s),"restore original scenery");
    key(KEY_ESCAPE);key(KEY_F8);
    check(g->paused && g->exhibition->compareStoryView,"pause panel switch");
    draw(*g,*renderer,dir/"paused.png");
    check(geometry==CanyonCameraChecks::geometry(scene),"paused F8 changed geometry");
    key(KEY_F8);key(KEY_ESCAPE);
    check(!g->paused && !g->exhibition->compareStoryView,"resume without preview");
    std::cout<<"W9 live and paused F8, meshes, placements, View and expedition unchanged"<<std::endl;
    key(KEY_M);
    check(g->surveyCampTarget()==camp && map.markedCamp<0 && !map.visible(s,camp),"default off");
    click(ui.showCamp());
    check(!map.reveal && map.markedCamp==camp && map.selected==camp && g->canTeleportOnMap(),"toggle selects camp");
    for(int i=0;i<s.arena.roomCount();++i)
        check(map.visible(s,i)==(i==camp||CanyonMap::seen(s,i)),"only camp added");
    draw(*g,*renderer,dir/"camp.png");
    click(ui.showCamp());
    check(!map.visible(s,camp) && map.selected==s.room && !g->canTeleportOnMap(),"off restores fog");
    click(ui.reveal());click(ui.showCamp());
    check(map.reveal && map.markedCamp==camp && map.selected==camp,"camp with reveal");
    draw(*g,*renderer,dir/"revealed.png");
    click(ui.showCamp());
    check(map.reveal && map.markedCamp<0 && map.visible(s,camp),"off preserves reveal");
    key(KEY_M);key(KEY_M);
    check(!map.reveal && map.markedCamp<0 && !CanyonMap::seen(s,camp) && !s.storySeen(),"no progress granted");
    click(ui.showCamp());key(KEY_T);
    check(!map.open && s.room==camp && !s.storySeen(),"teleport to actual camp");
    std::cout<<"Survey Camp seed "<<seed<<" room index "<<camp<<std::endl;
    renderer->unload();
}
void checkReturn(std::unique_ptr<Game> &g,Renderer &renderer,const Path &dir) {
    const auto file=g->campaign.path();
    const auto blocked=Path(file.string()+".tmp");
    auto frame=[&] {
        g->update(.08f);BeginDrawing();EndDrawing();
        check(g->error.empty(),g->error);
    };
    auto key=[&](int k) {
        PlayAutomationEvent({0,2,{k}});frame();
        PlayAutomationEvent({0,1,{k}});frame();
    };
    auto checkStage=[&](ArrivalStage stage) {
        const auto &c=g->campaign.data();
        check(g->screen==Screen::Hub&&!g->run&&!g->questDialogueOpen()&&g->rourkeReleased()&&
              g->arrivalStage()==stage&&!c.pending&&c.liveExpedition.empty()&&c.world.completed==1&&
              c.history.size()==1&&c.history.back().reason==EndReason::Victory&&c.history.back().evidence.size()==4,
              "return stage "+std::to_string(int(stage)));
        check(c.world.flags.contains("signal.answered")== (stage>=ArrivalStage::CorrectSketch)&&
              c.world.flags.contains("signal.corrected")== (stage>=ArrivalStage::RecognisePump)&&
              c.world.flags.contains("signal.eleanor_ready")== (stage==ArrivalStage::EleanorReady),"return flags");
        int graduates=0,eleanors=0;
        for(auto *people:{&g->characters,&g->questCharacters})for(auto &a:people->residents()) {
            check(a.definition.id!="story-outlaw"&&a.definition.id!="story-guard","no double guide");
            graduates+=a.definition.id=="graduate";eleanors+=a.definition.id=="story-wife";
        }
        check(graduates==1&&eleanors==1&&g->town.walkable(g->town.player.position),"return cast and footing");
    };
    auto reopen=[&](ArrivalStage stage) {
        g->close();g.reset();
        const auto slot=SaveSlots(dir).start(0,Journey::Signal);
        check(!slot.opening&&!slot.interrupted&&slot.expeditions==1,"saved chapter");
        g=std::make_unique<Game>(slot.file,HubKind::Redstone);
        checkStage(stage);
    };
    auto approach=[&](bool click) {
        const auto marker=g->questMarker();check(bool(marker),"missing return marker");
        if(click) {
            const auto icon=g->questMarkerScreen();
            PlayAutomationEvent({0,7,{int(icon.x),int(icon.y-40)}});frame();
            PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT}});frame();
            PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT}});frame();
        } else check(g->town.moveTo(marker->approach),"return path "+marker->action);
        for(int i=0;i<1000&&!g->questDialogueOpen()&&!g->nearQuest(*marker);++i)frame();
        check(g->nearQuest(*marker),"walk to "+marker->action);
        if(!g->questDialogueOpen())key(KEY_E);
        check(g->questDialogueOpen(),"talk to "+marker->action);
    };
    checkStage(ArrivalStage::ReportSignal);
    draw(*g,renderer,dir/"gate-return.png");
    check(CanyonCameraChecks::player(renderer).guide,"active guide at gate");
    key(KEY_W);
    reopen(ArrivalStage::ReportSignal);
    for(auto at:{ArrivalStage::ReportSignal,ArrivalStage::CorrectSketch,ArrivalStage::RecognisePump}) {
        const auto name=at==ArrivalStage::ReportSignal?"count":at==ArrivalStage::CorrectSketch?"sketch":"pump";
        std::cout<<"Walk to "<<name<<std::endl;
        const auto next=at==ArrivalStage::ReportSignal?ArrivalStage::CorrectSketch:
                        at==ArrivalStage::CorrectSketch?ArrivalStage::RecognisePump:ArrivalStage::EleanorReady;
        approach(true);
        key(KEY_ESCAPE);checkStage(at);
        key(KEY_E);
        check(g->questDialogueOpen(),"repeat conversation");
        while(!g->questLastLine()) {
            if(g->questLine()->text=="But you could?")draw(*g,renderer,dir/"original.png");
            key(KEY_E);
        }
        if(at==ArrivalStage::CorrectSketch) {
            check(g->sketchMove<.4f,"start moving the mark");
            for(int i=0;i<11;++i)frame();
            check(g->sketchMove==1,"mark moved");
        }
        draw(*g,renderer,dir/(std::string(name)+".png"));
        reopen(at); // A final line on screen is still unconfirmed.
        approach(false);
        while(!g->questLastLine())key(KEY_E);
        std::filesystem::create_directory(blocked);
        g->perform(Action::QuestNext);
        check(!g->error.empty()&&g->questDialogueOpen()&&g->arrivalStage()==at&&
              ArrivalQuest::stage(CampaignStore(file).data().world)==at,"blocked conversation preserves stage");
        std::filesystem::remove(blocked);
        g->audioCues.clear();
        g->perform(Action::QuestNext);checkStage(next);
        if(at==ArrivalStage::ReportSignal) {
            check(g->lampTurn==0&&std::count_if(g->audioCues.cues().begin(),g->audioCues.cues().end(),
                  [](auto c){return c.kind==AudioCueKind::Shutter;})==1,"light once after commit");
            for(int i=0;i<18;++i)frame();
            check(g->lampTurn==1,"lamp turned");
        }
        draw(*g,renderer,dir/(std::string(name)+"-done.png"));
        reopen(next);
    }
    const auto ready=SaveSlots(dir).inspect(0);
    check(ready.detail=="Eleanor ready"&&!ArrivalQuest::ready(g->campaign.data().world),"next chapter held");
    g->perform(Action::Launch);g->perform(Action::RetryExpedition);checkStage(ArrivalStage::EleanorReady);
    key(KEY_J);key(KEY_RIGHT);draw(*g,renderer,dir/"notebook.png");key(KEY_ESCAPE);
    const auto gate=g->questMarker();
    check(gate&&g->town.moveTo(gate->approach),"ready gate approach");
    for(int i=0;i<1000&&!g->nearQuest(*gate);++i)frame();
    check(g->nearQuest(*gate),"walk to ready gate");
    key(KEY_E);
    check(g->conversation()==ArrivalStage::EleanorReady,"gate handoff");
    key(KEY_ESCAPE);checkStage(ArrivalStage::EleanorReady);
    draw(*g,renderer,dir/"ready.png");
    check(CanyonCameraChecks::player(renderer).guide,"Eleanor stays an NPC");
    g->close();
}
// Walk to known goals using ordinary navigation. The combat bot has no story
// knowledge. Keep assisted route coverage separate from its fallible attempts.
void journeyReview(const Path &dir,const std::string &seed,bool fight) {
    auto slot=SaveSlots(dir).start(0,Journey::Signal);
    auto g=std::make_unique<Game>(slot.file,HubKind::Redstone);
    g->seedText=seed;
    for(int i=0;i<4;++i)talk(*g);
    check(g->run&&g->hubCanyon()&&g->run->expedition.seed==std::stoull(seed)&&
          !g->run->godMode&&g->rourkeReleased(),"ordinary Signal departure");
    const int floors=g->run->expedition.floorCount;
    std::cout<<"seed "<<seed<<" length "<<floors<<(fight?" combat bot":" assisted clears")<<std::endl;
    size_t pages=0;
    for(int f=0;f<floors;++f) {
        check(g->run&&g->run->floor==f&&g->run->evidence.size()==pages,"walked descent");
        auto &s=*g->run;
        const int site=s.storyRoomIndex(),boss=s.finalRoom();
        std::cout<<"floor "<<f+1<<" planned "<<s.arena.roomCount()<<" marker "<<site<<" exit "<<boss<<std::endl;
        int last=-1;
        auto travel=[&](Vector3 target,bool inspect) {
            // Choose one public crossing at a time, as in canyon_travel_tests.
            // A single click across the entire floor can miss an elevated link.
            const int goal=inspect?site:boss;
            std::vector<int> via(s.rooms.size(),-1),queue{goal};
            for(size_t n=0;n<queue.size();++n) {
                const int here=queue[n];
                for(int link:s.arena.rooms[here].passages) {
                    const auto &p=s.arena.passages[link];
                    const int next=p.rooms[p.rooms[0]==here?1:0];
                    if(p.locked||p.secret||next==goal||via[next]>=0)continue;
                    via[next]=link;
                    queue.push_back(next);
                }
            }
            for(int t=0;t<36000;++t) {
                if(s.room!=last||s.dead) {
                    last=s.room;
                    std::cout<<" room "<<last<<" hp "<<s.player.hp<<" damage "<<s.stats.damageTaken
                             <<" seconds "<<s.stats.duration<<" shots "<<s.stats.shots<<std::endl;
                }
                if(s.dead)return false;
                if(!s.roomClear || (fight && g->pilot.active())) {
                    if(!fight){s.clearRoomDebug();continue;}
                    if(!g->pilot.active()) {
                        s.stopClickMovement();
                        g->pilot.start(s,slot.file,true);
                        g->pilot.collectAfterFight=true;
                    }
                    g->advanceRun(Tick,{});
                    check(g->pilot.driving||s.dead||(s.roomClear&&g->pilot.result=="Encounter cleared"),
                          "combat controller stopped: "+g->pilot.result);
                    continue;
                }
                if(g->pilot.active())g->pilot.stop("Room cleared");
                if(inspect?canExamineStory(s):s.room==boss&&distance(s.player.position,target)<.7f) {
                    s.stopClickMovement();
                    return true;
                }
                if(!s.moveDestination()) {
                    auto point=target;
                    if(s.room!=goal) {
                        const int link=via[s.room];
                        check(link>=0,"missing public route");
                        point=s.arena.doorApproach(link,s.arena.passages[link].rooms[0]==s.room?1:0);
                    }
                    s.walkWithoutInteraction(point);
                    check(bool(s.moveDestination()),"no walk from room "+std::to_string(s.room)+
                          " via "+std::to_string(via[s.room])+" toward "+std::to_string(goal));
                }
                g->advanceRun(Tick,{});
            }
            throw std::runtime_error("walk timeout in room "+std::to_string(s.room));
        };
        auto interact=[&] {
            Input input;
            input.interact=true;
            g->advanceRun(Tick,input);
        };
        if(site>=0) {
            if(!travel(s.arena.rooms[site].objective,true))break;
            interact();
            check(s.storyOpen==s.arena.rooms[site].story&&s.evidence.size()==++pages,"walked inspection");
            g->perform(Action::CloseJournal);
        }
        if(!travel(s.arena.exit,false))break;
        check(s.canUseFloorExit()&&s.rooms[boss].bossPaid,"walked paid exit");
        std::cout<<" floor complete pages "<<pages<<" money "<<s.money()<<" items "<<s.items.size()<<std::endl;
        interact();
    }
    if(g->run&&g->run->dead) {
        g->close();
        check(fight&&g->lastSummary.reason==EndReason::Death&&!g->lastSummary.rescued&&
              g->campaign.data().history.size()==1,"ordinary loss");
        std::cout<<"BOT LOSS floor "<<g->lastSummary.floor+1<<" pages "<<pages<<std::endl;
        return;
    }
    check(!g->run&&pages==4&&g->lastSummary.rescued&&g->lastSummary.moneySpent==0,"walked rescue");
    g->perform(Action::Hub);
    for(int i=0;i<3;++i)talk(*g);
    check(g->arrivalStage()==ArrivalStage::EleanorReady&&g->campaign.data().history.size()==1,"walked return");
    std::cout<<"WIN seconds "<<g->lastSummary.stats.duration<<" damage "<<g->lastSummary.stats.damageTaken
             <<" shots "<<g->lastSummary.stats.shots<<std::endl;
    g->close();
}
void fieldReview(const Path &dir,const std::string &seed,bool preview=false,bool drain=false) {
    auto slot=SaveSlots(dir).start(0,Journey::Signal);
    auto g=std::make_unique<Game>(slot.file,HubKind::Redstone);
    g->seedText=seed;
    if(drain) {
        check(g->arrivalStage()==ArrivalStage::EleanorReady,"Rourke checkpoint");
        talk(*g);
        check(g->playingEleanor()&&g->arrivalStage()==ArrivalStage::DrainGate,"Eleanor takes control");
        g->close();
        g=std::make_unique<Game>(slot.file,HubKind::Redstone);
        g->seedText=seed;
        talk(*g);
        check(g->run && g->run->expedition.account==WitnessAccount::Eleanor &&
              g->run->itemStacks(ItemId::Scatter)==0,"Eleanor kit");
    } else for(int i=0;i<4;++i)talk(*g);
    // Fail after one real inspection. Notes survive, but the fresh exit must stay locked.
    if(drain) {
        auto &first=*g->run;
        const int room=first.storyRoomIndex();
        first.jumpDebug(room);
        first.clearRoomDebug();
        first.player.position=first.arena.rooms[room].objective;
        first.interact();
        check(first.storySeen() && first.evidence.size()==1,"camp on failed attempt");
        first.storyOpen=StoryRoom::None;
        g->advanceRun(0,{});
        first.dead=true;
        g->perform(Action::RetryExpedition);
        check(g->run && g->playingEleanor() && !g->run->storySeen() && g->run->evidence.empty() &&
              g->run->itemStacks(ItemId::Scatter)==0 && g->journalEntries().size()==5 &&
              !g->campaign.data().world.flags.contains("drain.returned"),"fresh Eleanor retry "+g->error);
    }
    const size_t prior=drain?2:0;
    check(g->run&&g->hubCanyon()&&g->run->expedition.seed==std::stoull(seed),"native departure");
    auto renderer=std::make_unique<Renderer>();
    auto frame=[&](float dt=.05f) {
        g->update(dt);BeginDrawing();EndDrawing();
        check(g->error.empty(),g->error);
    };
    auto key=[&](int k) {
        // Compare from the exact same camera and simulation tick, even mid-stride.
        const float dt=k==KEY_F8?0.f:.05f;
        PlayAutomationEvent({0,2,{k}});frame(dt);
        PlayAutomationEvent({0,1,{k}});frame(dt);
    };
    auto restore=[&] {
        const auto evidence=g->run->evidence;
        const auto open=g->run->storyOpen;
        const auto position=g->run->player.position;
        const auto floor=g->run->floor;
        g->close();g.reset();
        g=std::make_unique<Game>(slot.file,HubKind::Redstone);
        check(!g->exhibition->compareStoryView,"preview must not persist");
        check(g->paused&&g->run&&g->run->floor==floor&&g->run->evidence==evidence&&
              g->run->storyOpen==open&&distance(g->run->player.position,position)<.001f,"restore "+g->error);
        key(KEY_ESCAPE);
        check(!g->paused,"resume restored game");
        if(open!=StoryRoom::None) {
            check(g->journalVisible(),"restored page");
            if(open==StoryRoom::SignalMast)check(g->mastSeconds==Game::mastEnd,"restore full written answer");
            key(KEY_ESCAPE);
        }
        check(!g->journalVisible(),"close restored page");
    };
    const int floors=g->run->expedition.floorCount;
    size_t count=0;
    for(int f=0;f<floors;++f) {
        const auto name=std::to_string(f+1);
        std::cout<<"Field floor "<<name<<std::endl;
        g->update(0);
        check(g->run->floor==f&&g->run->evidence.size()==count,"descent");
        const int site=g->run->storyRoomIndex(),boss=g->run->finalRoom();
        const auto story=g->run->expedition.storyAt(f,Journey::Signal);
        if(site>=0) {
            key(KEY_M);
            check(g->canyonMap.open&&!g->mapToolsEnabled()&&!g->canyonMap.reveal&&
                  !g->canyonMap.visible(*g->run,site)&&!g->canTeleportOnMap(),"public lead only");
            draw(*g,*renderer,dir/("map"+name+".png"));
            key(KEY_M);
        }
        g->run->jumpDebug(boss);
        if(floors==8)g->run->tunePlayer(24,500);
        g->run->clearRoomDebug();
        g->run->player.position=g->run->arena.exit;
        key(KEY_E);
        if(site<0)continue;
        check(g->run->floor==f&&!g->run->storySeen()&&g->run->rooms[boss].bossPaid&&
              g->floorExitMarker().has_value(),"cleared exit holds");
        draw(*g,*renderer,dir/("locked"+name+".png"));
        if(site==boss)restore();
        else {g->run->jumpDebug(site);g->run->clearRoomDebug();}
        auto &s=*g->run;
        const auto p=s.arena.rooms[site].objective;
        if(story==StoryRoom::BlindBend) {
            s.player.position=BlindBend::read(s.arena)->point(.95f,0);key(KEY_E);
            check(!s.storySeen()&&!g->journalVisible(),"off step");
        }
        walk(s,p);
        if(story==StoryRoom::BlindBend&&!BlindBend::read(s.arena)->onStep(s.player.position))s.player.position=p;
        check(g->expeditionNotice().starts_with("E   "),"E prompt "+g->expeditionNotice());
        std::string geometry;
        if(preview) {
            g->developerMap=true;
            draw(*g,*renderer,dir/("original"+name+".png"));
            geometry=CanyonCameraChecks::geometry(CanyonCameraChecks::scene(*renderer));
            key(KEY_F8);
            check(g->storyVisuals(),"developer comparison on");
        }
        if(drain) {
            g->actVisuals=true;
            if(story!=StoryRoom::Homestead) {
                s.checkpointNeeded=true;
                g->advanceRun(0,{});
                std::filesystem::copy_file(slot.file,dir/("site"+name+".save"));
            }
        }
        draw(*g,*renderer,dir/("site"+name+".png"));
        if(preview) {
            check(geometry==CanyonCameraChecks::geometry(CanyonCameraChecks::scene(*renderer)),"site geometry changed");
            const auto &lighting=CanyonCameraChecks::scene(*renderer).lighting();
            check(lighting.ready() && lighting.storyProgress()==float(f)/(floors-1),"floor sun");
            if(story==StoryRoom::BlindBend) {
                const auto bend=*BlindBend::read(s.arena);
                s.checkpointNeeded=true;
                g->advanceRun(0,{});
                std::filesystem::copy_file(slot.file,dir/"at-bend.save");
                const auto start=s.player.position;
                for(bool blocked:{true,false}) {
                    s.player.position=blocked?bend.stake():bend.opening();
                    const auto target=blocked?bend.step:bend.stake();
                    const auto hit=segmentBox(s.player.position,target,bend.shoulder());
                    check(hit.hit==blocked && s.arena.sight(s.player.position,target)!=blocked,"sight preview");
                    draw(*g,*renderer,dir/(blocked?"stake.png":"flank.png"));
                }
                s.player.position=start;
            }
            if(story==StoryRoom::SignalCamp) {
                const auto start=s.player.position;
                const auto &crossing=*s.arena.canyon->basin()->crossing;
                s.player.position={-16,crossing.height(CanyonCrossing::West)+.85f,0};
                draw(*g,*renderer,dir/"rail.png");
                s.player.position={0,.85f,6};
                g->canyonSceneTime=2;
                draw(*g,*renderer,dir/"road.png");
                s.player.position=start;
            }
        }
        if(story==StoryRoom::SignalMast) {
            s.checkpointNeeded=true;
            g->advanceRun(0,{});
            std::filesystem::copy_file(slot.file,dir/"at-mast.save");
            g->audioCues.clear();
        }
        key(KEY_E);
        check(g->journalVisible()&&s.storyOpen==story&&s.evidence.size()==++count&&s.storySeen(),"E records page");
        if(drain) {
            check(CanyonCameraChecks::player(*renderer).eleanor &&
                  CanyonCameraChecks::revolver(CanyonCameraChecks::player(*renderer)) && s.evidence.back()==StoryEvidence{
                story,WitnessAccount::Eleanor,f,s.expedition.floorSeed(f)} && !s.rescued,"Eleanor page");
            if(story==StoryRoom::DrainCamp || story==StoryRoom::PumpDrain) {
                check(g->knockSeconds<Game::knocks.front(),"knocks start");
                g->audioCues.clear();
                for(int i=0;i<83;++i)frame();
                size_t heard=0;
                for(auto cue:g->audioCues.cues())heard+=cue.kind==AudioCueKind::Shutter;
                check(heard==(story==StoryRoom::DrainCamp?3u:6u),"knocks and fast reply");
                draw(*g,*renderer,dir/("exchange"+name+".png"));
                key(KEY_R);
                check(g->knockSeconds<Game::knocks.front()&&s.evidence.size()==count&&!s.rescued,"replay only");
            }
        }
        if(story==StoryRoom::SignalMast) {
            const auto evidence=s.evidence;
            const auto wallet=s.money();
            check(g->mastPage()&&g->mastSeconds<Game::mastBeats.front(),"mast starts on inspection");
            int flashes=0;
            bool silence=false;
            for(int i=0;i<110;++i) {
                frame();
                if(flashes<5 && g->mastFlashing(flashes)) {
                    draw(*g,*renderer,dir/("flash"+std::to_string(++flashes)+".png"));
                }
                if(!silence && g->mastSeconds>3.7f) {
                    check(flashes==4,"pause after two returns");
                    check(g->mastWindGain()==(preview?0.f:1.f),"wind between replies");
                    draw(*g,*renderer,dir/"silence.png");
                    silence=true;
                }
            }
            std::vector<AudioCueKind> heard;
            for(auto cue:g->audioCues.cues())if(cue.kind==AudioCueKind::Shutter||cue.kind==AudioCueKind::SignalReply)
                heard.push_back(cue.kind);
            check(flashes==5 && silence && g->mastSeconds==Game::mastEnd && g->mastWindGain()==1 &&
                  heard==std::vector<AudioCueKind>{AudioCueKind::Shutter,AudioCueKind::Shutter,
                  AudioCueKind::SignalReply,AudioCueKind::SignalReply,AudioCueKind::SignalReply},"two out, two back, one extra");
            draw(*g,*renderer,dir/"caption.png");
            key(KEY_R);
            check(g->mastSeconds<Game::mastBeats.front()&&s.evidence==evidence&&s.money()==wallet&&
                  !s.rescued&&g->campaign.data().history.empty(),"replay is presentation only");
            std::cout<<"PASS five timed flashes and cues, silence, recap, replay"<<std::endl;
        }
        draw(*g,*renderer,dir/("page"+name+".png"));
        restore();
        key(KEY_J);check(g->journalVisible()&&g->journalIndex==1+int(count+(drain?4:0)),"latest journal");
        key(KEY_LEFT);check(g->journalIndex==int(count+(drain?4:0)),"previous record");
        key(KEY_RIGHT);key(KEY_J);
        check(!g->journalVisible(),"close reread");
        key(KEY_E);
        check(g->run->storyOpen==story&&g->run->evidence.size()==count&&g->run->rooms[boss].bossPaid,"read twice");
        key(KEY_ESCAPE);
        if(site==boss)break;
        g->run->jumpDebug(boss);
        g->run->player.position=g->run->arena.exit;
        key(KEY_E);
    }
    check(count==4&&g->run&&!g->run->finished&&!g->run->rescued&&g->campaign.data().pending&&
          g->campaign.data().history.size()==prior,"unsettled reply");
    restore();
    auto &s=*g->run;
    check(s.storySeen()&&s.canUseFloorExit()&&s.rooms[s.finalRoom()].bossPaid,"mast checkpoint");
    walk(s,s.arena.exit);
    const auto blocked=Path(slot.file.string()+".tmp");
    std::filesystem::create_directory(blocked);
    PlayAutomationEvent({0,2,{KEY_E}});g->update(.05f);BeginDrawing();EndDrawing();
    PlayAutomationEvent({0,1,{KEY_E}});g->update(.05f);BeginDrawing();EndDrawing();
    check(g->paused&&s.finished&&!g->error.empty()&&g->campaign.data().pending&&
          g->campaign.data().history.size()==prior,"failed win is retryable");
    g->perform(Action::Retreat);
    check(g->campaign.data().pending&&g->run,"blocked return cannot retreat");
    CampaignStore durable(slot.file);
    check(durable.data().pending&&durable.data().pending->evidence.size()==4&&durable.data().history.size()==prior,"mast preserved");
    std::filesystem::remove(blocked);
    key(KEY_ESCAPE);
    check(!g->run&&g->screen==Screen::Summary&&!g->canRetryExpedition()&&g->lastSummary.rescued,"winning exit");
    draw(*g,*renderer,dir/"win.png");
    const auto money=g->campaign.data().world.money;
    g->campaign.resolve(g->lastSummary,EndReason::Victory);
    check(g->campaign.data().history.size()==prior+1&&g->campaign.data().world.money==money,"one settlement");
    std::filesystem::copy_file(slot.file,dir/"after-exit.save");
    key(KEY_ENTER);
    if(drain) {
        check(g->playingEleanor() && g->arrivalStage()==ArrivalStage::ReportDrain &&
              g->campaign.data().world.flags.contains("drain.returned"),"walkers home");
        for(auto stage:{ArrivalStage::ReportDrain,ArrivalStage::CorrectPistol}) {
            g->close();
            g=std::make_unique<Game>(slot.file,HubKind::Redstone);
            check(g->arrivalStage()==stage && g->playingEleanor(),"return persists");
            int walkers=0;
            for(const auto &actor:g->questCharacters.residents())
                if(actor.definition.id.starts_with("walker-") && !actor.blocked)++walkers;
            check(walkers==2,"survivors by the mess");
            draw(*g,*renderer,dir/(stage==ArrivalStage::ReportDrain?"walkers.png":"pistol.png"));
            talk(*g);
        }
        check(g->arrivalStage()==ArrivalStage::MercerReady&&g->campaign.data().world.completed==2,"return complete");
        g->perform(Action::Launch);
        check(!g->run,"Mercer held");
        g->close();
        check(SaveSlots(dir).inspect(0).detail=="Mercer ready","completed slot");
        std::cout<<"PASS The Drain, four pages, timed knocks, final exit and return"<<std::endl;
    } else checkReturn(g,*renderer,dir);
    renderer->unload();
}
// Start only from a completed, inactive Drain save. All branches use disposable copies.
void wheelReview(const Path &dir,const std::string &seed,const Path &source) {
    auto file=SaveSlots(dir).path(0);
    std::filesystem::copy_file(source,file);
    auto g=std::make_unique<Game>(file,HubKind::Redstone);
    auto renderer=std::make_unique<Renderer>();
    const auto history=g->campaign.data().history.size();
    check(g->arrivalStage()==ArrivalStage::MercerReady && g->playingEleanor(),"need completed Drain slot");
    auto key=[&](int k) {
        for(int type:{2,1}) {
            PlayAutomationEvent({0,(unsigned)type,{k}});
            g->update(.05f);BeginDrawing();EndDrawing();
            check(g->error.empty(),g->error);
        }
    };
    auto open=[&](const Path &path) {
        g->close();g.reset();
        g=std::make_unique<Game>(path,HubKind::Redstone);
        if(g->run) {
            check(g->paused&&g->playingMercer(),"Mercer snapshot");
            key(KEY_ESCAPE);
            check(!g->paused,"resume");
        }
    };
    auto capturePage=[&](const std::string &name) {
        g->actVisuals=true;
        draw(*g,*renderer,dir/(name+".png"));
    };
    capturePage("handoff");
    talk(*g);
    check(g->playingMercer()&&g->arrivalStage()==ArrivalStage::WheelGate,"Mercer handover");
    open(file);
    g->seedText=seed;
    const auto wallet=g->campaign.data().world.money;
    talk(*g);
    check(g->run && g->hubCanyon() && g->run->expedition.account==WitnessAccount::Mercer &&
          g->run->items.empty() && g->run->money()==wallet && !g->run->activeItem,"free spare");
    auto inspect=[&](StoryRoom expected) {
        // Release the transition input guard just as the first idle frame after descent does.
        g->update(0);
        auto &s=*g->run;
        const int room=s.storyRoomIndex();
        check(room>=0 && s.arena.rooms[room].story==expected,"scheduled site");
        s.jumpDebug(room);
        s.clearRoomDebug();
        walk(s,s.arena.rooms[room].objective);
        check(g->expeditionNotice().starts_with("E   "),"missing prompt "+g->expeditionNotice());
        g->updateCamera(10);
        if(expected==StoryRoom::WhiteStake)capturePage("stake-before");
        if(expected==StoryRoom::Blockade)capturePage("road-before");
        key(KEY_E);
        check(g->journalVisible() && s.storyOpen==expected,"open "+std::string(storyRoomName(expected)));
    };
    for(auto page:{StoryRoom::SpareWheel,StoryRoom::WhiteStake,StoryRoom::OilFreight}) {
        while(g->run->storyRoomIndex()<0)leave(*g);
        std::cout<<storyRoomName(page)<<std::endl;
        const auto count=g->run->evidence.size();
        g->run->jumpDebug(g->run->finalRoom());
        g->run->clearRoomDebug();
        check(!g->run->canUseFloorExit(),"marker holds exit");
        if(page==StoryRoom::SpareWheel) {
            auto &s=*g->run;
            s.jumpDebug(s.storyRoomIndex());s.clearRoomDebug();
            walk(s,s.arena.rooms[s.room].objective);
            capturePage("broken");
            const auto &player=CanyonCameraChecks::player(*renderer);
            check(!player.guide&&!player.eleanor&&!player.passenger&&!CanyonCameraChecks::revolver(player),"Mercer rifle");
        }
        inspect(page);
        if(page==StoryRoom::OilFreight) {
            check(g->run->awaitingOilOrder()&&!g->run->storySeen(),"no implicit order");
            capturePage("order");
            key(KEY_DOWN);key(KEY_ENTER);
            check(g->proposedOil==OilOrder::Armed && g->run->evidence.size()==count,"preview only");
            key(KEY_ESCAPE);
            check(!g->run->storySeen()&&!g->journalVisible(),"cancel leaves freight");
            key(KEY_E);
            open(file);
            check(g->run->awaitingOilOrder() && g->proposedOil==OilOrder::Pending,"pending order restored");
            break;
        }
        if(page==StoryRoom::WhiteStake) {
            check(g->unfoldSeconds<1.2f,"Mercer speaks first");capturePage("folded");
            for(int i=0;i<22;++i)g->update(.1f);
            check(g->unfoldSeconds==2,"turn revealed");capturePage("turn");
        }
        open(file);
        check(g->run->storySeen()&&g->run->storyOpen==page,"restored observation");
        key(KEY_ESCAPE);
        if(page==StoryRoom::SpareWheel)capturePage("repaired");
        if(page==StoryRoom::WhiteStake)capturePage("stake-after");
        key(KEY_E);key(KEY_ESCAPE);
        check(g->run->evidence.size()==count+1,"one observation");
        leave(*g);
    }
    const auto choice=dir/"order.save";
    std::filesystem::copy_file(file,choice);
    for(const std::string branch:{"spent","unused","saved"}) {
        const auto copy=dir/(branch+".save");
        std::filesystem::copy_file(choice,copy);
        open(copy);
        std::cout<<"Order "<<branch<<std::endl;
        const bool spend=branch!="saved";
        if(spend)key(KEY_DOWN);
        key(KEY_ENTER);
        check(g->proposedOil==(spend?OilOrder::Armed:OilOrder::Saved),"select order");
        capturePage(branch+"-confirm");
        key(KEY_ENTER);
        check(g->run->storySeen()&&g->run->evidence.size()==3,"confirmed freight");
        open(copy);
        check(g->run->oilOrder==(spend?OilOrder::Armed:OilOrder::Saved),"saved decision");
        key(KEY_ESCAPE);key(KEY_E);
        check(!g->run->awaitingOilOrder()&&g->run->evidence.size()==3,"immutable order");
        key(KEY_ESCAPE);
        do {leave(*g);}while(!g->run->lastFloor());
        auto &s=*g->run;
        s.jumpDebug(s.finalRoom());
        check(s.storyRoomIndex()==s.finalRoom() && !s.roomClear && !s.bossKilled,"live blockade");
        if(branch=="spent") {
            s.godMode=true;
            s.grant(ItemId::Split);
            const auto before=s.stats.explosions;
            for(int t=0;t<900 && s.oilOrder==OilOrder::Armed;++t) {
                Input shot;
                for(const auto &e:s.enemies)if(e.alive&&!e.friendly&&!e.environment) {
                    shot.fire=true;shot.aim=e.position;break;
                }
                s.step(shot);
            }
            check(s.oilOrder==OilOrder::Fired && s.stats.explosions==before+1,"one direct-hit blast");
            g->advanceRun(0,{});
            open(copy);
            check(g->run->oilOrder==OilOrder::Fired,"used charge saved");
            const auto failure=dir/"failed.save";
            std::filesystem::copy_file(copy,failure);
            open(failure);
            g->run->dead=true;
            g->perform(Action::RetryExpedition);
            check(g->run && g->playingMercer() && g->run->oilOrder==OilOrder::Pending &&
                  g->run->evidence.empty() && g->run->floor==0 && !g->campaign.data().world.flags.contains("wheel.oil_spent"),
                  "failed order discarded "+g->error);
            open(copy);
        }
        inspect(StoryRoom::Blockade);
        open(copy);
        check(g->run->storySeen() && g->run->canUseFloorExit() && !g->run->rescued &&
              !g->campaign.data().world.flags.contains("wheel.returned"),"wave alone cannot settle");
        key(KEY_ESCAPE);
        capturePage("road-after-"+branch);
        leave(*g,true);
        check(!g->run && g->lastSummary.rescued && g->lastSummary.expedition==WheelExpeditionTitle,"rescue");
        g->campaign.resolve(g->lastSummary,EndReason::Victory);
        open(copy);
        const auto &c=g->campaign.data();
        check(c.history.size()==history+1 && c.world.completed==3 && c.world.flags.contains("wheel.returned") &&
              c.world.flags.contains("wheel.oil_spent")==spend && g->playingMercer() &&
              g->arrivalStage()==ArrivalStage::Wheelwright,"one rescue with correct cost");
        const auto &cast=g->questCharacters.residents();
        check(std::count_if(cast.begin(),cast.end(),[](const auto &actor){
            return actor.definition.id=="tom-pike";
        })==1,"Tom at the infirmary");
        capturePage(branch+"-return");
        const auto marker=g->questMarker();
        check(marker&&g->town.moveTo(marker->approach),"walk to the wheelwright");
        for(int i=0;i<1500&&!g->nearQuest(*marker);++i)g->update(.1f);
        check(g->nearQuest(*marker),"reached wheelwright");
        g->perform(Action::Launch);check(!g->run,"no fourth departure");
    }
    g->close();renderer->unload();
    std::cout<<"PASS Mercer repair, survey, order, blast, retry, cargo and return"<<std::endl;
}
// Both inputs are completed Wheel saves. Never open either source for writing.
void reportReview(const Path &dir,const Path &saved,const Path &spent) {
    auto renderer=std::make_unique<Renderer>();
    for(bool oil:{false,true})for(bool amend:{false,true}) {
        const auto name=std::string(oil?"spent":"saved")+(amend?"-amend":"-draft");
        std::cout<<name<<std::endl;
        const auto folder=dir/name;
        std::filesystem::create_directory(folder);
        const auto file=SaveSlots(folder).path(0);
        std::filesystem::copy_file(oil?spent:saved,file);
        auto g=std::make_unique<Game>(file,HubKind::Redstone);
        auto open=[&] {
            g->close();
            g=std::make_unique<Game>(file,HubKind::Redstone);
            check(g->error.empty()&&g->playingMercer()&&!g->run,"reload "+g->error);
        };
        auto key=[&](int k) {
            for(int type:{2,1}) {
                PlayAutomationEvent({0,(unsigned)type,{k}});
                g->update(.05f);BeginDrawing();EndDrawing();
                check(g->error.empty(),g->error);
            }
        };
        auto approach=[&](ArrivalStage stage) {
            const auto marker=g->questMarker();
            check(marker && g->arrivalStage()==stage,"stage "+std::to_string(int(stage)));
            if(!g->nearQuest(*marker)) {
                check(g->town.moveTo(marker->approach),"route to "+marker->action);
                for(int i=0;i<1200&&!g->nearQuest(*marker);++i)g->update(.05f);
            }
            check(g->nearQuest(*marker),"walk to "+marker->action);
            key(KEY_E);
            check(g->conversation()==stage,"interaction "+marker->action);
        };
        const auto &before=g->campaign.data();
        const auto money=before.world.money,history=before.history.size(),entries=before.history.back().consequences.size();
        check(before.world.flags.contains("wheel.oil_spent")==oil && before.world.completed==3,"cargo");
        approach(ArrivalStage::Wheelwright);
        if(!oil&&!amend)draw(*g,*renderer,folder/"bench.png");
        for(int i=0;i<8;++i)key(KEY_E);
        check(g->showingCompass(),"compass");
        if(!oil&&!amend)draw(*g,*renderer,folder/"compass.png");
        const auto reveal=g->questLine()->text;
        key(KEY_ESCAPE);open();
        approach(ArrivalStage::Wheelwright);
        check(g->questLine()->text==reveal,"resume at compass");
        for(int i=0;i<15 && g->questDialogueOpen();++i)key(KEY_E);
        check(g->arrivalStage()==ArrivalStage::ReportDesk,"bench complete");
        open();
        approach(ArrivalStage::ReportDesk);
        key(KEY_E);
        check(g->atDocument(),"open report");
        key(KEY_ENTER);key(KEY_ESCAPE);
        check(!g->questDialogueOpen()&&g->arrivalStage()==ArrivalStage::Unsigned,"cancel unsigned");
        open();
        check(g->atDocument()&&g->reportChoice==Action::None,"restore unsigned");
        key(KEY_E);
        check(g->atDocument()&&g->reportChoice==Action::None,"dialogue key cannot sign");
        if(amend)key(KEY_DOWN);
        key(KEY_ENTER);
        check(g->atDocument()&&g->reportChoice==(amend?Action::AmendReport:Action::DraftReport),"preview only");
        draw(*g,*renderer,folder/"choice.png");
        const auto blocked=Path(file.string()+".tmp");
        std::filesystem::create_directory(blocked);
        g->perform(Action::SignReport);
        check(!g->error.empty()&&g->atDocument()&&ArrivalQuest::stage(CampaignStore(file).data().world)==ArrivalStage::Unsigned,
              "failed signature stays unsigned");
        std::filesystem::remove(blocked);
        g->error.clear();
        key(KEY_ENTER);
        check(!g->questDialogueOpen()&&g->arrivalStage()==ArrivalStage::Boarding,"signed");
        const std::string expected=oil?(amend?"Lt. Mercer ordered the oil used. Charge our family account.":"Oil lost in the storm."):
            (amend?"Tom Pike took the reins. Lt. Mercer covered him.":"Lt. Mercer brought the wagon through.");
        auto verify=[&] {
            const auto &c=g->campaign.data();
            check(c.history.size()==history&&c.history.back().consequences.size()==entries+1&&
                  c.history.back().consequences.back()==expected&&c.world.money==money&&c.world.completed==3&&
                  c.world.flags.contains("wheel.oil_spent")==oil&&c.world.flags.contains("report.amended")==amend,
                  "one exact sentence, cargo and purse intact");
        };
        verify();open();verify();
        g->perform(Action::SignReport);
        approach(ArrivalStage::Boarding);
        key(KEY_E);
        check(g->questLine()&&g->questLine()->speaker=="MRS. PIKE","Mrs. Pike");
        draw(*g,*renderer,folder/"pike.png");
        for(int i=0;i<10&&g->questDialogueOpen();++i)key(KEY_E);
        check(g->arrivalStage()==ArrivalStage::Departed&&!g->sandstorm,"departure");
        for(int i=0;i<8;++i)g->update(.1f);
        const auto &actors=g->questCharacters.residents();
        check(std::any_of(actors.begin(),actors.end(),[](const auto &actor) {
            return actor.definition.id=="graduate"&&!actor.blocked&&actor.position.z>actor.definition.position.z+.5f;
        }),"graduate walks up to carriage");
        if(!amend)draw(*g,*renderer,folder/"boarding.png");
        for(int i=0;i<16;++i)g->update(.1f);
        check(g->townObjects.pathDistance()>1 && g->townObjects.pathSpeed()>0,"moving train");
        if(amend)open();
        else {
            draw(*g,*renderer,folder/"leaving.png");
            const auto time=g->departureSeconds;
            key(KEY_J);
            check(g->journalVisible() && g->departureSeconds==time,"journal pauses the departure");
            if(!oil)draw(*g,*renderer,folder/"departure-journal.png");
            key(KEY_J);
            check(!g->journalVisible(),"return to the train");
            for(int i=0;i<50;++i) {
                g->update(.1f);
                if(i==21)draw(*g,*renderer,folder/"passing.png");
            }
        }
        const auto travel=g->townObjects.pathDistance();
        check(travel>55 && g->townObjects.pathSpeed()==0,"train clear");
        open();verify();
        for(int i=0;i<10;++i)g->update(.1f);
        check(!g->questMarker() && g->arrivalStage()==ArrivalStage::Departed &&
              std::abs(g->townObjects.pathDistance()-travel)<.5 && SaveSlots(folder).inspect(0).detail=="Act I complete",
              "no second departure");
        for(const auto &actor:g->questCharacters.residents())check(actor.definition.id!="graduate","graduate aboard");
        draw(*g,*renderer,folder/"westbound.png");
        key(KEY_J);check(g->journalVisible(),"filed report in journal");
        draw(*g,*renderer,folder/"journal.png");
        key(KEY_ESCAPE);g->perform(Action::Launch);check(!g->run,"no fourth run");
        g->close();
        std::cout<<"PASS "<<expected<<"  train "<<travel<<std::endl;
    }
    renderer->unload();
}
// Keep one train passenger's slot through all three rescues. Like the individual
// chapter reviews, assist travel and combat in the canyon, never the quest flags.
void actReview(std::unique_ptr<Game> g,const Path &file) {
    using Lead=WitnessAccount;
    constexpr int seeds[]={3,5,2,1,12};
    constexpr int pages[][4]={{1,2,3,4},{1,2,4,5},{1,3,5,6},{1,3,5,7},{1,3,6,8}};
    for(int chapter=0;chapter<3;++chapter)for(int n=0;n<5;++n) {
        ExpeditionPlan plan(seeds[n],false,Lead(1+chapter),ExpeditionPacing::Compact);
        check(plan.floorCount==4+n,"length fixture");
        int found=0;
        for(int f=0;f<plan.floorCount;++f) {
            const auto site=plan.storyAt(f,Journey::Signal);
            if(site==StoryRoom::None)continue;
            check(found<4 && f+1==pages[n][found] &&
                  int(site)==int(StoryRoom::SignalCamp)+4*chapter+found,"wrong observation schedule");
            ++found;
        }
        check(found==4,"missing observation");
    }
    std::cout<<"PASS 15 account and floor schedules"<<std::endl;
    auto reopen=[&] {
        g->close();
        g=std::make_unique<Game>(file,HubKind::Redstone);
        check(g->error.empty(),g->error);
        if(g->run) {
            check(g->paused,"live save must pause");
            g->perform(Action::Resume);
        }
    };
    auto ride=[&](Lead lead,int seed,int floors,bool loseOil) {
        if(!g->run) {
            g->seedText=std::to_string(seed);
            for(int i=0;i<5 && !g->run;++i)talk(*g);
        }
        check(g->run && g->run->expedition.account==lead && g->run->expedition.seed==uint64_t(seed) &&
              g->run->expedition.floorCount==floors && g->run->evidence.empty(),"fresh expedition");
        int count=0;
        for(int f=0;f<floors;++f) {
            check(g->run && g->run->floor==f,"floor progression");
            auto &s=*g->run;
            const auto index=s.storyRoomIndex();
            std::cout<<accountName(lead)<<" seed "<<seed<<" floor "<<f+1<<"/"<<floors
                     <<" rooms "<<s.arena.roomCount()<<" marker "<<index<<std::endl;
            if(index>=0) {
                s.jumpDebug(index);
                s.clearRoomDebug();
                s.player.position=s.arena.rooms[index].objective;
                s.interact();
                check(s.storyOpen==s.arena.rooms[index].story && !s.rescued,"live inspection");
                if(s.awaitingOilOrder()) {
                    g->perform(loseOil?Action::SpendOil:Action::SaveOil);
                    g->perform(Action::ConfirmOil);
                    check(s.oilOrder==(loseOil?OilOrder::Armed:OilOrder::Saved),"oil confirmation");
                }
                check(s.storySeen() && s.evidence.size()==size_t(++count),"one inspection");
                g->perform(Action::CloseJournal);
            }
            if(f+1==floors) {
                check(count==4 && s.canUseFloorExit(),"last inspection");
                s.checkpointNeeded=true;
                g->advanceRun(0,{});
                reopen();
                check(g->run && g->run->canUseFloorExit() && g->run->evidence.size()==4 &&
                      !g->run->rescued,"interrupted before exit");
                if(loseOil) {
                    check(g->run->oilOrder==OilOrder::Armed,"armed order restored");
                    g->run->dead=true;
                    g->perform(Action::RetryExpedition);
                    check(g->run && g->run->oilOrder==OilOrder::Pending &&
                          !g->campaign.data().world.flags.contains("wheel.oil_spent"),"failed cargo leaked");
                    return;
                }
            }
            leave(*g);
        }
        check(!g->run && g->lastSummary.rescued && g->campaign.data().world.completed==int(lead),"settlement");
        g->perform(Action::Hub);
        reopen();
        check(!g->run && !g->campaign.data().pending && g->journalEntries().size()==4*size_t(lead),"return reload");
    };
    ride(Lead::Rourke,3,4,false);
    ride(Lead::Eleanor,12,8,false);
    ride(Lead::Mercer,3,4,true);
    ride(Lead::Mercer,3,4,false);
    check(g->arrivalStage()==ArrivalStage::Wheelwright && !g->campaign.data().world.flags.contains("wheel.oil_spent"),
          "only the winning oil order counts");
    talk(*g);
    check(g->arrivalStage()==ArrivalStage::ReportDesk,"wheelwright");
    g->perform(Action::QuestAction);
    for(int i=0;i<2000 && !g->questDialogueOpen();++i)g->update(.1f);
    g->perform(Action::QuestNext);
    check(g->atDocument(),"railway desk");
    g->perform(Action::AmendReport);
    reopen();
    check(g->atDocument() && g->reportChoice==Action::None,"confirmation cannot sign on reload");
    g->perform(Action::AmendReport);
    g->perform(Action::SignReport);
    check(g->arrivalStage()==ArrivalStage::Boarding,"signature");
    talk(*g);
    for(int i=0;i<80;++i)g->update(.1f);
    check(g->departureSeconds>=6 && g->townObjects.pathDistance()>55,"outgoing train");
    reopen();
    const auto &data=g->campaign.data();
    check(g->arrivalStage()==ArrivalStage::Departed && g->canBrowseTales() && data.history.size()==4 &&
          data.history[2].reason==EndReason::Death && !data.history.back().consequences.empty() &&
          data.history.back().consequences.back()=="Tom Pike took the reins. Lt. Mercer covered him.",
          "signed credit or defeat history");
    g->close();
    std::cout<<"PASS train to departure, 12 observations, spent loss to saved win, signed credit and replay access"<<std::endl;
}
void signalReview(const Path &dir,bool fullAct=false) {
    FrontEnd menu(dir,dir/"a",dir/"v",{},{},{});
    menu.newJourney=Journey::Signal;
    auto event=[](unsigned type,int a,int b=0){PlayAutomationEvent({0,type,{a,b}});};
    auto flush=[] {BeginDrawing();EndDrawing();};
    for(int i=0;i<4 && !menu.launch;++i) {
        event(2,KEY_ENTER);menu.update(.1f);BeginDrawing();menu.draw();EndDrawing();
        event(1,KEY_ENTER);flush();
    }
    check(menu.launch && !menu.launch->opening && menu.launch->journey==Journey::Signal,"default skips train");
    auto g=std::make_unique<Game>(menu.launch->file,HubKind::Redstone);
    check(g->sandstorm && !g->questDialogueOpen() && !g->run,"direct arrival under player control");
    FrontEnd train(dir/"with-train",dir/"a",dir/"v",{},{},{});
    train.newJourney=Journey::Signal;
    train.page=FrontPage::Slots;
    for(int key:{KEY_T,KEY_ENTER,KEY_ENTER}) {
        event(2,key);train.update(.1f);flush();event(1,key);flush();
    }
    check(train.launch&&train.launch->opening,"train opt-in");
    auto passenger=std::make_unique<Game>(train.launch->file,HubKind::BlackCreek);
    auto intro=std::make_unique<CinematicEditor>();
    check(intro->open(CinematicEditor::openingDirectory(),g->camera),intro->status);
    intro->playIntro(true,g->signalJourney());
    const auto &doc=intro->document();
    check(std::any_of(doc.cast.begin(),doc.cast.end(),[](auto &a){return a.id=="hero"&&a.name=="GRADUATE";}),
          "passenger identity");
    intro->seek(20);
    BeginDrawing();intro->draw();capture(dir/"train.png");EndDrawing();
    event(2,KEY_ESCAPE);intro->update(.1f,g->audioSettings);flush();event(1,KEY_ESCAPE);flush();
    check(intro->storyCancelled && doc.destination=="redstone" && doc.destinationStorm>0,"skip to storm");
    intro->playIntro(true,true);
    for(int i=0;i<2000 && !intro->storyFinished;i++)intro->update(.1f,g->audioSettings);
    check(intro->storyFinished && doc.destination=="redstone","natural train arrival");
    intro->unload();
    passenger->perform(Action::Hub);
    check(passenger->selectHub(HubKind::Redstone)&&passenger->sandstorm&&
          passenger->arrivalStage()==g->arrivalStage()&&!passenger->questDialogueOpen(),"same Fort Mercy arrival");
    check(passenger->arrivalStage()==ArrivalStage::Station,"passenger starts with the conductor");
    passenger->perform(Action::Launch);
    check(!passenger->rourkeReleased()&&!passenger->run,"no early release");
    if(fullAct)return actReview(std::move(passenger),train.launch->file);
    passenger.reset();
    auto renderer=std::make_unique<Renderer>();
    renderer->setSandstormStrength(1);
    auto frame=[&](bool render=false) {
        g->update(.05f);
        BeginDrawing();auto action=render?renderer->draw(*g):Action::None;EndDrawing();
        g->perform(action);
        check(g->error.empty(),g->error);
    };
    auto key=[&](int k) {event(2,k);frame();event(1,k);frame();};
    auto click=[&](float x,float y) {
        event(7,int(x),int(y));event(5,MOUSE_BUTTON_LEFT);frame(true);
        event(6,MOUSE_BUTTON_LEFT);frame(true);event(5,MOUSE_BUTTON_LEFT);frame(true);
    };
    auto reopen=[&] {
        g->close();g.reset();
        auto slot=SaveSlots(dir).start(0,Journey::Signal);
        check(!slot.opening && !slot.interrupted,"story slot lost progress");
        g=std::make_unique<Game>(slot.file,HubKind::Redstone);
    };
    auto checkCast=[&](bool released) {
        int captive=0,graduate=0;
        for(auto *people:{&g->characters,&g->questCharacters})
            for(const auto &c:people->residents()) {
                captive+=c.definition.id=="story-outlaw";
                graduate+=c.definition.id=="graduate";
            }
        check(captive==int(!released) && graduate==int(released) && released==g->rourkeReleased(),"single guide and graduate");
    };
    checkCast(false);
    draw(*g,*renderer,dir/"station.png");
    const auto &model=CanyonCameraChecks::player(*renderer);
    check(model.loaded()&&model.passenger&&!model.guide,"play as the graduate");
    key(KEY_E);check(!g->questDialogueOpen()&&!g->walkingToQuest(),"E only talks within reach");
    const auto spawn=g->town.player.position;
    key(KEY_W);
    check(distance(spawn,g->town.player.position)>.02f,"movement before release");
    g->perform(Action::Launch);
    check(!g->run&&!g->campaign.data().pending,"no launch before release");
    auto walkTo=[&](ArrivalStage topic) {
        const auto marker=g->questMarker();
        check(g->arrivalStage()==topic&&marker&&g->town.moveTo(marker->approach),"unreachable person");
        for(int i=0;i<220&&!g->nearQuest(*marker);++i)frame();
        check(g->nearQuest(*marker)&&!g->questDialogueOpen(),"walk without auto-dialogue");
        key(KEY_E);
        check(g->conversation()==topic,"talk with E");
    };
    walkTo(ArrivalStage::Station);key(KEY_ESCAPE);
    check(g->arrivalStage()==ArrivalStage::Station&&!g->questDialogueOpen(),"cancel conductor");
    key(KEY_E);key(KEY_E);key(KEY_E);
    check(g->arrivalStage()==ArrivalStage::Lamp&&!g->questDialogueOpen(),"next stop Mrs. Pike");
    draw(*g,*renderer,dir/"walk.png");
    const auto p=GetWorldToScreen(add(g->questMarker()->position,{0,1,0}),g->camera);
    click(p.x,p.y);
    for(int i=0;i<180&&!g->questDialogueOpen();++i)frame();
    check(g->conversation()==ArrivalStage::Lamp,"click to walk to Mrs. Pike");
    key(KEY_ENTER);
    check(g->questLine()&&g->questLine()->text==ArrivalQuest::Lesson,"lamp lesson");
    g->audioCues.clear();
    int flashes=0;
    bool lit=false;
    for(int i=0;i<85;++i) {
        frame();
        if(g->lampFlashing()&&!lit)draw(*g,*renderer,dir/("lesson"+std::to_string(++flashes)+".png"));
        lit=g->lampFlashing();
    }
    check(flashes==3&&!lit&&std::count_if(g->audioCues.cues().begin(),g->audioCues.cues().end(),
          [](auto c){return c.kind==AudioCueKind::Shutter;})==3,"lamp demonstration plays once");
    draw(*g,*renderer,dir/"lamp.png");
    key(KEY_E);
    draw(*g,*renderer,dir/"dark.png");
    key(KEY_ESCAPE);reopen();
    check(g->arrivalStage()==ArrivalStage::Lamp&&!g->questDialogueOpen(),"unfinished lamp on reload");
    walkTo(ArrivalStage::Lamp);key(KEY_E);key(KEY_E);key(KEY_E);
    walkTo(ArrivalStage::Release);key(KEY_ESCAPE);
    check(!g->rourkeReleased()&&!g->run,"cancel Mercer");
    reopen();checkCast(false);
    check(!g->questDialogueOpen(),"no automatic dialogue on reopen");
    walkTo(ArrivalStage::Release);
    draw(*g,*renderer,dir/"mercer.png");
    key(KEY_E);key(KEY_E);
    check(g->questLine()&&g->questLine()->text==ArrivalQuest::Claim,"exact claim");
    draw(*g,*renderer,dir/"sketch.png");
    check(!model.guide,"graduate hears the claim");
    const auto before=g->town.player.position;
    Vector3 captive{};
    for(const auto &c:g->questCharacters.residents())if(c.definition.id=="story-outlaw")captive=c.position;
    for(int i=0;i<6&&g->questDialogueOpen();++i)key(KEY_E);
    check(!g->run&&!g->questDialogueOpen()&&!g->campaign.data().pending&&
          distance(captive,sub(g->town.player.position,{0,.85f,0}))<.01f&&g->town.walkable(captive),"take control at Rourke");
    checkCast(true);
    for(const auto &c:g->questCharacters.residents())if(c.definition.id=="graduate")
        check(distance(c.position,sub(before,{0,.85f,0}))<.01f,"graduate stays behind");
    draw(*g,*renderer,dir/"released.png");
    check(model.guide&&!model.passenger&&CanyonCameraChecks::revolver(model),"armed guide after handoff");
    reopen();checkCast(true);
    const auto start=g->town.player.position;
    check(distance(start,g->town.mission)>2.2f && g->town.walkable(start),"gate approach");
    draw(*g,*renderer,dir/"gate.png");
    check(model.loaded()&&model.guide,"town guide");
    key(KEY_W);check(distance(start,g->town.player.position)>.02f,"WASD after release");
    key(KEY_J);check(g->journalVisible(),"station journal");key(KEY_ESCAPE);
    const auto marker=g->questMarkerScreen();
    click(marker.x,marker.y-40);
    for(int n=0;n<200 && !g->questDialogueOpen();++n)frame();
    check(g->questDialogueOpen()&&g->questLine()->text==ArrivalQuest::Objective,"walk to gate");
    key(KEY_ESCAPE);check(!g->run&&!g->questDialogueOpen(),"gate cancelled");
    key(KEY_E);g->seedText="3";
    const Path blocked=g->campaign.path().string()+".tmp";
    std::filesystem::create_directory(blocked);
    g->perform(Action::QuestNext);
    check(!g->run&&!g->campaign.data().pending&&g->campaign.data().nextRunId==1&&
          !g->error.empty()&&g->questDialogueOpen()&&!g->paused,"blocked departure");
    std::filesystem::remove(blocked);
    g->perform(Action::QuestNext);
    check(g->run&&g->hubCanyon()&&!g->run->surveyTutorial&&!g->run->godMode&&g->run->items.empty()&&
          g->campaign.data().pending&&g->campaign.data().pending->journey==Journey::Signal&&
          g->run->summary().id==1&&g->run->expedition.seed==3,"first departure "+g->error);
    const auto preset=g->balancePreset.revision();
    draw(*g,*renderer,dir/"canyon.png");
    check(model.loaded()&&model.guide&&renderer->missionShadowsReady(),"canyon guide and shadows");
    reopen();
    check(g->paused&&g->run&&g->hubCanyon()&&g->run->summary().id==1&&g->balancePreset.revision()==preset,
          "paused living restore");
    g->perform(Action::Resume);frame();
    key(KEY_J);check(g->journalVisible(),"canyon journal");
    draw(*g,*renderer,dir/"journal.png");
    key(KEY_RIGHT);check(g->journalIndex==1,"optional case notes");
    draw(*g,*renderer,dir/"case.png");key(KEY_ESCAPE);
    key(KEY_M);check(g->canyonMap.open&&!g->mapToolsEnabled(),"ordinary map");key(KEY_M);
    key(KEY_F2);check(!g->run->godMode,"ordinary campaign keeps shortcuts disabled");
    g->developerMap=true;
    key(KEY_F2);check(g->run->godMode,"review cheats enabled");
    key(KEY_F2);check(!g->run->godMode,"invulnerability off");
    event(7,830,400);event(6,MOUSE_BUTTON_RIGHT);frame(true);event(5,MOUSE_BUTTON_RIGHT);frame();
    check(g->run->stats.shots>0&&CanyonCameraChecks::revolver(model),"guide fires fitted revolver");
    draw(*g,*renderer,dir/"revolver.png");
    key(KEY_SPACE);check(g->run->player.dodgeCooldown>0,"dodge");
    for(int i=0;i<14;++i)frame();
    key(KEY_M);
    const auto reveal=CanyonMap::controls(g->run->arena,1280,800,false).reveal();
    click(reveal.x+8,reveal.y+reveal.height*.5f);
    check(g->canyonMap.reveal,"map reveal");
    draw(*g,*renderer,dir/"map.png");
    int goal=-1;
    for(const auto &pin:CanyonMap::pins(g->run->arena,1280,800,false)) {
        if(pin.room==g->run->room || !g->canyonMap.visible(*g->run,pin.room,false) ||
           g->run->roomEnemies(pin.room).empty())continue;
        click(pin.center.x,pin.center.y);
        if(g->canTeleportOnMap()){goal=g->canyonMap.selected;break;}
    }
    check(goal>=0,"combat pin selection");
    key(KEY_T);frame();
    check(g->run->room==goal&&!g->canyonMap.open&&g->run->livingEnemies()>0,"teleport to combat");
    key(KEY_F3);check(g->run->livingEnemies()==0,"kill room enemies");
    event(2,KEY_LEFT_SHIFT);key(KEY_F3);event(1,KEY_LEFT_SHIFT);frame();
    check(g->run->roomClear,"clear room");
    key(KEY_F8);check(g->run&&!g->run->finished&&!g->run->storySeen(),"debug cannot win or award a clue");
    auto readCamp=[&] {
        auto &s=*g->run;
        s.jumpDebug(s.storyRoomIndex());s.clearRoomDebug();
        s.player.position=s.arena.rooms[s.room].objective;
        Input use;use.interact=true;g->advanceRun(.05f,use);
        check(s.storyOpen==StoryRoom::SignalCamp&&s.evidence.size()==1&&
              g->campaign.data().pending->evidence==s.evidence,"checkpointed camp record");
        g->perform(Action::CloseJournal);
    };
    readCamp();
    g->run->dead=true;
    const auto failed=g->run->summary();
    std::filesystem::create_directory(blocked);
    g->perform(Action::ExhibitionRestart);
    check(g->run && g->campaign.data().pending && !g->error.empty() && g->campaign.data().history.empty(),
          "blocked settlement preserved attempt");
    std::filesystem::remove(blocked);
    g->perform(Action::ExhibitionRestart);
    check(g->run&&!g->run->dead&&g->run->summary().id==2&&g->run->expedition.seed==3&&
          g->run->evidence.empty()&&g->balancePreset.revision()==preset&&g->campaign.data().history.size()==1,
          "same seed retry "+g->error);
    g->run->jumpDebug(g->run->finalRoom());g->run->clearRoomDebug();
    g->run->player.position=g->run->arena.exit;g->run->interact();
    check(!g->run->floorExitRequested&&!g->run->storySeen()&&g->journalEntries()==failed.evidence,"history cannot unlock");
    readCamp();check(g->run->evidence==failed.evidence&&g->journalEntries().size()==1,"new live inspection");
    g->campaign.resolve(failed,EndReason::Death);
    check(g->campaign.data().pending->id==2&&g->campaign.data().history.size()==1,"repeated death");
    g->perform(Action::Pause);g->perform(Action::Retreat);
    check(!g->run&&!g->campaign.data().pending&&g->campaign.data().history.size()==2&&
          g->lastSummary.journey==Journey::Signal&&g->campaign.data().world.completed==0,"retreat "+g->error);
    g->perform(Action::Hub);checkCast(true);reopen();checkCast(true);
    g->seedText="1";talk(*g);
    check(g->run&&g->run->summary().id==3&&g->run->expedition.seed==1&&!g->run->storySeen()&&g->run->evidence.empty(),"new gate attempt");
    g->close();renderer->unload();
}
std::unique_ptr<Game> arrival(const Path &dir) {
    FrontEnd menu(dir,dir/"a",dir/"v",{},{},{});
    for(int i=0;i<4 && !menu.launch;++i) {
        PlayAutomationEvent({0,2,{KEY_ENTER}});
        menu.update(.1f);
        BeginDrawing();menu.draw();EndDrawing();
        PlayAutomationEvent({0,1,{KEY_ENTER}});
        BeginDrawing();EndDrawing();
    }
    check(menu.launch && menu.launch->opening,"new story slot");
    auto game=std::make_unique<Game>(menu.launch->file,HubKind::BlackCreek);
    auto intro=std::make_unique<CinematicEditor>();
    check(intro->open(CinematicEditor::openingDirectory(),game->camera),intro->status);
    intro->playIntro(true);
    for(int i=0;i<2000 && !intro->storyFinished;i++){
        intro->update(.1f,game->audioSettings);
        if(i==100){BeginDrawing();intro->draw();capture(dir/"train.png");EndDrawing();}
    }
    check(intro->storyFinished && intro->document().destination=="redstone","train destination");
    intro->unload();
    game->perform(Action::Hub);
    check(game->selectHub(HubKind::Redstone),"Redstone");
    game->seedText="715";
    for(int i=0;i<5;i++) talk(*game);
    check(game->run && game->run->surveyTutorial,"Lost Survey");
    auto &s=*game->run;
    walk(s,s.surveyPosition());
    s.interact();
    check(game->letterVisible(),"letter");
    game->perform(Action::CloseLetter);
    leave(*game,true);
    game->perform(Action::Hub);
    talk(*game);
    talk(*game);
    return game;
}
void reachRock(Game &game,int seed,bool foot=false) {
    game.seedText=std::to_string(seed);
    talk(game);
    check(game.run && game.hubCanyon() && game.run->testimony(),"hub testimony");
    auto &s=*game.run;
    if(foot)walk(s,s.arena.rooms[s.storyRoomIndex()].objective);
    else {s.jumpDebug(s.storyRoomIndex());s.clearRoomDebug();s.player.position=s.arena.rooms[s.room].objective;}
    s.interact();
    check(s.storySeen(),"camp");
    game.perform(Action::CloseJournal);
    const int bendFloor=s.expedition.floorCount/3;
    for(int i=0;i<bendFloor;i++)leave(game,foot);
    check(s.floor==bendFloor,"testimony floor");
    if(foot)walk(s,s.arena.rooms[s.storyRoomIndex()].objective);
    else s.jumpDebug(s.storyRoomIndex());
    check(s.arena.isCanyonFloor() && s.arena.rooms[s.room].story==StoryRoom::SplitRock,"generated split");
    std::cout<<"seed "<<seed<<" floor "<<s.floor+1<<" room "<<s.room<<" floor seed "<<s.arena.visualSeed
             <<" count "<<s.arena.roomCount()<<" halves "<<s.arena.storyProps.size()<<std::endl;
}
void probe(Game &g, Renderer &renderer,const Path &dir,std::string tag,int seed) {
    auto &s=*g.run;
    auto &a=s.arena;
    auto obj=a.rooms[s.room].objective;
    const auto *routes=highRoutes::get(a);
    const bool raised=routes && routes->lifted(s.room);
    check(a.roomCount()==11 && (seed==3 ?
        raised && s.floor==1 && s.room==1 && a.visualSeed==2092789425003139053ULL :
        !raised && s.floor==2 && s.room==7 && a.visualSeed==13757245211066428519ULL),
        "wrong Split Rock witness");
    auto ground=[&](Vector3 p){return raised?routes->ground(p):0.f;};
    check(std::abs(obj.y-.85f-ground(obj))<.001f,"objective off surface");
    check(a.storyProps.size()==2,"missing halves");
    auto l=a.storyProps.front().bounds,r=a.storyProps.back().bounds;
    check(std::abs(r.min.x-l.max.x-.6f)<.001f,"changed cleft");
    Vector3 mid{l.max.x+.3f,obj.y,(l.min.z+l.max.z)/2};
    s.player.position=add(mid,{0,0,4});
    std::cout<<"objective "<<obj.x<<" "<<obj.y<<" "<<obj.z<<" rock "<<mid.x<<" "<<l.min.y<<" "<<mid.z<<std::endl;
    draw(g,renderer,dir/(tag+".png"));
    auto &w=CanyonCameraChecks::scene(renderer);
    check(w.loaded() && w.terrainReady(),"Western assets");
    std::cout<<"Western loaded, shadows "<<renderer.missionShadowsReady()<<" zoom "<<g.cameraZoomPercent()
             <<" room scale "<<s.roomSizeScale<<" range "<<s.roomMinHalfTiles<<"-"<<s.roomMaxHalfTiles<<std::endl;
    check(renderer.missionShadowsReady(),"shadow pass unavailable");
    for(auto box:{l,r}){
        const auto surface=ground(mul(add(box.min,box.max),.5f));
        std::cout<<"surface "<<surface<<" base "<<box.min.y<<" top "<<box.max.y<<std::endl;
        check(std::abs(box.min.y-surface)<.001f,"buried or floating half");
        auto same=[&](Box b){return distance(b.min,box.min)<.001f && distance(b.max,box.max)<.001f;};
        check(std::count_if(a.walls.begin(),a.walls.end(),same)==1 &&
              std::count_if(a.flightCover.begin(),a.flightCover.end(),same)==1,"stale collision");
        check(std::count_if(w.placements().begin(),w.placements().end(),[&](const auto &b){
            return b.asset==WesternAsset::RockA && same(b.bounds);
        })==1,"missing or duplicate Western half");
    }
    for(float x:{(l.min.x+l.max.x)/2,(r.min.x+r.max.x)/2,mid.x}) {
        Vector3 p{x,obj.y,mid.z};
        auto start=add(p,{0,0,4}), end=add(p,{0,0,-4});
        auto pick=renderer.pickScenery(s,g.camera,{add(p,{0,10,0}),{0,-1,0}});
        s.player.position=start;
        Input walk;walk.movement={0,0,-1};
        for(int i=0;i<60;i++)s.step(walk);
        float walked=start.z-s.player.position.z;
        s.player.position=start;
        Input shot;shot.fire=true;shot.aim=end;
        s.player.fireCooldown=0;s.step(shot);
        float travel=0;
        for(int i=0;i<80 && !s.projectiles.empty();i++){
            travel=std::max(travel,start.z-s.projectiles.front().position.z);
            s.step({});
        }
        const bool gap=x==mid.x;
        std::cout<<"x "<<x<<" pickY "<<(pick&&pick->hit?pick->point.y:-99)
                 <<" sight "<<a.sight(start,end)<<" walk "<<walked<<" shot "<<travel<<std::endl;
        check(walked>1 && walked<3 && !a.clear(start,end,.48f),"split movement");
        check(a.sight(start,end)==gap && a.sight(end,start)==gap,"split sight");
        check(gap ? travel>8 : travel>2 && travel<3,"cleft or rock shot");
        if(!gap){
            const auto &box=x<mid.x?l:r;
            check(pick && pick->hit && pick->point.y>box.min.y+.7f &&
                  pick->point.y<=box.max.y+.01f,"missing rock pick");
        }else check(!pick || !pick->hit || pick->point.y<ground(p)+.1f,"blocked cleft pick");
    }
    {
        auto forward=unit(horizontal(sub(g.camera.target,g.camera.position)));
        auto centre=mul(add(l.min,l.max),.5f);
        centre.y=obj.y;
        for(float offset:{1.85f,2.f,2.2f,2.4f}){
            auto spot=add(centre,mul(forward,offset));
            if(a.blocked(spot,.48f))continue;
            s.player.position=spot;
            draw(g,renderer,dir/(tag+"-fade.png"));
            bool faded=CanyonCameraChecks::faded(w,l);
            std::cout<<"left rock camera fade "<<faded<<std::endl;
            if(faded)break;
        }
    }
    s.player.position=add(obj,{0,0,3});
    draw(g,renderer,dir/(tag+"-evidence.png"));
    g.update(0); // Release the launch input guard before sending a fresh click.
    auto cursor=GetWorldToScreen(sub(obj,{0,.7f,0}),g.camera);
    auto picker=[&](const Simulation &run,const Camera3D &cam,Ray ray){return renderer.pickScenery(run,cam,ray);};
    PlayAutomationEvent({0,7,{int(cursor.x),int(cursor.y)}});
    PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT}});
    g.update(Tick,picker);
    BeginDrawing();EndDrawing();
    PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT}});
    for(int i=0;i<100 && !g.journalVisible();++i)g.update(Tick,picker);
    std::cout<<"marker click journal "<<g.journalVisible()<<" distance "<<distance(s.player.position,obj)<<std::endl;
    check(g.journalVisible(),"marker click");
    g.perform(Action::CloseJournal);
    std::cout<<"prompt "<<s.nearbyInteraction()<<std::endl;
    check(s.nearbyInteraction()=="EXAMINE SITE","site prompt");
    g.update(0);
    PlayAutomationEvent({0,2,{KEY_E}});
    g.update(Tick*2,picker);
    PlayAutomationEvent({0,1,{KEY_E}});
    check(s.storySeen() && g.journalVisible(),"E inspection from walked position");
    g.perform(Action::CloseJournal);
    g.visualSettings.visualHelpers=true;
    g.setDefaultZoom(160);
    draw(g,renderer,dir/(tag+"-marker.png"));
    g.setDefaultZoom(165);
    g.visualSettings.visualHelpers=false;
}
void verify(const Path &dir,int seed) {
    auto g=arrival(dir);
    reachRock(*g,seed,true);
    auto renderer=std::make_unique<Renderer>();
    g->run->clearRoomDebug();
    probe(*g,*renderer,dir,"before",seed);
    auto save=g->campaign.path();
    g->perform(Action::Quit);
    g=std::make_unique<Game>(save);
    check(g->paused&&g->hubCanyon()&&g->run->storySeen(),"reload");
    g->paused=false;
    probe(*g,*renderer,dir,"reload",seed);
    renderer->unload();
}

// W1 lives only in this review executable. Reuse an actual hub floor and
// isolate one duel after generation, never change the encounter planner.
struct Bend {
    Vector3 stake,step,open,approach;
    Box shoulder;
    std::optional<BlindBend> generated;
    explicit Bend(const BlindBend &b):stake(b.stake()),step(b.step),open(b.opening()),
        approach(b.approach()),shoulder(b.shoulder()),generated(b) {}
    explicit Bend(Vector3 c):
        stake(add(c,{0,0,-4})),step(add(c,{0,0,4})),
        open(add(c,{2.6f,0,4})),approach(add(c,{5,0,4})),
        shoulder{sub(c,{2.3f,.85f,1.1f}),add(c,{.60f,2.1f,1.1f})} {}
    bool onStep(Vector3 p) const {
        if(generated)return generated->onStep(p);
        auto d=sub(p,step);
        return std::abs(d.y)<.06f && std::abs(d.x)<.80f && std::abs(d.z)<.72f;
    }
    bool valid(const Arena &a) const {
        if(generated)return generated->valid(a,a.roomAt(step));
        for(auto p:{stake,step,open,approach})if(a.blocked(p,.48f))return false;
        for(auto p:{open,approach})if(!a.sight(p,stake)||!a.sight(stake,p))return false;
        return !a.sight(stake,step) && !a.sight(step,stake) &&
            a.clear(step,approach,.48f) && a.clear(approach,stake,.48f);
    }
};
std::unique_ptr<Game> prepare(const Path &dir) {
    auto g=std::make_unique<Game>(dir/"review.save",HubKind::Redstone);
    while(g->arrivalStage()<ArrivalStage::RourkeTrail)
        ArrivalQuest::advance(g->campaign,g->arrivalStage());
    reachRock(*g,1);
    auto &s=*g->run;
    s.clearRoomDebug();
    auto &a=s.arena;
    auto &room=a.rooms[s.room];
    Bend b(room.center);
    check(s.room==7 && room.center.y==.85f,"wrong test clearing");
    room.story=StoryRoom::None; // No examination or legacy payroll text in the duel.
    a.storyProps={{StoryPropKind::SplitRock,b.shoulder}};
    a.rebuildWalls();
    check(b.valid(a),"invalid test placement");
    s.debugScenario=true;
    s.roomClear=false;
    a.sealRoom(s.room);
    s.player.position=b.step;
    s.player.aim=b.stake;
    s.player.facing={0,0,-1};
    s.messageTime=0;
    s.dynamite=3;
    g->debug=false;
    g->sandstorm=false;
    g->updateCamera(10);
    g->update(0);
    return g;
}
EntityId marksman(Simulation &s,Vector3 position) {
    auto id=s.spawnMonster(monsterId(12),position);
    auto *e=s.findEnemy(id);
    check(e && distance(e->position,position)<.01f,"grounded marksman");
    e->cooldown=0;
    return id;
}

// Fire with the real input, player projectile and Horf controller. A live
// windup acquired in the open lets us test impact even with sight blocked.
void physical(Game &g,Renderer &renderer,const Bend &b) {
    auto baseline=std::make_unique<Simulation>(*g.run);
    auto &s=*g.run;
    const auto along=unit(sub(b.stake,b.step)),right=unit(sub(b.approach,b.step));
    auto faceDistance=[&](Vector3 p){
        return std::min(std::abs(dot(sub(p,b.shoulder.min),along)),std::abs(dot(sub(p,b.shoulder.max),along)));
    };
    auto reset=[&](Vector3 p) {
        s=*baseline;
        s.player.position=p;
        g.updateCamera(10);
    };
    auto picker=[&](const Simulation &run,const Camera3D &cam,Ray ray){return renderer.pickScenery(run,cam,ray);};
    auto playerShot=[&](Vector3 p,Vector3 target,bool blocked,bool mouse,bool freeAim=false) {
        reset(p);
        auto id=marksman(s,target);
        auto *e=s.findEnemy(id);
        e->state=EnemyState::Stunned;
        e->stateTime=10;
        auto hp=e->hp;
        auto shots=s.stats.shots;
        if(mouse) {
            RecordedControls keys;
            keys.keys.rightMouse=true;
            keys.keys.cursor=GetWorldToScreen(freeAim?add(add(target,mul(along,2)),{0,-.85f,0}):target,g.camera);
            g.advanceRun(Tick,{},picker,&keys);
            check(freeAim?!g.hoveredEnemy:g.hoveredEnemy==id,"mouse target selection");
        } else {
            Input in;in.fire=true;in.aimDirection=unit(sub(target,p));
            s.step(in);
        }
        check(s.stats.shots==shots+1 && !s.projectiles.empty(),"primary did not fire");
        float nearest=100;
        for(int i=0;i<80 && !s.projectiles.empty();++i) {
            auto &q=s.projectiles.front();
            nearest=std::min(nearest,faceDistance(q.position));
            s.step({});
        }
        e=s.findEnemy(id);
        std::cout<<"player shot blocked="<<blocked<<" mouse="<<mouse<<" free="<<freeAim
                 <<" nearest face="<<nearest<<" damage="<<(hp-(e?e->hp:0))<<std::endl;
        check(blocked ? e&&hp==e->hp&&nearest<.55f&&s.projectiles.empty() : !e||e->hp<hp,"player impact");
    };
    playerShot(b.step,b.stake,true,false);
    playerShot(b.stake,b.step,true,false);
    playerShot(b.step,b.stake,true,true);
    playerShot(b.step,b.stake,true,true,true);
    playerShot(b.open,b.stake,false,true);
    playerShot(b.approach,b.stake,false,false);
    if(b.generated) {
        for(float x:{-.68f,.68f})for(float z:{-.60f,.60f})
            playerShot(b.generated->point(x,z),b.stake,true,false);
        // A centre ray just outside the face can see through, but an
        // ordinary projectile still grazes the visible edge until it clears.
        for(float x:{1.02f,1.10f,1.27f}) {
            auto from=b.generated->point(x,0),to=b.generated->point(x,2*b.generated->reach);
            auto hit=renderer.pickScenery(s,g.camera,{from,along});
            const bool picked=hit && hit->hit && hit->distance<distance(from,to);
            check(picked==(x<1.05f) && s.arena.sight(from,to)==!picked,"visible edge does not match sight");
            playerShot(from,to,x<1.19f,false);
        }
    }
    auto incoming=[&](Vector3 start,Vector3 target,bool blocked) {
        reset(target);
        auto id=marksman(s,start);
        auto hp=s.player.totalHealth();
        if(blocked){
            for(int i=0;i<70;i++)s.step({});
            check(s.projectiles.empty() && s.findEnemy(id)->state!=EnemyState::Windup && s.player.totalHealth()==hp,"blind acquisition");
            s.player.position=add(target,mul(right,distance(b.step,b.approach)));
        }
        for(int i=0;i<80 && s.findEnemy(id)->state!=EnemyState::Windup;i++)s.step({});
        check(s.findEnemy(id)->state==EnemyState::Windup,"no open windup");
        s.player.position=target;
        bool fired=false;
        float nearest=100;
        for(int i=0;i<70;i++) {
            s.step({});
            if(s.projectiles.empty()){if(fired)break;continue;}
            auto &q=s.projectiles.front();
            fired|=q.hostile;
            nearest=std::min(nearest,faceDistance(q.position));
        }
        std::cout<<"Horf blocked="<<blocked<<" fired="<<fired<<" nearest face="<<nearest
                 <<" damage="<<hp-s.player.totalHealth()<<std::endl;
        check(fired && (blocked?nearest<.65f && hp==s.player.totalHealth():s.player.totalHealth()<hp),"hostile impact");
    };
    incoming(b.stake,b.step,true);
    incoming(b.step,b.stake,true);
    incoming(b.stake,b.approach,false);
    incoming(b.stake,b.open,false);
    reset(b.step);
    for(auto waypoint:{b.approach,b.generated?b.generated->point(4.6f,2*b.generated->reach):b.stake,b.stake}){
        for(int i=0;i<180 && distance(s.player.position,waypoint)>.18f;i++){
            Input walk;walk.movement=unit(sub(waypoint,s.player.position));s.step(walk);
        }
        check(distance(s.player.position,waypoint)<.2f,"walk flank");
    }
    reset(b.step);
    for(int i=0;i<60;i++){Input walk;walk.movement=along;s.step(walk);}
    check(dot(sub(s.player.position,b.step),along)<distance(b.step,b.stake)*.5f,"walked through stone");
    s.godMode=true;
    auto blasts=s.stats.explosions;
    for(int i=0;i<2;i++) {
        Input bomb;bomb.placeDynamite=true;s.step(bomb);
        for(int t=0;t<200;t++)s.step({});
        check(b.valid(s.arena),"destroyed shoulder");
    }
    check(s.stats.explosions>=blasts+2,"two blasts");
    check(!s.arena.ordinaryRockBlastClear(b.step,b.stake) &&
          s.arena.ordinaryRockBlastClear(b.open,b.stake),"blast obstruction");
    reset(b.step);
    auto id=marksman(s,b.stake);
    auto *e=s.findEnemy(id);
    e->state=EnemyState::Stunned;e->stateTime=10;
    auto hp=e->hp;
    s.grant({"dw",ItemKind::Collectible,0});
    s.grant({"dw",ItemKind::Collectible,1});
    s.grant({"dw",ItemKind::Collectible,2});
    s.player.nextRound=6;
    auto banks=s.stats.bounces;
    Input fire;fire.fire=true;fire.aim=b.stake;s.step(fire);
    check(!s.projectiles.empty() && s.projectiles.front().pierce>0,"sixth pierce");
    for(int i=0;i<90;i++)s.step({});
    check(s.stats.bounces>banks && s.findEnemy(id)->hp==hp,"bank and pierce");
    reset(b.step);
    Event special;special.position=special.origin=b.step;special.direction=along;
    special.noWallCollision=true;special.hostile=true;
    s.player.position=b.stake;
    s.queueRoot(special);s.drainEvents();
    bool passed=false;
    for(int i=0;i<60;i++){
        s.step({});
        for(auto &q:s.projectiles)passed|=dot(sub(q.position,b.step),along)>
            std::max(dot(sub(b.shoulder.min,b.step),along),dot(sub(b.shoulder.max,b.step),along));
    }
    std::cout<<"special flight crossed="<<passed<<std::endl;
    check(passed && b.valid(s.arena),"special flight control");
    reset(b.step);
    s.arena.storyProps.clear();s.arena.rebuildWalls();
    check(!b.valid(s.arena),"invalid placement accepted");
    reset(b.step);
    std::cout<<"PASS flank, blasts, sixth shot, ricochet, special flight, negative control"<<std::endl;
}

void play(Game &g,Renderer &renderer,const Bend &b,const Path &dir,bool verifyOnly) {
    auto &s=*g.run;
    auto baseline=std::make_unique<Simulation>(s);
    auto start=[&](bool duel){
        s=*baseline;
        if(duel)marksman(s,b.stake);
        s.debugScenario=true;
        g.paused=false;
        g.hoveredEnemy=0;
        g.canyonMap={};
        g.updateCamera(10);
    };
    start(true);
    bool guide=true;
    bool waitingForFocus=false;
    auto frame=[&](const char *name) {
        BeginDrawing();
        renderer.drawWorld(s,g.camera,false,g.hoveredEnemy,g.deathTime,0,false,0,g.canyonSceneTime);
        const Color ink{27,24,24,235},paper{255,240,204,255},gold{255,190,84,255};
        if(guide){
            auto label=[&](Vector3 p,const char *word){
                auto xy=GetWorldToScreen(p,g.camera);
                int w=MeasureText(word,18);
                DrawRectangle(int(xy.x)-w/2-9,int(xy.y)-13,w+18,26,ink);
                DrawText(word,int(xy.x)-w/2,int(xy.y)-9,18,paper);
            };
            label(add(b.stake,{0,2.7f,0}),"WHITE STAKE");
            label(add(b.step,{0,-.8f,1.35f}),"PUMP STEP");
        }
        DrawRectangle(24,22,360,68,ink);
        DrawText(b.generated?TextFormat("BLIND BEND   /   SEED %i",int(s.expedition.seed)):"BLIND BEND   /   FIELD TEST",40,33,20,gold);
        DrawText(TextFormat("HEALTH  %d/6     DYNAMITE  %d",int(s.player.totalHealth()),s.dynamite),40,61,17,paper);
        DrawRectangle(0,720,1280,80,ink);
        const auto *hover=g.hoveredEnemy?s.findEnemy(g.hoveredEnemy):nullptr;
        const char *status=s.dead?"Down. Press F8 to retry.":g.paused?"Paused. Press P to resume.":
            hover && !s.arena.sight(s.player.position,hover->position)?"Target behind stone":
            b.onStep(s.player.position)?"On the pump step":distance(s.player.position,b.stake)<.9f?"At the white stake":"Move between the two marks";
        DrawText(status,28,732,21,gold);
        DrawText("WASD  Move     RMB / Arrows  Fire     Space  Dodge     Q  Dynamite     R  Rotate     P  Pause     Esc  Exit",28,768,17,paper);
        DrawText("F8  Duel     F9  Empty     H  Labels",880,733,18,paper);
        if(waitingForFocus || g.paused){
            const char *notice=waitingForFocus?"Click the game window to play":"Paused - press P to resume";
            DrawRectangle(370,140,540,62,ink);
            DrawText(notice,640-MeasureText(notice,26)/2,158,26,paper);
        }
        if(name)capture(dir/name);
        EndDrawing();
    };
    if(verifyOnly) {
        frame("step.png");
        auto &w=CanyonCameraChecks::scene(renderer);
        check(w.loaded() && renderer.missionShadowsReady(),"lit Western scene");
        check(std::count_if(w.placements().begin(),w.placements().end(),[&](const auto &p){
            return p.asset==WesternAsset::RockA && distance(p.bounds.min,b.shoulder.min)<.01f
                && distance(p.bounds.max,b.shoulder.max)<.01f;
        })==(b.generated?0:1),"unexpected duplicate shoulder mesh");
        for(auto from:{b.step,b.stake}) {
            auto to=distance(from,b.step)<.01f?b.stake:b.step;
            auto hit=renderer.pickScenery(s,g.camera,{from,unit(sub(to,from))});
            std::cout<<"rendered body ray distance "<<(hit?hit->distance:-1)<<std::endl;
            if(b.generated) {
                auto contact=s.arena.trace(from,to);
                check(hit && hit->hit && contact.hit && std::abs(hit->distance-distance(from,to)*contact.t)<.002f,
                      "picked face differs from physical shoulder");
            } else check(hit && hit->hit && hit->distance>2.8f && hit->distance<4.2f,"visible shoulder at shot height");
        }
        s.player.position=b.approach;
        g.updateCamera(10);
        frame("open.png");
        g.hoveredEnemy=s.enemies.front().id; // Exercise reset with a selected shooter.
        start(false);
        check(s.enemies.empty() && !g.hoveredEnemy,"stale target after empty reset");
        s.player.position=b.stake;g.updateCamera(10);
        frame("stake.png");
        start(true);
        check(s.enemies.size()==1 && b.onStep(s.player.position),"restart duel");
        for(int i=0;i<5;i++){
            g.update(Tick,[&](const Simulation &r,const Camera3D &cam,Ray ray){return renderer.pickScenery(r,cam,ray);});
            check(g.error.empty(),g.error);
        }
        const int shots=s.stats.shots;
        PlayAutomationEvent({0,2,{KEY_UP}});
        g.update(Tick*2);
        PlayAutomationEvent({0,1,{KEY_UP}});
        check(s.stats.shots>shots,"arrow key");
        BeginDrawing();EndDrawing();
        start(false);
        g.update(Tick);
        check(g.error.empty(),g.error);
        const int charges=s.dynamite;
        PlayAutomationEvent({0,2,{KEY_Q}});
        check(IsKeyPressed(KEY_Q),"Q press");
        g.update(Tick*2);
        PlayAutomationEvent({0,1,{KEY_Q}});
        std::cout<<"Q charges "<<charges<<" -> "<<s.dynamite<<" cooldown "<<s.dynamiteCooldown
                 <<" paused "<<g.paused<<" error "<<g.error<<std::endl;
        check(s.dynamite==charges-1 && s.dynamiteCooldown>0,"hub Q binding");
        return;
    }
    while(!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)){
        // Losing focus suspends the review only while another window is active.
        // Keep the user's explicit pause separate and consume the focus click.
        const bool returning=waitingForFocus && IsWindowFocused();
        waitingForFocus=!IsWindowFocused();
        if(waitingForFocus || returning){frame(nullptr);continue;}
        if(IsKeyPressed(KEY_F8)||IsKeyPressed(KEY_F9)){start(IsKeyPressed(KEY_F8));frame(nullptr);continue;}
        if(IsKeyPressed(KEY_H))guide=!guide;
        if(IsKeyPressed(KEY_P))g.paused=!g.paused;
        if(!s.dead&&!g.paused&&!IsKeyPressed(KEY_J)&&!IsKeyPressed(KEY_L)&&!IsKeyPressed(KEY_F1)){
            g.update(GetFrameTime(),[&](const Simulation &run,const Camera3D &cam,Ray ray){return renderer.pickScenery(run,cam,ray);});
            if(!g.run||g.screen!=Screen::Expedition)break;
            g.canyonMap={};
            g.buildOpen=g.controlsOpen=false;
            check(g.error.empty(),g.error);
        }
        frame(nullptr);
    }
}
}
namespace dw {
void drawBendMarkers(const Simulation &run) {
    if(BlindBend::read(run.arena))return;
    if(!run.debugScenario || run.arena.storyProps.size()!=1 ||
       run.arena.storyProps[0].kind!=StoryPropKind::SplitRock)return;
    const Bend b(run.arena.rooms[run.room].center);
    bendMarkers(b.stake,b.step,{1,0,0},1.6f,1.44f);
}
}
int main(int argc,char **argv){
    const std::string mode=argc>1?argv[1]:"";
    if(argc==2 && mode=="--bend-checks") {
        try {bendChecks::suite();return 0;}
        catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
    }
    const bool generated=mode=="--generated" && (argc==3 || argc==4);
    const bool journey=mode=="--walk"||mode=="--fight";
    const bool camp=(mode=="--camp"||mode=="--field"||mode=="--w9"||mode=="--drain"||journey) && argc==4;
    const bool wheel=mode=="--wheel" && argc==5;
    const bool report=mode=="--report" && argc==5;
    const bool views=mode=="--views" && argc==6;
    const bool tales=mode=="--tales" && argc==6;
    const bool test=tales || views || report || wheel || camp || (generated?argc==4:argc==3);
    if(argc!=1 && !tales && !views && !report && !generated && !camp && !wheel && !(test && (mode=="--act" || mode=="--signal" || mode=="--split" || mode=="--raised" || mode=="--verify"))){
        std::cerr<<"Test --tales SIGNAL_SAVE DRAIN_SAVE DEPARTED_SAVE NEW_DIR, --views SEED COMPLETED_SIGNAL_SAVE COMPLETED_DRAIN_SAVE NEW_DIR, --report SAVED_OIL_SAVE SPENT_OIL_SAVE NEW_DIR or --wheel SEED COMPLETED_DRAIN_SAVE NEW_DIR. Play with no arguments or --generated SEED [new capture directory]. Test with --camp, --field, --w9, --drain, --walk or --fight SEED NEW_DIR. Use --bend-checks for headless tests or --act, --signal, --split, --raised or --verify with a new capture directory.\n";
        return 2;
    }
    const Path dir=test?Path(argv[argc-1]):std::filesystem::temp_directory_path()/
        ("roughshod-bend-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!std::filesystem::create_directories(dir)){std::cerr<<"Use a new directory\n";return 2;}
    SetTraceLogLevel(LOG_ERROR);
    if(!journey) {
        if(test)SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(1280,800,"Roughshod | Blind Bend");
        SetExitKey(KEY_NULL);
        SetTargetFPS(60);
    }
    int status=0;
    try {
        if(tales)talesReview(dir,argv[2],argv[3],argv[4]);
        else if(views)viewsReview(dir,argv[2],argv[3],argv[4]);
        else if(report)reportReview(dir,argv[2],argv[3]);
        else if(wheel)wheelReview(dir,argv[2],argv[3]);
        else if(journey)journeyReview(dir,argv[2],mode=="--fight");
        else if(mode=="--drain") {
            fieldReview(dir/"signal",argv[2]);
            std::filesystem::copy_file(SaveSlots(dir/"signal").path(0),SaveSlots(dir).path(0));
            fieldReview(dir,argv[2],false,true);
        }
        else if(mode=="--field"||mode=="--w9")fieldReview(dir,argv[2],mode=="--w9");
        else if(camp)campReview(dir,argv[2]);
        else if(mode=="--act" || mode=="--signal")signalReview(dir,mode=="--act");
        else if(mode=="--split" || mode=="--raised")verify(dir,mode=="--split"?1:3);
        else {
            BeginDrawing();ClearBackground(BLACK);DrawText("Preparing Blind Bend...",480,380,26,RAYWHITE);EndDrawing();
            std::unique_ptr<Game> g;
            if(generated) {
                // Standalone camera and controls. The generated run never enters
                // the story launcher or writes checkpoints into a player's slot.
                g=std::make_unique<Game>(dir/"review.save");
                g->enableExhibition(true,60,true,true,true);
                g->run=bendChecks::generate(std::stoi(argv[2]));
                auto &s=*g->run;
                auto marks=bendChecks::inspect(s);
                s.jumpDebug(s.storyRoomIndex());
                s.clearRoomDebug();
                s.arena.sealRoom(s.room);
                s.roomClear=false;
                s.player.position=marks.step;
                s.player.aim=marks.stake();
                s.player.facing=marks.forward;
                s.dynamite=3;
                s.debugScenario=true;
                s.messageTime=0;
                g->debug=g->sandstorm=false;
                g->updateCamera(10);
                g->update(0);
            } else g=prepare(dir);
            BeginDrawing();ClearBackground(BLACK);DrawText("Loading the canyon...",480,380,26,RAYWHITE);EndDrawing();
            auto renderer=std::make_unique<Renderer>();
            const Bend b=generated?Bend(bendChecks::inspect(*g->run)):Bend(g->run->arena.rooms[g->run->room].center);
            if(test)physical(*g,*renderer,b);
            play(*g,*renderer,b,dir,test);
            renderer->unload();
        }
        std::cout<<(mode=="--fight"?"COMPLETE ":"PASS ")<<mode<<std::endl;
    } catch(const std::exception &e) {
        std::cerr<<"FAIL "<<e.what()<<std::endl;
        status=1;
    }
    if(!journey)CloseWindow();
    if(!test){std::error_code ec;std::filesystem::remove_all(dir,ec);}
    return status;
}
