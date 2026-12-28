#pragma once
#include "core/Game.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "render/Renderer.hpp"
#include "world/CanyonAppearance.hpp"
#include "canyon_cliff_checks.hpp"

namespace junction {
inline void hubExpedition(const std::filesystem::path &directory,const std::filesystem::path &captures) {
    using namespace dw;
    if(!captures.empty())std::filesystem::create_directories(captures);
    auto renderer=std::make_unique<Renderer>();
    auto game=std::make_unique<Game>(directory/"town.save");
    auto draw=[&](std::string name) {
        game->updateCamera(10);
        BeginDrawing();
        renderer->draw(*game);
        if(!captures.empty())CanyonCliffCapture::frame(captures/(name+".png"));
        else EndDrawing();
        require(game->error.empty(),name+" "+game->error);
    };
    auto key=[&](int code) {
        for(int state:{2,1}) {
            PlayAutomationEvent({0,unsigned(state),{code,0,0,0}});
            game->update(Tick);
            BeginDrawing();EndDrawing();
        }
    };
    auto click=[&](Rectangle button) {
        PlayAutomationEvent({0,7,{int(button.x+button.width*.5f),int(button.y+button.height*.5f),0,0}});
        for(unsigned state:{6u,5u}) {
            PlayAutomationEvent({0,state,{MOUSE_BUTTON_LEFT,0,0,0}});
            game->update(0);
            BeginDrawing();EndDrawing();
        }
    };
    auto controls=[&] {
        return CanyonMap::controls(game->run->arena,GetScreenWidth(),GetScreenHeight(),game->mineMapActive());
    };
    auto selectPin=[&](int room) {
        for(const auto &pin:CanyonMap::pins(game->run->arena,GetScreenWidth(),GetScreenHeight(),game->mineMapActive()))
            if(pin.room==room)click({pin.center.x,pin.center.y,0,0});
        require(game->canyonMap.selected==room,"select atlas destination");
    };
    auto launch=[&] {
        game->seedText="715";
        game->perform(Action::Launch);
        require(game->run && game->hubCanyon() && game->run->arena.isCanyonFloor() &&
                game->camera.projection==CAMERA_ORTHOGRAPHIC && !game->shortDevelopment() &&
                !game->exhibition->title && !game->exhibition->attractAfter &&
                game->campaign.data().pending && !game->campaign.data().liveExpedition.empty(),
                "hub starts persistent canyon "+game->error);
    };
    auto reopen=[&] {
        const auto save=game->campaign.path();
        const auto hub=game->activeHub;
        game->perform(Action::Quit);
        const auto bytes=game->campaign.data().liveExpedition;
        game=std::make_unique<Game>(save);
        require(game->hubCanyon() && game->paused && game->activeHub==hub &&
                game->camera.projection==CAMERA_ORTHOGRAPHIC && game->run &&
                encodeExpedition(*game->run,game->balancePreset,game->balanceDraft,game->nextBalancePreset,
                                 hub,game->canyonDust.checkpoint,true)==bytes,"exact hub checkpoint and camera");
        game->perform(Action::Resume);
        game->update(Tick);
    };
    auto home=[&](HubKind hub) {
        require(!game->run && !game->exhibition && game->screen==Screen::Summary &&
                !game->campaign.data().pending && game->campaign.data().liveExpedition.empty(),"campaign resolved");
        game->perform(Action::Hub);
        require(game->screen==Screen::Hub && game->activeHub==hub && !game->canyonMap.open &&
                game->camera.projection==CAMERA_PERSPECTIVE && game->camera.fovy==45,"return to original hub");
    };
    game->perform(Action::Missions);
    for(int i=0;i<2400 && !game->missionMenu;++i)game->update(.1f);
    require(game->missionMenu,"walk to Black Creek board");
    game->seedText="715";
    draw("board");
    launch();
    const auto &landscape=game->run->arena.canyon->basin()->landscape;
    require(landscape.plateaus.enabled && landscape.plateaus.bridges && landscape.roomRelief==0 &&
            game->visualSettings.creekStyles.openVistas,"hub enables plateau, bridge and vista generation");
    const auto gds=BalancePreset::load(sourceAssetDirectory()/"gds/preset.json",defaultMechanics()->fingerprint());
    const auto &player=game->run->player;
    require(player.attributes.speed==gds.playerSpeed && player.attributes.tearsPerSecond==gds.tearsPerSecond &&
            player.attributes.shotSpeed==gds.shotSpeed && player.attributes.rangeTiles==gds.rangeTiles &&
            player.attributes.luck==gds.playerLuck && player.attributes.damage==gds.playerDamage &&
            player.shotDamage==gds.playerDamage*CombatHealthUnitsPerSource && player.hp==6,
            "fresh hub canyon starts with the GDS player and weapon settings");
    const BalancePreset campaignDefaults{};
    require(game->run->routeLengthScale==campaignDefaults.routeLengthScale &&
            game->exhibition->population()==1 && game->balancePreset.seededBosses==campaignDefaults.seededBosses &&
            game->balancePreset.sourceSacrificeRooms==campaignDefaults.sourceSacrificeRooms,
            "hub retains campaign routes, population and room rules");
    draw("hub");
    game->update(Tick);
    key(KEY_M);require(game->canyonMap.open,"atlas opens");draw("map");
    click(controls().reveal());
    key(KEY_T);
    require(!game->mapToolsEnabled() && game->canyonMap.open && !game->canyonMap.reveal &&
            game->run->room==0,"normal campaign has no developer map actions");
    key(KEY_M);require(!game->canyonMap.open,"atlas closes");
    game->update(Tick);
    const int bombs=game->run->dynamite;
    key(KEY_Q);require(game->run->dynamite==bombs-1,"Q places dynamite");
    game->perform(Action::Pause);draw("pause");
    game->perform(Action::Retreat);home(HubKind::BlackCreek);
    require(game->campaign.data().history.size()==1,"retreat recorded once");
    std::cout<<"PASS Black Creek board, atlas, Q, pause and return"<<std::endl;

    game=std::make_unique<Game>(directory/"atlas.save");
    game->developerMap=true;
    launch();
    game->update(Tick);
    key(KEY_M);
    {
        auto &run=*game->run;
        const auto snapshot=[&] {
            return encodeExpedition(run,game->balancePreset,game->balanceDraft,game->nextBalancePreset,
                                    game->activeHub,game->canyonDust.checkpoint,true);
        };
        const auto before=snapshot();
        click(controls().reveal());
        require(game->mapToolsEnabled() && !game->shortDevelopment() && game->canyonMap.reveal,
                "campaign opts into only atlas tools");
        for(int i=0;i<run.arena.roomCount();++i)
            require(game->canyonMap.visible(run,i)!=run.arena.rooms[i].secret,"preview only public rooms");
        selectPin(CanyonCrossing::West);
        draw("dev-reveal");
        click(controls().ride(true));
        key(KEY_ENTER);
        require(game->canyonMap.open && before==snapshot(),"preview cannot discover rooms or enable walking");
        click(controls().reveal());
        require(game->canyonMap.selected==0 && !game->canTeleportOnMap(),"fog drops the concealed destination");
        click(controls().reveal());
        selectPin(CanyonCrossing::West);
        run.player.hp-=1;
        run.player.fireCooldown=.35f;
        const auto hp=run.player.hp;
        const auto kills=run.stats.kills;
        const auto count=run.stats.rooms;
        const auto keys=run.keys;
        click(controls().teleport());
        const auto &site=run.arena.rooms[CanyonCrossing::West];
        require(!game->canyonMap.open && run.room==CanyonCrossing::West && !run.roomClear &&
                run.arena.roomAt(run.player.position)==run.room && !run.arena.blocked(run.player.position,.48f) &&
                run.player.position.y>2.85f && std::abs(site.center.y-run.player.position.y)<.01f &&
                distance(game->camera.target,run.player.position)<.01f,"teleport to the raised encounter and snap camera");
        require(run.player.hp==hp && run.player.fireCooldown==.35f && run.stats.kills==kills &&
                run.stats.rooms==count && run.keys==keys && !run.moveDestination() &&
                !run.godMode && game->campaign.data().liveExpedition==snapshot(),"teleport preserves health and progression");
        draw("dev-landing");
        key(KEY_M);
        require(!game->canyonMap.reveal,"reveal is temporary");
        selectPin(0);
        key(KEY_T);
        require(!game->canyonMap.open && run.room==0 && run.player.position.y<1.1f &&
                !run.rooms[CanyonCrossing::West].cleared && !run.roomEnemies(CanyonCrossing::West).empty(),
                "T returns to ground without resolving the fight");
    }
    reopen();
    require(!game->mapToolsEnabled() && !game->canyonMap.reveal,"saved campaign never grants developer access");
    key(KEY_M);
    selectPin(CanyonCrossing::West);
    key(KEY_T);
    require(game->canyonMap.open && game->run->room==0,"ordinary reload rejects teleport to a known pin");
    std::cout<<"PASS temporary map reveal, developer button and T, height, live encounter and ordinary reload"<<std::endl;

    game=std::make_unique<Game>(directory/"frontier.save",HubKind::Frontier);
    game->missionMenu=true;
    game->perform(Action::ToggleCanyonRiver);
    game->setDefaultZoom(177);
    game->setPlayerSpeed(.85f);
    launch();
    require(game->run->player.attributes.speed==.85f,"selected speed takes precedence over GDS");
    require(std::abs(game->cameraZoomPercent()-177)<.01f && !game->visualSettings.canyonRiver,"board options");
    reopen();
    require(game->run->player.attributes.speed==.85f,"resumed expedition retains selected speed");
    for(size_t attempt=1;attempt<=2;++attempt) {
        game->run->dead=true;
        game->perform(Action::RetryExpedition);
        const auto &data=game->campaign.data();
        require(game->run && game->hubCanyon() && game->run->expedition.seed==715 &&
                data.history.size()==attempt && data.pending &&
                !decodeExpedition(data.liveExpedition,*data.pending).canyonRiver,
                "retry preserves campaign history, board seed and river setting");
    }
    game->run->dead=true;
    game->perform(Action::Hub);
    require(game->screen==Screen::Hub && !game->exhibition && game->activeHub==HubKind::Frontier &&
            game->campaign.data().history.size()==3,"death returns to Frontier");
    game->perform(Action::ThemeMine);
    game->perform(Action::Launch);
    require(game->run && game->run->arena.theme==MissionTheme::Mine && !game->exhibition,"explicit mine preserved");
    std::cout<<"PASS Frontier save, retry, return and Western Mine"<<std::endl;

    // Skip conversations and fights only. Exercise the real record, letter,
    // evidence, checkpoint, descent and campaign-resolution code.
    game=std::make_unique<Game>(directory/"fort.save",HubKind::Redstone);
    auto advanceTo=[&](ArrivalStage stage) {
        while(game->arrivalStage()<stage)ArrivalQuest::advance(game->campaign,game->arrivalStage());
        require(game->arrivalStage()==stage,"quest stage");
    };
    auto exitFloor=[&] {
        auto &run=*game->run;
        run.jumpDebug(run.finalRoom());run.clearRoomDebug();
        run.player.position=run.arena.exit;
        require(run.canUseFloorExit(),"story exit unlocked");
        run.interact();
        require(run.finished||run.floorExitRequested,"story exit interaction");
        game->advanceRun(0,{});
    };
    advanceTo(ArrivalStage::Trail);
    launch();
    require(game->run->surveyTutorial && game->run->arena.roomCount()==5,"five-site introductory trail");
    reopen();
    auto &survey=*game->run;
    survey.jumpDebug(survey.finalRoom());survey.clearRoomDebug();
    require(!survey.canUseFloorExit(),"survey case required");
    survey.player.position=survey.surveyPosition();
    draw("records");
    key(KEY_E);
    require(survey.surveyRecovered && game->letterVisible(),"case opens letter");
    draw("letter");
    key(KEY_ESCAPE);
    require(!game->letterVisible(),"close letter");
    exitFloor();home(HubKind::Redstone);
    require(game->arrivalStage()==ArrivalStage::Report,"survey progress saved");
    std::cout<<"PASS Fort Mercy survey, letter and return"<<std::endl;
    advanceTo(ArrivalStage::RourkeTrail);
    launch();reopen();
    const int floors=game->run->expedition.floorCount;
    for(int floor=0;floor<floors;++floor) {
        auto &run=*game->run;
        require(run.testimony() && run.floor==floor && run.arena.isCanyonFloor(),"testimony floor");
        if(run.expedition.storyAt(floor)!=StoryRoom::None) {
            const int site=run.storyRoomIndex();
            require(site>=0 && !run.arena.rooms[site].secret && !run.storySeen(),"public evidence site");
            run.jumpDebug(site);run.clearRoomDebug();
            const auto &room=run.arena.rooms[site];
            require(!run.arena.blocked(room.objective,.48f) &&
                    !run.arena.path(room.entry,room.objective,.48f).empty(),"evidence is reachable");
            run.player.position=room.objective;
            game->update(Tick);
            key(KEY_E);
            require(run.storySeen() && game->journalVisible(),"examine evidence");
            key(KEY_ESCAPE);
            require(!game->journalVisible(),"close journal");
        }
        exitFloor();
        if(floor==0)reopen();
    }
    home(HubKind::Redstone);
    require(game->arrivalStage()==ArrivalStage::EleanorResponse && game->lastSummary.evidence.size()==4,
            "all four observations reach the campaign");
    std::cout<<"PASS Fort Mercy testimony, "<<floors<<" canyon floors, four evidence sites and return"<<std::endl;
    renderer->unload();
}
} // namespace junction
