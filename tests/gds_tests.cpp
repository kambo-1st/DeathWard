#include "core/Game.hpp"
#include "core/ExhibitionConfig.hpp"
#include "core/ExhibitionText.hpp"
#include "render/Renderer.hpp"
#include "render/MonsterVisuals.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "platform/Assets.hpp"
#include "world/PedestalGeometry.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace dw;
namespace {
void check(bool value,const std::string &message) {
    if(!value)throw std::runtime_error(message);
}
void event(unsigned type,int first,int second=0) {PlayAutomationEvent({0,type,{first,second,0,0}});}
std::string snapshot(const Game &game) {
    return encodeExpedition(*game.run,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
}
void configure(Game &game,std::optional<uint64_t> seed=std::nullopt) {
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset(); // Same staged-map boundary as the actual CLI.
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText=seed?std::to_string(*seed):exhibitionSeed();game.enableExhibition();
    check(game.run&&game.error.empty(),"demo starts an ordinary expedition: "+game.error);
}
void catalog(const std::filesystem::path &directory,uint64_t first=2,uint64_t last=2) {
    for(uint64_t seed=first;seed<=last;++seed) {
        Game game(directory/("seed-"+std::to_string(seed)+".save"));configure(game,seed);
        const auto &run=*game.run;
        std::cout<<"SEED "<<seed<<" rooms="<<run.arena.roomCount()<<" zoom="<<game.cameraZoomPercent()<<" speed="<<run.player.attributes.speed
                 <<" damage="<<run.player.shotDamage<<" preset="<<game.balancePreset.revision()<<'\n';
        std::set<std::string> variety;int largest=0,combat=0,total=0;
        for(int i=0;i<run.arena.roomCount();++i) {
            const auto &r=run.arena.rooms[size_t(i)];
            std::cout<<"ROOM "<<i+1<<" kind="<<int(r.kind)<<" source="<<r.sourceCombatTemplate<<" secret="<<r.secret<<" super="<<r.superSecret<<" adjacent=";
            for(int p:r.passages)for(int other:run.arena.passages[size_t(p)].rooms)if(other!=i)std::cout<<other+1<<',';
            std::cout<<" enemies=";
            int threats=0;
            for(const auto &e:run.roomEnemies(i)) {
                std::cout<<monsterIdText(e.monster)<<',';
                const auto *definition=run.content->monster(e.monster);
                if(r.kind==RoomKind::Combat&&definition&&!definition->roomHazard){variety.insert(monsterIdText(e.monster));++threats;}
            }
            if(r.kind==RoomKind::Combat){largest=std::max(largest,threats);total+=threats;++combat;}
            std::cout<<'\n';
        }
        std::cout<<"CANDIDATE "<<seed<<" variety="<<variety.size()<<" max_room="<<largest<<" total="<<total<<" combats="<<combat<<" types=";
        for(const auto &id:variety)std::cout<<id<<',';
        std::cout<<'\n';
    }
}
void navigation(Game &game) {
    auto &run=*game.run;
    // Geometry-only audit: clear combat and unlock doors in this test fixture.
    // No such modifications are used by the public exhibition mode.
    for(int i=0;i<run.arena.roomCount();++i){run.jumpDebug(i);run.clearRoomDebug();}
    for(auto &p:run.arena.passages){p.locked=false;p.sealed={false,false};if(p.secret)p.discovered=true;}
    run.arena.rebuildWalls();
    int routes=0,walks=0;
    for(int i=0;i<run.arena.roomCount();++i) {
        run.jumpDebug(i);
        const auto &room=run.arena.rooms[size_t(i)];
        const auto origin=run.player.position;
        std::vector<Vector3> targets;
        for(int p:room.passages) {
            const auto &door=run.arena.passages[size_t(p)];
            const int side=door.rooms[0]==i?0:1;
            targets.push_back(door.secret?run.arena.doorPosition(p,side):run.arena.doorApproach(p,side));
        }
        if(room.kind==RoomKind::Power||room.kind==RoomKind::Boss)targets.push_back(run.rewardPosition(i));
        if(i==run.finalRoom())targets.push_back(run.arena.exit);
        if(room.kind==RoomKind::Shop)targets.push_back(room.objective);
        for(auto target:targets) {
            // Interaction positions may be solid (pedestal/shop body). Check a
            // reachable approach within the normal interaction distance.
            bool reachable=false;Vector3 goal{};
            for(float radius:{0.f,.8f,1.4f,2.f})for(int n=0;n<16&&!reachable;++n) {
                const float a=n*Pi/8;auto at=add(target,{radius*std::cos(a),0,radius*std::sin(a)});at.y=origin.y;
                if((room.kind==RoomKind::Power||room.kind==RoomKind::Boss)&&planarDistance(target,run.rewardPosition(i))<.1f&&
                   pedestalGeometry::intersects(at,at,target,.48f))continue;
                if(run.arena.blocked(at,.48f)||run.arena.roomAt(at)!=i)continue;
                const auto route=run.arena.path(origin,at,.48f);
                if(!route.empty()||planarDistance(origin,at)<.2f){reachable=true;goal=at;}
            }
            check(reachable,"reachable demo interaction/door: room "+std::to_string(i+1));++routes;
            run.jumpDebug(i);run.player.position=origin;run.player.velocity={};
            const bool rewardTarget=(room.kind==RoomKind::Power||room.kind==RoomKind::Boss)&&planarDistance(target,run.rewardPosition(i))<.1f;
            const bool exitTarget=i==run.finalRoom()&&planarDistance(target,run.arena.exit)<.1f;
            Input input;input.moveTarget=rewardTarget?target:goal;run.step(input);
            if(rewardTarget) {
                // A click on a pedestal deliberately selects a reachable edge,
                // not its solid centre or an arbitrary point on the far side.
                goal=run.moveDestination().value_or(run.player.position);
                check(planarDistance(goal,target)<2.6f,"pedestal route ends within collection range");
            }
            for(int step=0;step<3600&&(planarDistance(run.player.position,goal)>.3f||
                (rewardTarget&&!run.rooms[size_t(i)].rewardTaken))&&!(exitTarget&&run.floorExitRequested);++step)run.step({});
            check(planarDistance(run.player.position,goal)<=.3f||(exitTarget&&run.floorExitRequested),"actual movement reaches demo approach: room "+std::to_string(i+1)+" distance="+std::to_string(planarDistance(run.player.position,goal)));++walks;
            if(rewardTarget)check(run.rooms[size_t(i)].rewardTaken,"actual approach collects the ordinary reward: room "+std::to_string(i+1));
        }
    }
    std::cout<<"PASS geometry approaches="<<routes<<" actual_walks="<<walks<<" rooms="<<run.arena.roomCount()<<'\n';
}
}
int main(int argc,char **argv) {
    const auto directory=std::filesystem::temp_directory_path()/("roughshod-gds-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Roughshod exhibition checks");
        check(IsWindowReady(),"graphics display available");SetExitKey(KEY_NULL);SetTargetFPS(0);
        if(argc>1&&std::string(argv[1])=="--catalog") {
            catalog(directory,argc>2?std::stoull(argv[2]):2,argc>3?std::stoull(argv[3]):2);CloseWindow();std::filesystem::remove_all(directory);return 0;
        }
        Game game(directory/"campaign.save");configure(game);
        check(!game.balancePreset.sourceSacrificeRooms&&!game.run->sacrificeTuning.enabled,"sacrifice generation and payment disabled");
        for(const auto &room:game.run->arena.rooms)check(!room.sacrifice,"no sacrifice rooms");
        for(const auto &item:game.run->content->items())if(item.id.package=="isaac") {
            const auto renamed=exhibitionText(item.name);
            check(renamed!=item.name,"public item renamed: "+item.name);
            check(exhibitionText(renamed)==renamed,"public names remain stable when wrapped");
            const auto description=exhibitionText(item.description);
            check(exhibitionText(description)==description,"description replacement is stable");
            for(const auto &forbidden:{"Pooter","Charger","Tears","tear per","source Tears"})
                check(description.find(forbidden)==std::string::npos,"public description: "+description);
        }
        check(exhibitionText("C / YUM HEART 4/4")=="C / RESTORATIVE FLASK 4/4","HUD all-caps active name");
        check(exhibitionText("TEMPERANCE")=="BLOOD CONTRACT","card renamed");
        check(exhibitionText("CANCEROUS SCREWDRIVER")=="CANCEROUS SCREWDRIVER","whole-word names only");
        check(game.run->arena.rooms.front().kind==RoomKind::Empty&&game.run->roomClear&&game.run->roomThreats()==0&&game.run->enemies.empty(),"starting room is safe and empty");
        check(game.run->stats.rooms==1,"safe entrance has ordinary clear accounting");
        for(int i=1;i<game.run->arena.roomCount();++i) {
            const auto &room=game.run->arena.rooms[size_t(i)];
            if(!room.secret&&!room.superSecret)check(room.kind!=RoomKind::Empty,"only the entrance is a quiet ordinary room");
        }
        // Rasterize the actual warning function in both helper states. This
        // catches the old line even when no enemy name or selection ring exists.
        const auto beforeWarnings=snapshot(game);
        for(int type:{14,249}) {
            std::optional<Enemy> bee;
            for(int i=0;i<game.run->arena.roomCount();++i)for(const auto &e:game.run->roomEnemies(i))
                if(e.monster==monsterId(type))bee=e;
            check(bee.has_value(),"selected demo contains both shooting bee variants");
            bee->state=EnemyState::Windup;bee->target=add(bee->position,{6,0,0});
            const Camera3D camera{add(bee->position,{10,20,10}),bee->position,{0,1,0},32,CAMERA_ORTHOGRAPHIC};
            for(bool helpers:{false,true}) {
                BeginDrawing();ClearBackground(BLACK);BeginMode3D(camera);
                drawMonsterWarning(*bee,*game.run,helpers);
                EndMode3D();rlDrawRenderBatchActive();
                Image shot=LoadImageFromScreen();Color *pixels=LoadImageColors(shot);
                int drawn=0;for(int n=0;n<shot.width*shot.height;++n)if(pixels[n].r||pixels[n].g||pixels[n].b)++drawn;
                UnloadImageColors(pixels);
                if(argc>1) {
                    std::filesystem::create_directories(argv[1]);
                    const auto name="bee-"+std::to_string(type)+(helpers?"-helpers-on.png":"-helpers-off.png");
                    check(ExportImage(shot,(std::filesystem::path(argv[1])/name).string().c_str()),"bee helper capture");
                }
                UnloadImage(shot);EndDrawing();
                check(helpers?drawn>20:drawn==0,"bee aiming guide respects visual helpers");
                std::cout<<"PASS bee="<<type<<" helpers="<<helpers<<" warning_pixels="<<drawn<<'\n';
            }
        }
        check(snapshot(game)==beforeWarnings,"bee warning rendering never mutates combat");
        Renderer renderer;
        auto frame=[&](float dt=Tick){game.update(dt);BeginDrawing();auto action=renderer.draw(game);EndDrawing();game.perform(action);};
        auto key=[&](int k){event(2,k);frame();event(1,k);frame();};
        auto click=[&](int x,int y){event(7,x,y);frame();event(6,MOUSE_BUTTON_LEFT);frame();event(5,MOUSE_BUTTON_LEFT);frame();};
        auto capture=[&](const char *name) {
            if(argc<2)return;
            std::filesystem::create_directories(argv[1]);
            BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();check(ExportImage(image,(std::filesystem::path(argv[1])/name).string().c_str()),"capture exported");UnloadImage(image);EndDrawing();
        };
        const auto original=snapshot(game);
        const auto camera=game.camera;
        check(game.cameraZoomPercent()==165&&game.visualSettings.vegetation==250&&!game.visualSettings.visualHelpers,"accepted presentation baseline");
        auto preset=BalancePreset::load(sourceAssetDirectory()/"gds/preset.json",defaultMechanics()->fingerprint());
        preset.sourceSacrificeRooms=false;preset.sacrifice.enabled=false;
        check(game.balancePreset.revision()==preset.revision()&&game.run->roomSizeScale==preset.roomSizeScale&&game.run->routeLengthScale==preset.routeLengthScale,"complete preset includes staged map and boss choices");
        check(!game.debug&&!game.run->godMode&&game.run->player.hp==6,"normal health and no cheats");
        frame();capture("01-title.png");
        key(KEY_W);key(KEY_UP);check(snapshot(game)==original,"title freezes simulation");
        click(200,510);check(game.controlsOpen,"mouse controls button");capture("02-controls.png");
        key(KEY_ESCAPE);check(!game.controlsOpen&&game.exhibition->title,"controls returns to title");
        click(200,445);check(!game.exhibition->title&&!game.paused,"mouse Play starts same run");
        const auto start=game.run->player.position;
        event(2,KEY_W);for(int i=0;i<12;++i)frame();event(1,KEY_W);frame();
        check(planarDistance(start,game.run->player.position)>.1f,"actual WASD moves");
        const auto shots=game.run->stats.shots;
        event(7,800,400);event(6,MOUSE_BUTTON_RIGHT);for(int i=0;i<80;++i)frame();event(5,MOUSE_BUTTON_RIGHT);frame();
        check(game.run->stats.shots>shots,"actual right mouse shoots");
        capture("03-play.png");
        const int charges=game.run->dynamite;
        const auto offset=sub(game.camera.position,game.camera.target);
        event(2,KEY_Q);for(int i=0;i<12;++i)frame();event(1,KEY_Q);frame();
        check(game.run->dynamite==charges-1,"held Q places exactly one dynamite charge in the demo");
        check(distance(offset,sub(game.camera.position,game.camera.target))<.001f,"Q placement does not rotate the demo camera");
        check(std::count_if(game.run->hazards.begin(),game.run->hazards.end(),[](const auto &h){return h.alive&&h.kind==HazardKind::PlayerDynamite;})==1,"Q creates a real lit dynamite charge");
        key(KEY_B);check(game.run->dynamite==charges-1,"old B binding is inactive in the demo");
        capture("09-q-dynamite.png");
        for(int k:{KEY_F1,KEY_F2,KEY_F4,KEY_F7,KEY_GRAVE})key(k);
        check(!game.debug&&!game.run->godMode&&!game.editorRequested&&!game.balanceOpen,"developer shortcuts disabled");
        const auto protectedState=snapshot(game);
        for(Action a:{Action::OpenBalance,Action::Reset,Action::EditTown,Action::HealthUp,Action::DamageUp,Action::ApplyMapChanges,Action::Hub,Action::Retreat,Action::ToggleVisualHelpers})game.perform(a);
        check(snapshot(game)==protectedState&&!game.balanceOpen&&game.screen==Screen::Expedition,"hidden actions cannot bypass exhibition boundary");
        key(KEY_ESCAPE);check(game.paused,"Escape pauses");capture("04-pause.png");
        const auto pauseState=snapshot(game);key(KEY_W);check(snapshot(game)==pauseState,"pause freezes simulation");
        click(200,615);check(game.exhibition->confirmRestart,"new visitor requires confirmation");capture("05-reset.png");
        key(KEY_ESCAPE);check(!game.exhibition->confirmRestart&&game.paused,"cancel keeps current attempt");
        key(KEY_ESCAPE);check(!game.paused,"Escape resumes");
        game.run->dead=true;game.run->player.hp=0;frame();capture("06-defeat.png");
        key(KEY_ENTER);check(game.run&&!game.run->dead&&game.run->player.hp==6&&game.run->stats.shots==0,"death retry restores baseline");
        game.campaign.setFlag("gds-test-progress",true);game.visualSettings.vegetation=10;game.audioSettings.muted=true;
        game.perform(Action::ExhibitionTitle);
        check(snapshot(game)==original&&game.campaign.data().history.empty()&&!game.campaign.data().world.flags.contains("gds-test-progress"),"complete visitor reset restores exact fresh snapshot and campaign");
        check(game.visualSettings==game.exhibition->visuals&&game.audioSettings==game.exhibition->audio&&distance(game.camera.position,camera.position)<.001f,"reset restores visual/audio/camera settings");
        navigation(game);
        game.perform(Action::ExhibitionPlay);game.perform(Action::InspectBuild);capture("08-public-items.png");
        game.perform(Action::ExhibitionTitle);game.perform(Action::ExhibitionPlay);frame();
        auto &run=*game.run;run.jumpDebug(run.finalRoom());run.clearRoomDebug();
        check(run.bossKilled&&run.canUseFloorExit(),"boss fixture has a usable exit");
        run.floorExitRequested=true;frame();check(game.run&&game.run->floor==0&&!game.run->floorExitRequested,"cannot descend or skip boss reward");
        // Take the normal physical reward; fixture clearance is explicitly not
        // a combat balance test. Completion still uses the real exit request.
        run.player.position=pedestalGeometry::approach(run.rewardPosition(run.finalRoom()),{1,0,0},.85f);
        run.step({},Tick);
        check(run.rooms[size_t(run.finalRoom())].rewardTaken,"ordinary boss reward collected");
        run.floorExitRequested=true;frame();
        check(!game.run&&game.screen==Screen::Summary&&game.lastSummary.reason==EndReason::Victory&&game.lastSummary.floor==0,"victory completes first floor without descent");capture("07-complete.png");
        key(KEY_ENTER);check(game.run&&game.run->floor==0&&!game.run->bossKilled&&game.run->items.empty(),"win Play Again starts clean");
        event(2,KEY_LEFT_CONTROL);event(2,KEY_LEFT_SHIFT);key(KEY_F12);event(1,KEY_LEFT_SHIFT);event(1,KEY_LEFT_CONTROL);frame();
        check(game.exhibition->title&&snapshot(game)==original,"operator reset returns to clean title");
        for(int i=0;i<5;++i){game.perform(Action::ExhibitionRestart);game.perform(Action::ExhibitionTitle);check(snapshot(game)==original,"repeated reset deterministic");}
        Game ordinary(directory/"ordinary.save");check(ordinary.debug&&!ordinary.exhibition,"ordinary development mode retained");ordinary.perform(Action::OpenBalance);check(ordinary.balanceOpen,"ordinary tuning retained");ordinary.perform(Action::CloseBalance);
        ordinary.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");ordinary.rememberBalancePreset();ordinary.nextBalancePreset->sourceSacrificeRooms=false;ordinary.nextBalancePreset->sacrifice.enabled=false;ordinary.visualSettings=game.exhibition->visuals;ordinary.seedText=exhibitionSeed();ordinary.launch(true);
        std::set<EntityId> identities;
        int originalThreats=0,demoThreats=0,bosses=0,hazards=0;
        for(int i=0;i<ordinary.run->arena.roomCount();++i) {
            const auto &before=ordinary.run->roomEnemies(i),&after=game.run->roomEnemies(i);
            const auto ordinaryThreat=[&](const Enemy &e) {
                const auto *d=ordinary.run->content->monster(e.monster);
                return e.alive&&!e.friendly&&e.kind!=EnemyKind::Boss&&!e.componentOwner&&
                    !(d&&(d->roomHazard||ordinary.run->content->monsterBoss(e.monster)||ordinary.run->content->environmentActor(e.monster)));
            };
            const auto count=std::count_if(before.begin(),before.end(),ordinaryThreat);
            const auto doubled=std::count_if(after.begin(),after.end(),ordinaryThreat);
            const bool seededQuiet=ordinary.run->arena.rooms[size_t(i)].kind==RoomKind::Empty&&game.run->arena.rooms[size_t(i)].kind==RoomKind::Combat;
            const auto expected=(seededQuiet&&count==0?1:count)*exhibitionConfig().enemyCopies;
            check(doubled==expected,"exact enemy count in room "+std::to_string(i+1));
            std::cout<<"ROOM "<<i+1<<" ordinary="<<doubled<<" kind="<<int(game.run->arena.rooms[size_t(i)].kind)<<'\n';
            originalThreats+=int(count);demoThreats+=int(doubled);
            for(const auto &e:before) {
                const auto found=std::find_if(after.begin(),after.end(),[&](const auto &other){return other.id==e.id;});
                check(found!=after.end()&&found->monster==e.monster&&found->hp==e.hp&&distance(found->position,e.position)<.001f,"original body unchanged");
                if(e.kind==EnemyKind::Boss)++bosses;
                if(e.environment)++hazards;
            }
            for(const auto &e:after) {
                check(identities.insert(e.id).second,"unique actor identity across rooms");
                if(std::none_of(before.begin(),before.end(),[&](const auto &old){return old.id==e.id;})) {
                    check(!game.run->arena.blocked(e.position,e.radius),"new body clear of terrain");
                    for(const auto &other:after)if(other.id!=e.id)check(planarDistance(e.position,other.position)>=e.radius+other.radius,"new body does not overlap another actor");
                }
            }
        }
        std::cout<<"PASS enemies "<<originalThreats<<" -> "<<demoThreats<<", bosses="<<bosses<<", environment actors="<<hazards<<'\n';
        check(ordinary.run->player.attributes.speed==game.run->player.attributes.speed&&ordinary.run->player.attributes.tearsPerSecond==game.run->player.attributes.tearsPerSecond&&ordinary.run->player.attributes.shotSpeed==game.run->player.attributes.shotSpeed&&ordinary.run->player.attributes.rangeTiles==game.run->player.attributes.rangeTiles&&ordinary.run->player.shotDamage==game.run->player.shotDamage,"player balance unchanged");
        ordinary.run->multiplyInitialRoomEnemies(exhibitionConfig().enemyCopies);
        ordinary.run->announce("Explore the canyon. Find an upgrade. Defeat the boss.",8);
        check(snapshot(ordinary)==original,"demo equals ordinary game plus only the documented sacrifice, population and welcome overrides");
        const auto ordinaryOffset=sub(ordinary.camera.position,ordinary.camera.target);
        const int ordinaryCharges=ordinary.run->dynamite;
        event(2,KEY_Q);ordinary.update(Tick);event(1,KEY_Q);ordinary.update(Tick);
        check(ordinary.run->dynamite==ordinaryCharges&&distance(ordinaryOffset,sub(ordinary.camera.position,ordinary.camera.target))>.01f,"ordinary Q still rotates without placing dynamite");
        event(2,KEY_B);ordinary.update(Tick);event(1,KEY_B);ordinary.update(Tick);
        check(ordinary.run->dynamite==ordinaryCharges-1,"ordinary B still places dynamite");
        std::cout<<"PASS demo Q placement/held-key/camera and ordinary Q/B controls\n";
        // A visitor walking away must leave a fresh, frozen run behind the movie.
        BeginDrawing();EndDrawing(); // Drain the ordinary B-release event.
        game.perform(Action::ExhibitionTitle);frame();
        check(game.exhibition->attractAfter==60,"default attract delay is 60 seconds");
        game.exhibition->idleSeconds=59.9f;
        event(2,KEY_W);frame(.25f);event(1,KEY_W);frame();
        check(!game.exhibition->attract&&game.exhibition->idleSeconds==0,"held visitor input prevents idle takeover");
        game.perform(Action::ExhibitionPlay);frame();
        game.run->player.hp=2;game.paused=true;game.audioSettings.muted=true;
        game.exhibition->idleSeconds=59.9f;frame(.25f);
        check(game.exhibition->attract&&game.exhibition->title&&snapshot(game)==original,"idle paused attempt resets exactly before trailer");
        check(game.audioSettings.muted&&renderer.attractVideoPlaying(),"trailer preserves operator mute and starts real video");
        for(int i=0;i<5;++i)frame();
        check(snapshot(game)==original,"simulation freezes during trailer");capture("10-attract.png");
        click(200,445); // Wake directly over PLAY: releasing the same click must not start a run.
        check(!game.exhibition->attract&&game.exhibition->title&&!renderer.attractVideoPlaying(),"wake click stops movie and cannot leak into PLAY");
        frame();key(KEY_ENTER);frame();
        check(!game.exhibition->title&&game.run->dynamite==3&&game.run->stats.shots==0,"fresh explicit Play works after wake release");
        game.exhibition->idleSeconds=59.9f;frame(.25f);
        check(game.exhibition->attract,"abandoned live attempt also enters trailer");
        key(KEY_Q);frame();check(game.exhibition->title&&game.run->dynamite==3,"wake Q cannot place dynamite");
        game.exhibition->attractAfter=0;game.exhibition->idleSeconds=3600;frame(.25f);
        check(!game.exhibition->attract,"operator can disable attract timeout");
        std::cout<<"PASS attract idle/active-input/fresh-reset/freeze/mute/click-and-Q wake/disable\n";
        // The manual menu option must preserve an existing attempt, including
        // its injury/inventory. Activation and wake gestures are both consumed.
        game.perform(Action::ExhibitionTitle);frame();
        for(int i=0;i<4;++i)key(KEY_DOWN);
        check(game.keyboardFocus()==Action::ExhibitionTrailer,"title keyboard navigation reaches Play Trailer");
        event(2,KEY_ENTER);frame();for(int i=0;i<5;++i)frame();
        check(game.exhibition->attract&&renderer.attractVideoPlaying(),"held activation Enter does not dismiss manual trailer");
        event(1,KEY_ENTER);frame();frame();key(KEY_SPACE);frame();
        check(game.exhibition->title&&!game.exhibition->attract,"manual title trailer returns safely to title");
        click(200,715);frame();check(game.exhibition->attract,"title Play Trailer mouse button");
        key(KEY_ESCAPE);frame();
        click(200,445);frame();game.run->player.hp=2;key(KEY_ESCAPE);
        const auto manualPaused=snapshot(game);check(game.paused,"manual review begins paused");
        click(200,685);frame();check(game.exhibition->attract,"pause Play Trailer mouse button");
        for(int i=0;i<5;++i)frame();
        key(KEY_Q);frame();
        check(game.paused&&!game.exhibition->title&&!game.exhibition->attract&&snapshot(game)==manualPaused,"manual trailer returns to same paused run; wake Q cannot spend a bomb");
        capture("11-manual-return.png");
        std::cout<<"PASS title/pause Play Trailer, keyboard activation, held-key guard and exact paused-run return\n";
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
        const int windowedWidth=GetScreenWidth(),windowedHeight=GetScreenHeight();
        const auto beforeFullscreen=snapshot(game);
        for(int repeat=0;repeat<2;++repeat) {
            // The desktop may place a restored window on another monitor.
            const int monitor=GetCurrentMonitor();
            const int desktopWidth=GetMonitorWidth(monitor),desktopHeight=GetMonitorHeight(monitor);
            game.perform(Action::ExhibitionFullscreen);
            for(int i=0;i<4;++i)frame();
            std::cout<<"FULLSCREEN repeat="<<repeat<<" monitor="<<monitor<<" expected="<<desktopWidth<<'x'<<desktopHeight
                     <<" actual="<<GetScreenWidth()<<'x'<<GetScreenHeight()<<'\n';
            check(IsWindowFullscreen()&&!IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE),"Linux requests real fullscreen, not an undecorated window");
            check(GetScreenWidth()==desktopWidth&&GetScreenHeight()==desktopHeight,"fullscreen uses current monitor resolution");
            check(snapshot(game)==beforeFullscreen&&game.paused,"fullscreen preserves paused attempt");
            game.perform(Action::ExhibitionFullscreen);
            for(int i=0;i<4;++i)frame();
            check(!IsWindowFullscreen()&&GetScreenWidth()==windowedWidth&&GetScreenHeight()==windowedHeight,"leaving fullscreen restores windowed dimensions");
        }
        std::cout<<"PASS Linux fullscreen/native resolution/window restoration and paused state\n";
#endif
        renderer.unload();CloseWindow();std::filesystem::remove_all(directory);
        std::cout<<"PASS actual Game/Renderer visitor flow, input, guards, exact reset, reward/exit and normal-mode regression\n";
        return 0;
    } catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<"\nEvidence state: "<<directory<<'\n';CloseWindow();return 1;}
}
