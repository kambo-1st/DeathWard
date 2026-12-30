#include "world/CanyonAppearance.hpp"
#include "world/CanyonRoute.hpp"
#include "world/PedestalGeometry.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "core/Game.hpp"
#include "combat/CanyonCampfire.hpp"
#include "combat/Navigation.hpp"
#include "core/ExhibitionConfig.hpp"
#include "platform/WindowMode.hpp"
#include "core/ExpeditionHud.hpp"
#include "world/ShopCartGeometry.hpp"
#include "render/AnimalModels.hpp"
#include "render/PlayerModel.hpp"
#include "render/TownScene.hpp"
#include <charconv>
#include <chrono>
#include <fstream>
#include <sstream>

namespace dw {
namespace {
// The headless player uses the same camera, HUD rectangles and cursor math
// as the 1280 x 800 input tests. No display or window has to exist.
int viewWidth() { return IsWindowReady()?GetScreenWidth():1280; }
int viewHeight() { return IsWindowReady()?GetScreenHeight():800; }
constexpr Vector3 CameraOffset{23, 30, 23};
constexpr float MinCameraZoom = 100.f/BalancePreset::MaxZoom, MaxCameraZoom = 100.f/BalancePreset::MinZoom;
constexpr float MinCameraPitch = 25 * DEG2RAD, MaxCameraPitch = 75 * DEG2RAD;
struct PointerTarget {
    EntityId enemy = 0;
    std::optional<Vector3> objective;
    std::optional<std::pair<int, int>> door;
};
PointerTarget pickTarget(const Simulation &run, Ray ray, const std::optional<RayCollision> &scenery) {
    PointerTarget result;
    float nearest = std::numeric_limits<float>::infinity();
    if (scenery) {
        if (scenery->hit)
            nearest = scenery->distance;
    } else if (run.arena.canyon) {
        const auto hit = run.arena.canyon->trace(ray.position, add(ray.position, mul(ray.direction, 1000)));
        if (hit.hit)
            nearest = hit.t * 1000;
    }
    // Scenery and gates limit interaction targets. Without a renderer, use the
    // collision geometry for those targets instead.
    const auto storyWalls=std::count_if(run.arena.storyProps.begin(),run.arena.storyProps.end(),
        [](const auto &prop){return prop.bounds.max.y>.45f;});
    const size_t firstWall = scenery ? run.arena.boundaryWalls.size() + run.arena.obstacles.size() + storyWalls + std::count_if(run.arena.floorProps.begin(),run.arena.floorProps.end(),
        [](const auto &p){return p.bounds.max.y>.45f;}) : 0;
    for (size_t i = firstWall; i < run.arena.walls.size(); ++i) {
        const auto &wall = run.arena.walls[i];
        const auto hit = GetRayCollisionBox(ray, {wall.min, wall.max});
        if (hit.hit)
            nearest = std::min(nearest, hit.distance);
    }
    auto hits = [&](Vector3 p, float radius, float height, float base=0) {
        const auto hit =
            GetRayCollisionBox(ray, {{p.x - radius, base, p.z - radius}, {p.x + radius, base+height, p.z + radius}});
        if (!hit.hit || hit.distance >= nearest)
            return false;
        nearest = hit.distance;
        return true;
    };
    auto objective = [&](Vector3 p, float radius, float height) {
        if (hits(p, radius, height))
            result.objective = p;
    };
    if (run.surveyTutorial && run.room==run.finalRoom() && run.roomClear)
        objective(run.surveyPosition(),1.1f,1.4f);
    const auto &site=run.arena.rooms[size_t(run.room)];
    if(site.story!=StoryRoom::None && run.roomClear &&
       hits(site.objective,1.2f,site.story==StoryRoom::SignalMast?3.5f:1.6f,site.story==StoryRoom::SplitRock||site.story>=StoryRoom::SignalCamp?site.objective.y-.85f:0.f))
        result.objective=site.objective;
    if (run.canUseFloorExit())
        objective(run.arena.exit, 2.0f, 3.2f);
    if (run.rewardAvailable(run.room))
        objective(run.rewardPosition(run.room), 1.2f, 2.4f);
    for (const auto &key : run.arena.keys)
        if (!key.collected && run.rooms[size_t(key.room)].cleared)
            objective(key.position, 1.0f, 2.0f);
    const float objectiveDistance = nearest;
    // Passage hit areas are intentionally generous. They must not steal a
    // visible evidence case, key, pedestal or exit lantern at their edge.
    // Open ramps and the underpass share screen space. Use the actual clicked
    // surface there instead of snapping to a large passage interaction box.
    if (!result.objective && !run.arena.isCanyonCrossing())
        for (size_t i = 0; i < run.arena.passages.size(); ++i) {
            const auto &door=run.arena.passages[i];
            if(door.secret?(!door.discovered||!door.portalReady):!run.roomClear)continue;
            for (int side = 0; side < 2; ++side)
                if(door.rooms[size_t(side)]==run.room&&hits(door.secret?run.arena.doorPosition(int(i),side):run.arena.doorApproach(int(i),side),door.secret?2.f:2.5f,3.2f)) {
                    result.objective.reset();result.door=std::pair{int(i),side};
                }
        }
    // Visible pickups and the shopkeeper take priority over passage click areas.
    // Keep opaque scenery and actual interaction objects in front of them solid.
    nearest = objectiveDistance;
    if(run.arena.shopRoom>=0) {
        const auto &shop=run.arena.rooms[size_t(run.arena.shopRoom)];
        const auto box=shopCartGeometry::bounds(shop.center);
        const auto hit=GetRayCollisionBox(ray,{box.min,box.max});
        // The shared cart surface also participates in scenery picking. Admit
        // that same surface, while retaining occlusion by anything in front.
        if(hit.hit&&hit.distance<=nearest+.001f) {
            nearest=hit.distance;result.objective=shop.center;result.door.reset();
        }
    }
    for (const auto &coin : run.moneyPickups)
        if (hits(coin.position, .65f, 1.1f,run.arena.isCanyonCrossing()?coin.position.y-.85f:0.f)) {
            result.objective = coin.position;
            result.door.reset();
        }
    for(const auto &bomb:run.suppliedBombs)
        if(bomb.state==SuppliedBombState::Pickup&&hits(bomb.charge.position,.45f,.7f)) {
            result.objective=add(bomb.charge.position,{0,.67f,0});result.door.reset();
        }
    // Aim at enemy bodies (including their occlusion outlines) through scenery.
    // Only the camera ray ignores cover; the fired projectile still collides.
    nearest = std::numeric_limits<float>::infinity();
    for (const auto &enemy : run.enemies) {
        if (enemy.alive && !enemy.friendly && !groundCampfire(enemy) && !(enemy.adultLeech&&enemy.adultLeech->intangible) && !(enemy.environment&&enemy.environment->spent) && enemy.state != EnemyState::Buried &&
            hits(enemy.position, enemy.radius, enemy.kind == EnemyKind::Boss ? 3.4f : 2.5f,enemy.position.y-.85f)) {
            result.enemy = enemy.id;
            result.objective.reset();
            result.door.reset();
        }
    }
    return result;
}

struct PointerSample {
    PointerTarget pointed;
    Vector3 ground;
    bool overControls,exitMarkerHovered;
};
// Human and virtual WASD / mouse samples take this same route through picking.
PointerSample resolveControls(Game &game,const PlayerControls &keys,const Game::SceneryPicker &pickScenery,Input &input) {
    const auto &camera=game.camera;
    const auto &run=game.run;
    input.movement=keys.movement(camera);
    const bool overControls = game.pointerOverControls(keys.cursor);
    input.aim = run->player.aim;
    Ray ray = GetScreenToWorldRayEx(keys.cursor,camera,viewWidth(),viewHeight());
    const auto scenery = !overControls && pickScenery ? pickScenery(*run, camera, ray) : std::nullopt;
    Vector3 ground = input.aim;
    if (!overControls && std::abs(ray.direction.y) > 0.0001f) {
        float t = -ray.position.y / ray.direction.y;
        ground = t > 0 ? add(ray.position, mul(ray.direction, t)) : run->player.aim;
        // Aim through all foreground geometry. Keep the scenery hit below
        // for movement/interaction so a wall click still approaches its edge.
        input.aim = ground;
        if (t > 0 && scenery) {
            if (scenery->hit && scenery->distance < t) {
                ground = scenery->point;
                ground.y = 0;
            }
        } else if (t > 0 && run->arena.canyon) {
            const auto hit = run->arena.canyon->trace(ray.position, ground);
            if (hit.hit) {
                ground = add(ray.position, mul(ray.direction, t * hit.t));
                ground.y = 0;
            }
        }
    }
    if (!overControls && run->arena.isCanyonCrossing() && ray.direction.y<-.001f) {
        const auto position=run->player.position;
        input.aim=add(ray.position,mul(ray.direction,(position.y-.85f-ray.position.y)/ray.direction.y));
        ground.y=.85f;
        // Free aim stays level over a void or an unrelated road. On the
        // active upper terrain, retain the height of the clicked step.
        input.aim.y=position.y;
        const auto &crossing=*run->arena.canyon->basin()->crossing;
        if (const auto point=crossing.pick(ray,position)) {
            ground=*point;
            if(!run->roomClear && crossing.onCombatSurface(run->room,*point)) input.aim=*point;
        }
    }
    auto pointed = overControls ? PointerTarget{} : pickTarget(*run, ray, scenery);
    bool exitMarkerHovered=false;
    if(const auto marker=game.floorExitMarker()) {
        const Vector2 mouse{float(int(keys.cursor.x))*1280.f/viewWidth(),float(int(keys.cursor.y))*800.f/viewHeight()};
        exitMarkerHovered=CheckCollisionPointRec(mouse,expeditionHud::exit(*marker));
        if(exitMarkerHovered) {
            pointed={};
            if(run->canUseFloorExit())pointed.objective=run->arena.exit;
        }
    }
    game.hoveredEnemy = pointed.enemy;
    if (const auto *enemy = run->findEnemy(pointed.enemy))
        input.aim = enemy->position;
    input.placeDynamite=keys.place;
    input.fire=keys.rightMouse && !overControls && !keys.place;
    input.dodge=keys.space;
    return {pointed,ground,overControls,exitMarkerHovered};
}
} // namespace

Game::Game(const std::filesystem::path &save, HubKind initialHub) : campaign(save), activeHub(initialHub) {
    if(signalJourney() && campaign.data().pending && !rourkeReleased())
        throw std::runtime_error("Signal expedition has no recorded release. Save preserved.");
    if(signalJourney() && activeHub!=HubKind::Redstone &&
       (activeHub!=HubKind::BlackCreek || arrivalStage()!=ArrivalStage::None || campaign.data().pending))
        throw std::runtime_error("Open The Signal from its story slot. Save preserved.");
    if (campaign.data().liveExpedition.empty() && campaign.recover()) {
        lastSummary = campaign.data().history.back();
        screen = Screen::Summary;
    }
    camera.position = CameraOffset;
    camera.target = {0, 0, 0};
    camera.up = {0, 1, 0};
    camera.fovy = 45;
    camera.projection = CAMERA_PERSPECTIVE;
    cameraYaw_ = std::atan2(CameraOffset.z, CameraOffset.x);
    cameraPitch_ = std::atan2(CameraOffset.y, std::hypot(CameraOffset.x, CameraOffset.z));
    if (!town.load(hubDirectory() / "town.nav"))
        error = town.error;
    else
        reloadTownObjects();
    snapCamera();
    newSeed();
    initializeBalance();
    if(!campaign.data().liveExpedition.empty()) {
        auto restored=decodeExpedition(campaign.data().liveExpedition,*campaign.data().pending);
        if(restored.hub!=activeHub&&!selectHub(restored.hub))throw std::runtime_error(error);
        if(!balanceRestoreError_.empty()){balanceRestoreError_.clear();error.clear();}
        balancePreset=std::move(restored.applied);balanceDraft=std::move(restored.draft);
        nextBalancePreset=std::move(restored.next);run=std::move(restored.run);
        retrySetup_=RetrySetup{run->expedition.seed,run->arena.theme,restored.canyonRiver,
                              run->surveyTutorial,run->expedition.account,run->expedition.pacing,restored.fromHub};
        seedText=std::to_string(run->expedition.seed);expeditionPacing=run->expedition.pacing;
        screen=Screen::Expedition;paused=true;lastLiveCheckpoint_=run->stats.duration;
        if(run->arena.isCanyonFloor()) {
            if(restored.fromHub)beginCanyonMode(true);
            else enableCanyonExpedition(false);
            canyonDust.restore(restored.dust);
        }
        useDefaultZoom();resetPointerInput();snapCamera();
        balanceNotice="Expedition restored. Pending map edits still require Apply map changes.";
    }
}
std::filesystem::path Game::hubDirectory() const {
    return TownScene::assetDirectory(activeHub);
}
void Game::enableExhibition(bool development,int frameCap,bool canyonJunction,bool canyonCrossing,bool canyonFloor) {
    canyonCrossing|=canyonFloor;
    canyonJunction|=canyonCrossing;
    if(canyonJunction&&!development)throw std::invalid_argument("The canyon junction requires short development");
    if(development&&(frameCap<0||frameCap>1000))throw std::invalid_argument("FPS cap must be 0 (uncapped) or 1-1000");
    exhibition=Exhibition{nextBalancePreset.value_or(balancePreset),visualSettings,audioSettings,seedText,exhibitionConfig().enemyCopies};
    exhibition->development=development;
    exhibition->canyonJunction=canyonJunction;
    exhibition->canyonCrossing=canyonCrossing;
    exhibition->canyonFloor=canyonFloor;
    if(development){exhibition->viewDefaults=currentOverrideView();exhibition->viewDefaults.frameCap=frameCap;}
    exhibition->attractAfter=development?0:exhibitionAttractDelay();
    exhibition->preset.sourceSacrificeRooms=false;
    exhibition->preset.sacrifice.enabled=false;
    restartExhibition(!canyonJunction);
    if(development)setDevelopmentFrameCap(frameCap);
}
// Campaign and standalone runs share the camera, atlas, controls and HUD.
// Only a standalone run owns a development profile and its launch options.
void Game::beginCanyonMode(bool fromHub) {
    exhibition.emplace();
    auto &mode=*exhibition;
    if(fromHub)mode.returnView=Exhibition::HubView{cameraYaw_,cameraPitch_,cameraZoom_,cameraZoomTarget_};
    mode.canyonExpedition=mode.canyonFloor=mode.canyonCrossing=mode.canyonJunction=true;
    mode.title=false;
    mode.attractAfter=0;
    mode.visuals=visualSettings;
    mode.audio=audioSettings;
    mode.seed=seedText;
    if(IsWindowReady())mode.lastPointer=GetMousePosition();
    mode.preset=run?balancePreset:nextBalancePreset.value_or(balancePreset);
    camera.projection=CAMERA_ORTHOGRAPHIC;
    cameraYaw_=45*DEG2RAD;
    cameraPitch_=43*DEG2RAD;
    canyonMap={};
    canyonSceneTime=0;
}
void Game::enableCanyonExpedition(bool development,std::optional<int> frameCap,const OverrideProfile *start,std::optional<bool> river) {
    if(hubCanyon() || (run&&!run->arena.isCanyonFloor()))throw std::runtime_error("This campaign already has a different expedition in progress.");
    if(frameCap&&(*frameCap<0||*frameCap>1000))throw std::invalid_argument("Invalid expedition frame limit");
    if(run) {
        seedText=std::to_string(run->expedition.seed);
        expeditionPacing=run->expedition.pacing;
    }
    beginCanyonMode(false);
    auto &mode=*exhibition;
    mode.development=debug=development;
    mode.enemyCopies=exhibitionConfig().enemyCopies;
    mode.preset.sourceSacrificeRooms=false;
    mode.preset.sacrifice.enabled=false;
    mode.overrideBaseline=mode.preset;
    mode.overrideViewBaseline=currentOverrideView();
    if(!run)balancePreset=balanceDraft=mode.preset;
    auto p=currentOverrides();
    if(run&&!run->developmentOverrideProfile.empty())
        p=prepareOverrides(OverrideProfile::parse(run->developmentOverrideProfile));
    else if(!run&&start)
        p=prepareOverrides(*start);
    if(run && (p.roomsOnFloor(run->expedition,run->floor)!=run->arena.roomCount() ||
               p.balance->json()!=balancePreset.json()))
        throw std::runtime_error("Canyon settings do not match the saved expedition");
    if(!run && river)p.canyonRiver=*river;
    if(frameCap)p.view->frameCap=*frameCap;
    mode.overrideBaseline=p.baseline;
    mode.overrideViewBaseline=p.viewBaseline;
    mode.overrides=p;
    mode.preset=*p.balance;
    mode.viewDefaults=*p.view;
    mode.frameCap=p.view->frameCap;
    applyOverrideView(*p.view);
    themeChoice=ThemeChoice::Canyon;
    if(!run) {
        nextBalancePreset=mode.preset;
        launch(true);
    }
    if(!run)throw std::runtime_error("Could not start the canyon expedition. "+error);
    snapCamera();
}
void Game::setDevelopmentFrameCap(int cap) {
    if(!shortDevelopment())return;
    if(cap<0||cap>1000)throw std::invalid_argument("FPS cap must be 0 (uncapped) or 1-1000");
    exhibition->frameCap=cap;exhibition->viewDefaults.frameCap=cap;
    if(IsWindowReady())SetTargetFPS(cap);
}
void Game::restartExhibition(bool title) {
    if(!exhibition||canyonExpedition())return;
    const auto settings=*exhibition;
    const auto context=audioContext+1;
    const auto status=audioStatus;
    // The CLI gives this mode a newly-created session directory. Reconstruct
    // the whole Game so donations, history, input, camera and UI cannot leak
    // from one visitor to the next. Never use ordinary campaign retry here.
    campaign.reset();
    Game fresh(campaign.path());
    fresh.exhibition=settings;
    fresh.overridesEditor=overridesEditor;
    ++fresh.exhibition->overrideEpoch;
    fresh.exhibition->title=title;
    fresh.exhibition->confirmRestart=false;
    fresh.exhibition->inputReady=false;
    fresh.exhibition->idleSeconds=0;
    fresh.exhibition->attract=false;
    fresh.exhibition->wakeInputBlocked=false;
    fresh.exhibition->lastPointer=GetMousePosition();
    fresh.seedText=settings.seed;
    fresh.nextBalancePreset=settings.preset;
    fresh.visualSettings=settings.visuals;
    if(settings.development)fresh.applyOverrideView(settings.viewDefaults);
    fresh.audioSettings=settings.audio;
    fresh.audioStatus=status;
    fresh.audioContext=context;
    fresh.debug=settings.development;
    fresh.themeChoice=ThemeChoice::Canyon;
    fresh.expeditionPacing=ExpeditionPacing::Compact;
    if (settings.canyonJunction) {
        fresh.camera.projection=CAMERA_ORTHOGRAPHIC;
        fresh.cameraYaw_=45*DEG2RAD;
        fresh.cameraPitch_=43*DEG2RAD;
    }
    fresh.launch(true);
    if(!fresh.run)throw std::runtime_error("Could not start the exhibition: "+fresh.error);
    fresh.run->multiplyInitialRoomEnemies(settings.population());
    if(!fresh.exhibition->overrideBaseline)fresh.exhibition->overrideBaseline=fresh.balancePreset;
    if(settings.development&&!fresh.exhibition->overrideViewBaseline)fresh.exhibition->overrideViewBaseline=fresh.currentOverrideView();
    if(settings.overrides) {
        auto active=*settings.overrides;active.balance=fresh.balancePreset;
        if(active.view)active.view->frameCap=settings.frameCap;
        fresh.applyOverrides(active,fresh.overrideEditRevision());
    }
    if(settings.canyonFloor)fresh.run->announce("Explore the canyon. Find the shop and upgrade, then defeat the boss.",7);
    else if(settings.canyonCrossing)fresh.run->announce("Follow the road under the bridge. Turn left at the fork to climb.",7);
    else if(settings.canyonJunction)fresh.run->announce("Follow the pass to the second clearing, then return.",5);
    else fresh.run->announce("Explore the canyon. Find an upgrade. Defeat the boss.",8);
    *this=std::move(fresh);
}
MusicScene Game::musicScene() const {
    if (screen == Screen::Expedition && run) {
        if (run->dead)
            return MusicScene::Defeat;
        if (!run->roomClear && run->roomThreats() > 0)
            return run->arena.rooms[size_t(run->room)].kind == RoomKind::Boss || run->boss() ? MusicScene::Boss : MusicScene::Combat;
        return run->arena.theme == MissionTheme::Canyon ? MusicScene::Canyon : MusicScene::Mine;
    }
    if (screen == Screen::Summary) {
        if (lastSummary.reason == EndReason::Victory)
            return MusicScene::Victory;
        if (lastSummary.reason == EndReason::Death)
            return MusicScene::Defeat;
    }
    return activeHub == HubKind::Redstone ? MusicScene::Canyon :
           activeHub == HubKind::BlackCreek ? MusicScene::Town : MusicScene::Frontier;
}
bool Game::reloadTownObjects() {
    TownDocument document;
    if (!document.load(hubDirectory() / "town.scene", error))
        return false;
    townObjects.reset(document);
    town.setMovingSolids(townObjects.solids());
    characters.reset(document, town);
    const bool loaded = document.ownsAnimals ? animals.reset(document.animals, town) :
        animals.load(activeHub == HubKind::BlackCreek ? AnimalModels::assetDirectory() / "town.animals"
                                                      : std::filesystem::path{}, town);
    configureArrival(document);
    if (!loaded)
        error = animals.error();
    return loaded;
}
bool Game::selectHub(HubKind hub) {
    if (screen != Screen::Hub || run || editorRequested || (signalJourney() && hub!=HubKind::Redstone))
        return false;
    HubWorld candidate;
    if (!candidate.load(TownScene::assetDirectory(hub) / "town.nav")) {
        error = candidate.error;
        return false;
    }
    TownDocument document;
    if (!document.load(TownScene::assetDirectory(hub) / "town.scene", error))
        return false;
    townObjects.reset(document);
    town = std::move(candidate);
    town.setMovingSolids(townObjects.solids());
    characters.reset(document, town);
    ++audioContext;
    audioCues.clear();
    activeHub = hub;
    configureArrival(document);
    if (document.ownsAnimals) animals.reset(document.animals, town);
    else animals.load(activeHub == HubKind::BlackCreek ? AnimalModels::assetDirectory() / "town.animals"
                                                      : std::filesystem::path{}, town);
    paused = missionMenu = walkingToMission = false;
    error = animals.error();
    resetPointerInput();
    snapCamera();
    return true;
}
bool Game::taleUnlocked(int book,int hero) const {
    if(!signalJourney() || book<0 || book>2 || hero<0 || hero>2)return false;
    const auto &flags=campaign.data().world.flags;
    if(flags.contains("report.departed"))return true;
    return book==hero && ((book==0 && flags.contains("signal.returned")) ||
                          (book==1 && flags.contains("drain.returned")));
}

bool Game::canBrowseTales() const {
    return screen==Screen::Hub && !run && !exhibition && !campaign.data().pending &&
           !paused && !controlsOpen && !questDialogueOpen() && !walkingToQuest_ &&
           !journalVisible() && !letterVisible() && !sleeping() && taleUnlocked(0,0) &&
           (arrivalStage()!=ArrivalStage::Departed || departureSeconds>=6.f);
}

void Game::taleAction(Action action) {
    if(!canBrowseTales())return;
    if(!tales.open) {
        if(action!=Action::TallTales)return;
        town.stop();
        resetPointerInput();
        tales.open=true;
        tales.wins={};
        auto path=campaign.path();path+=".tales";
        std::ifstream records(path);
        for(std::string line;std::getline(records,line);) {
            std::istringstream row(line);
            int edition,book,hero,reason,floors;
            uint64_t seed;
            double seconds,damage;
            if(row>>edition>>book>>hero>>seed>>reason>>floors>>seconds>>damage &&
               edition>=0 && edition<2 && book>=0 && book<3 && hero>=0 && hero<3 &&
               reason==int(EndReason::Victory))++tales.wins[edition][3*book+hero];
        }
        if(!tales.seed.empty())return;
        action=Action::TaleSeed;
    }
    const int book=int(action)-int(Action::TaleSignal);
    const int hero=int(action)-int(Action::TaleRourke);
    if(action==Action::TaleClose || action==Action::TallTales) {
        tales.open=false;
        resetPointerInput();
    } else if(book>=0 && book<3 && taleUnlocked(book,book)) {
        tales.book=book;
        if(!taleUnlocked(book,tales.hero))tales.hero=book;
    } else if(taleUnlocked(tales.book,hero)) {
        tales.hero=hero;
    } else if(action==Action::TaleEdition) {
        tales.priceOfLead=!tales.priceOfLead;
    } else if(action==Action::TaleSeed) {
        static Random draws(uint64_t(std::chrono::steady_clock::now().time_since_epoch().count()));
        tales.seed=std::to_string(draws.next()%1000000000);
    } else if(action==Action::TalePlay && taleUnlocked(tales.book,tales.hero)) {
        tales.storySeed=seedText;
        tales.storyStorm=sandstorm;
        seedText=tales.seed;
        sandstorm=tales.book==0;
        tales.active=true;
        tales.result.clear();
        try {launch();}
        catch(const std::exception &e) {tales.result=e.what();}
        if(!run) {
            seedText=tales.storySeed;
            sandstorm=tales.storyStorm;
            tales.active=false;
            return;
        }
        tales.open=false;
        journalIndex=0;
        proposedOil=OilOrder::Pending;
    }
}

// One result per line beside this slot. A partial final line cannot damage
// the campaign or any earlier score. The collection stamps are derived wins.
void Game::recordTale(EndReason reason) {
    const auto &stats=run->stats;
    const bool won=reason==EndReason::Victory;
    tales.result=std::string(won?"CLEARED":reason==EndReason::Death?"FELL":"RETIRED")+
        "   /   "+signalTitle(tales.account())+"   /   "+tales.name()+"   /   "+
        std::to_string(int(stats.duration))+"s   /   "+std::to_string(stats.kills)+" kills";
    auto path=campaign.path();path+=".tales";
    std::ofstream out(path,std::ios::app);
    out<<int(tales.priceOfLead)<<' '<<tales.book<<' '<<tales.hero<<' '<<run->expedition.seed
       <<' '<<int(reason)<<' '<<run->floor+1<<' '<<stats.duration<<' '<<stats.damageTaken<<'\n';
    out.close();
    if(!out)tales.result+="   /   SCORE NOT SAVED";
    else if(won)++tales.wins[tales.priceOfLead][3*tales.book+tales.hero];
}

void Game::launch(bool freeMission) {
    // --expedition may be used on every invocation. An existing live run wins;
    // starting another run requires the explicit Retreat/death/retry workflow.
    if(run){seedText=std::to_string(run->expedition.seed);return;}

    const bool storyReview=reviewStoryModel>=0&&reviewStoryModel<5;
    if(tales.active)expeditionPacing=ExpeditionPacing::Compact;
    else if(signalJourney()) {
        const auto gate=questMarker();
        if(!ArrivalQuest::testimonyReady(campaign.data().world) || !gate || !nearQuest(*gate) || !questDialogueOpen() ||
           conversationStage_!=arrivalStage() || freeMission || storyReview || exhibition)return;
        expeditionPacing=ExpeditionPacing::Compact;
    }
    if(!tales.active&&!storyReview&&!freeMission&&arrivalActive()&&!ArrivalQuest::ready(campaign.data().world)) {
        requestQuestAction();return;
    }
    uint64_t seed = 0;
    auto result = std::from_chars(seedText.data(), seedText.data() + seedText.size(), seed);
    if (result.ec != std::errc{} || result.ptr != seedText.data() + seedText.size()) {
        error = "Enter a whole-number seed (up to 20 digits).";
        return;
    }
    const bool search=storyReview?reviewStoryModel==0:!freeMission&&arrivalActive()&&ArrivalQuest::tutorialReady(campaign.data().world);
    const bool account=tales.active || (storyReview?reviewStoryModel>0:!freeMission&&arrivalActive()&&ArrivalQuest::testimonyReady(campaign.data().world));
    const auto witness=tales.active?tales.account():!account?WitnessAccount::None:
                       signalJourney()?campaign.data().world.signalLead():WitnessAccount::Rourke;
    int firstFloor=0;
    if(storyReview&&account){
        const ExpeditionPlan plan(seed,false,WitnessAccount::Rourke,expeditionPacing);
        for(int i=0;i<plan.floorCount;++i)if(int(plan.storyAt(i))==reviewStoryModel){firstFloor=i;break;}
    }
    const auto theme = search||account?MissionTheme::Canyon:resolveTheme(themeChoice, seed);
    // The story and mission board keep their own seeds, campaign flags, river
    // switch and pacing. Fixed reviews and the Western Mine use their own maps.
    const bool fromHub=!freeMission && !storyReview && !exhibition && theme==MissionTheme::Canyon;
    const int hubRooms=fromHub?ExpeditionPlan(seed,search,witness,expeditionPacing).roomsOnFloor(0):0;
    // The booth preset controls legacy boundary rivers. Generated floors
    // use their own exported choice, also when restarting a visitor run.
    if(exhibition && exhibition->canyonFloor)
        visualSettings.canyonRiver=!exhibition->overrides || exhibition->overrides->canyonRiver;
    auto preset=nextBalancePreset.value_or(BalancePreset{1,defaultMechanics()->fingerprint()});
    if(fromHub && !nextBalancePreset) {
        // Share the GDS player and weapon baseline with canyon development.
        // Campaign pacing, routes, encounters and rewards remain independent.
        const auto defaults=BalancePreset::load(sourceAssetDirectory()/"gds/preset.json",preset.mechanicsFingerprint);
        preset.playerSpeed=defaults.playerSpeed;
        preset.tearsPerSecond=defaults.tearsPerSecond;
        preset.shotSpeed=defaults.shotSpeed;
        preset.rangeTiles=defaults.rangeTiles;
        preset.playerDamage=defaults.playerDamage;
        preset.playerLuck=defaults.playerLuck;
        preset.defaultZoomPercent=defaults.defaultZoomPercent;
        preset.roomSizeScale=defaults.roomSizeScale;
        preset.roomMinHalfTiles=defaults.roomMinHalfTiles;
        preset.roomMaxHalfTiles=defaults.roomMaxHalfTiles;
    }
    const int canyonRooms=exhibition && exhibition->canyonFloor ?
        (exhibition->overrides ? exhibition->overrides->canyonRooms : OverrideProfile::DefaultCanyonRooms) : hubRooms;
    // The book owns the site schedule. The rider only supplies a kit and model.
    WorldState printing;
    if(tales.active) {
        printing.flags.insert("journey.signal");
        if(tales.book>=1)printing.flags.insert("drain.started");
        if(tales.book==2)printing.flags.insert("wheel.started");
        if(tales.priceOfLead)preset.shopBombPrice=10;
    }
    auto candidate = std::make_unique<Simulation>(seed,tales.active?1:campaign.data().nextRunId,
        tales.active?printing:campaign.data().world,
        theme,visualSettings.canyonRiver,search,witness,firstFloor,
        expeditionPacing,defaultMechanics(),preset.roomSizeScale,preset.roomMinHalfTiles,preset.roomMaxHalfTiles,
        preset.routeLengthScale,preset.sourceCombatRoom,preset.roomHeartLayouts,preset.coinClearRewards,
        preset.sourceRoomLocks,preset.sourceTreasureUpgrade,preset.sourceShopHeart,preset.sourceShopKey,
        preset.sourceShopVariation,preset.shopCollectiblePool,preset.treasureCollectiblePool,preset.monstro,
        preset.duke,preset.seededBosses,preset.bossRewardItem,preset.roomProps,preset.sourceSecretRooms,
        preset.sourceSuperSecretRooms,preset.sourceSacrificeRooms,preset.sourceFloorContents,
        exhibition && exhibition->canyonJunction,exhibition && exhibition->canyonCrossing,canyonRooms,
        exhibition && exhibition->overrides ? exhibition->overrides->elevatedRoomPercent : 100,
        exhibition && exhibition->overrides ? exhibition->overrides->landscape : CanyonLandscape{});
    if(canyonExpedition()) {
        candidate->multiplyInitialRoomEnemies(exhibition->population());
        candidate->setExtraDynamiteChance(exhibition->overrides->extraDynamiteChance);
        canyonMap={};
        exhibition->inputReady=false;
    }
    startExpedition(std::move(candidate),std::move(preset));
    if(search&&arrivalStage()==ArrivalStage::Trail)ArrivalQuest::advance(campaign,ArrivalStage::Trail);
    if(account&&arrivalStage()==ArrivalStage::RourkeTrail)ArrivalQuest::advance(campaign,ArrivalStage::RourkeTrail);
    if(search)run->announce("THE LOST SURVEY / Recover Bell's records from the near camp.",6);
}
void Game::checkpoint() {
    if(tales.active) {
        if(run)run->checkpointNeeded=false;
        return;
    }
    // A terminal Signal run is settled in one write. Never strip its live snapshot first.
    if(run && signalJourney() && (run->dead||run->finished))return;
    if(run && run->arena.isCanyonJunction() && !canyonExpedition()) {run->checkpointNeeded=false;return;}
    if(run&&(run->checkpointNeeded||run->stats.duration-lastLiveCheckpoint_>=10)) {
        const bool needed=run->checkpointNeeded;run->checkpointNeeded=false;
        try {
            if(canyonExpedition()&&!hubCanyon())run->developmentOverrideProfile=currentOverrides().json();
            auto live=run->dead||run->finished?std::string{}:encodeExpedition(*run,balancePreset,balanceDraft,nextBalancePreset,activeHub,canyonDust.checkpoint,hubCanyon());
            // Signal verifies the raw mechanics fingerprint against the simulation.
            // Its balance revision is already in the archived preset.
            campaign.checkpoint(signalJourney()?run->summary():configuredSummary(),std::move(live));
            lastLiveCheckpoint_=run->stats.duration;
        } catch(...) {run->checkpointNeeded=needed;throw;}
    }
}
void Game::finish(EndReason reason) {
    if (!run)
        return;
    pilot.stop("Run ended");
    if(signalJourney()&&reason==EndReason::Victory&&(!hubCanyon()||reviewStoryModel>=0||!run->finished))
        throw std::runtime_error("The Signal requires the normal canyon exit.");
    if(tales.active)recordTale(reason);
    else lastSummary = campaign.resolve(configuredSummary(), reason);
    if(signalJourney())error.clear();
    if(tales.active || !retainTrialState)run.reset();
    if(hubCanyon()) {
        const auto view=*exhibition->returnView;
        camera.projection=CAMERA_PERSPECTIVE;
        camera.fovy=45;
        cameraYaw_=view.yaw;cameraPitch_=view.pitch;
        cameraZoom_=view.zoom;cameraZoomTarget_=view.targetZoom;
        exhibition.reset();
        canyonMap={};
        canyonDust={};
    }
    buildOpen=balanceOpen=balancePathEditing=false;
    ++audioContext;
    audioCues.clear();
    if(tales.active) {
        tales.active=false;
        tales.open=true;
        seedText=tales.storySeed;
        sandstorm=tales.storyStorm;
        retrySetup_.reset();
        screen=Screen::Hub;
        paused=journalOpen=controlsOpen=false;
        accumulator=0;
        resetPointerInput();
        snapCamera();
        return;
    }
    town.reset();
    if(rourkeReleased())stageSignal();
    newSeed();
    screen = Screen::Summary;
    paused = false;
    accumulator = 0;
    resetPointerInput();
}
void Game::resetPointerInput() {
    placeDynamiteQueued_ = activeQueued_ = trinketQueued_ = pillUseQueued_ = pillDropQueued_ = false;
    cameraDragging_ = false;
    leftCommand_ = LeftCommand::None;
    attackTarget_ = hoveredEnemy = 0;
    dodgeQueued_ = interactQueued_ = standStillQueued_ = false;
    dodgeAimQueued_.reset();
    moveQueued_.reset();
    doorQueued_.reset();
    fireQueued_.reset();
    mouseMoveCooldown_ = 0;
}
void Game::close() {
    pilot.stop("Closed");
    if(tales.active && run && !run->dead && !run->finished)finish(EndReason::Interrupted);
    if(run) {
        if(run->dead||run->finished)finish(run->dead?EndReason::Death:EndReason::Victory);
        else {run->checkpointNeeded=true;checkpoint();}
    }
    quit = true;
}
void Game::perform(Action action) {
    try {
        if(action>=Action::TallTales && action<=Action::TaleClose) {
            taleAction(action);
            return;
        }
        if(tales.open && action!=Action::Quit)return;
        if(signalJourney()&&run&&run->finished&&!run->dead) {
            // A failed atomic exit is still on the same live run. Retry the
            // settlement before accepting any other transition, including retreat.
            if(action==Action::Resume||action==Action::Quit) {
                finish(EndReason::Victory);
                if(action==Action::Quit)quit=true;
            }
            return;
        }
        if(action==Action::DraftReport || action==Action::AmendReport || action==Action::SignReport) {
            if(!atDocument() || screen!=Screen::Hub || paused)return;
            if(action!=Action::SignReport) {
                reportChoice=action;
                keyboardFocus_=Action::SignReport;
            } else if(reportChoice==Action::DraftReport || reportChoice==Action::AmendReport) {
                campaign.signReport(reportChoice==Action::AmendReport);
                questDialogue_.clear();
                reportChoice=Action::None;
                stageSignal(true);
                resetPointerInput();
            }
            error.clear();
            return;
        }
        if(signalJourney() && questDialogueOpen() && action!=Action::QuestNext && action!=Action::QuestCancel &&
           action!=Action::QuestAction && action!=Action::Quit)return;
        if(signalJourney() && (action==Action::Reset || action==Action::EditTown || action==Action::TravelHub ||
           action==Action::TravelRedstone || action==Action::TravelFrontier))return;
        if(exhibition) {
            if(canyonExpedition()) {
                if(action==Action::ExhibitionTitle||action==Action::ExhibitionNewVisitor||
                   action==Action::ExhibitionCancel||action==Action::ExhibitionTrailer)return;
                if(action==Action::ExhibitionRestart||action==Action::RetryExpedition) {
                    if(run&&!run->dead)return;
                    if(hubCanyon()){retryExpedition();return;}
                    if(run)finish(EndReason::Death);
                    seedText=exhibition->seed;
                    nextBalancePreset=exhibition->preset;
                    launch(true);
                    return;
                }
                if(hubCanyon()&&action==Action::Hub&&run&&run->dead) {
                    finish(EndReason::Death);
                    perform(Action::Hub);
                    return;
                }
            }
            if(exhibition->wakeInputBlocked&&action!=Action::Quit)return;
            if(exhibition->attract&&action!=Action::Quit&&action!=Action::ExhibitionTitle&&action!=Action::ExhibitionTrailer)return;
            // Public booth controls are an explicit allow-list. Hiding a tuning
            // button must not leave the same action reachable by a shortcut.
            switch(action) {
            case Action::None: case Action::Quit: case Action::Pause: case Action::Resume:
            case Action::Controls: case Action::CloseControls: case Action::InspectBuild: case Action::CloseBuild:
            case Action::Dodge: case Action::Interact: case Action::Dynamite:
            case Action::UseActiveItem: case Action::UsePill: case Action::DropPill: case Action::DropTrinket:
            case Action::Reward0: case Action::Reward1: case Action::CloseShop:
            case Action::BuyShop0: case Action::BuyShop1: case Action::BuyShop2: case Action::BuyShop3:
            case Action::AudioMute: break;
            case Action::Retreat:
            case Action::SaveOil: case Action::SpendOil: case Action::ConfirmOil:
            case Action::ReadJournal: case Action::CloseJournal: case Action::JournalPrevious: case Action::JournalNext:
            case Action::ReadLetter: case Action::CloseLetter:
                if(!hubCanyon()&&!shortDevelopment())return;
                break;
            case Action::ExhibitionPlay:
                exhibition->title=false;exhibition->inputReady=false;paused=false;resetPointerInput();return;
            case Action::ExhibitionTrailer:
                if(exhibition->attract) {
                    exhibition->attract=false;
                } else {
                    if(!exhibition->title&&!paused&&!(run&&run->dead)&&screen!=Screen::Summary)return;
                    exhibition->attract=true;
                }
                exhibition->idleSeconds=0;exhibition->wakeInputBlocked=true;
                resetPointerInput();accumulator=0;++audioContext;return;
            case Action::ExhibitionNewVisitor:
                exhibition->confirmRestart=true;resetPointerInput();return;
            case Action::ExhibitionCancel:
                exhibition->confirmRestart=false;return;
            case Action::ExhibitionRestart: case Action::RetryExpedition:
                restartExhibition(false);return;
            case Action::ExhibitionTitle:
                restartExhibition(true);return;
            case Action::ExhibitionFullscreen:
                toggleDesktopFullscreen();return;
            default:if(!shortDevelopment())return;break;
            }
            if(action==Action::Resume||action==Action::CloseControls)exhibition->inputReady=false;
        }
        if(balanceOpen&&action!=Action::None&&action!=Action::Quit&&
           (action<Action::CloseBalance||action>Action::EditBalancePath)&&
           (action<Action::BalanceDamageHealthTab||action>Action::ResetYumHeart)&&
           (action<Action::BalanceTrinketTab||action>Action::ResetTrinkets)&&action!=Action::WhipDown&&action!=Action::WhipUp&&
           (action<Action::BalanceHaloTab||action>Action::ResetLatchKey)&&action!=Action::ToggleSecretRooms&&action!=Action::ToggleSuperSecretRooms&&(action<Action::BalanceBeggarTab||action>Action::ToggleSourceFloorContents))return;
        if(balanceOpen&&action!=Action::None)balancePathEditing=false;
        if(buildOpen&&action!=Action::CloseBuild&&action!=Action::Quit)return;
        if(controlsOpen && action!=Action::CloseControls && action!=Action::Quit)return;
        if(letterVisible()&&action!=Action::CloseLetter&&action!=Action::Quit)return;
        // An interrupted field page reopens beneath the canyon pause screen.
        if(action==Action::SaveOil || action==Action::SpendOil || action==Action::ConfirmOil) {
            if(!run || run->expedition.account!=WitnessAccount::Mercer || paused || !run->awaitingOilOrder())return;
            if(action!=Action::ConfirmOil) {
                proposedOil=action==Action::SaveOil?OilOrder::Saved:OilOrder::Armed;
                keyboardFocus_=Action::ConfirmOil;
                return;
            }
            if(proposedOil==OilOrder::Pending)return;
            run->orderOil(proposedOil==OilOrder::Armed);
            // Do not show a binding decision until the same snapshot holds the order and page.
            try {checkpoint();}
            catch(...) {
                run->evidence.pop_back();
                run->oilOrder=OilOrder::Pending;
                throw;
            }
            proposedOil=OilOrder::Pending;
            audioCues.push(AudioCueKind::Pickup);
            error.clear();
            return;
        }
        if(journalVisible()&&!(paused&&action==Action::Resume)&&action!=Action::CloseJournal&&
           action!=Action::JournalPrevious&&action!=Action::JournalNext&&action!=Action::Quit)return;
        switch (action) {
        case Action::DevelopmentFpsDown:case Action::DevelopmentFpsUp:case Action::DevelopmentFpsUncapped:
            if(shortDevelopment()) {
                constexpr int caps[]{30,60,90,120,144,165,240,360};
                const int current=exhibition->frameCap;
                int next=0;
                if(action==Action::DevelopmentFpsUp) {
                    for(int cap:caps)if(cap>current){next=cap;break;}
                } else if(action==Action::DevelopmentFpsDown) {
                    for(int cap:caps)if(current==0||cap<current)next=cap;
                }
                setDevelopmentFrameCap(next);
            }
            break;
        case Action::OpenOverridesEditor:
            openOverridesEditor();break;
        case Action::NextStoryModelReview:
            if(reviewStoryModel>=0)showStoryModelReview((reviewStoryModel+1)%8);
            break;
        case Action::OpenBalance:
            if(shortDevelopment()){openOverridesEditor();break;}
            if(!run||(!run->dead&&!run->finished)) {
                balanceOpen=true;balancePathEditing=false;resetPointerInput();accumulator=0;
            }
            break;
        case Action::CloseBalance:
            balanceOpen=balancePathEditing=false;accumulator=0;resetPointerInput();break;
        case Action::BalanceWorldTab:balanceRewardsOpen=balanceShootingOpen=balanceEnemiesOpen=balanceCombatOpen=false;break;
        case Action::BalanceShootingTab:balancePillsOpen=false;balanceTrinketOpen=false;balanceActiveOpen=balanceFamiliarOpen=balanceTreasureOpen=false;balanceShootingOpen=true;balanceEnemiesOpen=balanceRewardsOpen=balanceCombatOpen=false;break;
        case Action::BalanceEnemiesTab:balanceAttackFlyOpen=false;balanceFrowningOpen=false;balanceRoundWormOpen=balanceFullFlyOpen=false;balanceMonstroOpen=false;balanceEnemiesOpen=true;balanceShootingOpen=balanceRewardsOpen=balanceCombatOpen=false;balancePooterOpen=false;break;
        case Action::BalanceRewardsTab:balanceGoldenChestsOpen=false;balanceShopOpen=false;balanceRewardsOpen=true;balanceShootingOpen=balanceEnemiesOpen=balanceCombatOpen=false;break;
        case Action::BalanceLatchKeyTab:
            balanceRewardsOpen=balanceGoldenChestsOpen=balanceLatchKeyOpen=true;
            balanceSqueezyOpen=balanceHangerOpen=balanceChestPoolOpen=balancePropsOpen=balanceRoomHeartsOpen=balanceShopOpen=false;break;
        case Action::ToggleLatchKeyAvailable:case Action::LatchLuckDown:case Action::LatchLuckUp:case Action::LatchKeysDown:case Action::LatchKeysUp:case Action::LatchSoulDown:case Action::LatchSoulUp:case Action::ResetLatchKey:{
            auto p=balancePreset;auto &t=p.latchKey;
            if(action==Action::ToggleLatchKeyAvailable)t.available=!t.available;
            if(action==Action::LatchLuckDown)t.luckStrength=std::max(0.f,std::round(t.luckStrength*20-1)/20);
            if(action==Action::LatchLuckUp)t.luckStrength=std::min(2.f,std::round(t.luckStrength*20+1)/20);
            if(action==Action::LatchKeysDown)t.keys=std::max(0,t.keys-1);
            if(action==Action::LatchKeysUp)t.keys=std::min(4,t.keys+1);
            if(action==Action::LatchSoulDown)t.soulHalfHearts=std::max(0,t.soulHalfHearts-1);
            if(action==Action::LatchSoulUp)t.soulHalfHearts=std::min(4,t.soulHalfHearts+1);
            if(action==Action::ResetLatchKey)t=LatchKeyTuning{};
            applyBalance(std::move(p));balanceNotice="Availability: new chests. Luck: immediate. Keys and health: next Latch Key pickup.";break;
        }
        case Action::BalanceSqueezyTab:
            balanceLatchKeyOpen=false;
            balanceRewardsOpen=balanceGoldenChestsOpen=balanceSqueezyOpen=true;balanceHangerOpen=balanceChestPoolOpen=balancePropsOpen=balanceRoomHeartsOpen=balanceShopOpen=false;break;
        case Action::ToggleSqueezyAvailable:case Action::SqueezyDown:case Action::SqueezyUp:case Action::SqueezyHeartsDown:case Action::SqueezyHeartsUp:case Action::ResetSqueezy:{
            auto p=balancePreset;auto &t=p.squeezy;
            if(action==Action::ToggleSqueezyAvailable)t.available=!t.available;
            if(action==Action::SqueezyDown)t.tearsStrength=std::max(0.f,std::round(t.tearsStrength*20-1)/20);
            if(action==Action::SqueezyUp)t.tearsStrength=std::min(2.f,std::round(t.tearsStrength*20+1)/20);
            if(action==Action::SqueezyHeartsDown)t.soulHearts=std::max(0,t.soulHearts-1);
            if(action==Action::SqueezyHeartsUp)t.soulHearts=std::min(4,t.soulHearts+1);
            if(action==Action::ResetSqueezy)t=SqueezyTuning{};
            applyBalance(std::move(p));balanceNotice="Availability: new chests. Tears: new shots. Hearts: next Squeezy pickup.";break;
        }
        case Action::BalanceChestPoolTab:
            balanceRewardsOpen=balanceGoldenChestsOpen=balanceChestPoolOpen=true;balanceLatchKeyOpen=balanceSqueezyOpen=balanceHangerOpen=balancePropsOpen=balanceRoomHeartsOpen=balanceShopOpen=false;break;
        case Action::ToggleChestPoolHistory:{
            auto p=balancePreset;p.sourceChestPoolHistory=!p.sourceChestPoolHistory;applyBalance(std::move(p));
            balanceNotice="Applies to new chests. Existing opening rules and expedition history stay fixed.";break;
        }
        case Action::BalanceHangerTab:
            balanceLatchKeyOpen=balanceSqueezyOpen=balanceChestPoolOpen=false;balanceRewardsOpen=balanceGoldenChestsOpen=balanceHangerOpen=true;balancePropsOpen=balanceRoomHeartsOpen=balanceShopOpen=false;break;
        case Action::ToggleHangerAvailable:case Action::HangerDown:case Action::HangerUp:case Action::ResetHanger:{
            auto p=balancePreset;auto &t=p.wireCoatHanger;
            if(action==Action::ToggleHangerAvailable)t.available=!t.available;
            if(action==Action::HangerDown)t.tearsStrength=std::max(0.f,std::round(t.tearsStrength*20-1)/20);
            if(action==Action::HangerUp)t.tearsStrength=std::min(2.f,std::round(t.tearsStrength*20+1)/20);
            if(action==Action::ResetHanger)t=WireCoatHangerTuning{};
            applyBalance(std::move(p));balanceNotice="Availability: new chests. Strength: new attacks. Existing loot and firing wait stay fixed.";break;
        }
        case Action::ToggleWoodenChestLoot:{
            auto p=balancePreset;p.sourceWoodenChestLoot=!p.sourceWoodenChestLoot;applyBalance(std::move(p));
            balanceNotice="Wooden loot rules apply to new chests. Existing contents stay fixed.";break;
        }
        case Action::BalanceGoldenChestsTab:
            balanceLatchKeyOpen=balanceSqueezyOpen=balanceChestPoolOpen=balanceHangerOpen=false;balanceRewardsOpen=balanceGoldenChestsOpen=true;balancePropsOpen=balanceRoomHeartsOpen=balanceShopOpen=false;break;
        case Action::ToggleGoldenChests:case Action::GoldenChestCostDown:case Action::GoldenChestCostUp:case Action::ResetGoldenChests:{
            auto p=balancePreset;auto &t=p.goldenChests;
            if(action==Action::ToggleGoldenChests)t.enabled=!t.enabled;
            if(action==Action::GoldenChestCostDown)t.keyCost=std::max(0,t.keyCost-1);
            if(action==Action::GoldenChestCostUp)t.keyCost=std::min(5,t.keyCost+1);
            if(action==Action::ResetGoldenChests)t=GoldenChestTuning{};
            applyBalance(std::move(p));balanceNotice="Opening and key cost apply live; opened chests and resolved loot stay fixed.";break;
        }
        case Action::BalanceGrabBagTab:balanceBatteryOpen=balancePropsOpen=balanceKeeperOpen=balanceCoinDonationOpen=false;balanceRewardsOpen=balanceShopOpen=balanceGrabBagOpen=true;break;
        case Action::ToggleGrabBags:case Action::GrabBagPriceDown:case Action::GrabBagPriceUp:case Action::ResetGrabBags:case Action::BagBombFuseDown:case Action::BagBombFuseUp:case Action::BagBombMovementDown:case Action::BagBombMovementUp:case Action::ToggleBagGoldenKeys:{
            auto p=balancePreset;auto &t=p.grabBags;
            if(action==Action::ToggleGrabBags)t.enabled=!t.enabled;
            if(action==Action::ToggleBagGoldenKeys)t.goldenKeys=!t.goldenKeys;
            if(action==Action::GrabBagPriceDown)t.price=std::max(0,t.price-1);
            if(action==Action::GrabBagPriceUp)t.price=std::min(30,t.price+1);
            if(action==Action::BagBombFuseDown)t.bombFuse=std::max(.25f,std::round((t.bombFuse-.05f)*20)/20);
            if(action==Action::BagBombFuseUp)t.bombFuse=std::min(4.f,std::round((t.bombFuse+.05f)*20)/20);
            if(action==Action::BagBombMovementDown)t.bombMovement=std::max(.1f,std::round((t.bombMovement-.05f)*20)/20);
            if(action==Action::BagBombMovementUp)t.bombMovement=std::min(2.f,std::round((t.bombMovement+.05f)*20)/20);
            if(action==Action::ResetGrabBags)t=GrabBagTuning{};
            applyBalance(std::move(p));balanceNotice="Price affects future purchases; bomb settings apply at birth. Gold key drops pause when disabled; collected gold keys last until descent.";break;
        }
        case Action::BalanceBatteryTab:balanceGrabBagOpen=false;balancePropsOpen=balanceKeeperOpen=balanceCoinDonationOpen=false;balanceRewardsOpen=balanceShopOpen=balanceBatteryOpen=true;break;
        case Action::ToggleBatteries:case Action::BatteryChargeDown:case Action::BatteryChargeUp:case Action::BatteryPriceDown:case Action::BatteryPriceUp:case Action::ResetBatteries:{
            auto p=balancePreset;auto &t=p.batteries;
            if(action==Action::ToggleBatteries)t.enabled=!t.enabled;
            if(action==Action::BatteryChargeDown)t.charges=std::max(1,t.charges-1);
            if(action==Action::BatteryChargeUp)t.charges=std::min(12,t.charges+1);
            if(action==Action::BatteryPriceDown)t.price=std::max(0,t.price-1);
            if(action==Action::BatteryPriceUp)t.price=std::min(30,t.price+1);
            if(action==Action::ResetBatteries)t=BatteryTuning{};
            applyBalance(std::move(p));balanceNotice="Battery settings apply to future purchases. Existing charge and sold stock stay unchanged.";break;
        }
        case Action::BalanceShopProgressTab:balanceGrabBagOpen=balanceBatteryOpen=false;balancePropsOpen=balanceKeeperOpen=false;balanceRewardsOpen=balanceShopOpen=balanceCoinDonationOpen=balanceShopProgressOpen=true;break;
        case Action::ShopLevelDown:case Action::ShopLevelUp:case Action::ShopLevelEarned:
            balanceDraft.shopLevelOverride=action==Action::ShopLevelEarned?-1:std::clamp(balanceDraft.shopLevelOverride+(action==Action::ShopLevelUp?1:-1),-1,4);
            balanceNotice="Shop level staged. APPLY MAP CHANGES resets this floor; earned milestones stay fixed.";break;
        case Action::BalanceCoinDonationTab:balanceGrabBagOpen=balanceBatteryOpen=false;balanceShopProgressOpen=false;balancePropsOpen=false;balanceKeeperOpen=false;balanceRewardsOpen=balanceShopOpen=balanceCoinDonationOpen=true;break;
        case Action::ToggleCoinDonation:case Action::ToggleDonationDestruction:case Action::DonationCycleDown:case Action::DonationCycleUp:
        case Action::DonationJamDown:case Action::DonationJamUp:case Action::CycleDonationOutcome:case Action::ResetCoinDonation: {
            auto preset=balancePreset;auto &t=preset.coinDonation;
            if(action==Action::ResetCoinDonation)t={};
            else if(action==Action::ToggleCoinDonation)t.enabled=!t.enabled;
            else if(action==Action::ToggleDonationDestruction)t.destructible=!t.destructible;
            else if(action==Action::DonationCycleDown||action==Action::DonationCycleUp)t.cycleSpeed=std::clamp(std::round((t.cycleSpeed+(action==Action::DonationCycleUp?.05f:-.05f))*20)/20,.25f,4.f);
            else if(action==Action::DonationJamDown||action==Action::DonationJamUp)t.jamScale=std::clamp(std::round((t.jamScale+(action==Action::DonationJamUp?.05f:-.05f))*20)/20,0.f,3.f);
            else t.outcome=(t.outcome+1)%3;
            applyBalance(std::move(preset));balanceNotice="Next donation / blast. Bank and existing jams stay fixed.";break;
        }
        case Action::BalanceKeeperTab:balanceGrabBagOpen=balanceBatteryOpen=false;balanceCoinDonationOpen=false;balanceRewardsOpen=balanceShopOpen=balanceKeeperOpen=true;break;
        case Action::ToggleKeeperDestruction:case Action::ToggleKeeperRewards:case Action::CycleKeeperOutcome:case Action::ResetKeeper: {
            auto preset=balancePreset;auto &t=preset.keeper;
            if(action==Action::ResetKeeper)t={};
            else if(action==Action::ToggleKeeperDestruction)t.destructible=!t.destructible;
            else if(action==Action::ToggleKeeperRewards)t.rewards=!t.rewards;
            else t.outcome=(t.outcome+1)%5;
            applyBalance(std::move(preset));balanceNotice="Next blast / destruction. Destroyed keepers and resolved drops stay fixed.";break;
        }
        case Action::BalanceShopTab:balanceGoldenChestsOpen=false;balanceGrabBagOpen=balanceBatteryOpen=false;balanceCoinDonationOpen=false;balanceKeeperOpen=false;balancePropsOpen=false;balanceShopOpen=true;balanceShopKeyOpen=balanceShopStockOpen=balanceShopBombOpen=balanceShopSoulHeartOpen=false;break;
        case Action::BalanceShopHeartTab:balanceShopKeyOpen=balanceShopStockOpen=balanceShopBombOpen=balanceShopSoulHeartOpen=false;break;
        case Action::BalanceShopKeyTab:balanceShopKeyOpen=true;balanceShopStockOpen=balanceShopBombOpen=balanceShopSoulHeartOpen=false;break;
        case Action::BalanceShopStockTab:balanceKeeperOpen=false;balanceShopStockOpen=true;balanceShopKeyOpen=balanceShopBombOpen=balanceShopSoulHeartOpen=false;break;
        case Action::BalanceShopBombTab:balanceShopBombOpen=true;balanceShopKeyOpen=balanceShopStockOpen=balanceShopSoulHeartOpen=false;break;
        case Action::ShopBombPriceDown:case Action::ShopBombPriceUp:case Action::ResetShopBombPrice: {
            auto preset=balancePreset;
            preset.shopBombPrice=action==Action::ResetShopBombPrice?5:std::clamp(preset.shopBombPrice+(action==Action::ShopBombPriceUp?1:-1),0,15);
            applyBalance(std::move(preset));balanceNotice="Unsold dynamite base price updated. Sold stock stays sold. Export to keep edits.";break;
        }
        case Action::BalanceShopRedHeartTab:balanceShopSoulHeartOpen=false;break;
        case Action::BalanceShopSoulHeartTab:balanceShopSoulHeartOpen=true;balanceShopKeyOpen=balanceShopStockOpen=balanceShopBombOpen=false;break;
        case Action::ShopSoulHeartPriceDown:case Action::ShopSoulHeartPriceUp:case Action::ResetShopSoulHeartPrice: {
            auto preset=balancePreset;
            preset.shopSoulHeartPrice=action==Action::ResetShopSoulHeartPrice?5:std::clamp(preset.shopSoulHeartPrice+(action==Action::ShopSoulHeartPriceUp?1:-1),0,15);
            applyBalance(std::move(preset));balanceNotice="Unsold soul-heart base price updated. Sold stock stays sold. Export to keep edits.";break;
        }
        case Action::BalanceFamiliarTab:balancePillsOpen=false;balanceHaloOpen=false;balanceTrinketOpen=false;balanceActiveOpen=false;balanceFamiliarOpen=true;balanceTreasureOpen=false;break;
        case Action::BalanceHaloTab:balanceHaloOpen=true;balanceFamiliarOpen=true;balanceActiveOpen=balanceTrinketOpen=balanceTreasureOpen=false;break;
        case Action::HaloSpeedDown:case Action::HaloSpeedUp:
        case Action::HaloRadiusDown:case Action::HaloRadiusUp:
        case Action::HaloContactDown:case Action::HaloContactUp:case Action::ResetHalo: {
            auto preset=balancePreset;auto &t=preset.haloOfFlies;
            if(action==Action::ResetHalo)t={};
            else {
                const int offset=int(action)-int(Action::HaloSpeedDown);
                float *field=offset<2?&t.orbitSpeed:offset<4?&t.orbitRadius:&t.contactRadius;
                *field=std::clamp(*field+(offset%2?.05f:-.05f),.25f,2.f);
            }
            applyBalance(std::move(preset));balanceNotice="Orbit and contact edits apply next tick; rotation phase and ownership remain.";break;
        }
        case Action::BobbyMovementDown:case Action::BobbyMovementUp:
        case Action::BobbyIntervalDown:case Action::BobbyIntervalUp:
        case Action::BobbyDamageDown:case Action::BobbyDamageUp:
        case Action::BobbyShotDown:case Action::BobbyShotUp:case Action::ResetBrotherBobby: {
            auto preset=balancePreset;auto &t=preset.brotherBobby;
            if(action==Action::ResetBrotherBobby)t={};
            else {
                const int offset=int(action)-int(Action::BobbyMovementDown);
                float *field=offset<2?&t.movement:offset<4?&t.interval:offset<6?&t.damage:&t.shotSpeed;
                *field=std::clamp(*field+(offset%2?.05f:-.05f),.25f,2.f);
            }
            applyBalance(std::move(preset));balanceNotice="Following updates next tick. New shots use edits; current waits and flying shots stay fixed.";break;
        }
        case Action::BalanceActiveTab:balancePillsOpen=false;balanceBookOpen=false;balanceTrinketOpen=false;balanceActiveOpen=true;balanceFamiliarOpen=balanceTreasureOpen=false;break;
        case Action::BalanceBookTab:balanceBookOpen=true;balanceActiveOpen=true;balanceTrinketOpen=balanceFamiliarOpen=balanceTreasureOpen=false;break;
        case Action::BookDurationDown:case Action::BookDurationUp:case Action::BookRechargeDown:case Action::BookRechargeUp:case Action::ResetBook: {
            auto preset=balancePreset;auto &t=preset.bookOfShadows;
            if(action==Action::ResetBook)t={};
            else if(action==Action::BookDurationDown||action==Action::BookDurationUp)t.duration=std::clamp(t.duration+(action==Action::BookDurationUp?.5f:-.5f),1.f,30.f);
            else t.recharge=std::clamp(t.recharge+(action==Action::BookRechargeUp?1:-1),0,3);
            applyBalance(std::move(preset));activeQueued_=false;
            balanceNotice="Duration applies on next use; recharge on future first combat clears. Current protection and charge stay fixed.";break;
        }
        case Action::YumHealingDown:case Action::YumHealingUp:
        case Action::YumRechargeDown:case Action::YumRechargeUp:
        case Action::CycleActiveBinding:case Action::ResetYumHeart: {
            auto preset=balancePreset;auto &t=preset.yumHeart;
            if(action==Action::ResetYumHeart)t={};
            else if(action==Action::CycleActiveBinding)t.binding=(t.binding+1)%3;
            else if(action==Action::YumHealingDown||action==Action::YumHealingUp)t.healing=std::clamp(t.healing+(action==Action::YumHealingUp?1:-1),1,6);
            else t.recharge=std::clamp(t.recharge+(action==Action::YumRechargeUp?1:-1),0,4);
            applyBalance(std::move(preset));activeQueued_=false;
            balanceNotice="Healing applies on next use; recharge on future first combat clears. Existing charge stays unchanged.";break;
        }
        case Action::BalanceTemperanceTab:balanceBloodExplosionsOpen=false;balanceTemperanceOpen=true;balanceBloodRewardsOpen=false;balancePillsOpen=balanceShootingOpen=true;break;
        case Action::BalanceBloodRewardsTab:balanceBloodExplosionsOpen=false;balanceBloodRewardsOpen=!balanceBloodRewardsOpen;break;
        case Action::BalanceBloodExplosionsTab:balanceBloodExplosionsOpen=true;balanceBloodRewardsOpen=false;break;
        case Action::ToggleBloodDestruction:case Action::ToggleBloodExplosionRewards:
        case Action::CycleBloodExplosionOutcome:case Action::ResetBloodExplosions: {
            auto preset=balancePreset;auto &t=preset.bloodExplosions;
            if(action==Action::ResetBloodExplosions)t={};
            else if(action==Action::ToggleBloodDestruction)t.destructible=!t.destructible;
            else if(action==Action::ToggleBloodExplosionRewards)t.rewards=!t.rewards;
            else t.outcome=(t.outcome+1)%4;
            applyBalance(std::move(preset));
            balanceNotice="Future explosions only. Existing drops stay fixed; destroyed machines stay destroyed.";break;
        }
        case Action::CardPriceDown:case Action::CardPriceUp:case Action::BloodCostDown:case Action::BloodCostUp:
        case Action::BloodCycleDown:case Action::BloodCycleUp:case Action::BloodBreakDown:case Action::BloodBreakUp:
        case Action::BloodPayoutDown:case Action::BloodPayoutUp:case Action::BloodBagDown:case Action::BloodBagUp:
        case Action::IvCooldownDown:case Action::IvCooldownUp:case Action::CycleBloodOutcome:case Action::ResetTemperance: {
            auto preset=balancePreset;auto &t=preset.temperance;
            const auto adjust=[](float v,bool up,float low,float high){return std::clamp(std::round((v+(up?.05f:-.05f))*100)/100,low,high);};
            if(action==Action::ResetTemperance)t={};
            else if(action==Action::CycleBloodOutcome)t.outcome=(t.outcome+1)%4;
            else if(action==Action::CardPriceDown||action==Action::CardPriceUp)t.cardPrice=std::clamp(t.cardPrice+(action==Action::CardPriceUp?1:-1),0,30);
            else if(action==Action::BloodCostDown||action==Action::BloodCostUp)t.healthCost=std::clamp(t.healthCost+(action==Action::BloodCostUp?1:-1),0,4);
            else if(action==Action::BloodCycleDown||action==Action::BloodCycleUp)t.cycleSpeed=adjust(t.cycleSpeed,action==Action::BloodCycleUp,.25f,4);
            else if(action==Action::BloodBreakDown||action==Action::BloodBreakUp)t.breakScale=adjust(t.breakScale,action==Action::BloodBreakUp,0,3);
            else if(action==Action::BloodPayoutDown||action==Action::BloodPayoutUp)t.payoutScale=adjust(t.payoutScale,action==Action::BloodPayoutUp,0,3);
            else if(action==Action::BloodBagDown||action==Action::BloodBagUp)t.bloodBagStrength=adjust(t.bloodBagStrength,action==Action::BloodBagUp,0,2);
            else t.ivCooldown=adjust(t.ivCooldown,action==Action::IvCooldownUp,.1f,3);
            applyBalance(std::move(preset));
            balanceNotice="Price: unsold cards. Cost: next donation. Cycle/rolls: next cycle. Blood Bag Speed: live. IV cooldown: next use.";break;
        }
        case Action::BalancePillsTab:
            balanceTemperanceOpen=false;
            balanceShootingOpen=balancePillsOpen=true;
            balanceEnemiesOpen=balanceRewardsOpen=balanceCombatOpen=balanceTrinketOpen=balanceActiveOpen=balanceFamiliarOpen=balanceTreasureOpen=false;break;
        case Action::PurseCountDown:case Action::PurseCountUp:case Action::PillStrengthDown:case Action::PillStrengthUp:case Action::CyclePillBinding:case Action::ResetPills: {
            auto preset=balancePreset;auto &t=preset.pills;
            if(action==Action::ResetPills)t={};
            else if(action==Action::CyclePillBinding)t.binding=(t.binding+1)%2;
            else if(action==Action::PurseCountDown||action==Action::PurseCountUp)t.purseCount=std::clamp(t.purseCount+(action==Action::PurseCountUp?1:-1),1,8);
            else t.statStrength=std::clamp(std::round((t.statStrength+(action==Action::PillStrengthUp?.05f:-.05f))*100)/100,0.f,2.f);
            applyBalance(std::move(preset));pillUseQueued_=pillDropQueued_=false;
            balanceNotice="Count applies to future purses. Stat strength changes consumed effects live; flying shots keep their settings.";break;
        }
        case Action::BalanceTrinketTab:balancePillsOpen=false;balanceTrinketOpen=true;balanceActiveOpen=balanceFamiliarOpen=balanceTreasureOpen=false;break;
        case Action::WhipDown:case Action::WhipUp:case Action::CancerDown:case Action::CancerUp:case Action::ToggleTrinketRewards:
        case Action::CycleTrinketBinding:case Action::ResetTrinkets: {
            auto preset=balancePreset;auto &t=preset.trinkets;
            if(action==Action::ResetTrinkets)t={};
            else if(action==Action::ToggleTrinketRewards)t.clearRewards=!t.clearRewards;
            else if(action==Action::CycleTrinketBinding)t.binding=(t.binding+1)%2;
            else if(action==Action::WhipDown||action==Action::WhipUp)t.whipStrength=std::clamp(t.whipStrength+(action==Action::WhipUp?.05f:-.05f),0.f,2.f);
            else t.cancerStrength=std::clamp(t.cancerStrength+(action==Action::CancerUp?.05f:-.05f),0.f,2.f);
            applyBalance(std::move(preset));trinketQueued_=false;
            balanceNotice="Owned effect changes next attack; current wait and flying shots stay fixed. Rewards apply to future first clears.";break;
        }
        case Action::BalanceMomsEyeTab:balanceMomsEyeOpen=true;balanceTreasureOpen=true;break;
        case Action::MomsEyeChanceDown:case Action::MomsEyeChanceUp:case Action::ResetMomsEye: {
            auto p=balancePreset;
            p.momsEyeChanceMultiplier=action==Action::ResetMomsEye?1:std::clamp(std::round((p.momsEyeChanceMultiplier+(action==Action::MomsEyeChanceUp?.05f:-.05f))*100)/100,0.f,2.f);
            applyBalance(p);balanceNotice="Mom's Eye chance applies to the next volley. Flying shots retain their settings.";break;
        }
        case Action::CycleTreasureCollectiblePool:
            balanceDraft.treasureCollectiblePool=(balanceDraft.treasureCollectiblePool+1)%8;
            balanceNotice="Treasure selection pending / Apply resets this floor";break;
        case Action::CricketHeadDown:case Action::CricketHeadUp:case Action::ResetCricketHead: {
            auto preset=balancePreset;
            preset.cricketHeadStrength=action==Action::ResetCricketHead?1:std::clamp(preset.cricketHeadStrength+(action==Action::CricketHeadUp?.05f:-.05f),0.f,2.f);
            applyBalance(std::move(preset));balanceNotice="Cricket strength applies to new attacks. Flying shots retain their damage and size.";break;
        }
        case Action::CycleShopCollectiblePool:
            balanceDraft.shopCollectiblePool=(balanceDraft.shopCollectiblePool+1)%4;
            balanceNotice="Collectible selection pending / Apply resets this floor";
            break;
        case Action::ToggleShopVariation:
            balanceDraft.sourceShopVariation=!balanceDraft.sourceShopVariation;
            balanceNotice="Stock selection pending. APPLY MAP CHANGES resets floor purchases; player/build retained.";break;
        case Action::ToggleSteamSaleDiscounts: {
            auto preset=balancePreset;preset.steamSaleDiscounts=!preset.steamSaleDiscounts;applyBalance(std::move(preset));
            balanceNotice="Owned Steam Sale effect updated on unsold source-shop stock. Export to keep this setting.";break;
        }
        case Action::ShopUpgradePriceDown:case Action::ShopUpgradePriceUp:case Action::ResetShopUpgradePrice: {
            auto preset=balancePreset;
            preset.shopUpgradePrice=action==Action::ResetShopUpgradePrice?15:std::clamp(preset.shopUpgradePrice+(action==Action::ShopUpgradePriceUp?1:-1),0,30);
            applyBalance(std::move(preset));balanceNotice="Upgrade base price updated; discounts are applied at purchase. Sold stock stays sold.";break;
        }
        case Action::ToggleShopKey:
            balanceDraft.sourceShopKey=!balanceDraft.sourceShopKey;
            balanceNotice="Key stock pending. APPLY MAP CHANGES resets floor purchases; player/build retained.";break;
        case Action::ShopKeyPriceDown:case Action::ShopKeyPriceUp:case Action::ResetShopKeyPrice: {
            auto preset=balancePreset;
            preset.shopKeyPrice=action==Action::ResetShopKeyPrice?5:std::clamp(preset.shopKeyPrice+(action==Action::ShopKeyPriceUp?1:-1),0,15);
            applyBalance(std::move(preset));
            balanceNotice="Unsold key price updated. Sold stock stays sold. Export or Use next expedition to keep edits.";break;
        }
        case Action::ToggleShopHeart:
            balanceDraft.sourceShopHeart=!balanceDraft.sourceShopHeart;
            balanceNotice="Shop stock pending. APPLY MAP CHANGES resets floor purchases; player/build retained.";break;
        case Action::ShopHeartPriceDown:case Action::ShopHeartPriceUp:case Action::ResetShopHeartPrice: {
            auto preset=balancePreset;
            preset.shopHeartPrice=action==Action::ResetShopHeartPrice?3:std::clamp(preset.shopHeartPrice+(action==Action::ShopHeartPriceUp?1:-1),0,15);
            applyBalance(std::move(preset));
            balanceNotice="Unsold heart price updated. Sold stock stays sold. Export or Use next expedition to keep edits.";break;
        }
        case Action::BalanceTreasureTab:balancePillsOpen=false;balanceMomsEyeOpen=false;balanceTrinketOpen=false;balanceActiveOpen=balanceFamiliarOpen=false;balanceTreasureOpen=true;break;
        case Action::ToggleTreasureUpgrade:
            balanceDraft.sourceTreasureUpgrade=!balanceDraft.sourceTreasureUpgrade;
            balanceNotice="Treasure offering pending. APPLY MAP CHANGES resets this floor; player/build retained.";break;
        case Action::SadOnionDown:case Action::SadOnionUp:case Action::ResetSadOnion: {
            auto preset=balancePreset;
            preset.sadOnionStrength=action==Action::ResetSadOnion?1:std::clamp(preset.sadOnionStrength+(action==Action::SadOnionUp?.05f:-.05f),0.f,2.f);
            applyBalance(std::move(preset));
            balanceNotice="Owned Sad Onion: next firing interval. Current wait and emitted shots retained.";break;
        }
        case Action::ToggleSuperSecretRooms:balanceDraft.sourceSuperSecretRooms=!balanceDraft.sourceSuperSecretRooms;balanceNotice="Super-secret access and SOURCE blood machines are staged until Apply map changes.";break;
        case Action::ToggleSecretRooms:balanceDraft.sourceSecretRooms=!balanceDraft.sourceSecretRooms;balanceNotice="Secret access and SOURCE contents are staged until Apply map changes.";break;
        case Action::BalanceSacrificeTab:balanceBeggarOpen=balancePropsOpen=balanceGoldenChestsOpen=balanceShopOpen=false;balanceRewardsOpen=balanceRoomHeartsOpen=balanceSacrificeOpen=true;break;
        case Action::ToggleSacrificeRooms:balanceDraft.sourceSacrificeRooms=!balanceDraft.sourceSacrificeRooms;balanceNotice="Sacrifice room allocation staged until Apply map changes.";break;
        case Action::ToggleSacrifice:case Action::SacrificeCostDown:case Action::SacrificeCostUp:case Action::ResetSacrifice:{
            auto preset=balancePreset;auto &t=preset.sacrifice;
            if(action==Action::ResetSacrifice)t={};else if(action==Action::ToggleSacrifice)t.enabled=!t.enabled;
            else t.healthCost=std::clamp(t.healthCost+(action==Action::SacrificeCostDown?-1:1),0,6);
            applyBalance(std::move(preset));balanceNotice="Next offering uses these settings. Paid offerings and rewards stay fixed.";break;
        }
        case Action::BalanceBeggarTab:balanceBeggarExplosionsOpen=false;balanceGoldenChestsOpen=balancePropsOpen=balanceShopOpen=false;balanceRewardsOpen=balanceRoomHeartsOpen=balanceBeggarOpen=true;break;
        case Action::BalanceBeggarExplosionsTab:balanceGoldenChestsOpen=balancePropsOpen=balanceShopOpen=false;balanceRewardsOpen=balanceRoomHeartsOpen=balanceBeggarOpen=balanceBeggarExplosionsOpen=true;break;
        case Action::ToggleBeggarDestruction:case Action::ToggleBeggarBlastRewards:case Action::CycleBeggarBlastOutcome:case Action::ResetBeggarExplosions: {
            auto preset=balancePreset;auto &t=preset.coinBeggar;
            if(action==Action::ResetBeggarExplosions){t.destructible=t.blastRewards=true;t.blastOutcome=0;}
            else if(action==Action::ToggleBeggarDestruction)t.destructible=!t.destructible;
            else if(action==Action::ToggleBeggarBlastRewards)t.blastRewards=!t.blastRewards;
            else t.blastOutcome=(t.blastOutcome+1)%10;
            applyBalance(std::move(preset));balanceNotice="Next explosion. Resolved drops stay fixed; killed beggars stay gone.";break;
        }
        case Action::ToggleCoinBeggar:case Action::BeggarCostDown:case Action::BeggarCostUp:case Action::BeggarCycleDown:case Action::BeggarCycleUp:case Action::CycleBeggarOutcome:case Action::ResetCoinBeggar: {
            auto preset=balancePreset;auto &t=preset.coinBeggar;
            if(action==Action::ResetCoinBeggar){t.enabled=true;t.cost=1;t.cycleSpeed=1;t.outcome=0;}
            else if(action==Action::ToggleCoinBeggar)t.enabled=!t.enabled;
            else if(action==Action::BeggarCostDown||action==Action::BeggarCostUp)t.cost=std::clamp(t.cost+(action==Action::BeggarCostUp?1:-1),0,10);
            else if(action==Action::BeggarCycleDown||action==Action::BeggarCycleUp)t.cycleSpeed=std::clamp(std::round((t.cycleSpeed+(action==Action::BeggarCycleUp?.05f:-.05f))*20)/20,.25f,4.f);
            else t.outcome=(t.outcome+1)%8;
            applyBalance(std::move(preset));balanceNotice="Next donation. Paid cycles and existing rewards keep their settings.";break;
        }
        case Action::BalanceRoomHeartsTab:balanceSacrificeOpen=false;balanceBeggarOpen=false;balanceGoldenChestsOpen=false;balancePropsOpen=false;balanceShopOpen=false;balanceRoomHeartsOpen=true;break;
        case Action::BalanceClearHeartsTab:balanceGoldenChestsOpen=false;balancePropsOpen=false;balanceShopOpen=false;balanceRoomHeartsOpen=false;break;
        case Action::BalancePropsTab:balanceGoldenChestsOpen=false;balancePropsOpen=true;balanceShopOpen=balanceRoomHeartsOpen=false;break;
        case Action::PropsOff:case Action::PropsSource:case Action::PropsTest:
            balanceDraft.roomProps.layouts=action==Action::PropsOff?0:action==Action::PropsSource?1:2;
            balanceNotice="Prop layout pending. APPLY MAP CHANGES resets this floor; player/build retained.";break;
        case Action::FireDamageDown:case Action::FireDamageUp:case Action::TogglePropRewards: {
            auto preset=balancePreset;
            if(action==Action::TogglePropRewards)preset.roomProps.rewards=!preset.roomProps.rewards;
            else preset.roomProps.fireDamageHalfHearts=std::clamp(preset.roomProps.fireDamageHalfHearts+(action==Action::FireDamageUp?1:-1),0,6);
            applyBalance(std::move(preset));balanceNotice="Fire contact and future destruction updated. Resolved drops stay fixed.";break;
        }
        case Action::RoomHeartsOff:setRoomHeartLayouts(0);break;
        case Action::RoomHeartsSource:setRoomHeartLayouts(1);break;
        case Action::RoomHeartsTest:setRoomHeartLayouts(2);break;
        case Action::ToggleKeyRewards: {
            auto preset=balancePreset;preset.keyClearRewards=!preset.keyClearRewards;applyBalance(std::move(preset));
            balanceNotice="Keys: future first clears. Existing keys, chest contents and room layouts stay fixed.";break;
        }
        case Action::ToggleBombRewards: {
            auto preset=balancePreset;preset.bombClearRewards=!preset.bombClearRewards;applyBalance(std::move(preset));
            balanceNotice="Dynamite: future first clears. Existing dynamite pickups, chest contents and room layouts stay fixed.";break;
        }
        case Action::ToggleChestRewards: {
            auto preset=balancePreset;preset.chestClearRewards=!preset.chestClearRewards;applyBalance(std::move(preset));
            balanceNotice="Applies to future first clears. Existing chests and their contents stay fixed.";break;
        }
        case Action::ToggleCoinRewards: {
            auto preset=balancePreset;preset.coinClearRewards=!preset.coinClearRewards;applyBalance(std::move(preset));
            balanceNotice="Coins: future clears/drops; initial piles change on floor regeneration. Existing pickups stay.";break;
        }
        case Action::ToggleRedHeartRewards:setRedHeartRewards(!balancePreset.redHeartClearRewards,balancePreset.playerLuck);break;
        case Action::RewardLuckDown:case Action::RewardLuckUp:
            setRedHeartRewards(balancePreset.redHeartClearRewards,std::clamp(balancePreset.playerLuck+(action==Action::RewardLuckUp?1.f:-1.f),BalancePreset::MinLuck,BalancePreset::MaxLuck));break;
        case Action::HeartAppearanceDown:case Action::HeartAppearanceUp:
            setRedHeartAppearanceSpeed(std::clamp(balancePreset.redHeartAppearanceSpeed+(action==Action::HeartAppearanceUp?.05f:-.05f),BalancePreset::MinHeartAppearanceSpeed,BalancePreset::MaxHeartAppearanceSpeed));break;
        case Action::ResetHeartAppearance:setRedHeartAppearanceSpeed(1);break;
        case Action::ResetRewardLuck:setRedHeartRewards(balancePreset.redHeartClearRewards,BalancePreset::ReferenceLuck);break;
        case Action::BalanceCombatTab:balanceCombatOpen=true;balanceBombsOpen=balanceDoorsOpen=false;balanceShootingOpen=balanceEnemiesOpen=balanceRewardsOpen=false;break;
        case Action::BalanceDamageHealthTab:balanceBombsOpen=balanceDoorsOpen=false;break;
        case Action::BalanceBombsTab:balanceBombsOpen=true;balanceDoorsOpen=false;break;
        case Action::BalanceDoorsTab:balanceDoorsOpen=true;balanceBombsOpen=false;break;
        case Action::ToggleSourceRoomLocks:
            balanceDraft.sourceRoomLocks=!balanceDraft.sourceRoomLocks;
            balanceNotice="Room lock rules pending. APPLY MAP CHANGES resets this floor; player/build retained.";break;
        case Action::DoorKeyCostDown:case Action::DoorKeyCostUp:case Action::ResetKeyedDoors: {
            auto preset=balancePreset;
            preset.keyedDoorCost=action==Action::ResetKeyedDoors?1:std::clamp(preset.keyedDoorCost+(action==Action::DoorKeyCostUp?1:-1),0,5);
            applyBalance(std::move(preset));
            balanceNotice="Applies at the next successful unlock. Opened doors stay open.";break;
        }
        case Action::BombFuseDown:case Action::BombFuseUp:
        case Action::BombRadiusDown:case Action::BombRadiusUp:
        case Action::BombDamageDown:case Action::BombDamageUp:
        case Action::BombSelfDamageDown:case Action::BombSelfDamageUp: {
            auto t=balancePreset.inventoryBombs;
            const auto adjust=[](float value,float step,float lo,float hi){return std::clamp(std::round((value+step)*100)/100,lo,hi);};
            if(action==Action::BombFuseDown||action==Action::BombFuseUp)
                t.fuseMultiplier=adjust(t.fuseMultiplier,action==Action::BombFuseUp?.05f:-.05f,.25f,4);
            else if(action==Action::BombRadiusDown||action==Action::BombRadiusUp)
                t.radiusMultiplier=adjust(t.radiusMultiplier,action==Action::BombRadiusUp?.05f:-.05f,.25f,3);
            else if(action==Action::BombDamageDown||action==Action::BombDamageUp)
                t.damage=std::clamp(t.damage+(action==Action::BombDamageUp?5:-5),1.f,500.f);
            else t.selfDamageHalfHearts=std::clamp(t.selfDamageHalfHearts+(action==Action::BombSelfDamageUp?1:-1),-1,12);
            setInventoryBombs(t);break;
        }
        case Action::ResetInventoryBombs:setInventoryBombs({});break;
        case Action::ToggleRockBlastShielding: {
            auto t=balancePreset.inventoryBombs;t.rocksBlockBlast=!t.rocksBlockBlast;setInventoryBombs(t);break;
        }
        case Action::CombatDamageDown:case Action::CombatDamageUp:
            setCombatBalance(std::clamp(std::round((balancePreset.playerDamage+(action==Action::CombatDamageUp?.1f:-.1f))*10)/10,
                             BalancePreset::MinDamage,BalancePreset::MaxDamage),balancePreset.regularHealthMultiplier);break;
        case Action::RegularHealthDown:case Action::RegularHealthUp:
            setCombatBalance(balancePreset.playerDamage,std::clamp(std::round((balancePreset.regularHealthMultiplier+(action==Action::RegularHealthUp?.05f:-.05f))*100)/100,
                             BalancePreset::MinRegularHealth,BalancePreset::MaxRegularHealth));break;
        case Action::ResetCombat:setCombatBalance(BalancePreset::ReferenceDamage,BalancePreset::ReferenceRegularHealth);break;
        case Action::BalanceChasersTab:balanceAttackFlyOpen=false;balanceFrowningOpen=false;balanceRoundWormOpen=balanceFullFlyOpen=false;balanceMonstroOpen=false;balancePooterOpen=false;break;
        case Action::BalanceMonstroTab:balanceAttackFlyOpen=false;balanceFrowningOpen=false;balanceRoundWormOpen=balanceFullFlyOpen=false;
            balanceMonstroOpen=true;balancePooterOpen=false;balanceBossRewardOpen=false;
            balanceDukeValues=openingBossType(run?run->expedition.floorSeed(0):0,balancePreset.seededBosses,balancePreset.monstro.enabled,balancePreset.duke.enabled)==67;break;
        case Action::BalanceBossRewardTab:balanceAttackFlyOpen=false;balanceFrowningOpen=false;balanceRoundWormOpen=balanceFullFlyOpen=false;balanceEnemiesOpen=balanceMonstroOpen=balanceBossRewardOpen=true;balancePooterOpen=false;break;
        case Action::SelectBreakfastReward:case Action::SelectScrewReward:
            balanceDraft.bossRewardItem=action==Action::SelectScrewReward?255:25;
            balanceNotice="Boss reward pending: Apply map changes regenerates this floor.";break;
        case Action::ScrewTearsDown:case Action::ScrewTearsUp:case Action::ScrewShotDown:case Action::ScrewShotUp:case Action::ResetScrew: {
            auto p=balancePreset;
            if(action==Action::ResetScrew)p.screw={};
            else {
                const int offset=int(action)-int(Action::ScrewTearsDown);
                auto &v=offset<2?p.screw.tearsStrength:p.screw.shotSpeedStrength;
                v=std::clamp(std::round((v+(offset%2?.05f:-.05f))*100)/100,0.f,2.f);
            }
            applyBalance(p);balanceNotice="Screw effects apply to new shots. Existing shots and firing wait are retained.";break;
        }
        case Action::CycleBossTuning:balanceDukeValues=!balanceDukeValues;break;
        case Action::SelectSeededBosses:balanceDukeValues=seededOpeningBossType(run?run->expedition.floorSeed(0):0)==67;balanceDraft.seededBosses=true;balanceDraft.duke.enabled=false;balanceDraft.monstro.enabled=true;balanceNotice="Seeded boss selection pending: Apply map changes resets floor encounters.";break;
        case Action::SelectLegacyBoss:balanceDraft.seededBosses=false;balanceDraft.duke.enabled=false;balanceDraft.monstro.enabled=false;balanceNotice="Boss selection pending: Apply map changes resets floor encounters.";break;
        case Action::ToggleDuke:balanceDukeValues=true;balanceDraft.seededBosses=false;balanceDraft.duke.enabled=true;balanceDraft.monstro.enabled=true;balanceNotice="Boss selection pending: Apply map changes resets floor encounters.";break;
        case Action::ToggleMonstro:balanceDukeValues=false;balanceDraft.seededBosses=false;balanceDraft.duke.enabled=false;balanceDraft.monstro.enabled=true;balanceNotice="Boss selection pending: Apply map changes resets floor encounters.";break;
        case Action::MonstroHealthDown:case Action::MonstroHealthUp:
        case Action::MonstroMovementDown:case Action::MonstroMovementUp:
        case Action::MonstroShotDown:case Action::MonstroShotUp:case Action::ResetMonstro: {
            auto p=balancePreset;
            if(balanceDukeValues) {
                auto &t=p.duke;
                if(action==Action::ResetMonstro)t.health=t.movement=t.flySpeed=1;
                else {const int offset=int(action)-int(Action::MonstroHealthDown);
                    float *v=offset<2?&t.health:offset<4?&t.movement:&t.flySpeed;
                    *v=std::clamp(std::round((*v+(offset%2?.05f:-.05f))*100)/100,.1f,3.f);}
                applyBalance(p);balanceNotice="Duke health keeps injury fraction; movement and fly speed apply live.";break;
            }
            auto &t=p.monstro;
            if(action==Action::ResetMonstro)t.health=t.movement=t.shotSpeed=1;
            else {const int offset=int(action)-int(Action::MonstroHealthDown);
                float *v=offset<2?&t.health:offset<4?&t.movement:&t.shotSpeed;
                *v=std::clamp(std::round((*v+(offset%2?.05f:-.05f))*100)/100,.1f,3.f);}
            applyBalance(p);balanceNotice="Boss health keeps injury fraction; movement live; new volleys use new speed.";break;
        }
        case Action::BalancePooterTab:balanceAttackFlyOpen=false;balanceFrowningOpen=false;balanceRoundWormOpen=balanceFullFlyOpen=false;balanceMonstroOpen=false;balancePooterOpen=true;break;
        case Action::PooterMovementDown:case Action::PooterMovementUp:
            setPooterTuning(std::clamp(std::round((balancePreset.pooterMovementMultiplier+(action==Action::PooterMovementUp?.05f:-.05f))*100)/100,
                           BalancePreset::MinPooterMovement,BalancePreset::MaxPooterMovement),balancePreset.pooterShotSpeedMultiplier,balancePreset.pooterAttackIntervalMultiplier);break;
        case Action::PooterShotDown:case Action::PooterShotUp:
            setPooterTuning(balancePreset.pooterMovementMultiplier,std::clamp(std::round((balancePreset.pooterShotSpeedMultiplier+(action==Action::PooterShotUp?.05f:-.05f))*100)/100,
                           BalancePreset::MinPooterShotSpeed,BalancePreset::MaxPooterShotSpeed),balancePreset.pooterAttackIntervalMultiplier);break;
        case Action::PooterDelayDown:case Action::PooterDelayUp:
            setPooterTuning(balancePreset.pooterMovementMultiplier,balancePreset.pooterShotSpeedMultiplier,std::clamp(std::round((balancePreset.pooterAttackIntervalMultiplier+(action==Action::PooterDelayUp?.05f:-.05f))*100)/100,
                           BalancePreset::MinPooterInterval,BalancePreset::MaxPooterInterval));break;
        case Action::ResetPooter:setPooterTuning(1,1,1);break;
        case Action::BalanceAttackFlyTab:
            balanceAttackFlyOpen=true;balanceFrowningOpen=balanceFullFlyOpen=balanceRoundWormOpen=balanceMonstroOpen=balancePooterOpen=false;break;
        case Action::AttackFlyMovementDown:case Action::AttackFlyMovementUp:case Action::AttackFlyMovementReset: {
            auto preset=balancePreset;
            preset.attackFlyMovementMultiplier=action==Action::AttackFlyMovementReset?1.f:
                std::clamp(std::round((preset.attackFlyMovementMultiplier+(action==Action::AttackFlyMovementUp?.05f:-.05f))*100)/100,.1f,2.f);
            applyBalance(std::move(preset));balanceNotice="Attack Fly movement: next steering tick; current momentum retained. Boss offspring use their own control.";break;
        }
        case Action::BalanceFrowningTab:
            balanceAttackFlyOpen=false;
            balanceFrowningOpen=true;balanceFullFlyOpen=balanceRoundWormOpen=balanceMonstroOpen=balancePooterOpen=false;break;
        case Action::FrowningMovementDown:case Action::FrowningMovementUp:case Action::FrowningMovementReset: {
            auto preset=balancePreset;
            preset.frowningMovementMultiplier=action==Action::FrowningMovementReset?1.f:
                std::clamp(std::round((preset.frowningMovementMultiplier+(action==Action::FrowningMovementUp?.05f:-.05f))*100)/100,
                           BalancePreset::MinGaperMovement,BalancePreset::MaxGaperMovement);
            applyBalance(std::move(preset));balanceNotice="Frowning movement: next steering tick; current momentum and awakening retained.";break;
        }
        case Action::BalanceRoundWormTab:balanceAttackFlyOpen=false;balanceFrowningOpen=false;balanceFullFlyOpen=false;balanceRoundWormOpen=true;balanceMonstroOpen=balancePooterOpen=false;break;
        case Action::RoundWormCycleDown:case Action::RoundWormCycleUp:
        case Action::RoundWormShotDown:case Action::RoundWormShotUp:case Action::ResetRoundWorm: {
            auto p=balancePreset;
            if(action==Action::ResetRoundWorm)p.roundWorm={};
            else {
                const bool movement=action==Action::RoundWormCycleDown||action==Action::RoundWormCycleUp;
                const bool up=action==Action::RoundWormCycleUp||action==Action::RoundWormShotUp;
                float &v=movement?p.roundWorm.cycleSpeed:p.roundWorm.shotSpeed;
                v=std::clamp(std::round((v+(up?.05f:-.05f))*100)/100,.1f,2.f);
            }
            applyBalance(std::move(p));balanceNotice="Round Worm cycle: next phase. Shot speed: next emergence; active attacks retained.";break;
        }
        case Action::BalanceFullFlyTab:balanceAttackFlyOpen=false;balanceFrowningOpen=false;balanceRoundWormOpen=false;balanceFullFlyOpen=true;balanceMonstroOpen=balancePooterOpen=false;break;
        case Action::FullFlyMovementDown:case Action::FullFlyMovementUp:
        case Action::FullFlyShotDown:case Action::FullFlyShotUp:case Action::ResetFullFly: {
            auto p=balancePreset;
            if(action==Action::ResetFullFly)p.fullFly={};
            else {
                const bool movement=action==Action::FullFlyMovementDown||action==Action::FullFlyMovementUp;
                const bool up=action==Action::FullFlyMovementUp||action==Action::FullFlyShotUp;
                float &v=movement?p.fullFly.movement:p.fullFly.shotSpeed;
                v=std::clamp(std::round((v+(up?.05f:-.05f))*100)/100,.1f,2.f);
            }
            applyBalance(std::move(p));balanceNotice="Full Fly movement: next steering tick. Death shots: next death; emitted bursts retained.";break;
        }
        case Action::GaperMovementDown:case Action::GaperMovementUp:
            setGaperMovement(std::clamp(std::round((balancePreset.gaperMovementMultiplier+(action==Action::GaperMovementUp?.05f:-.05f))*100)/100,
                                       BalancePreset::MinGaperMovement,BalancePreset::MaxGaperMovement));break;
        case Action::GaperMovementReset:setGaperMovement(BalancePreset::ReferenceGaperMovement);break;
        case Action::SpiderMovementDown:case Action::SpiderMovementUp:
            setSpiderMovement(std::clamp(std::round((balancePreset.spiderMovementMultiplier+(action==Action::SpiderMovementUp?.05f:-.05f))*100)/100,
                                        BalancePreset::MinSpiderMovement,BalancePreset::MaxSpiderMovement));break;
        case Action::SpiderMovementReset:setSpiderMovement(BalancePreset::ReferenceSpiderMovement);break;
        case Action::TearsDown:case Action::TearsUp:
            setShooting(std::clamp(balancePreset.tearsPerSecond+(action==Action::TearsUp?.1f:-.1f),
                                  BalancePreset::MinTears,BalancePreset::MaxTears),balancePreset.shotSpeed,balancePreset.rangeTiles);break;
        case Action::ShotSpeedDown:case Action::ShotSpeedUp:
            setShooting(balancePreset.tearsPerSecond,std::clamp(std::round((balancePreset.shotSpeed+(action==Action::ShotSpeedUp?.05f:-.05f))*100)/100,
                        BalancePreset::MinShotSpeed,BalancePreset::MaxShotSpeed),balancePreset.rangeTiles);break;
        case Action::RangeDown:case Action::RangeUp:
            setShooting(balancePreset.tearsPerSecond,balancePreset.shotSpeed,
                        std::clamp(std::round((balancePreset.rangeTiles+(action==Action::RangeUp?.25f:-.25f))*100)/100,
                                   BalancePreset::MinRange,BalancePreset::MaxRange));break;
        case Action::ResetShooting:resetShooting();break;
        case Action::RoomRangeAuto:setRoomSizeRange(0,0);break;
        case Action::RoomMinDown:case Action::RoomMinUp:case Action::RoomMaxDown:case Action::RoomMaxUp: {
            auto [lo,hi]=roomSizeRange();
            if(action==Action::RoomMinDown)lo=std::max(5,lo-1);
            if(action==Action::RoomMinUp)lo=std::min(hi,lo+1);
            if(action==Action::RoomMaxDown)hi=std::max(lo,hi-1);
            if(action==Action::RoomMaxUp)hi=std::min(10,hi+1);
            setRoomSizeRange(lo,hi);break;
        }
        case Action::RoomSizeDown:
        case Action::RoomSizeUp:
            setRoomSize(std::clamp(std::round(balanceDraft.roomSizeScale*100+(action==Action::RoomSizeUp?1:-1))/100,.75f,1.5f));break;
        case Action::RouteLengthDown:case Action::RouteLengthUp:
            setRouteLength(std::clamp(std::round(balanceDraft.routeLengthScale*100+(action==Action::RouteLengthUp?1:-1))/100,.25f,2.f));break;
        case Action::ToggleSourceFloorContents:balanceDraft.sourceFloorContents=!balanceDraft.sourceFloorContents;balanceNotice="Whole rooms staged: needs source rooms, source layouts and props. Apply map changes.";break;
        case Action::ToggleSourceCombatRoom:setSourceCombatRoom(!balanceDraft.sourceCombatRoom);break;
        case Action::ApplyMapChanges:applyMapChanges();break;
        case Action::DefaultZoomDown:case Action::DefaultZoomUp:
            setDefaultZoom(std::clamp(std::round(balancePreset.defaultZoomPercent)+(action==Action::DefaultZoomUp?1:-1),
                                     BalancePreset::MinZoom,BalancePreset::MaxZoom));break;
        case Action::DefaultZoomCurrent:
            setDefaultZoom(std::clamp(std::round(cameraZoomPercent()),BalancePreset::MinZoom,BalancePreset::MaxZoom));break;
        case Action::DefaultZoomReset:setDefaultZoom(BalancePreset::ReferenceZoom);break;
        case Action::SpeedDown:
        case Action::SpeedUp:
            setPlayerSpeed(std::clamp(std::round(balancePreset.playerSpeed*100+(action==Action::SpeedUp?10:-10))/100,
                                      BalancePreset::MinSpeed,BalancePreset::MaxSpeed));break;
        case Action::ResetBalance:resetBalance();break;
        case Action::ExportBalance:exportBalancePreset();break;
        case Action::LoadBalance:loadBalancePreset(balanceFile);break;
        case Action::RememberBalance:rememberBalancePreset();break;
        case Action::EditBalancePath:
            balancePathBeforeEdit_=balanceFile;balancePathEditing=true;break;
        case Action::RetryExpedition:retryExpedition();break;
        case Action::InspectBuild:
            if(run&&!run->dead&&(paused||(!run->shopOpen&&!run->rewardOpen))) {buildOpen=true;resetPointerInput();}
            break;
        case Action::CloseBuild: buildOpen=false;accumulator=0;resetPointerInput();break;
        case Action::Controls: controlsOpen=true;resetPointerInput();break;
        case Action::CloseControls: controlsOpen=false;resetPointerInput();break;
        case Action::ReadJournal:
            journalOpen=true;journalIndex=0;
            if(rourkeReleased()&&run&&!run->evidence.empty())journalIndex=1+int(journalEntries().size());
            resetPointerInput();town.stop();break;
        case Action::CloseJournal:
            proposedOil=OilOrder::Pending;
            journalOpen=false;
            if(run&&run->storyOpen!=StoryRoom::None) {
                run->storyOpen=StoryRoom::None;
                if(rourkeReleased())run->checkpointNeeded=true;
            }
            accumulator=0;resetPointerInput();break;
        case Action::JournalPrevious:
        case Action::JournalNext: {
            if(run&&run->awaitingOilOrder())return;
            const auto entries=journalEntries();
            if(run&&run->storyOpen!=StoryRoom::None) {
                for(size_t i=0;i<entries.size();++i)if(entries[i].room==run->storyOpen)journalIndex=int(i)+(rourkeReleased()?2:0);
                run->storyOpen=StoryRoom::None;journalOpen=true;
                if(rourkeReleased())run->checkpointNeeded=true;
            }
            journalIndex=std::clamp(journalIndex+(action==Action::JournalNext?1:-1),0,rourkeReleased()?1+int(entries.size()):std::max(0,int(entries.size())-1));
            break;
        }
        case Action::ReadLetter:
            if((run&&run->surveyRecovered)||campaign.data().world.flags.contains("redstone.survey_recovered")) {
                readingLetter=true;resetPointerInput();town.stop();
            }
            break;
        case Action::CloseLetter:
            readingLetter=false;if(run)run->letterOpen=false;
            accumulator=0;resetPointerInput();break;
        case Action::QuestAction: requestQuestAction(); break;
        case Action::QuestNext: nextQuestLine(); break;
        case Action::QuestCancel:
            reportChoice=Action::None;
            if(signalJourney())error.clear();
            questDialogue_.clear();walkingToQuest_=false;town.stop();resetPointerInput();break;
        case Action::ToggleSandstorm:
            sandstorm = !sandstorm;
            break;
        case Action::CycleVisualStyle:
            visualStyle = nextVisualStyle(visualStyle);
            break;
        case Action::CycleExpeditionPacing:
            if (screen == Screen::Hub && missionMenu)
                expeditionPacing = nextExpeditionPacing(expeditionPacing);
            break;
        case Action::ToggleCanyonRiver:
            if (screen == Screen::Hub && missionMenu)
                visualSettings.canyonRiver = !visualSettings.canyonRiver;
            break;
        case Action::ToggleGroundDetail:
            visualSettings.groundDetail = !visualSettings.groundDetail;
            break;
        case Action::ToggleVisualHelpers:
            visualSettings.visualHelpers = !visualSettings.visualHelpers;
            break;
        case Action::ShotSizeLess:
        case Action::ShotSizeMore:
            visualSettings.shotSize = std::clamp(visualSettings.shotSize +
                (action == Action::ShotSizeMore ? 5 : -5), 15, 100);
            break;
        case Action::VegetationLess:
        case Action::VegetationMore:
            visualSettings.vegetation =
                std::clamp(visualSettings.vegetation + (action == Action::VegetationMore ? 25 : -25), 0,
                           VisualSettings::MaxVegetation);
            break;
        case Action::MasterDown:
        case Action::MasterUp:
            audioSettings.master =
                std::clamp(audioSettings.master + (action == Action::MasterUp ? .1f : -.1f), 0.f, 1.f);
            break;
        case Action::EffectsDown:
        case Action::EffectsUp:
            audioSettings.effects =
                std::clamp(audioSettings.effects + (action == Action::EffectsUp ? .1f : -.1f), 0.f, 1.f);
            break;
        case Action::AmbienceDown:
        case Action::AmbienceUp:
            audioSettings.ambience =
                std::clamp(audioSettings.ambience + (action == Action::AmbienceUp ? .1f : -.1f), 0.f, 1.f);
            break;
        case Action::AudioMute:
            audioSettings.muted = !audioSettings.muted;
            break;
        case Action::MusicDown:
        case Action::MusicUp:
            audioSettings.music =
                std::clamp(audioSettings.music + (action == Action::MusicUp ? .1f : -.1f), 0.f, 1.f);
            break;
        case Action::AudioTest:
            audioCues.push(AudioCueKind::Test);
            break;
        case Action::HealthDown:
        case Action::HealthUp:
        case Action::DamageDown:
        case Action::DamageUp:
        case Action::ResetPlayer:
            if (debug && run && !run->dead && !run->finished) {
                float health = playerHealth, damage = playerDamage;
                if (action == Action::HealthDown)
                    health -= 2;
                if (action == Action::HealthUp)
                    health += 2;
                if (action == Action::DamageDown)
                    damage -= 4;
                if (action == Action::DamageUp)
                    damage += 4;
                if (action == Action::ResetPlayer) {
                    health = StartingHealth;
                    damage = BalancePreset::ReferenceDamage*CombatHealthUnitsPerSource;
                }
                run->tunePlayer(health, damage);
                setCombatBalance(std::clamp(damage/CombatHealthUnitsPerSource,BalancePreset::MinDamage,BalancePreset::MaxDamage),balancePreset.regularHealthMultiplier);
                playerHealth = run->player.baseHealth;
                playerDamage = run->player.shotDamage;
                run->debugNotice("PLAYER / base health " + std::to_string(int(playerHealth)) +
                              " / shot damage " + std::to_string(int(playerDamage)));
            }
            break;
        case Action::TravelHub:
            selectHub(primaryTravelHub(activeHub));
            break;
        case Action::TravelFrontier:
            selectHub(HubKind::Frontier);
            break;
        case Action::TravelRedstone:
            selectHub(HubKind::Redstone);
            break;
        case Action::ThemeSeeded:
        case Action::ThemeMine:
        case Action::ThemeCanyon:
            if (screen == Screen::Hub && !run)
                themeChoice = action == Action::ThemeSeeded ? ThemeChoice::Seeded
                              : action == Action::ThemeMine ? ThemeChoice::Mine
                                                            : ThemeChoice::Canyon;
            break;
        case Action::EditTown:
            if (screen == Screen::Hub && !run) {
                editorRequested = true;
                missionMenu = paused = walkingToMission = false;
                town.stop();
                resetPointerInput();
                questDialogue_.clear();walkingToQuest_=false;
            }
            break;
        case Action::Launch:
            launch();
            break;
        case Action::History:
            screen = Screen::History;
            historyIndex = std::max(0, int(campaign.data().history.size()) - 1);
            break;
        case Action::Missions:
            if(arrivalActive()) {requestQuestAction();break;}
            if (screen == Screen::Hub && town.loaded()) {
                if (town.nearMission()) {
                    missionMenu = true;
                    town.stop();
                } else
                    walkingToMission = town.moveTo(town.mission);
            }
            break;
        case Action::CloseMissions:
            missionMenu = false;
            walkingToMission = false;
            town.stop();
            break;
        case Action::NewSeed:
            newSeed();
            error.clear();
            break;
        case Action::Hub:
            questDialogue_.clear();walkingToQuest_=false;
            resetPointerInput();
            missionMenu = walkingToMission = false;
            paused = false;
            town.stop();
            screen = Screen::Hub;
            resetArmed = false;
            error.clear();
            snapCamera();
            break;
        case Action::Pause:
            walkingToQuest_=false;
            paused = true;
            if (screen == Screen::Hub) {
                town.stop();
                walkingToMission = false;
            }
            break;
        case Action::Resume:
            paused = false;
            break;
        case Action::ReviewPowerupFight:case Action::ReviewPowerupBoss:
            if(run&&!paused&&run->visitPowerupReviewEncounter(action==Action::ReviewPowerupBoss)){resetPointerInput();accumulator=0;updateCamera(10);checkpoint();}
            break;
        case Action::UsePill:case Action::DropPill:
            if(run&&!paused&&!run->dead&&!run->finished&&!run->rewardOpen&&!run->shopOpen) {
                if(action==Action::UsePill)pillUseQueued_=true;else pillDropQueued_=true;
            }break;
        case Action::DropTrinket:
            if(run&&!paused&&!run->dead&&!run->finished&&!run->rewardOpen&&!run->shopOpen)trinketQueued_=true;
            break;
        case Action::UseActiveItem:
            if(run&&!paused&&!run->dead&&!run->finished&&!run->rewardOpen&&!run->shopOpen)activeQueued_=true;
            break;
        case Action::Dodge:
            if (run && !paused && !run->rewardOpen && !run->shopOpen)
                dodgeQueued_ = true;
            break;
        case Action::Dynamite:
            if (run && !paused && !run->dead && !run->rewardOpen && !run->shopOpen) {
                resetPointerInput();
                placeDynamiteQueued_ = true;
            }
            break;
        case Action::DynamiteMode:
            // Retired action ID: ordinary dynamite is always placed at the feet.
            break;
        case Action::Interact:
            if (run && !paused && !run->rewardOpen && !run->shopOpen)
                interactQueued_ = true;
            break;
        case Action::Retreat:
            finish(EndReason::Retreat);
            break;
        case Action::BuyShop0:
        case Action::BuyShop1:
        case Action::BuyShop2:
        case Action::BuyShop3:
            if (run && !paused && run->buyShop(int(action) - int(Action::BuyShop0)))
                checkpoint();
            break;
        case Action::CloseShop:
            if (run) {
                run->closeShop();
                resetPointerInput();
            }
            break;
        case Action::Quit:
            close();
            break;
        case Action::Reward0:
        case Action::Reward1:
            if (run) {
                run->chooseReward(int(action) - int(Action::Reward0));
                checkpoint();
            }
            break;
        case Action::Previous:
            historyIndex = std::max(0, historyIndex - 1);
            break;
        case Action::Next:
            historyIndex = std::min(int(campaign.data().history.size()) - 1, historyIndex + 1);
            break;
        case Action::Reset:
            if (resetArmed) {
                campaign.reset();
                if(activeHub==HubKind::Redstone)ArrivalQuest::begin(campaign);
                resetArmed = false;
            } else
                resetArmed = true;
            break;
        default:
            break;
        }
        if (action != Action::None && action != Action::AudioTest && action != Action::Dodge &&
            action != Action::Interact)
            audioCues.push(AudioCueKind::UI);
    } catch (const std::exception &e) {
        error = e.what();
        // Keep a failed briefing or departure write retryable in its own dialogue.
        paused = !(signalJourney() && screen==Screen::Hub && questDialogueOpen());
    }
}
const RunSummary *Game::inspectedHistory() const {
    const auto &h = campaign.data().history;
    return historyIndex >= 0 && size_t(historyIndex) < h.size() ? &h[size_t(historyIndex)] : nullptr;
}
void Game::debugInput() {
    const bool signalTools=signalToolsEnabled();
    if(exhibition&&!shortDevelopment()&&!signalTools)return;
    if (IsKeyPressed(KEY_F1)) {
        debug = !debug;
        if (!debug) {
            collisionDebug = slow = debugPanelOpen = false;
            if (run)
                run->godMode = false;
        }
    }
    if (!debug)
        return;
    if (IsKeyPressed(KEY_GRAVE))
        debugPanelOpen = !debugPanelOpen;
    if (IsKeyPressed(KEY_F10))
        collisionDebug = !collisionDebug;
    if (IsKeyPressed(KEY_LEFT_BRACKET))
        selectedItem = (selectedItem + int(defaultMechanics()->items().size()) - 1) % int(defaultMechanics()->items().size());
    if (IsKeyPressed(KEY_RIGHT_BRACKET))
        selectedItem = (selectedItem + 1) % int(defaultMechanics()->items().size());
    if (!run)
        return;
    const bool shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    if (shift && IsKeyPressed(KEY_B)) {
        run->dynamite = MaxDynamite;
        run->dynamiteCooldown = 0;
        run->debugNotice("CHEAT / dynamite refilled");
    }
    if (IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT))
        perform(shift ? Action::HealthDown : Action::DamageDown);
    if (IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD))
        perform(shift ? Action::HealthUp : Action::DamageUp);
    if (IsKeyPressed(KEY_HOME))
        perform(Action::ResetPlayer);
    if (IsKeyPressed(KEY_COMMA) || IsKeyPressed(KEY_PERIOD)) {
        const int count = int(monsterCatalog().size());
        selectedMonster = (selectedMonster + (IsKeyPressed(KEY_COMMA) ? count - 1 : 1)) % count;
        const auto &d = monsterCatalog()[size_t(selectedMonster)];
        run->debugNotice("TEST ENEMY / " + monsterIdText(d.id) + " / " + d.name);
    }
    if (IsKeyPressed(KEY_F4) && shift)
        run->spawnMonsterDebug(monsterCatalog()[size_t(selectedMonster)].id);
    if (IsKeyPressed(KEY_F2)) {
        if (shift)
            run->healDebug();
        else {
            run->godMode = !run->godMode;
            run->debugNotice(run->godMode ? "CHEAT / invincible ON" : "CHEAT / invincible OFF");
        }
    }
    if (IsKeyPressed(KEY_F3)) {
        if (shift) {
            run->clearRoomDebug();
            resetPointerInput();
        } else {
            run->killAll();
            run->debugNotice("CHEAT / enemies killed.");
        }
    }
    if (IsKeyPressed(KEY_F4) && !shift)
        run->spawnEnemies(20);
    if (IsKeyPressed(KEY_F5))
        run->spawnEnemies(100);
    if (IsKeyPressed(KEY_F6)) {
        if (shift) {
            run->keys += 3;
            run->debugNotice("CHEAT / added 3 keys");
        } else
            for (const auto &item:run->content->items())
                run->grant(item.id);
    }
    if (IsKeyPressed(KEY_F7) || IsKeyPressed(KEY_F12)) {
        if (IsKeyPressed(KEY_F7))
            run->startBoss();
        else
            run->jumpDebug(shift ? run->room : (run->room + 1) % run->arena.roomCount(), shift);
        resetPointerInput();
        accumulator = 0;
        paused = false;
        snapCamera();
    }
    // Developer traversal is useful in the review. Never fake a story victory or rescue.
    if (!signalTools && IsKeyPressed(KEY_F8)) {
        run->finishDebug(true);
        finish(EndReason::Victory);
        return;
    }
    if (IsKeyPressed(KEY_F9)) {
        run->finishDebug(false);
        finish(EndReason::Death);
        return;
    }
    if (IsKeyPressed(KEY_F11))
        run->startStress();
    if (IsKeyPressed(KEY_I)) {
        if (shift && shortDevelopment() && run->arena.isCanyonFloor()) {
            if (!CanyonMap::ownsMineMap(*run))
                run->grant(CanyonMap::ProspectorKey);
            run->debugNotice(!CanyonMap::ownsMineMap(*run) ? "TEST / NO ROOM FOR PROSPECTOR'S KEY" :
                             mineMapActive() ? "TEST / PROSPECTOR'S KEY / M FOR MINE ENTRANCES" :
                                               "TEST / PROSPECTOR'S KEY / MINE MARKERS DISABLED");
        } else
            run->grant(run->content->items()[size_t(selectedItem)%run->content->items().size()].id);
    }
    if (IsKeyPressed(KEY_V))
        for (int i = 0; i < 5; ++i)
            run->grant(run->content->items()[run->rewardRng.bounded(uint32_t(run->content->items().size()))].id);
    if (IsKeyPressed(KEY_P))
        paused = !paused;
    if (IsKeyPressed(KEY_O))
        slow = !slow;
    if (!signalTools && IsKeyPressed(KEY_M) && (!run->arena.isCanyonJunction() || IsKeyDown(KEY_LEFT_CONTROL))) {
        run->rescued = true;
        run->checkpointNeeded = true;
    }
}
Vector3 Game::cameraOffset() const {
    const float radius = camera.projection==CAMERA_ORTHOGRAPHIC ? 44.6f : length(CameraOffset) * cameraZoom_;
    const float horizontal = radius * std::cos(cameraPitch_);
    return {horizontal * std::cos(cameraYaw_), radius * std::sin(cameraPitch_),
            horizontal * std::sin(cameraYaw_)};
}
Vector3 Game::cameraFocus() const {
    const auto position = run ? run->player.position : town.player.position;
    if (run && camera.projection==CAMERA_ORTHOGRAPHIC) {
        const auto motion=horizontal(run->player.velocity);
        return length(motion)>.001f ? add(position,mul(unit(motion),.63f)) : position;
    }
    const float framing = std::sqrt(8.0f) * cameraZoom_;
    return sub(position, {framing * std::cos(cameraYaw_), .85f, framing * std::sin(cameraYaw_)});
}
void Game::updateCameraInput(float dt) {
    const float step=std::clamp(dt,0.f,.1f);
    const float orbit=float(IsKeyDown(KEY_R))-float(!exhibition&&IsKeyDown(KEY_Q));
    const float tilt=float(IsKeyDown(KEY_INSERT))-float(IsKeyDown(KEY_DELETE));
    const float zoom=float(IsKeyDown(KEY_PAGE_UP))-float(IsKeyDown(KEY_PAGE_DOWN));
    cameraYaw_=std::remainder(cameraYaw_+orbit*1.5f*step,2*PI);
    cameraPitch_=std::clamp(cameraPitch_+tilt*.8f*step,MinCameraPitch,MaxCameraPitch);
    cameraZoomTarget_=std::clamp(cameraZoomTarget_*std::exp(-zoom*step),MinCameraZoom,MaxCameraZoom);
    if(orbit!=0||tilt!=0)camera.position=add(camera.target,cameraOffset());
    const bool over = pointerOverControls();
    if (!over) {
        const float wheel = std::clamp(GetMouseWheelMoveV().y, -20.0f, 20.0f);
        cameraZoomTarget_ =
            std::clamp(cameraZoomTarget_ * std::exp(-wheel * .12f), MinCameraZoom, MaxCameraZoom);
    }
    const auto mouse = GetMousePosition();
    if (!IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
        cameraDragging_ = false;
    if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
        cameraDragging_ = !over;
        cameraDragPosition_ = mouse; // Pressing starts a gesture without jumping to the cursor.
    }
    if (cameraDragging_) {
        cameraYaw_ = std::remainder(cameraYaw_ - (mouse.x - cameraDragPosition_.x) * .006f, 2 * PI);
        cameraPitch_ = std::clamp(cameraPitch_ + (mouse.y - cameraDragPosition_.y) * .004f, MinCameraPitch,
                                  MaxCameraPitch);
        // Apply the angle before movement and picking so WASD and clicks use the current view.
        camera.position = add(camera.target, cameraOffset());
    }
    cameraDragPosition_ = mouse;
}
namespace {
void updateOrthoSpan(Camera3D &camera,float zoom) {
    if (camera.projection!=CAMERA_ORTHOGRAPHIC) return;
    const float aspect=float(std::max(1,viewWidth()))/std::max(1,viewHeight());
    // Align the saved 165% GDS preset with Dust Devils' default framing.
    camera.fovy=std::max(21.6f,17.4f/aspect)*1.65f*zoom;
}
}
void Game::snapCamera() {
    updateOrthoSpan(camera,cameraZoom_);
    camera.target = cameraFocus();
    camera.position = add(camera.target, cameraOffset());
}
void Game::updateCamera(float dt) {
    if (!run && !town.loaded())
        return;
    cameraZoom_ += (cameraZoomTarget_ - cameraZoom_) * (1 - std::exp(-12 * dt));
    updateOrthoSpan(camera,cameraZoom_);
    const float follow=camera.projection==CAMERA_ORTHOGRAPHIC ? 7.5f : 5.f;
    const Vector3 target = cameraFocus();
    if(distance(target,camera.target)>80)camera.target=target; // A mine transition is not a camera flight across the map.
    else camera.target = add(camera.target, mul(sub(target, camera.target), 1 - std::exp(-follow * dt)));
    camera.position = add(camera.target, cameraOffset());
}
bool Game::pointerOverControls(Vector2 mouse) const {
    if(tales.open||canyonMap.open)return true;
    if(balanceOpen)return true;
    if(controlsOpen||buildOpen||journalVisible()||letterVisible())return true;
    const float x = mouse.x * 1280.0f / float(viewWidth());
    const float y = mouse.y * 800.0f / float(viewHeight());
    if(reviewStoryModel>=0&&x>=420&&x<=860&&y>=82&&y<=155)return true;
    if (screen == Screen::Expedition && run && run->shopOpen)
        return true;
    if (x >= 1040 && x <= 1256 && y >= 2 && y <= 20)
        return true;
    if(screen==Screen::Hub&&!signalJourney()&&x>=24&&x<=202&&y>=636&&y<=668)return true;
    if(screen==Screen::Hub&&signalJourney())
        return (canBrowseTales()&&x>=1032&&x<=1256&&y>=701&&y<=762) || questDialogueOpen() || paused || (x>=24&&x<=514&&y>=24&&y<=106) ||
               (x>=24&&x<=544&&y>=701&&y<=762);
    if (screen == Screen::Hub)
        return questDialogueOpen()||sleeping()||(arrivalActive()&&x>=880&&x<=1256&&y>=30&&y<=257)||
               missionMenu || paused || (x >= 24 && x <= 410 && y >= 24 && y <= 122) ||
               (x >= 24 && x <= 700 && y >= 700) || (x >= 856 && x <= 1256 && y >= 646) ||
               (debug && debugPanelOpen && x >= 24 && x <= 480 && y >= 140 && y <= 245);
    const auto over=[&](Rectangle r){return CheckCollisionPointRec({x,y},r);};
    const bool live=run&&!paused&&!run->dead&&!run->rewardOpen&&!run->shopOpen;
    const bool basin=run&&run->arena.isCanyonJunction();
    if(live&&basin&&(CheckCollisionPointRec(mouse,CanyonMap::mini(viewWidth(),viewHeight())) ||
                     (run->activeItem&&CheckCollisionPointRec(mouse,CanyonMap::active(viewWidth(),viewHeight()))) ||
                     CheckCollisionPointRec(mouse,CanyonMap::shortcut(viewWidth(),viewHeight(),*run))))return true;
    return (!exhibition&&run&&(run->surveyTutorial||run->testimony())&&x>=964&&x<=1256&&y>=22&&y<=153)||
           (exhibition&&!exhibition->canyonJunction&&run&&run->stats.duration<35&&x>=964&&x<=1256&&y>=22&&y<=153)||
           (live&&(((reviewActives||reviewTrinkets)&&over(expeditionHud::categoryReview(reviewActives&&run->activeReviewCollected>=2&&run->roomClear)))||(run->powerupReview&&over(expeditionHud::categoryReview(run->roomClear&&run->powerupReview->collected==4)))||
               (run->pills.held&&(over(expeditionHud::PillUse)||over(expeditionHud::PillDrop)))||(run->heldTrinket&&over(expeditionHud::Trinket))||(!basin&&run->activeItem&&over(expeditionHud::Active))||
               (basin?CheckCollisionPointRec(mouse,CanyonMap::dodge(viewWidth(),viewHeight())):over(expeditionHud::Dodge))||
               (ownedItemTypes()>0&&over(expeditionHud::items(ownedItemTypes(),basin)))))||
           (!exhibition && x >= 1040 && x <= 1256 && y >= 170 && y <= 362) ||
           (debug && debugPanelOpen && x >= 24 && x <= 539 && y >= 133 && y <= 592);
}
int Game::ownedItemTypes() const {
    int count=0;
    if(run)for(const auto &item:run->content->items())count+=run->itemStacks(item.id)>0;
    return count;
}
std::string Game::expeditionNotice() const {
    if(!run)return {};
    if(run->carriedBomb())return "LIT BOMB / THROW OR PLACE";
    if(const auto warning=run->demolitionWarning();!warning.empty())return warning;
    if(const auto prompt=run->canoePrompt();!prompt.empty())return prompt;
    const bool visible=run->messageTime>0&&
        (run->messageKind==MessageKind::Notice||
         (run->messageKind==MessageKind::Debug&&debug&&debugPanelOpen));
    if(rourkeReleased()) {
        const auto site=run->expedition.storyAt(run->floor,Journey::Signal);
        if(site==StoryRoom::Blockade&&run->storySeen()&&run->canUseFloorExit())
            return "Take the exit to bring the wagon home.";
        if(site==StoryRoom::Homestead&&run->storySeen()&&run->canUseFloorExit())
            return "Take the exit to bring the walkers home.";
        if(site==StoryRoom::SignalMast&&run->storySeen()&&run->canUseFloorExit())
            return "Reply recorded. Return to Fort Mercy at the exit.";
        if(canExamineStory(*run))return "E   "+run->nearbyInteraction();
        if(visible)return run->message;
        if(!run->roomClear)return run->floor==0?"Clear the area.     Hold RMB to fire     Space to dodge":"";
        if(!run->storySeen()) {
            if(run->room==run->storyRoomIndex())switch(site) {
            case StoryRoom::SpareWheel:return "Fit the spare wheel.";
            case StoryRoom::WhiteStake:return "Read the folded survey.";
            case StoryRoom::OilFreight:return "Give Tom the oil order.";
            case StoryRoom::Blockade:return "Wave Tom through.";
            case StoryRoom::DrainCamp:return "Listen at the camp pipe.";
            case StoryRoom::PumpDrain:return "Answer the knocks.";
            case StoryRoom::ShaftLadder:return "Try the bottom rung.";
            case StoryRoom::Homestead:return "Speak to Tom by the wagon.";
            case StoryRoom::SignalCamp:return "Walk up to the papers.";
            case StoryRoom::BlindBend:return "Stand on the pump step.";
            case StoryRoom::SignalCutting:return "Approach the crew's signal card.";
            case StoryRoom::SignalMast:return "Walk to the signal mast.";
            default:break;
            }
            return std::string("Find ")+storyRoomName(site)+"     M  Map     J  Journal";
        }
        if(run->canUseFloorExit())return {};
        return run->bossKilled?"Head back to the exit.     M  Map":"Find the guardian.     M  Map     J  Journal";
    }
    if(visible)return run->message;
    if(hubCanyon() && run->surveyTutorial) {
        if(run->surveyRecovered)return "Return to Fort Mercy at the lantern. Press L to reread the letter.";
        if(run->room==run->finalRoom())return "Approach the leather case and press E to recover the records.";
        if(!run->roomClear)return "Hold the right mouse button to shoot. Press Space to dodge.";
        return "Use WASD to move. Follow the trail to the survey camp. Press M for the map.";
    }
    if(hubCanyon() && !run->storySeen())
        return std::string("Press E near the evidence at ")+storyRoomName(run->expedition.storyAt(run->floor))+"   /   J  Journal";
    return run->demolitionHint();
}
Game::Menu Game::menuContext() const {
    if(exhibition&&(exhibition->title||exhibition->confirmRestart))return Menu::Summary;
    if(balanceOpen)return Menu::Balance;
    if(run&&run->dead&&canRetryExpedition())return Menu::Death;
    if(controlsOpen)return Menu::Controls;
    if(buildOpen)return Menu::Build;
    if(journalVisible())return Menu::Journal;
    if(letterVisible())return Menu::Letter;
    if(screen==Screen::Hub&&questDialogueOpen())return Menu::Dialogue;
    if(paused)return screen==Screen::Hub?Menu::HubPause:Menu::ExpeditionPause;
    if(screen==Screen::Hub&&missionMenu)return Menu::Missions;
    if(screen==Screen::Expedition&&run&&!run->dead) {
        if(run->shopOpen)return Menu::Shop;
        if(run->rewardOpen)return Menu::Reward;
    }
    if(screen==Screen::History)return Menu::History;
    if(screen==Screen::Summary)return Menu::Summary;
    return Menu::None;
}
std::vector<Action> Game::menuActions() const {
    if(exhibition&&!balanceOpen) {
        if(controlsOpen)return {Action::CloseControls};
        if(exhibition->confirmRestart)return {Action::ExhibitionCancel,Action::ExhibitionTitle};
        if(exhibition->title)return {Action::ExhibitionPlay,Action::Controls,Action::AudioMute,Action::ExhibitionFullscreen,Action::ExhibitionTrailer};
        if((run&&run->dead)||screen==Screen::Summary) {
            if(hubCanyon())return {Action::ExhibitionRestart,Action::Hub,Action::Quit};
            if(canyonExpedition())return {Action::ExhibitionRestart,Action::Quit};
            return {Action::ExhibitionRestart,Action::ExhibitionTitle,Action::ExhibitionTrailer};
        }
        if(paused) {
            if(signalJourney()&&run&&run->finished)return {Action::Resume,Action::Quit};
            std::vector<Action> actions{Action::Resume,Action::Controls,Action::AudioMute,Action::ExhibitionFullscreen,Action::ExhibitionNewVisitor,Action::ExhibitionTrailer};
            if(canyonExpedition())actions={Action::Resume,Action::Controls,Action::AudioMute,Action::ExhibitionFullscreen,Action::Quit};
            if(hubCanyon())actions.push_back(Action::Retreat);
            if(shortDevelopment())actions.insert(actions.end(),{Action::OpenOverridesEditor,Action::DevelopmentFpsDown,Action::DevelopmentFpsUp,Action::DevelopmentFpsUncapped});
            return actions;
        }
    }
    const auto context=menuContext();
    if(context==Menu::Balance) {
        std::vector<Action> actions{Action::CloseBalance,Action::BalanceWorldTab,Action::BalanceShootingTab,Action::BalanceCombatTab,Action::BalanceEnemiesTab,Action::BalanceRewardsTab};
        if(balanceEnemiesOpen){actions.push_back(Action::BalanceChasersTab);actions.push_back(Action::BalancePooterTab);actions.push_back(Action::BalanceMonstroTab);}
        if(balanceRewardsOpen)actions.push_back(Action::BalanceShopTab);
        if(balanceRewardsOpen&&balanceShopOpen&&!balanceGrabBagOpen&&!balanceBatteryOpen&&!balanceCoinDonationOpen&&!balanceKeeperOpen&&!balanceShopStockOpen&&!balanceShopKeyOpen&&!balanceShopBombOpen) {
            actions.push_back(Action::BalanceShopRedHeartTab);actions.push_back(Action::BalanceShopSoulHeartTab);
        }
        if(balanceRewardsOpen&&balanceShopOpen){actions.push_back(Action::BalanceGrabBagTab);actions.push_back(Action::BalanceBatteryTab);actions.push_back(Action::BalanceKeeperTab);actions.push_back(Action::BalanceCoinDonationTab);}
        const std::vector<Action> page=balanceRewardsOpen&&balanceGoldenChestsOpen&&balanceLatchKeyOpen&&!balanceShopOpen&&!balancePropsOpen&&!balanceRoomHeartsOpen?
            std::vector<Action>{Action::ToggleLatchKeyAvailable,Action::LatchLuckDown,Action::LatchLuckUp,Action::LatchKeysDown,Action::LatchKeysUp,Action::LatchSoulDown,Action::LatchSoulUp,Action::ResetLatchKey,Action::BalanceGoldenChestsTab}:
            balanceRewardsOpen&&balanceGoldenChestsOpen&&balanceSqueezyOpen&&!balanceShopOpen&&!balancePropsOpen&&!balanceRoomHeartsOpen?
            std::vector<Action>{Action::BalanceGoldenChestsTab,Action::ToggleSqueezyAvailable,Action::SqueezyDown,Action::SqueezyUp,Action::SqueezyHeartsDown,Action::SqueezyHeartsUp,Action::ResetSqueezy}:
            balanceRewardsOpen&&balanceGoldenChestsOpen&&balanceChestPoolOpen&&!balanceShopOpen&&!balancePropsOpen&&!balanceRoomHeartsOpen?
            std::vector<Action>{Action::BalanceGoldenChestsTab,Action::ToggleChestPoolHistory}:
            balanceRewardsOpen&&balanceGoldenChestsOpen&&balanceHangerOpen&&!balanceShopOpen&&!balancePropsOpen&&!balanceRoomHeartsOpen?
            std::vector<Action>{Action::BalanceGoldenChestsTab,Action::ToggleHangerAvailable,Action::HangerDown,Action::HangerUp,Action::ResetHanger}:
            balanceRewardsOpen&&balanceGoldenChestsOpen&&!balanceShopOpen&&!balancePropsOpen&&!balanceRoomHeartsOpen?
            std::vector<Action>{Action::BalanceClearHeartsTab,Action::BalanceRoomHeartsTab,Action::ToggleGoldenChests,Action::GoldenChestCostDown,Action::GoldenChestCostUp,Action::ResetGoldenChests,Action::ToggleWoodenChestLoot,Action::BalanceHangerTab,Action::BalanceChestPoolTab,Action::BalanceSqueezyTab,Action::BalanceLatchKeyTab}:
            balanceRewardsOpen&&balanceShopOpen&&balanceGrabBagOpen?
            std::vector<Action>{Action::ToggleGrabBags,Action::ToggleBagGoldenKeys,Action::GrabBagPriceDown,Action::GrabBagPriceUp,Action::BagBombFuseDown,Action::BagBombFuseUp,Action::BagBombMovementDown,Action::BagBombMovementUp,Action::ResetGrabBags}:
            balanceRewardsOpen&&balanceShopOpen&&balanceBatteryOpen?
            std::vector<Action>{Action::ToggleBatteries,Action::BatteryChargeDown,Action::BatteryChargeUp,Action::BatteryPriceDown,Action::BatteryPriceUp,Action::ResetBatteries}:
            balanceRewardsOpen&&balanceShopOpen&&balanceCoinDonationOpen&&balanceShopProgressOpen?
            std::vector<Action>{Action::BalanceCoinDonationTab,Action::ShopLevelDown,Action::ShopLevelUp,Action::ShopLevelEarned,Action::ApplyMapChanges}:
            balanceRewardsOpen&&balanceShopOpen&&balanceCoinDonationOpen?
            std::vector<Action>{Action::BalanceShopProgressTab,Action::ToggleCoinDonation,Action::ToggleDonationDestruction,Action::DonationCycleDown,Action::DonationCycleUp,Action::DonationJamDown,Action::DonationJamUp,Action::CycleDonationOutcome,Action::ResetCoinDonation}:
            balanceRewardsOpen&&balanceShopOpen&&balanceKeeperOpen?
            std::vector<Action>{Action::BalanceClearHeartsTab,Action::BalanceRoomHeartsTab,Action::ToggleKeeperDestruction,Action::ToggleKeeperRewards,Action::CycleKeeperOutcome,Action::ResetKeeper}:
            balanceRewardsOpen&&balanceShopOpen&&balanceShopStockOpen?
            std::vector<Action>{Action::BalanceClearHeartsTab,Action::BalanceRoomHeartsTab,Action::BalanceShopStockTab,Action::BalanceShopHeartTab,Action::BalanceShopKeyTab,Action::BalanceShopBombTab,
                Action::ToggleShopVariation,Action::ShopUpgradePriceDown,Action::ShopUpgradePriceUp,Action::ToggleSteamSaleDiscounts,Action::ResetShopUpgradePrice,Action::CycleShopCollectiblePool,Action::ApplyMapChanges}:
            balanceRewardsOpen&&balanceShopOpen?
            std::vector<Action>{Action::BalanceClearHeartsTab,Action::BalanceRoomHeartsTab,Action::BalanceShopStockTab,Action::BalanceShopHeartTab,Action::BalanceShopKeyTab,Action::BalanceShopBombTab,
                (balanceShopSoulHeartOpen||balanceShopBombOpen)?Action::ToggleShopVariation:balanceShopKeyOpen?Action::ToggleShopKey:Action::ToggleShopHeart,
                balanceShopSoulHeartOpen?Action::ShopSoulHeartPriceDown:balanceShopBombOpen?Action::ShopBombPriceDown:balanceShopKeyOpen?Action::ShopKeyPriceDown:Action::ShopHeartPriceDown,
                balanceShopSoulHeartOpen?Action::ShopSoulHeartPriceUp:balanceShopBombOpen?Action::ShopBombPriceUp:balanceShopKeyOpen?Action::ShopKeyPriceUp:Action::ShopHeartPriceUp,
                balanceShopSoulHeartOpen?Action::ResetShopSoulHeartPrice:balanceShopBombOpen?Action::ResetShopBombPrice:balanceShopKeyOpen?Action::ResetShopKeyPrice:Action::ResetShopHeartPrice,Action::ApplyMapChanges}:
            balanceRewardsOpen&&balancePropsOpen?
            std::vector<Action>{Action::BalanceClearHeartsTab,Action::BalanceRoomHeartsTab,Action::PropsOff,Action::PropsSource,Action::PropsTest,Action::FireDamageDown,Action::FireDamageUp,Action::TogglePropRewards,Action::ApplyMapChanges}:
            balanceRewardsOpen&&balanceRoomHeartsOpen&&balanceSacrificeOpen?
            std::vector<Action>{Action::BalanceRoomHeartsTab,Action::ToggleSacrificeRooms,Action::ToggleSacrifice,Action::SacrificeCostDown,Action::SacrificeCostUp,Action::ResetSacrifice,Action::ApplyMapChanges}:
            balanceRewardsOpen&&balanceRoomHeartsOpen&&balanceBeggarOpen&&balanceBeggarExplosionsOpen?
            std::vector<Action>{Action::BalanceBeggarTab,Action::ToggleBeggarDestruction,Action::ToggleBeggarBlastRewards,Action::CycleBeggarBlastOutcome,Action::ResetBeggarExplosions}:
            balanceRewardsOpen&&balanceRoomHeartsOpen&&balanceBeggarOpen?
            std::vector<Action>{Action::BalanceRoomHeartsTab,Action::ToggleCoinBeggar,Action::BeggarCostDown,Action::BeggarCostUp,Action::BeggarCycleDown,Action::BeggarCycleUp,Action::CycleBeggarOutcome,Action::ResetCoinBeggar,Action::BalanceBeggarExplosionsTab}:
            balanceRewardsOpen&&balanceRoomHeartsOpen?
            std::vector<Action>{Action::BalanceClearHeartsTab,Action::BalanceRoomHeartsTab,Action::RoomHeartsOff,Action::RoomHeartsSource,Action::RoomHeartsTest,Action::ToggleSecretRooms,Action::ToggleSuperSecretRooms,Action::BalanceSacrificeTab,Action::BalanceBeggarTab,Action::BalancePropsTab,Action::ApplyMapChanges}:
            balanceRewardsOpen?
            std::vector<Action>{Action::BalanceClearHeartsTab,Action::BalanceRoomHeartsTab,Action::BalanceGoldenChestsTab,Action::ToggleRedHeartRewards,Action::ToggleCoinRewards,Action::ToggleChestRewards,Action::ToggleKeyRewards,Action::ToggleBombRewards,Action::RewardLuckDown,Action::RewardLuckUp,Action::ResetRewardLuck,Action::HeartAppearanceDown,Action::HeartAppearanceUp,Action::ResetHeartAppearance}:
            balanceCombatOpen&&balanceDoorsOpen?
            std::vector<Action>{Action::BalanceDamageHealthTab,Action::BalanceBombsTab,Action::BalanceDoorsTab,Action::DoorKeyCostDown,Action::DoorKeyCostUp,Action::ToggleSourceRoomLocks,Action::ApplyMapChanges,Action::ResetKeyedDoors}:
            balanceCombatOpen&&balanceBombsOpen?
            std::vector<Action>{Action::BalanceDamageHealthTab,Action::BalanceBombsTab,Action::BalanceDoorsTab,Action::BombFuseDown,Action::BombFuseUp,Action::BombRadiusDown,Action::BombRadiusUp,Action::BombDamageDown,Action::BombDamageUp,Action::BombSelfDamageDown,Action::BombSelfDamageUp,Action::ToggleRockBlastShielding,Action::ResetInventoryBombs}:
            balanceCombatOpen?
            std::vector<Action>{Action::BalanceDamageHealthTab,Action::BalanceBombsTab,Action::BalanceDoorsTab,Action::CombatDamageDown,Action::CombatDamageUp,Action::RegularHealthDown,Action::RegularHealthUp,Action::ResetCombat}:
            balanceEnemiesOpen&&balanceMonstroOpen&&balanceBossRewardOpen?
            std::vector<Action>{Action::SelectBreakfastReward,Action::SelectScrewReward,Action::ScrewTearsDown,Action::ScrewTearsUp,Action::ScrewShotDown,Action::ScrewShotUp,Action::ResetScrew,Action::ApplyMapChanges}:
            balanceEnemiesOpen&&balanceMonstroOpen?
            std::vector<Action>{Action::CycleBossTuning,Action::SelectSeededBosses,Action::SelectLegacyBoss,Action::ToggleMonstro,Action::ToggleDuke,Action::MonstroHealthDown,Action::MonstroHealthUp,Action::MonstroMovementDown,Action::MonstroMovementUp,Action::MonstroShotDown,Action::MonstroShotUp,Action::ResetMonstro,Action::BalanceBossRewardTab,Action::ApplyMapChanges}:
            balanceEnemiesOpen&&balanceAttackFlyOpen?
            std::vector<Action>{Action::AttackFlyMovementDown,Action::AttackFlyMovementUp,Action::AttackFlyMovementReset,Action::BalanceFullFlyTab}:
            balanceEnemiesOpen&&balanceFrowningOpen?
            std::vector<Action>{Action::FrowningMovementDown,Action::FrowningMovementUp,Action::FrowningMovementReset,Action::BalanceChasersTab}:
            balanceEnemiesOpen&&balanceRoundWormOpen?
            std::vector<Action>{Action::RoundWormCycleDown,Action::RoundWormCycleUp,Action::RoundWormShotDown,Action::RoundWormShotUp,Action::ResetRoundWorm,Action::BalanceFullFlyTab}:
            balanceEnemiesOpen&&balanceFullFlyOpen?
            std::vector<Action>{Action::FullFlyMovementDown,Action::FullFlyMovementUp,Action::FullFlyShotDown,Action::FullFlyShotUp,Action::ResetFullFly,Action::BalanceRoundWormTab,Action::BalanceAttackFlyTab}:
            balanceEnemiesOpen&&balancePooterOpen?
            std::vector<Action>{Action::PooterMovementDown,Action::PooterMovementUp,Action::PooterShotDown,Action::PooterShotUp,Action::PooterDelayDown,Action::PooterDelayUp,Action::ResetPooter}:
            balanceEnemiesOpen?
            std::vector<Action>{Action::BalanceFrowningTab,Action::BalanceFullFlyTab,Action::GaperMovementDown,Action::GaperMovementUp,Action::GaperMovementReset,Action::SpiderMovementDown,Action::SpiderMovementUp,Action::SpiderMovementReset}:
            balanceShootingOpen&&balancePillsOpen&&balanceTemperanceOpen&&balanceBloodExplosionsOpen?
            std::vector<Action>{Action::BalancePillsTab,Action::BalanceTemperanceTab,Action::ToggleBloodDestruction,Action::ToggleBloodExplosionRewards,Action::CycleBloodExplosionOutcome,Action::ResetBloodExplosions}:
            balanceShootingOpen&&balancePillsOpen&&balanceTemperanceOpen&&balanceBloodRewardsOpen?
            std::vector<Action>{Action::BalancePillsTab,Action::BalanceBloodExplosionsTab,Action::BalanceBloodRewardsTab,Action::BloodPayoutDown,Action::BloodPayoutUp,Action::BloodBagDown,Action::BloodBagUp,Action::IvCooldownDown,Action::IvCooldownUp,Action::CycleBloodOutcome,Action::ResetTemperance}:
            balanceShootingOpen&&balancePillsOpen&&balanceTemperanceOpen?
            std::vector<Action>{Action::BalancePillsTab,Action::BalanceBloodExplosionsTab,Action::BalanceBloodRewardsTab,Action::CardPriceDown,Action::CardPriceUp,Action::BloodCostDown,Action::BloodCostUp,Action::BloodCycleDown,Action::BloodCycleUp,Action::BloodBreakDown,Action::BloodBreakUp,Action::ResetTemperance}:
            balanceShootingOpen&&balancePillsOpen?
            std::vector<Action>{Action::BalanceTemperanceTab,Action::PurseCountDown,Action::PurseCountUp,Action::PillStrengthDown,Action::PillStrengthUp,Action::CyclePillBinding,Action::ResetPills}:
            balanceShootingOpen&&balanceTrinketOpen?
            std::vector<Action>{Action::BalanceTreasureTab,Action::CancerDown,Action::CancerUp,Action::WhipDown,Action::WhipUp,Action::ToggleTrinketRewards,Action::CycleTrinketBinding,Action::ResetTrinkets}:
            balanceShootingOpen&&balanceActiveOpen&&balanceBookOpen?
            std::vector<Action>{Action::BalanceTreasureTab,Action::BalanceActiveTab,Action::BookDurationDown,Action::BookDurationUp,Action::BookRechargeDown,Action::BookRechargeUp,Action::CycleActiveBinding,Action::ResetBook}:
            balanceShootingOpen&&balanceActiveOpen?
            std::vector<Action>{Action::BalanceTreasureTab,Action::BalanceBookTab,Action::YumHealingDown,Action::YumHealingUp,Action::YumRechargeDown,Action::YumRechargeUp,Action::CycleActiveBinding,Action::ResetYumHeart}:
            balanceShootingOpen&&balanceFamiliarOpen&&balanceHaloOpen?
            std::vector<Action>{Action::BalanceTreasureTab,Action::BalanceFamiliarTab,Action::HaloSpeedDown,Action::HaloSpeedUp,Action::HaloRadiusDown,Action::HaloRadiusUp,Action::HaloContactDown,Action::HaloContactUp,Action::ResetHalo}:
            balanceShootingOpen&&balanceFamiliarOpen?
            std::vector<Action>{Action::BalanceTreasureTab,Action::BalanceHaloTab,Action::BobbyMovementDown,Action::BobbyMovementUp,Action::BobbyIntervalDown,Action::BobbyIntervalUp,Action::BobbyDamageDown,Action::BobbyDamageUp,Action::BobbyShotDown,Action::BobbyShotUp,Action::ResetBrotherBobby}:
            balanceShootingOpen&&balanceTreasureOpen&&balanceMomsEyeOpen?
            std::vector<Action>{Action::MomsEyeChanceDown,Action::MomsEyeChanceUp,Action::RewardLuckDown,Action::RewardLuckUp,Action::ResetMomsEye,Action::BalanceTreasureTab}:
            balanceShootingOpen&&balanceTreasureOpen?
            std::vector<Action>{Action::BalanceMomsEyeTab,Action::BalanceTrinketTab,Action::BalanceActiveTab,Action::BalanceFamiliarTab,Action::ToggleTreasureUpgrade,Action::SadOnionDown,Action::SadOnionUp,Action::ResetSadOnion,Action::CycleTreasureCollectiblePool,Action::CricketHeadDown,Action::CricketHeadUp,Action::ResetCricketHead,Action::ApplyMapChanges}:
            balanceShootingOpen?
            std::vector<Action>{Action::BalancePillsTab,Action::BalanceTreasureTab,Action::TearsDown,Action::TearsUp,Action::ShotSpeedDown,Action::ShotSpeedUp,Action::RangeDown,Action::RangeUp,Action::ResetShooting}:
            std::vector<Action>{Action::SpeedDown,Action::SpeedUp,Action::DefaultZoomDown,Action::DefaultZoomUp,Action::DefaultZoomCurrent,Action::DefaultZoomReset,
                Action::RoomSizeDown,Action::RoomSizeUp,Action::RoomMinDown,Action::RoomMinUp,Action::RoomMaxDown,Action::RoomMaxUp,Action::RoomRangeAuto,
                Action::RouteLengthDown,Action::RouteLengthUp,Action::ApplyMapChanges,Action::ToggleSourceCombatRoom,Action::ToggleSourceFloorContents,Action::ResetBalance};
        actions.insert(actions.end(),page.begin(),page.end());
        actions.insert(actions.end(),{Action::ExportBalance,Action::LoadBalance,Action::RememberBalance,Action::EditBalancePath});
        return actions;
    }
    if(context==Menu::Death)return {Action::RetryExpedition};
    if(context==Menu::Controls)return {Action::CloseControls};
    if(context==Menu::Build)return {Action::CloseBuild};
    if(context==Menu::Journal) {
        if(run&&run->awaitingOilOrder()) {
            if(proposedOil==OilOrder::Pending)return {Action::SaveOil,Action::SpendOil,Action::CloseJournal};
            return {Action::ConfirmOil,Action::SaveOil,Action::SpendOil,Action::CloseJournal};
        }
        if(rourkeReleased()||journalEntries().size()>1)return {Action::CloseJournal,Action::JournalPrevious,Action::JournalNext};
        return {Action::CloseJournal};
    }
    if(context==Menu::Letter)return {Action::CloseLetter};
    if(context==Menu::Dialogue && atDocument()) {
        if(reportChoice==Action::None)return {Action::DraftReport,Action::AmendReport,Action::QuestCancel};
        return {Action::SignReport,Action::DraftReport,Action::AmendReport,Action::QuestCancel};
    }
    if(context==Menu::Dialogue)return {Action::QuestNext,Action::QuestCancel};
    if(context==Menu::HubPause||context==Menu::ExpeditionPause) {
        std::vector<Action> result;result.reserve(32);
        result.push_back(Action::Resume);result.push_back(Action::Controls);result.push_back(Action::OpenBalance);
        if(screen==Screen::Hub) {
            if(signalJourney())return {Action::Resume,Action::Quit};
            else result.insert(result.end(),{Action::EditTown,Action::Quit,Action::TravelHub,
                secondaryTravelHub(activeHub)==HubKind::Redstone?Action::TravelRedstone:Action::TravelFrontier});
        } else result.insert(result.end(),{Action::InspectBuild,Action::Retreat,Action::Quit});
        result.insert(result.end(),{Action::MasterDown,Action::MasterUp,Action::EffectsDown,Action::EffectsUp,
            Action::AmbienceDown,Action::AmbienceUp,Action::MusicDown,Action::MusicUp,Action::AudioMute,
            Action::AudioTest,Action::VegetationLess,Action::VegetationMore,Action::CycleVisualStyle,
            Action::ToggleVisualHelpers,Action::ShotSizeLess,Action::ShotSizeMore});
        if(screen==Screen::Expedition) {
            result.push_back(Action::ToggleGroundDetail);
            if(debug&&run&&!run->dead)result.insert(result.end(),{Action::HealthDown,Action::HealthUp,
                Action::DamageDown,Action::DamageUp,Action::ResetPlayer});
        }
        result.push_back(Action::ToggleSandstorm);
        return result;
    }
    if(context==Menu::Missions) {
        std::vector<Action> result{Action::Launch,Action::ThemeSeeded,Action::ThemeMine,Action::ThemeCanyon,
            Action::NewSeed,Action::OpenBalance,Action::CycleExpeditionPacing};
        if(offeredTheme()==MissionTheme::Canyon)result.push_back(Action::ToggleCanyonRiver);
        result.push_back(Action::CloseMissions);
        return result;
    }
    if(context==Menu::Shop) {
        std::vector<Action> result;
        const int count=run->arena.rooms[size_t(run->room)].kind==RoomKind::Service?2:4;
        for(int i=0;i<count;++i)if(run->shopUnavailable(i).empty())result.push_back(Action(int(Action::BuyShop0)+i));
        result.push_back(Action::CloseShop);
        return result;
    }
    if(context==Menu::Reward)return {Action::Reward0,Action::Reward1,Action::CloseShop};
    if(context==Menu::History) {
        if(inspectedHistory())return {Action::Hub,Action::Previous,Action::Next};
        return {Action::Hub};
    }
    if(context==Menu::Summary) {
        if(signalJourney()&&lastSummary.reason==EndReason::Victory)return {Action::Hub};
        if(canRetryExpedition())return {Action::RetryExpedition,Action::Hub,Action::History};
        return {Action::Hub,Action::History};
    }
    return {};
}
Action Game::keyboardFocus() const {
    const auto actions=menuActions();
    if(actions.empty())return Action::None;
    return keyboardMenu_==menuContext()&&std::find(actions.begin(),actions.end(),keyboardFocus_)!=actions.end()
        ?keyboardFocus_:actions.front();
}
bool Game::updateMenuInput() {
    const auto actions=menuActions();
    keyboardFocus_=keyboardFocus();
    keyboardMenu_=menuContext();
    if(actions.empty())return false;
    menuArrowsHeld_=true;
    resetPointerInput();
    if(balanceOpen&&IsKeyPressed(KEY_ESCAPE)) {perform(Action::CloseBalance);return true;}
    if(buildOpen&&(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_TAB))) {perform(Action::CloseBuild);return true;}
    if(controlsOpen&&IsKeyPressed(KEY_ESCAPE)) {perform(Action::CloseControls);return true;}
    if(paused&&!controlsOpen&&IsKeyPressed(KEY_H)) {perform(Action::Controls);return true;}
    // Preserve journal/history page shortcuts; Tab still visits their buttons.
    if((journalVisible()&&!(run&&run->awaitingOilOrder()))||screen==Screen::History) {
        if(IsKeyPressed(KEY_LEFT)||IsKeyPressed(KEY_RIGHT)) {
            perform(journalVisible()?(IsKeyPressed(KEY_LEFT)?Action::JournalPrevious:Action::JournalNext):
                (IsKeyPressed(KEY_LEFT)?Action::Previous:Action::Next));
            return true;
        }
    }
    const auto pressed=[](int key){return IsKeyPressed(key)||IsKeyPressedRepeat(key);};
    int direction=0;
    if(pressed(KEY_TAB))direction=(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))?-1:1;
    else if(pressed(KEY_DOWN)||pressed(KEY_RIGHT))direction=1;
    else if(pressed(KEY_UP)||pressed(KEY_LEFT))direction=-1;
    if(direction) {
        const int at=int(std::find(actions.begin(),actions.end(),keyboardFocus_)-actions.begin());
        keyboardFocus_=actions[size_t((at+direction+int(actions.size()))%int(actions.size()))];
        return true;
    }
    if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)||IsKeyPressed(KEY_SPACE)) {
        perform(keyboardFocus_);
        return true;
    }
    return controlsOpen||buildOpen||balanceOpen;
}
std::optional<Vector2> Game::floorExitMarker() const {
    if(screen!=Screen::Expedition||!run||(run->arena.isCanyonJunction()&&!run->arena.isCanyonFloor())||run->dead||run->room!=run->finalRoom()||!run->roomClear||
        paused||controlsOpen||buildOpen||balanceOpen||journalVisible()||letterVisible()||run->shopOpen||run->rewardOpen)return std::nullopt;
    const auto projected=GetWorldToScreenEx(add(run->arena.exit,{0,4.2f,0}),camera,viewWidth(),viewHeight());
    // Clear of the title, minimap and bottom controls, including at close zoom.
    return Vector2{std::clamp(projected.x*1280.f/viewWidth(),150.f,850.f),
                   std::clamp(projected.y*800.f/viewHeight(),180.f,480.f)};
}
MissionTheme Game::offeredTheme() const {
    uint64_t seed = 0;
    const auto parsed = std::from_chars(seedText.data(), seedText.data() + seedText.size(), seed);
    if (parsed.ec != std::errc{} || parsed.ptr != seedText.data() + seedText.size())
        seed = 0;
    return resolveTheme(themeChoice, seed);
}
void Game::newSeed() {
    // Fresh offers each time the player returns, while retaining editable seeds
    // for replaying a particular mission layout.
    static Random seeds(uint64_t(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    seedText = std::to_string(seeds.next() % 1000000000);
}
void Game::updateHub(float dt) {
    if(updateQuest(dt))return;
    if (IsKeyPressed(KEY_F4)) {
        perform(Action::EditTown);
        return;
    }
    if (!signalJourney() && debug && IsKeyPressed(KEY_G)) {
        const bool set = campaign.data().world.flags.contains("something_followed");
        campaign.setFlag("something_followed", !set);
    }
    if (IsKeyPressed(KEY_H)) {
        perform(Action::History);
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (missionMenu)
            perform(Action::CloseMissions);
        else {
            paused = !paused;
            town.stop();
            walkingToMission = false;
            walkingToQuest_=false;
        }
    }
    if (missionMenu) {
        cameraDragging_ = false;
        for (int c = GetCharPressed(); c; c = GetCharPressed())
            if (c >= '0' && c <= '9' && seedText.size() < 20)
                seedText.push_back(char(c));
        if (IsKeyPressed(KEY_BACKSPACE) && !seedText.empty())
            seedText.pop_back();
        if (IsKeyPressed(KEY_N))
            newSeed();
        if (IsKeyPressed(KEY_ENTER))
            perform(Action::Launch);
        return;
    }
    if (paused || !town.loaded()) {
        cameraDragging_ = false;
        return;
    }
    townObjects.update(std::min(dt, .1f), [&](Vector3 p) { return town.height(p); }, town.player.position);
    town.setMovingSolids(townObjects.solids());
    const bool over = pointerOverControls();
    updateCameraInput(dt);
    Vector3 forward = unit({camera.target.x - camera.position.x, 0, camera.target.z - camera.position.z});
    Vector3 right{-forward.z, 0, forward.x};
    Vector3 movement = add(mul(forward, float(IsKeyDown(KEY_W)) - float(IsKeyDown(KEY_S))),
                           mul(right, float(IsKeyDown(KEY_D)) - float(IsKeyDown(KEY_A))));
    if (length(movement) > .01f)
        walkingToMission = walkingToQuest_ = false;
    mouseMoveCooldown_ = std::max(0.0f, mouseMoveCooldown_ - dt);
    const bool leftDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    const bool leftPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const Ray ray = GetScreenToWorldRay(GetMousePosition(), camera);
    if (!leftDown)
        leftCommand_ = LeftCommand::None;
    if(!over&&leftPressed&&arrivalActive()) {
        const auto marker=questMarker();
        const auto icon=questMarkerScreen();
        const auto mouse=GetMousePosition();
        const Vector2 normalized{mouse.x*1280.f/viewWidth(),mouse.y*800.f/viewHeight()};
        if(marker&&(CheckCollisionPointRec(normalized,{icon.x-110,icon.y-(signalJourney()?56:27),220,83})||
            GetRayCollisionBox(ray,{add(marker->position,{-.65f,0,-.65f}),add(marker->position,{.65f,2.6f,.65f})}).hit)) {
            requestQuestAction();leftCommand_=LeftCommand::Interact;
        }
    }
    if (!over && leftPressed && leftCommand_!=LeftCommand::Interact) {
        const auto p = town.mission;
        const bool board =
            GetRayCollisionBox(ray, {{p.x - 1, p.y, p.z - 1}, {p.x + 1, p.y + 3, p.z + 1}}).hit;
        leftCommand_ = board ? LeftCommand::Interact : LeftCommand::Move;
        if (board)
            perform(Action::Missions);
    }
    if (!over && leftDown && leftCommand_ == LeftCommand::Move && (leftPressed || mouseMoveCooldown_ <= 0)) {
        if (auto point = town.pickGround(ray)) {
            town.moveTo(*point);
            walkingToMission = false;
            walkingToQuest_=false;
        }
        mouseMoveCooldown_ = .1f;
    }
    if (IsKeyPressed(KEY_E) || IsKeyPressed(KEY_ENTER)) {
        if(signalJourney()) {
            if(auto marker=questMarker();marker&&nearQuest(*marker))perform(Action::QuestAction);
        }
        else perform(arrivalActive()?Action::QuestAction:Action::Missions);
    }
    town.step(movement, std::min(dt, .1f));
    animals.update(std::min(dt, .1f), town);
    characters.update(std::min(dt, .1f), town);
    questCharacters.update(std::min(dt,.1f),town);
    if(walkingToQuest_) {
        const auto marker=questMarker();
        if(marker&&nearQuest(*marker))requestQuestAction();
        else if(!town.destination()) {walkingToQuest_=false;error="The objective's approach is blocked. Try a clear route closer to it.";}
    }
    if (walkingToMission && town.nearMission()) {
        walkingToMission = false;
        missionMenu = true;
        town.stop();
    }
    updateCamera(dt);
}
void CanyonMap::advanceTravel(Simulation &run,bool manual) {
    auto stop=[&] {
        run.stopClickMovement();
        walkTo=legRoom=-1;
        corners.clear();
    };
    if(manual || !run.roomClear) {stop();return;}
    if(run.moveDestination())return;

    const auto &arena=run.arena;
    const auto links=route(run,walkTo);
    if(!canTravel(run,walkTo,links)) {stop();return;}
    const int passage=links.empty()?-1:links.front();
    const int side=passage>=0 && arena.passages[passage].rooms[0]==run.room?1:0;
    const int next=passage<0?run.room:arena.passages[passage].rooms[side];
    auto follow=[&] {
        const auto point=corners.back();
        corners.pop_back();
        run.walkWithoutInteraction(point);
        return run.moveDestination().has_value();
    };
    if(!corners.empty() && (legRoom==next || legRoom==run.room) && follow())return;
    corners.clear();
    if(run.room==walkTo && legRoom==walkTo) {stop();return;}
    legRoom=next;

    // main.js toggleAtlas plans one route to each successive room centre.
    // Check Roughshod's generated props, water and gates on every segment.
    // A best-effort partial trail from the source isn't an arrival.
    const auto center=arena.rooms[next].center;
    const auto from=run.player.position;
    constexpr float radius=pedestalGeometry::PlayerRadius;
    const bool clearPin=!arena.blocked(center,radius);
    if(clearPin) {
        auto path=canyonRoute(*arena.canyon->basin(),from,center);
        auto previous=from;
        bool valid=!path.empty() && distance(path.back(),center)<.45f;
        for(auto point:path) {
            if(!valid || arena.blocked(point,radius) || !arena.clear(previous,point,radius)) {
                valid=false;
                break;
            }
            previous=point;
        }
        if(valid) {
            corners.assign(path.rbegin(),path.rend());
            if(follow())return;
            corners.clear();
        }
    }

    // Native obstacles can require a detour or occupy the pin. The physical
    // approach used by manual crossings stays available in either case.
    if(clearPin || passage<0 || !arena.isCanyonFloor() || passage<=CanyonCrossing::Chute)
        run.walkWithoutInteraction(center);
    if(passage>=0 && arena.isCanyonFloor() && !run.moveDestination()) {
        // A landing can be inside the destination room but far from its
        // pin. Replan on the ground after this approach, even if the room
        // changed on the way down. A blocked pin still ends at the landing.
        if(clearPin)legRoom=-1;
        run.walkWithoutInteraction(arena.doorApproach(passage,side));
        if(!run.moveDestination()) {
            const auto approach=arena.doorApproach(passage,1-side);
            if(distance(from,approach)>.05f)run.walkWithoutInteraction(approach);
        }
    }
    if(!run.moveDestination())stop();
}

bool Game::canTeleportOnMap() const {
    return mapToolsEnabled() && canyonMap.open && run && run->arena.isCanyonJunction() &&
           !run->dead && !run->finished && !run->floorExitRequested &&
           !run->canoeTrip && !run->carriedBomb() && !run->player.launch && run->player.dodge<=0 &&
           canyonMap.selected!=run->room && canyonMap.visible(*run,canyonMap.selected,false);
}

void Game::teleportOnMap() {
    if(!canTeleportOnMap())return;
    pilot.stop("Developer travel");
    const int goal=canyonMap.selected;
    const auto &arena=run->arena;
    const auto &site=arena.rooms[goal];
    // Use the room's own elevation. A bridge and the trail beneath it may
    // occupy the same XZ position. Stay clear of gates that seal on arrival.
    const auto safe=[&](Vector3 p) {
        constexpr float radius=pedestalGeometry::PlayerRadius;
        if(arena.roomAt(p)!=goal || arena.blocked(p,radius))return false;
        for(int index:site.passages) {
            const auto &passage=arena.passages[index];
            const int side=passage.rooms[0]==goal?0:1;
            if(!passage.secret && sphereBox(p,radius+.12f,passage.gates[side]))return false;
        }
        for(const auto &enemy:run->roomEnemies(goal))
            if(enemy.alive && distance(p,enemy.position)<enemy.radius+1.5f)return false;
        return true;
    };
    auto landing=site.entry;
    landing.y=site.center.y;
    if(!safe(landing)) {
        float nearest=std::numeric_limits<float>::max();
        for(float x=site.bounds.min.x+.75f;x<site.bounds.max.x;x+=.5f)
            for(float z=site.bounds.min.z+.75f;z<site.bounds.max.z;z+=.5f) {
                const Vector3 candidate{x,site.center.y,z};
                const float d=distance(candidate,site.entry);
                if(d<nearest && safe(candidate)) { nearest=d;landing=candidate; }
            }
        if(nearest==std::numeric_limits<float>::max()) {
            canyonMap.landingBlocked=true;
            return;
        }
    }

    // jumpDebug also restores health and cooldowns. Enter the room normally
    // so the encounter, residents, inventory and campaign objectives persist.
    run->stopClickMovement();
    run->player.position=landing;
    run->player.aim=site.center;
    run->enterRoom(goal);
    canyonMap={};
    canyonMap.suppressInput=true;
    resetPointerInput();
    accumulator=0;
    ++audioContext;
    audioCues.clear();
    snapCamera();
    checkpoint();
}

bool Game::updateCanyonMap() {
    auto &map=canyonMap;
    const auto mouse=GetMousePosition();
    const int width=viewWidth(),height=viewHeight();
    const bool click=IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool toggle=IsKeyPressed(KEY_M) && !IsKeyDown(KEY_LEFT_CONTROL);
    const bool mines=mineMapActive();
    if (map.suppressInput) {
        map.suppressInput=IsMouseButtonDown(MOUSE_BUTTON_LEFT)||IsMouseButtonDown(MOUSE_BUTTON_RIGHT)||
                          IsKeyDown(KEY_ENTER)||IsKeyDown(KEY_SPACE)||(mapToolsEnabled() && IsKeyDown(KEY_T));
        resetPointerInput();
        return true;
    }
    if (!map.open) {
        const bool shortcut=CheckCollisionPointRec(mouse,CanyonMap::shortcut(width,height,*run));
        if (!toggle && !(click && (shortcut || CheckCollisionPointRec(mouse,CanyonMap::mini(width,height))))) return false;
        map={};
        map.open=true;
        map.selected=CanyonMap::location(*run,mines);
        run->stopClickMovement();
        accumulator=0;
        resetPointerInput();
        return true;
    }
    const auto pressed=[&](Rectangle r){return click && CheckCollisionPointRec(mouse,r);};
    const auto controls=CanyonMap::controls(run->arena,width,height,mines);
    if (toggle || IsKeyPressed(KEY_ESCAPE) || pressed(controls.back)) {
        map={};
        map.suppressInput=true;
    } else if (const int camp=surveyCampTarget(); camp>=0 && pressed(controls.showCamp())) {
        map.markedCamp=map.markedCamp<0?camp:-1;
        map.landingBlocked=false;
        if(map.markedCamp>=0)map.selected=camp;
        else if(!map.visible(*run,map.selected,mines))map.selected=CanyonMap::location(*run,mines);
    } else if (mapToolsEnabled() && pressed(controls.reveal())) {
        map.reveal=!map.reveal;
        map.landingBlocked=false;
        if (!map.visible(*run,map.selected,mines)) map.selected=CanyonMap::location(*run,mines);
    } else if (mapToolsEnabled() && (pressed(controls.teleport()) || IsKeyPressed(KEY_T))) {
        teleportOnMap();
    } else if (pressed(controls.ride(mapToolsEnabled())) || IsKeyPressed(KEY_ENTER)) {
        if (CanyonMap::canTravel(*run,map.selected,CanyonMap::route(*run,map.selected))) {
            const int goal=map.selected;
            map={};
            map.walkTo=goal;
            map.suppressInput=true;
        }
    } else if (click) {
        map.landingBlocked=false;
        const int selected=map.selected;
        for(const auto &pin:CanyonMap::pins(run->arena,width,height,mines)) {
            if(!map.visible(*run,pin.room,mines))continue;
            const auto symbol=CanyonMap::pinSymbol(*run,pin.room,mines);
            const auto radii=CanyonMap::pinRadii(width,height,symbol);
            if(CanyonMap::pinContains(mouse,pin.center,radii,pin.room==selected))map.selected=pin.room;
        }
    }
    return true;
}

void Game::update(float dt, const SceneryPicker &pickScenery) {
    // The death screen stops simulation ticks. Finish the last hit behind
    // the menu without advancing the player or the encounter.
    if(run && run->dead && dt>0)
        for(auto &burst:run->combatBursts)
            if(burst.kind==CombatBurst::PlayerHurt && burst.age<CombatBurst::HurtLifetime)
                burst.age+=dt;
    // The source advances scene time before the atlas early return. The
    // campsite clock keeps running while the airborne dust is hidden.
    if(run && run->arena.isCanyonJunction() && dt>0)
        canyonSceneTime+=std::min(.05,double(dt));
    const auto inspecting=run?run->storyOpen:StoryRoom::None;
    updateFrame(dt,pickScenery);
    if(signalJourney())updateSignal(dt,inspecting);
    // Only advance after resolving map input. The world is hidden in the
    // atlas, on the title screen and during trailer playback.
    if(!quit && run && screen==Screen::Expedition && run->arena.isCanyonJunction() &&
       !canyonMap.open && !(exhibition && (exhibition->title || exhibition->attract)))
        canyonDust.advance(dt,paused);
}
void Game::updateFrame(float dt, const SceneryPicker &pickScenery) {
    try {
        if(tales.open) {
            if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_B))perform(Action::TaleClose);
            else if(IsKeyPressed(KEY_ENTER))perform(Action::TalePlay);
            else if(IsKeyPressed(KEY_N))perform(Action::TaleSeed);
            else if(IsKeyPressed(KEY_TAB))perform(Action::TaleEdition);
            else if(IsKeyPressed(KEY_Q))perform(Action::TaleRourke);
            else if(IsKeyPressed(KEY_W))perform(Action::TaleEleanor);
            else if(IsKeyPressed(KEY_E))perform(Action::TaleMercer);
            else for(int i=0;i<3;++i)
                if(IsKeyPressed(KEY_ONE+i))perform(Action(int(Action::TaleSignal)+i));
            return;
        }
        if(canBrowseTales() && IsKeyPressed(KEY_B)) {perform(Action::TallTales);return;}
        pollOverridesEditor();
        if(shortDevelopment()&&!canyonMap.open&&overridesEditorVisible()&&!IsWindowFocused()) {
            resetPointerInput();
            if(run&&!pilot.driving)run->stopClickMovement();
            if(run&&!paused&&!exhibition->title&&!exhibition->attract&&!exhibition->confirmRestart&&
               !controlsOpen&&!balanceOpen&&!run->dead&&!run->finished&&!run->shopOpen&&!run->rewardOpen&&
               !run->letterOpen&&run->storyOpen==StoryRoom::None)advanceRun(dt,{},pickScenery);
            else accumulator=0;
            return;
        }
        if(exhibition) {
            if(!canyonExpedition()&&IsKeyDown(KEY_LEFT_CONTROL)&&IsKeyDown(KEY_LEFT_SHIFT)&&IsKeyPressed(KEY_F12)) {
                restartExhibition(true);return;
            }
            const auto mouse=GetMousePosition();
            const auto previous=exhibition->lastPointer;
            bool activity=std::hypot(mouse.x-previous.x,mouse.y-previous.y)>.5f||GetMouseWheelMove()!=0;
            exhibition->lastPointer=mouse;
            for(int key=KEY_SPACE;key<=KEY_KB_MENU;++key)
                activity=activity||IsKeyDown(key)||IsKeyPressed(key)||IsKeyReleased(key);
            for(int button=0;button<=MOUSE_BUTTON_BACK;++button)
                activity=activity||IsMouseButtonDown(button)||IsMouseButtonPressed(button)||IsMouseButtonReleased(button);
            if(exhibition->attract) {
                if(exhibition->wakeInputBlocked) {
                    exhibition->wakeInputBlocked=activity;
                } else if(activity) {
                    exhibition->attract=false;exhibition->wakeInputBlocked=true;
                    exhibition->idleSeconds=0;++audioContext;
                    TraceLog(LOG_INFO,"GDS: Trailer dismissed; returning to menu");
                }
                resetPointerInput();accumulator=0;return;
            }
            if(exhibition->wakeInputBlocked) {
                exhibition->wakeInputBlocked=activity;
                exhibition->idleSeconds=0;
                resetPointerInput();accumulator=0;return;
            }
            exhibition->idleSeconds=activity?0:exhibition->idleSeconds+std::clamp(dt,0.f,.25f);
            if(exhibition->attractAfter>0&&exhibition->idleSeconds>=exhibition->attractAfter) {
                const auto operatorAudio=audioSettings;
                restartExhibition(true);
                audioSettings=operatorAudio;
                exhibition->attract=true;
                TraceLog(LOG_INFO,"GDS: Idle visitor reset; entering attract mode");
                return;
            }
            if(shortDevelopment()&&balanceOpen) {
                if(!updateBalanceInput())updateMenuInput();
                return;
            }
            // F8 compares scenery in play and on the developer pause panel.
            if(signalToolsEnabled() && debug && run && !run->dead && !run->finished &&
               !controlsOpen && !exhibition->confirmRestart && !canyonMap.open && IsKeyPressed(KEY_F8))
                exhibition->compareStoryView=!exhibition->compareStoryView;
            if(exhibition->title||exhibition->confirmRestart||paused||controlsOpen||
               (run&&run->dead)||screen==Screen::Summary) {
                resetPointerInput();accumulator=0;
                if(updateMenuInput())return;
                if(IsKeyPressed(KEY_ESCAPE)) {
                    if(exhibition->confirmRestart)perform(Action::ExhibitionCancel);
                    else if(paused)perform(Action::Resume);
                }
                return;
            }
            if(!exhibition->inputReady) {
                bool held=IsMouseButtonDown(MOUSE_BUTTON_LEFT)||IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
                for(int key:{KEY_ENTER,KEY_KP_ENTER,KEY_SPACE,KEY_UP,KEY_DOWN,KEY_LEFT,KEY_RIGHT,KEY_E,KEY_Q})held=held||IsKeyDown(key);
                exhibition->inputReady=!held;
                resetPointerInput();accumulator=0;return;
            }
        }
        if (run && run->arena.isCanyonJunction() && !buildOpen && !journalVisible() && !letterVisible() && !run->shopOpen && !run->rewardOpen &&
            updateCanyonMap()) return;
        if (shortDevelopment() && run && run->arena.isCanyonCrossing() && !paused && !buildOpen &&
            (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) &&
            (IsKeyPressed(KEY_F5) || IsKeyPressed(KEY_F6))) {
            auto file=campaign.path().parent_path()/"crossing.save";
            if(canyonExpedition()) {file=campaign.path();file+=".crossing";}
            try {
                if (IsKeyPressed(KEY_F5)) {
                    saveCrossing(file,*run,balancePreset,canyonDust.checkpoint);
                    run->announce("Crossing saved. Ctrl+F6 to reload.",3);
                } else {
                    pilot.stop("Checkpoint loaded");
                    run=loadCrossing(file,*run,balancePreset,&canyonDust);
                    canyonMap={};
                    resetPointerInput();
                    accumulator=0;
                    ++audioContext;
                    audioCues.clear();
                    snapCamera();
                    run->announce("Crossing restored.",3);
                }
            } catch (const std::exception &e) {
                run->announce(e.what(),4);
            }
            return;
        }
        if(updateBalanceInput())return;
        if(updateMenuInput())return;
        if(journalVisible()) {
            resetPointerInput();checkpoint();
            if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_J))perform(Action::CloseJournal);
            else if(IsKeyPressed(KEY_LEFT))perform(Action::JournalPrevious);
            else if(IsKeyPressed(KEY_RIGHT))perform(Action::JournalNext);
            return;
        }
        if(letterVisible()) {
            resetPointerInput();checkpoint();
            if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_SPACE))perform(Action::CloseLetter);
            return;
        }
        if(screen==Screen::Hub&&(questDialogueOpen()||sleeping())) {updateHub(dt);return;}
        if(screen==Screen::Expedition&&run&&!run->dead&&!paused&&!run->shopOpen&&!run->rewardOpen&&IsKeyPressed(KEY_TAB)) {
            perform(Action::InspectBuild);return;
        }
        if((screen==Screen::Hub||screen==Screen::Expedition)&&IsKeyPressed(KEY_J)) {perform(Action::ReadJournal);return;}
        if((screen==Screen::Hub||screen==Screen::Expedition)&&IsKeyPressed(KEY_L)) {perform(Action::ReadLetter);return;}
        debugInput();
        if (IsKeyPressed(KEY_K) && (screen == Screen::Hub || screen == Screen::Expedition))
            perform(Action::ToggleSandstorm);
        if (screen == Screen::Hub) {
            updateHub(dt);
            return;
        }
        if (screen == Screen::Summary) {
            cameraDragging_ = false;
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE))
                perform(Action::Hub);
            return;
        }
        if (screen == Screen::History) {
            cameraDragging_ = false;
            if (IsKeyPressed(KEY_ESCAPE))
                perform(Action::Hub);
            if (IsKeyPressed(KEY_LEFT))
                perform(Action::Previous);
            if (IsKeyPressed(KEY_RIGHT))
                perform(Action::Next);
            return;
        }
        if (!run)
            return;
        if (run->dead) {
            resetPointerInput();
            deathTime += std::min(dt, 0.1f);
            if (deathTime >= PlayerDeathSeconds)
                finish(EndReason::Death);
            return;
        }
        deathTime = 0;
        if (run->shopOpen && !paused) {
            resetPointerInput();
            if (IsKeyPressed(KEY_ESCAPE))
                perform(Action::CloseShop);
            else if (IsKeyPressed(KEY_ONE))
                perform(Action::BuyShop0);
            else if (IsKeyPressed(KEY_TWO))
                perform(Action::BuyShop1);
            else if (IsKeyPressed(KEY_THREE))
                perform(Action::BuyShop2);
            else if (IsKeyPressed(KEY_FOUR))
                perform(Action::BuyShop3);
            return;
        }
        if(run->rewardOpen&&IsKeyPressed(KEY_ESCAPE)&&!paused) {
            perform(Action::CloseShop);resetPointerInput();return;
        }
        if (IsKeyPressed(KEY_ESCAPE))
            paused = !paused;
        if (paused) {
            resetPointerInput();
            if (IsKeyPressed(KEY_T))
                perform(Action::Retreat);
            return;
        }
        if (run->rewardOpen) {
            resetPointerInput();
            if (IsKeyPressed(KEY_ONE))
                perform(Action::Reward0);
            if (IsKeyPressed(KEY_TWO))
                perform(Action::Reward1);
            return;
        }
        if(shortDevelopment() && run->arena.isCanyonFloor()) {
            if(IsKeyPressed(KEY_G))
                togglePilot(true,canyonExpedition() && (IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)));
            if(IsKeyPressed(KEY_FOUR) && !pilot.driving)togglePilot(false);
            if(IsKeyPressed(KEY_THREE))pilot.overlay=!pilot.overlay;
            if(pilot.driving) {
                if(IsKeyPressed(KEY_ONE))pilot.frozen=!pilot.frozen;
                if(IsKeyPressed(KEY_TWO))pilot.stepDecision();
            }
        }
        updateCameraInput(dt);
        Input input;
        const auto keys=PlayerControls::read(bool(exhibition),debug,balancePreset.yumHeart.binding);
        if(pilot.active() && !pilot.driving)pilot.controls=keys;
        const auto forward=unit(horizontal(sub(camera.target,camera.position)));
        const Vector3 right{-forward.z,0,forward.x};
        if(!IsKeyDown(KEY_UP)&&!IsKeyDown(KEY_DOWN)&&!IsKeyDown(KEY_LEFT)&&!IsKeyDown(KEY_RIGHT))
            menuArrowsHeld_=false;
        const Vector3 arrowDirection = menuArrowsHeld_?Vector3{}:
            add(mul(forward, float(IsKeyDown(KEY_UP)) - float(IsKeyDown(KEY_DOWN))),
                mul(right, float(IsKeyDown(KEY_RIGHT)) - float(IsKeyDown(KEY_LEFT))));
        const auto [pointed,ground,overControls,exitMarkerHovered]=
            resolveControls(*this,keys,pickScenery,input);
        const bool leftDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        const bool leftPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        const bool rightDown = keys.rightMouse;
        const bool dynamiteKey = keys.place;
        const bool dynamiteGesture = placeDynamiteQueued_ || dynamiteKey;
        if(dynamiteGesture)input.fire=false;
        if (dynamiteKey) {
            placeDynamiteQueued_ = true;
            moveQueued_.reset();
            doorQueued_.reset();
            fireQueued_.reset();
            leftCommand_ = LeftCommand::None;
            attackTarget_ = 0;
        }
        input.standStill = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        mouseMoveCooldown_ = std::max(0.0f, mouseMoveCooldown_ - dt);
        if (!leftDown) {
            leftCommand_ = LeftCommand::None;
            attackTarget_ = 0;
        }
        if (!overControls && leftPressed && !dynamiteGesture) {
            moveQueued_.reset();
            doorQueued_.reset();
            attackTarget_ = pointed.enemy;
            leftCommand_ = exitMarkerHovered                     ? LeftCommand::Interact
                           : run->carriedBomb()                    ? LeftCommand::Attack
                           : attackTarget_                         ? LeftCommand::Attack
                           : (pointed.objective || pointed.door) ? LeftCommand::Interact
                                                                 : LeftCommand::Move;
            if (leftCommand_ == LeftCommand::Interact && !input.standStill && !rightDown) {
                if (pointed.door)
                    doorQueued_ = pointed.door;
                else
                    moveQueued_ = pointed.objective;
            }
        }
        if (!overControls && !dynamiteGesture) {
            if (rightDown || (leftDown && input.standStill)) {
                // The prototype has one weapon: RMB also force-fires the revolver.
                input.fire = true;
            } else if (leftDown && leftCommand_ == LeftCommand::Attack) {
                // Lock the clicked enemy until release, including when the cursor moves.
                // Once it dies, keep the attack gesture from turning into a movement order.
                if(run->carriedBomb())input.fire=true;
                else if (const auto *enemy = run->findEnemy(attackTarget_); enemy && enemy->alive) {
                    input.aim = enemy->position;
                    input.fire = true;
                }
            } else if (leftDown && leftCommand_ == LeftCommand::Move && !input.standStill &&
                       (leftPressed || mouseMoveCooldown_ <= 0)) {
                moveQueued_ = ground;
                mouseMoveCooldown_ = 0.1f;
            }
        }
        if (!dynamiteGesture && length(arrowDirection) > .01f) {
            // Arrows take aim priority while held, even with the cursor over the HUD.
            input.aimDirection = unit(arrowDirection);
            input.fire = true;
        }
        if(keys.space&&!input.aimDirection&&!leftDown&&!rightDown)
            dodgeAimQueued_=run->player.facing;
        if(dodgeAimQueued_&&!input.aimDirection)input.aimDirection=dodgeAimQueued_;
        const bool arrowPressed = input.aimDirection &&
            (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT));
        if (input.fire && (arrowPressed || leftPressed || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))) {
            fireQueued_ = FireCommand{input.aim, input.aimDirection}; // Preserve short taps between ticks.
            standStillQueued_ = input.standStill;
        }
        if (!input.fire && fireQueued_) {
            input.aim = fireQueued_->aim;
            input.aimDirection = fireQueued_->direction;
        }
        input.fire = input.fire || fireQueued_.has_value();
        input.standStill = input.standStill || standStillQueued_;
        if (input.fire || input.standStill) {
            moveQueued_.reset();
            doorQueued_.reset();
        }
        dodgeQueued_ = dodgeQueued_ || keys.space;
        interactQueued_ = interactQueued_ || keys.e || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
        input.moveTarget = moveQueued_;
        input.doorTarget = doorQueued_;
        input.dodge = dodgeQueued_;
        input.interact = interactQueued_;
        activeQueued_=activeQueued_||keys.active;
        input.useActive=activeQueued_;
        trinketQueued_=trinketQueued_||IsKeyPressed(balancePreset.trinkets.binding==1?KEY_Y:KEY_U);
        input.dropTrinket=trinketQueued_;
        pillUseQueued_=pillUseQueued_||IsKeyPressed(balancePreset.pills.binding?KEY_N:KEY_F);
        pillDropQueued_=pillDropQueued_||IsKeyPressed(balancePreset.pills.binding?KEY_COMMA:KEY_H);
        input.usePill=pillUseQueued_;input.dropPill=pillDropQueued_;
        input.placeDynamite = placeDynamiteQueued_;
        if(pilot.driving && (length(input.movement)>.01f || input.dodge || input.interact || input.fire ||
           input.moveTarget || input.doorTarget || input.useActive || input.usePill || input.dropPill ||
           input.dropTrinket || input.placeDynamite || input.standStill || canyonMap.walkTo>=0))
            togglePilot();
        if (canyonMap.walkTo>=0) {
            const bool manual=length(input.movement)>.01f || input.dodge || input.interact || input.fire ||
                              input.standStill || input.moveTarget || input.doorTarget || input.placeDynamite;
            canyonMap.advanceTravel(*run,manual);
        }
        advanceRun(dt,input,pickScenery);
    } catch (const std::exception &e) {
        error = e.what();
        paused = true;
    }
}
void Game::togglePilot(bool automatic,int floors) {
    if(!shortDevelopment() || !run || !run->arena.isCanyonFloor())return;
    if(pilot.active()) {
        if(pilot.driving)run->stopClickMovement();
        pilot.stop(automatic?"Manual control":"Recording ended");
        return;
    }
    if(run->dead || run->finished || run->shopOpen || run->rewardOpen || run->godMode) {
        pilot.result="Requires normal play";
        return;
    }
    pilot.start(*run,campaign.path(),automatic);
    pilot.floorLimit=std::min(floors,run->expedition.floorCount-run->floor);
    if(pilot.driving) {
        resetPointerInput();
        canyonMap.advanceTravel(*run,true);
        run->stopClickMovement();
        accumulator=0;
    }
}
void Game::advanceRun(float dt,Input input,const SceneryPicker &pickScenery,const RecordedControls *recorded) {
        if(pilot.active() && run->godMode)pilot.stop("Invulnerability");
        if(pilot.waiting()){accumulator=0;updateCamera(dt);return;}
        accumulator += std::min(dt, 0.1f) * (slow ? 0.2f : 1.0f);
        while (accumulator >= Tick) {
            const bool controlled=pilot.driving;
            if(pilot.active())pilot.before(*run,camera,viewWidth(),viewHeight());
            if(controlled || recorded) {
                const auto &keys=recorded?recorded->keys:pilot.controls;
                input={};
                resolveControls(*this,keys,pickScenery,input);
                input.interact=keys.e;
                input.useActive=keys.active;
                if(input.dodge && !keys.rightMouse)input.aimDirection=run->player.facing;
            }
            run->step(input);
            // The same numbered reward shortcut used in the visible menu.
            // Contact pedestals never open this menu.
            int reward=0;
            if(run->rewardOpen) {
                if(recorded)reward=recorded->reward;
                else if(controlled)reward=pilot.rewardKey(*run);
                if(reward)perform(reward==1?Action::Reward0:Action::Reward1);
            }
            if(pilot.active())pilot.after(*run,input,reward);
            accumulator -= Tick;
            input.useActive=activeQueued_=false;
            input.dropTrinket=trinketQueued_=false;
            input.usePill=pillUseQueued_=false;input.dropPill=pillDropQueued_=false;
            input.dodge = input.interact = false;
            input.placeDynamite = placeDynamiteQueued_ = false;
            input.moveTarget.reset();
            input.doorTarget.reset();
            moveQueued_.reset();
            doorQueued_.reset();
            fireQueued_.reset();
            standStillQueued_ = false;
            dodgeQueued_ = interactQueued_ = false;
            dodgeAimQueued_.reset();
            if(controlled && (!pilot.driving || pilot.waiting())) {
                if(!pilot.driving)run->stopClickMovement();
                accumulator=0;
                break;
            }
            if (run->finished || run->dead || run->rewardOpen || run->shopOpen || run->letterOpen ||
                run->storyOpen!=StoryRoom::None || run->floorExitRequested)
                break;
        }
        if(!canyonExpedition()||!run->floorExitRequested)checkpoint();
        if(exhibition&&!canyonExpedition()&&run->floorExitRequested) {
            run->floorExitRequested=false;
            if(run->canUseFloorExit()&&run->rooms[size_t(run->finalRoom())].rewardTaken) {
                finish(EndReason::Victory);return;
            }
            run->announce("Collect the boss reward before finishing the demo.",4);
        }
        if(run->floorExitRequested&&!run->lastFloor()) {
            const int rooms=canyonExpedition()&&exhibition->overrides?exhibition->overrides->roomsOnFloor(run->expedition,run->floor+1):0;
            if(run->advanceFloor(rooms,canyonExpedition()?exhibition->population():1)) {
                if(canyonExpedition()) {
                    canyonMap={};
                    canyonDust={};
                    ++exhibition->overrideEpoch;
                    exhibition->inputReady=false;
                    run->announce("FLOOR "+std::to_string(run->floor+1)+" / "+std::to_string(run->expedition.floorCount)+
                                  "   "+std::string(run->arena.profile.name),5);
                }
                ++audioContext;audioCues.clear();resetPointerInput();accumulator=0;snapCamera();checkpoint();
                if(pilot.driving)pilot.descended();
            } else if(pilot.driving)pilot.stop("Exit blocked");
        }
        if (run->finished && !run->dead)
            finish(EndReason::Victory);
        updateCamera(dt);
}
} // namespace dw
