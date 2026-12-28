#include "core/Game.hpp"
#include "combat/ChestGeometry.hpp"
#include "core/ExhibitionConfig.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "platform/Assets.hpp"
#include <chrono>
#include <nlohmann/json.hpp>
#include <set>
#include "world/SourceShopStock.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace dw;
void check(bool ok,const char*why){if(!ok)throw std::runtime_error(why);}
template<class F> void rejects(F f,const char*why){bool caught=false;try{f();}catch(const std::exception&){caught=true;}check(caught,why);}
std::string snapshot(const Game&g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
size_t additions(const Simulation&s){return std::count_if(s.bombPickups.begin(),s.bombPickups.end(),[](auto&p){return p.developmentAddition;});}
void configure(Game&g){g.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");g.rememberBalancePreset();g.seedText=exhibitionSeed();g.enableExhibition(true);}
std::vector<int> combats(const Game&g){std::vector<int> out;for(int i=1;i<g.run->finalRoom();++i)if(g.run->arena.rooms[size_t(i)].kind==RoomKind::Combat)out.push_back(i);return out;}
void clear(Game&g,int room){g.run->jumpDebug(room);g.run->clearRoomDebug();}
void checkCanyonTuning(const std::filesystem::path &dir) {
    auto start=[&](const char *name) {
        auto g=std::make_unique<Game>(dir/name);
        g->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        g->rememberBalancePreset();
        g->seedText="72";
        g->enableCanyonExpedition(true);
        return g;
    };
    auto game=start("canyon.save");
    const auto original=game->currentOverrides();
    const auto restored=OverrideProfile::parse(original.json());
    auto off=original;
    for(auto id:{"canyon.plateaus","canyon.bridges","view.open_vistas"}) {
        check(original.value(id)==1 && original.baselineValue(id)==1 && restored.value(id)==1,
              "canyon terrain and vistas default on in the game, Reset and sparse presets");
        off.setValue(id,0);
    }
    check(OverrideProfile::parse(off.json())==off && game->overridesNeedRebuild(off),
          "explicit terrain and vista opt-outs survive export");
    game->applyOverrides(off,game->overrideEditRevision());
    check(game->currentOverrides()==off && !game->overridesNeedRebuild(off) &&
          !game->visualSettings.creekStyles.openVistas,"disabled terrain and vistas applied");
    game->applyOverrides(original,game->overrideEditRevision());
    check(game->currentOverrides()==original && !game->overridesNeedRebuild(original) &&
          game->visualSettings.creekStyles.openVistas,"terrain and vistas restored");
    const auto terrain=game->run->arena.canyon;
    auto draft=original;
    draft.setValue("room_size_scale",115);
    draft.setValue("route_length_scale",35);
    draft.setValue("canyon.population",2);
    draft.setValue("view.vegetation_percent",310);
    game->applyOverrides(draft,game->overrideEditRevision(),true);
    check(game->run->arena.canyon==terrain && game->visualSettings.vegetation==310 &&
          game->exhibition->population()==1 && game->overridesNeedRebuild(draft),
          "live rendering keeps the original expedition and pending map edits");
    game->run->player.hp=4;
    game->applyOverrides(draft,game->overrideEditRevision());
    check(game->run->arena.canyon!=terrain && game->run->expedition.seed==72 &&
          game->run->roomSizeScale==1.15f && game->run->routeLengthScale==.35f &&
          game->run->player.hp==4 && game->exhibition->population()==2 &&
          !game->overridesNeedRebuild(draft),"apply regenerates on the same seed and retains health");
    const auto file=dir/"map-and-view.json";
    game->currentOverrides().save(file);
    const auto json=nlohmann::json::parse(game->currentOverrides().json());
    const auto &settings=json.at("settings");
    check(!settings.at("balance_patch").empty() && settings.at("canyon.population")==2 &&
          !settings.contains("canyon.rooms"),"sparse balance and canyon edits");
    game->applyOverrides(original,game->overrideEditRevision());
    check(game->currentOverrides()==original,"restore baseline without restarting");
    game->loadOverrides(file);
    check(game->currentOverrides()==draft && game->run->player.hp==4,"reapply saved map and rendering in the same game");
    auto fresh=start("canyon-fresh.save");
    fresh->loadOverrides(file);
    check(fresh->currentOverrides()==draft && fresh->visualSettings.vegetation==310 &&
          fresh->run->arena.canyon->heights==game->run->arena.canyon->heights,
          "fresh game reproduces saved terrain and rendering settings");
    std::cout<<"PASS canyon live rendering, staged map, same-seed rebuild, reset and v3 reload\n";
}
int main(int argc,char**argv){
 const auto dir=std::filesystem::temp_directory_path()/("roughshod-override-check-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(960,600,"Overrides checks");SetExitKey(KEY_NULL);
 {
 Game g(dir/"campaign.save"),control(dir/"control.save");configure(g);configure(control);check(!g.overridesEditorVisible(),"editor never opens automatically");
 const auto rooms=combats(g);check(rooms.size()==5,"accepted GDS five ordinary fights");
 auto p=g.currentOverrides();p.extraDynamiteChance=100;const auto revision=g.overrideEditRevision();g.applyOverrides(p,revision);
 check(additions(*g.run)==0&&g.run->dynamite==3,"chance override adds no entrance stash or inventory");
 for(int room:rooms){clear(g,room);clear(control,room);const auto&a=g.run->rooms[size_t(room)].extraDynamiteAward;check(a&&a->delivered&&!a->normalBomb,"100 percent creates one ordinary clear drop");}
 check(additions(*g.run)==rooms.size(),"one extra pickup per eligible first clear");
 auto normalized=decodeExpedition(snapshot(g),g.run->summary());
 std::erase_if(normalized.run->bombPickups,[](auto&p){return p.developmentAddition;});normalized.run->extraDynamiteChance=0;normalized.run->developmentOverrideProfile.clear();
 for(auto&r:normalized.run->rooms)r.extraDynamiteAward.reset();
 check(encodeExpedition(*normalized.run,normalized.applied,normalized.draft,normalized.next,normalized.hub)==snapshot(control),"original generated state, normal rewards and shared RNG remain exactly equal");
 auto before=snapshot(g);rejects([&]{g.applyOverrides(p,revision);},"stale draft rejected");check(snapshot(g)==before,"stale draft leaves live state exact");
 auto wrong=p;wrong.baseRevision="wrong";rejects([&]{g.applyOverrides(wrong,g.overrideEditRevision());},"mismatched baseline rejected");check(snapshot(g)==before,"baseline rejection leaves state exact");
 const auto file=dir/"overrides"/"test profile.json";p.extraDynamiteChance=25.5;p.save(file);check(OverrideProfile::load(file)==p,"decimal value named-file roundtrip");
 if(argc>1&&std::string(argv[1])=="--export"){auto example=p;example.extraDynamiteChance=50;example.save(argv[2]);std::cout<<"EXPORTED "<<argv[2]<<'\n';}
 for(const auto&bad:{std::string("{}"),std::string("[]"),std::string(262145,'x')})rejects([&]{OverrideProfile::parse(bad);},"malformed/oversized document rejected");
 auto duplicate=p.json();duplicate.insert(duplicate.find('{')+1,"\"name\":\"duplicate\",");rejects([&]{OverrideProfile::parse(duplicate);},"duplicate keys rejected");
 auto future=p.json();const auto version=future.rfind("\"schema_version\": 3");future[version+18]='4';rejects([&]{OverrideProfile::parse(future);},"unsupported version rejected");
 wrong=p;wrong.extraDynamiteChance=-1;rejects([&]{wrong.save(file);},"invalid overwrite rejected");check(OverrideProfile::load(file)==p,"invalid save preserves previous file");
 // Real collection uses the existing appearance gate and inventory behavior.
 const auto pickup=*std::find_if(g.run->bombPickups.begin(),g.run->bombPickups.end(),[](auto&p){return p.developmentAddition;});g.run->jumpDebug(pickup.room);g.run->player.position=pickup.position;
 for(int i=0;i<100;++i)g.run->step({});check(g.run->dynamite==4,"extra pickup grants one charge through ordinary collection");
 const auto left=additions(*g.run);g.applyOverrides(p,g.overrideEditRevision());
 for(int room:rooms)clear(g,room);check(additions(*g.run)==left,"revisit, clearing again and Apply never reroll");
 auto restored=decodeExpedition(snapshot(g),g.run->summary());restored.run->setExtraDynamiteChance(100);restored.run->resolveExtraDynamiteAward();restored.run->deliverExtraDynamiteAward();check(additions(*restored.run)==left,"snapshot restores original decision/delivery state");
 Game fresh(dir/"fresh.save");configure(fresh);clear(fresh,rooms[0]);fresh.loadOverrides(file);clear(fresh,rooms[0]);check(!fresh.run->rooms[size_t(rooms[0])].extraDynamiteAward,"enabling chance cannot pay an earlier clear");
 // Reverse discovery order uses exactly the same per-room decision, independent of other loot streams.
 Game low(dir/"low.save"),high(dir/"high.save");configure(low);configure(high);auto a=low.currentOverrides();a.extraDynamiteChance=25;low.applyOverrides(a,low.overrideEditRevision());a.extraDynamiteChance=75;high.applyOverrides(a,high.overrideEditRevision());
 for(int room:rooms)clear(low,room);for(auto it=rooms.rbegin();it!=rooms.rend();++it)clear(high,*it);
 for(int room:rooms){auto&l=*low.run->rooms[size_t(room)].extraDynamiteAward;auto&h=*high.run->rooms[size_t(room)].extraDynamiteAward;check(l.roll==h.roll&&l.pickupSeed==h.pickupSeed&&(!l.delivered||h.delivered),"stable room roll and monotonic threshold");std::cout<<"ROOM "<<room+1<<" bonus_roll="<<l.roll<<" percent\n";}
 low.restartExhibition(false);check(low.run->extraDynamiteChance==25&&additions(*low.run)==0,"fresh retry retains probability without preplaced pickups");clear(low,rooms[0]);check(low.run->rooms[size_t(rooms[0])].extraDynamiteAward->roll==high.run->rooms[size_t(rooms[0])].extraDynamiteAward->roll,"fresh retry repeats same room roll");
 const auto previousBase=low.overrideBaseRevision();low.perform(Action::SpeedUp);low.rememberBalancePreset();low.restartExhibition(false);
 check(low.overrideBaseRevision()==previousBase&&low.run->extraDynamiteChance==25&&low.currentOverrides().baseRevision==low.overrideBaseRevision(),"remembered tuning and retry preserve active rule and immutable baseline");
 // A capacity-blocked award keeps its original chance and seed until admission.
 Game deferred(dir/"deferred.save");configure(deferred);a=deferred.currentOverrides();a.extraDynamiteChance=100;deferred.applyOverrides(a,deferred.overrideEditRevision());deferred.run->bombPickups.resize(1024);clear(deferred,rooms[0]);
 auto pending=*deferred.run->rooms[size_t(rooms[0])].extraDynamiteAward;check(pending.pending&&!pending.delivered,"full pickup queue defers delivery");deferred.run->setExtraDynamiteChance(0);deferred.run->bombPickups.clear();deferred.run->deliverExtraDynamiteAward();check(additions(*deferred.run)==1&&deferred.run->bombPickups.back().seed==pending.pickupSeed,"deferred old decision survives changed probability");
 Game duplicateBomb(dir/"normal-bomb.save");configure(duplicateBomb);a=duplicateBomb.currentOverrides();a.extraDynamiteChance=100;duplicateBomb.applyOverrides(a,duplicateBomb.overrideEditRevision());duplicateBomb.run->jumpDebug(rooms[0]);
 RedHeartClearAward normal;normal.variant=40;normal.subtype=1;normal.delivered=true;duplicateBomb.run->rooms[size_t(rooms[0])].redHeartAward=normal;duplicateBomb.run->clearRoomDebug();check(additions(*duplicateBomb.run)==0&&duplicateBomb.run->rooms[size_t(rooms[0])].extraDynamiteAward->normalBomb,"normal dynamite reward suppresses redundant bonus");
 Game booth(dir/"booth.save");booth.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");booth.rememberBalancePreset();booth.seedText=exhibitionSeed();booth.enableExhibition();
 rejects([&]{booth.applyOverrides(p,booth.overrideEditRevision());},"booth cannot apply overrides");booth.perform(Action::OpenOverridesEditor);check(!booth.overridesEditorVisible()&&additions(*booth.run)==0,"booth remains unchanged");
 // The full experiment owns an immutable baseline; reading/editing remains pure.
 Game edit(dir/"edit.save");configure(edit);const auto original=edit.currentOverrides();auto draft=original;
 const auto unchanged=snapshot(edit);const auto baseId=edit.overrideBaseRevision();
 draft.name="Slow bullets test";draft.setValue("player_speed",.85);draft.setValue("tears_per_second",2.25);draft.setValue("shot_speed",.7);draft.setValue("range_tiles",4.5);draft.setValue("player_damage",4.2);draft.setValue("player_luck",2);draft.setValue("default_zoom_percent",175);draft.setValue("room_clear.extra_dynamite_chance",35.5);
 check(snapshot(edit)==unchanged,"typed draft has no game effects");
 check(draft.baselineValue("player_speed")==original.value("player_speed")&&draft.baselineValue("default_zoom_percent")==165,"reset baseline is selected GDS values");
 const auto parsed=OverrideProfile::parse(draft.json());check(parsed==draft,"v2 preserves all fields and baseline exactly");
 const auto experiment=dir/"complete-experiment.json";draft.save(experiment);
 // Changes must not rewrite shots already in flight, health, pickups, or RNG.
 Projectile flying{};flying.position={1,2};flying.velocity={3,4};flying.damage=6;edit.run->projectiles.push_back(flying);edit.run->player.fireCooldown=.42f;
 const auto flightBefore=encodeExpedition(*edit.run,edit.balancePreset,edit.balanceDraft,edit.nextBalancePreset,edit.activeHub);
 edit.balanceDraft.roomSizeScale=1.2f; // Existing Advanced map draft must stay pending.
 edit.applyOverrides(draft,edit.overrideEditRevision());
 check(edit.balanceDraft.roomSizeScale==1.2f&&edit.balancePreset.roomSizeScale==original.balance->roomSizeScale,"live Apply preserves pending Advanced map draft");
 check(edit.run->player.attributes.speed==.85f&&edit.run->player.attributes.tearsPerSecond==2.25f&&edit.run->player.attributes.shotSpeed==.7f&&edit.run->player.attributes.rangeTiles==4.5f&&edit.run->player.attributes.luck==2,"actual player consumers receive independent stats");
 check(edit.balancePreset.playerDamage==4.2f&&edit.balancePreset.defaultZoomPercent==175,"damage and zoom consumers receive values");
 auto flight=decodeExpedition(flightBefore,edit.run->summary());
 check(edit.run->projectiles.size()==flight.run->projectiles.size()&&edit.run->projectiles.back().damage==6&&edit.run->projectiles.back().velocity.x==3,"existing bullets keep birth specs");
 check(edit.run->player.fireCooldown==.42f,"fire-rate Apply retains current cooldown");
 auto normalizedEdit=decodeExpedition(snapshot(edit),edit.run->summary());
 normalizedEdit.run->player.attributes=flight.run->player.attributes;normalizedEdit.run->player.shotDamage=flight.run->player.shotDamage;normalizedEdit.run->extraDynamiteChance=flight.run->extraDynamiteChance;normalizedEdit.run->developmentOverrideProfile=flight.run->developmentOverrideProfile;
 check(encodeExpedition(*normalizedEdit.run,flight.applied,flight.draft,flight.next,flight.hub)==flightBefore,"all other health, AI, pickups, projectile state and shared RNG remain exact");
 check(edit.overrideBaseRevision()==baseId,"Apply does not rebase Reset");
 check(edit.currentOverrides()==draft,"applied experiment equals draft");
 edit.restartExhibition(false);check(edit.balancePreset.json()==draft.balance->json()&&edit.currentOverrides()==draft,"retry retains full experiment without Remember");
 Game different(dir/"different.save");configure(different);different.setPlayerSpeed(1.7f);different.loadOverrides(experiment);
 check(different.currentOverrides()==draft&&different.balancePreset.json()==draft.balance->json(),"one file restores from a different current preset");
 auto oldPreset=OverrideProfile::parse(original.balance->json());check(oldPreset.importedBalance,"old balance format recognized");const auto importBefore=snapshot(different);auto imported=different.prepareOverrides(oldPreset);check(snapshot(different)==importBefore,"import prepares a draft without applying");
 check(imported.balance->json()==original.balance->json(),"old preset keeps effective GDS settings");
 OverrideProfile legacy;legacy.baseRevision="gds-"+different.balancePreset.revision()+"-copies4";legacy.extraDynamiteChance=45;
 auto bound=different.prepareOverrides(OverrideProfile::parse(legacy.json()));check(bound.balance->json()==different.balancePreset.json()&&bound.extraDynamiteChance==45,"v1 import preserves current stats");
 auto map=original;map.balance->roomSizeScale=1.15f;check(different.overridesNeedRebuild(map),"imported map difference explicitly flagged");
 different.applyOverrides(map,different.overrideEditRevision());check(different.run->roomSizeScale==1.15f&&different.balanceDraft.roomSizeScale==1.15f,"explicit rebuild updates actual floor and draft");
 auto reset=draft;for(const auto&setting:overrideSettings()){if(std::string(setting.id)=="inventory_bombs.self_damage_half_hearts"&&reset.value("inventory_bombs.self_damage_mode")==0)continue;reset.setValue(setting.id,reset.baselineValue(setting.id));}check(reset.balance->json()==original.balance->json()&&reset.extraDynamiteChance==0,"every migrated reset restores exact baseline");
 auto bad=draft.json();auto loc=bad.find("/overrides/");check(loc!=std::string::npos,"patch exists");bad.replace(loc,11,"/reference/");rejects([&]{OverrideProfile::parse(bad);},"patch cannot alter references");
 auto stale=different.overrideEditRevision();different.setPlayerSpeed(1.2f);const auto state=snapshot(different);rejects([&]{different.applyOverrides(original,stale);},"Advanced changes invalidate stale editor draft");check(snapshot(different)==state,"rejected stale edit leaves state exact");
 auto customBase=*original.baseline;customBase.playerSpeed=1.3f;customBase.defaultZoomPercent=185;
 OverrideProfile custom;custom.bind(customBase,4);custom.name="Custom selected baseline";custom.setValue("player_speed",.9);custom.extraDynamiteChance=60;
 const auto customFile=dir/"custom-baseline.json";custom.save(customFile);const auto expectedCustom=different.prepareOverrides(custom);different.loadOverrides(customFile);
 check(different.currentOverrides()==expectedCustom&&different.currentOverrides().baselineValue("player_speed")==1.3f&&different.balancePreset.playerSpeed==.9f,"single file carries a selected custom baseline, not just GDS deltas");
 different.restartExhibition(false);check(different.currentOverrides()==expectedCustom,"custom baseline remains immutable across retry");
 bad=custom.json();loc=bad.find(customBase.mechanicsFingerprint);check(loc!=std::string::npos,"mechanics identity exists");bad.replace(loc,customBase.mechanicsFingerprint.size(),"incompatible");rejects([&]{OverrideProfile::parse(bad);},"incompatible mechanics rejected on import");
 // T02: mixed drafts, live-only application and explicit regeneration.
 Game roomsEdit(dir/"t02-rooms.save"),roomsTogether(dir/"t02-together.save");configure(roomsEdit);configure(roomsTogether);
 for(auto*g:{&roomsEdit,&roomsTogether}){clear(*g,combats(*g)[0]);g->run->player.hp=5;g->run->keys=3;g->run->dynamite=2;}
 const auto roomBefore=snapshot(roomsEdit);auto roomDraft=roomsEdit.currentOverrides();
 roomDraft.setValue("room_size_scale",111);roomDraft.setValue("route_length_scale",27);roomDraft.setValue("room_size_mode",1);roomDraft.setValue("room_min_half_tiles",12);roomDraft.setValue("room_max_half_tiles",16);
 roomDraft.setValue("coin_clear_rewards",0);roomDraft.setValue("red_heart_clear_rewards",0);roomDraft.setValue("trinkets.clear_rewards",0);roomDraft.setValue("keyed_door_cost",2);roomDraft.setValue("golden_chests.enabled",0);roomDraft.setValue("red_heart_appearance_speed",175);
 roomDraft.setValue("source_wooden_chest_loot",0);roomDraft.setValue("source_chest_pool_history",0);roomDraft.setValue("room_props.fire_damage_half_hearts",1.5);
 check(snapshot(roomsEdit)==roomBefore,"T02 draft leaves game exact");
 for(auto pair:{std::pair{"room_min_half_tiles",11.},std::pair{"keyed_door_cost",1.5},std::pair{"room_props.fire_damage_half_hearts",.3},std::pair{"source_sacrifice_rooms",1.}})rejects([&]{roomDraft.setValue(pair.first,pair.second);},"T02 discrete/mode limits reject");
 auto invalidMap=roomDraft;invalidMap.setValue("room_min_half_tiles",18);rejects([&]{roomsEdit.applyOverrides(invalidMap,roomsEdit.overrideEditRevision());},"inverted range rejects whole Apply");check(snapshot(roomsEdit)==roomBefore,"invalid map has no partial live changes");
 const auto roomBaseId=roomsEdit.overrideBaseRevision();roomsEdit.applyOverrides(roomDraft,roomsEdit.overrideEditRevision(),true);
 check(roomsEdit.balancePreset.roomSizeScale==1.1f&&roomsEdit.balancePreset.roomMinHalfTiles==roomDraft.baseline->roomMinHalfTiles&&roomsEdit.balancePreset.roomMaxHalfTiles==roomDraft.baseline->roomMaxHalfTiles&&roomsEdit.balancePreset.routeLengthScale==.26f,"live-only retains actual map settings");
 check(roomsEdit.run->keyedDoorCost==2&&!roomsEdit.run->goldenChests.enabled&&roomsEdit.run->roomProps.fireDamageHalfHearts==3&&roomsEdit.run->redHeartAppearanceSpeed==1.75f,"display units reach live consumers");
 auto originalRoom=decodeExpedition(roomBefore,roomsEdit.run->summary()),liveRoom=decodeExpedition(snapshot(roomsEdit),roomsEdit.run->summary());
 liveRoom.run->coinClearRewards=originalRoom.run->coinClearRewards;liveRoom.run->redHeartClearRewards=originalRoom.run->redHeartClearRewards;liveRoom.run->trinkets=originalRoom.run->trinkets;liveRoom.run->keyedDoorCost=originalRoom.run->keyedDoorCost;liveRoom.run->goldenChests=originalRoom.run->goldenChests;liveRoom.run->roomProps=originalRoom.run->roomProps;liveRoom.run->redHeartAppearanceSpeed=originalRoom.run->redHeartAppearanceSpeed;liveRoom.run->sourceWoodenChestLoot=originalRoom.run->sourceWoodenChestLoot;liveRoom.run->sourceChestPoolHistory=originalRoom.run->sourceChestPoolHistory;liveRoom.run->developmentOverrideProfile=originalRoom.run->developmentOverrideProfile;
 check(encodeExpedition(*liveRoom.run,originalRoom.applied,originalRoom.draft,originalRoom.next,originalRoom.hub)==roomBefore,"live-only preserves all geometry, clear decisions, pickups, player, actors and RNG exactly");
 check(roomsEdit.overridesNeedRebuild(roomDraft)&&roomsEdit.overrideBaseRevision()==roomBaseId,"map draft remains pending after live-only");
 roomsEdit.applyOverrides(roomDraft,roomsEdit.overrideEditRevision());roomsTogether.applyOverrides(roomDraft,roomsTogether.overrideEditRevision());
 check(snapshot(roomsEdit)==snapshot(roomsTogether),"combined Apply equals live-then-map for creation-time reward policies");
 check(roomsEdit.run->roomSizeScale==1.11f&&roomsEdit.run->roomMinHalfTiles==6&&roomsEdit.run->roomMaxHalfTiles==8&&roomsEdit.run->routeLengthScale==.27f,"1 percent and nominal full-tile values reach generated floor");
 check(roomsEdit.run->player.hp==5&&roomsEdit.run->keys==3&&roomsEdit.run->dynamite==2,"rebuild after exploration retains player health and inventory");
 check(!roomsEdit.run->rooms[size_t(combats(roomsEdit)[0])].cleared,"explicit rebuild resets prior ordinary encounter");
 const auto t02File=dir/"rooms-rewards.json";roomsEdit.currentOverrides().save(t02File);check(OverrideProfile::load(t02File)==roomsEdit.currentOverrides(),"T02 named choices/nested gates/converted units roundtrip");
 roomsEdit.restartExhibition(false);check(roomsEdit.currentOverrides()==roomDraft,"T02 full map and live policy survive retry");
 // Actual creation/opening consumers: previous chest birth policy stays immutable.
 Game chestEdit(dir/"t02-chests.save");configure(chestEdit);
 auto chestAt=[&](uint32_t seed,bool golden){for(auto[x,z]:chestEdit.run->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};if(chestEdit.run->arena.roomAt(at)!=chestEdit.run->room||chestEdit.run->arena.blocked(at,1.7f)||planarDistance(at,chestEdit.run->player.position)<4)continue;if(chestEdit.run->spawnChest(at,seed,golden)){chestEdit.run->chests.back().age=.8f;return at;}}throw std::runtime_error("T02 chest placement");};
 chestAt(2,false);const size_t oldWood=chestEdit.run->chests.size()-1;auto chestDraft=chestEdit.currentOverrides();
 chestDraft.setValue("source_wooden_chest_loot",0);chestDraft.setValue("source_chest_pool_history",0);chestDraft.setValue("red_heart_appearance_speed",200);chestDraft.setValue("golden_chests.enabled",0);chestDraft.setValue("golden_chests.key_cost",2);chestEdit.applyOverrides(chestDraft,chestEdit.overrideEditRevision());
 check(chestEdit.run->chests[oldWood].nativeLoot&&chestEdit.run->chests[oldWood].heartAppearanceSpeed==1,"existing chest retains birth policy and timing");chestAt(2,false);check(!chestEdit.run->chests.back().nativeLoot&&chestEdit.run->chests.back().heartAppearanceSpeed==2,"new chest uses applied creation policy/timing");
 const auto goldenAt=chestAt(9,true);chestEdit.run->keys=3;chestEdit.run->player.position={goldenAt.x+chestGeometry::StopX-.02f,.85f,goldenAt.z};
 chestEdit.run->step({});check(!chestEdit.run->chests.back().opened&&chestEdit.run->keys==3,"disabled chest cannot spend keys");
 chestDraft.setValue("golden_chests.enabled",1);chestEdit.applyOverrides(chestDraft,chestEdit.overrideEditRevision());chestEdit.run->step({});check(chestEdit.run->chests.back().opened&&chestEdit.run->keys==1,"enabled same chest consumes selected key cost once");
 // The group choices remain named/explicit in reviews; mode restrictions persist.
 auto named=chestEdit.currentOverrides();named.setValue("room_heart_layouts",2);named.setValue("treasure_collectible_pool",4);named.setValue("boss_reward_item",1);
 check(named.balance->bossRewardItem==255&&named.balance->treasureCollectiblePool==4&&named.forcedOptions().size()==chestEdit.currentOverrides().forcedOptions().size()+2,"named choices map to actual policies and expose forced outcomes");
 auto reviews=named.changesFrom(chestEdit.currentOverrides());check(std::any_of(reviews.begin(),reviews.end(),[](const auto&v){return v.find("Gunsmith's Bolt")!=std::string::npos;}),"review uses public item names");
 auto preciseBase=*original.baseline;preciseBase.roomSizeScale=1.234567f;OverrideProfile precise;precise.bind(preciseBase,4);precise.setValue("room_size_scale",125);precise.setValue("room_size_scale",precise.baselineValue("room_size_scale"));check(precise.balance->roomSizeScale==preciseBase.roomSizeScale,"scaled baseline reset preserves exact imported float");
 auto automatic=roomsEdit.currentOverrides();automatic.setValue("room_size_mode",0);automatic.validate();check(automatic.balance->roomMinHalfTiles==0&&automatic.balance->roomMaxHalfTiles==0,"Automatic clears both stored range bounds");automatic.setValue("room_size_mode",1);automatic.setValue("room_min_half_tiles",12);automatic.setValue("room_max_half_tiles",16);automatic.validate();check(automatic.balance->roomMinHalfTiles==6&&automatic.balance->roomMaxHalfTiles==8,"Custom range uses full displayed tiles");
 check(roomDraft.value("route_length_scale")==27&&roomDraft.value("room_size_scale")==111,"percentage display hides float noise without changing persisted values");
 std::cout<<"PASS T02 typed units/choices and restrictions, pure mixed draft, exact live-only state, post-exploration rebuild, mixed reward ordering, retry/files, real chest birth/opening and forced-choice review\n";
 // T03 goes through the actual editor Apply consumer with active AI and charges.
 {
 Game battle(dir/"t03-battle.save");configure(battle);auto &s=*battle.run;s.enemies.clear();
 const auto at=add(s.player.position,{3,0,0});
 const auto pursuer=s.spawnMonster(monsterId(10,1),at),shooter=s.spawnMonster(monsterId(14),at),worm=s.spawnMonster(monsterId(244),at),boar=s.spawnMonster(monsterId(20),at),queen=s.spawnMonster(monsterId(67),at),child=s.spawnMonster(monsterId(18),at);
 check(pursuer&&shooter&&worm&&boar&&queen&&child,"T03 actual controller fixtures spawn");
 for(auto&e:s.enemies)e.hp=e.maxHp*.5f;
 s.findEnemy(shooter)->buzz->attackFrame=4;s.findEnemy(shooter)->buzz->attackShotSpeed=.7f;s.findEnemy(shooter)->buzz->attackIntervalMultiplier=.8f;s.findEnemy(shooter)->cooldown=.6f;
 s.findEnemy(worm)->roundWorm->initialized=true;s.findEnemy(worm)->roundWorm->phase=RoundWormPhase::DigOut;s.findEnemy(worm)->roundWorm->frame=12;s.findEnemy(worm)->roundWorm->shotSpeed=.7f;s.findEnemy(worm)->roundWorm->cycleSpeed=.8f;
 s.findEnemy(boar)->monstro->shotSpeed=.8f;s.findEnemy(boar)->monstro->pendingShots.push_back({{2,0,3},-2,.32f,1});
 s.findEnemy(child)->dukeChild=DukeChildRuntime{};s.findEnemy(child)->velocity={2,0,4};
 const auto residentP=s.spawnMonster(monsterId(10,1),at),residentB=s.spawnMonster(monsterId(20),at);s.findEnemy(residentP)->hp*=.5f;s.findEnemy(residentB)->hp*=.5f;
 s.rooms.back().residents={*s.findEnemy(residentP),*s.findEnemy(residentB)};std::erase_if(s.enemies,[&](const auto&e){return e.id==residentP||e.id==residentB;});
 check(s.placeDynamite(),"T03 old lit charge admitted");const auto oldCharge=s.hazards.back();
 Projectile oldShot{};oldShot.velocity={2,0,3};oldShot.damage=7;s.projectiles.push_back(oldShot);
 const auto prior=snapshot(battle);auto old=decodeExpedition(prior,s.summary());auto tuning=battle.currentOverrides();
 for(const auto &[id,v]:std::vector<std::pair<std::string,double>>{{"regular_health_multiplier",50},{"gaper_movement_multiplier",61},{"frowning_movement_multiplier",62},{"spider_movement_multiplier",63},{"attack_fly_movement_multiplier",64},{"pooter_movement_multiplier",65},{"pooter_shot_speed_multiplier",66},{"pooter_attack_interval_multiplier",150},{"full_fly.movement",67},{"full_fly.shot_speed",68},{"round_worm.cycle_speed",69},{"round_worm.shot_speed",70},{"monstro.health",150},{"monstro.movement",71},{"monstro.shot_speed",72},{"duke.health",200},{"duke.movement",73},{"duke.fly_speed",150},{"inventory_bombs.fuse_multiplier",200},{"inventory_bombs.radius_multiplier",150},{"inventory_bombs.damage",150},{"inventory_bombs.self_damage_mode",1},{"inventory_bombs.self_damage_half_hearts",.5},{"inventory_bombs.rocks_block_blast",1}})tuning.setValue(id,v);
 check(snapshot(battle)==prior,"T03 editing is pure");
 for(const auto &[id,v]:std::vector<std::pair<std::string,double>>{{"regular_health_multiplier",4},{"duke.health",301},{"pooter_attack_interval_multiplier",24},{"inventory_bombs.damage",501},{"inventory_bombs.self_damage_half_hearts",.25},{"inventory_bombs.self_damage_half_hearts",-.5}})rejects([&]{tuning.setValue(id,v);},"T03 exact bounds reject invalid entries");
 battle.applyOverrides(tuning,battle.overrideEditRevision());
 for(const auto&e:s.enemies){const auto*before=old.run->findEnemy(e.id);const float factor=e.monstro?1.5f:e.duke?2.f:.5f;check(std::abs(e.hp-before->hp*factor)<.0001f&&std::abs(e.maxHp-before->maxHp*factor)<.0001f,"T03 independent proportional ordinary/boss HP");}
 check(s.rooms.back().residents[0].hp==old.run->rooms.back().residents[0].hp*.5f&&s.rooms.back().residents[1].hp==old.run->rooms.back().residents[1].hp*1.5f,"resident injury preserved");
 check(s.findEnemy(child)->velocity.x==3&&s.findEnemy(child)->velocity.z==6,"queen child movement adjusts existing velocity");
 check(s.gaperMovementMultiplier==.61f&&s.frowningMovementMultiplier==.62f&&s.spiderMovementMultiplier==.63f&&s.attackFlyMovementMultiplier==.64f,"independent ordinary movement consumers");
 check(s.pooterTuning->movement==.65f&&s.pooterTuning->shotSpeed==.66f&&s.pooterTuning->attackInterval==1.5f&&s.fullFlyTuning.movement==.67f&&s.fullFlyTuning.shotSpeed==.68f&&s.roundWormTuning.cycleSpeed==.69f&&s.roundWormTuning.shotSpeed==.70f,"independent shooter/death/burrow consumers");
 check(s.monstroTuning.movement==.71f&&s.monstroTuning.shotSpeed==.72f&&s.dukeTuning.movement==.73f,"boss consumers receive selected values");
 auto normalized=decodeExpedition(snapshot(battle),s.summary());auto &n=*normalized.run;const auto &o=*old.run;
 n.content=o.content;n.gaperMovementMultiplier=o.gaperMovementMultiplier;n.frowningMovementMultiplier=o.frowningMovementMultiplier;n.spiderMovementMultiplier=o.spiderMovementMultiplier;n.attackFlyMovementMultiplier=o.attackFlyMovementMultiplier;n.pooterTuning=o.pooterTuning;n.fullFlyTuning=o.fullFlyTuning;n.roundWormTuning=o.roundWormTuning;n.monstroTuning=o.monstroTuning;n.dukeTuning=o.dukeTuning;n.inventoryBombTuning=o.inventoryBombTuning;n.developmentOverrideProfile=o.developmentOverrideProfile;
 for(auto&e:n.enemies){const auto*b=o.findEnemy(e.id);e.hp=b->hp;e.maxHp=b->maxHp;if(e.dukeChild)e.velocity=b->velocity;}
 for(size_t i=0;i<n.rooms.size();++i)for(size_t j=0;j<n.rooms[i].residents.size();++j){n.rooms[i].residents[j].hp=o.rooms[i].residents[j].hp;n.rooms[i].residents[j].maxHp=o.rooms[i].residents[j].maxHp;}
 check(encodeExpedition(n,old.applied,old.draft,old.next,old.hub)==prior,"T03 exact AI/queued shots/lit charges/player/rewards/RNG preserved beyond intended health and offspring velocity");
 s.dynamiteCooldown=0;check(s.placeDynamite(),"T03 new charge admitted");const auto &charge=s.hazards.back();
 check(charge.delay==oldCharge.delay*2&&std::abs(charge.radius-90*11.f/260*1.5f)<.0001f&&charge.blastDamage==480&&charge.damage==10&&!charge.ordinaryRockBlast,"new charge uses selected fuse/radius/damage/half-heart/shielding");
 check(tuning.dynamiteSummary().find("0.5 hearts")!=std::string::npos&&tuning.dynamiteSummary().find("2.856 floor tiles")!=std::string::npos,"derived dynamite help matches actual charge");
 const auto saved=dir/"t03-experiment.json";tuning.save(saved);check(OverrideProfile::load(saved)==tuning,"T03 self-contained file roundtrip");battle.restartExhibition(false);check(battle.currentOverrides()==tuning,"T03 retry preserves all independent values");
 auto automatic=tuning;automatic.setValue("inventory_bombs.self_damage_mode",0);automatic.setValue("inventory_bombs.damage",80);check(automatic.balance->inventoryBombs.selfDamage()==1&&automatic.value("inventory_bombs.self_damage_mode")==0,"automatic self-damage derives from damage");automatic.setValue("inventory_bombs.self_damage_mode",1);check(automatic.value("inventory_bombs.self_damage_half_hearts")==.5,"switch to override starts from resolved automatic injury");
 auto boss=tuning;boss.setValue("boss_selection",2);check(battle.overridesNeedRebuild(boss)&&boss.balance->duke.enabled&&!boss.balance->seededBosses&&!boss.balance->monstro.enabled,"fixed queen is a staged boss selection");
 battle.applyOverrides(boss,battle.overrideEditRevision(),true);check(battle.balancePreset.monstro.enabled&&!battle.balancePreset.duke.enabled&&battle.overridesNeedRebuild(boss),"live-only defers boss selection");
 battle.applyOverrides(boss,battle.overrideEditRevision());check(battle.run->arena.profile.bossMonster==monsterId(67),"boss rebuild creates actual queen encounter");
 boss.setValue("boss_selection",1);battle.applyOverrides(boss,battle.overrideEditRevision());check(battle.run->arena.profile.bossMonster==monsterId(20),"boss rebuild restores actual boar encounter");
 // All legacy flag combinations remain byte-exact through no-op files and Reset.
 for(int flags=0;flags<8;++flags){auto base=*tuning.baseline;base.seededBosses=flags&1;base.monstro.enabled=flags&2;base.duke.enabled=flags&4;OverrideProfile legacy;legacy.bind(base,4);const auto originalChoice=legacy.value("boss_selection");check(OverrideProfile::parse(legacy.json())==legacy,"legacy boss flags file preserved");legacy.setValue("boss_selection",originalChoice==2?1:2);legacy.setValue("boss_selection",originalChoice);check(legacy.balance->seededBosses==base.seededBosses&&legacy.balance->monstro.enabled==base.monstro.enabled&&legacy.balance->duke.enabled==base.duke.enabled,"boss Reset restores exact baseline flags");}
 std::cout<<"PASS T03 independent enemy consumers, proportional active/resident HP, exact AI/queued/lit/player/RNG state, actual new charge, derived help, validation, files/retry, staged boss rebuild and legacy flags\n";
 }
 // T04: complete balance coverage and actual owned-item/service consumers.
 {
 Game items(dir/"t04-items.save");configure(items);auto original=items.currentOverrides();
 const auto resolved=nlohmann::json::parse(original.balance->json()).at("resolved").flatten();
 std::set<std::string> covered;for(const auto &row:overrideSettings()){std::string key=row.id;std::replace(key.begin(),key.end(),'.','/');covered.insert("/"+key);}
 covered.insert("/seeded_bosses");covered.insert("/monstro/enabled");covered.insert("/duke/enabled");
 for(auto it=resolved.begin();it!=resolved.end();++it)check(covered.contains(it.key()),("unmigrated balance leaf "+it.key()).c_str());
 check(resolved.size()==141,"all 141 balance leaves accounted for");
 auto all=original;int migrated=0;
 for(const auto &row:overrideSettings())if(std::string(row.category)=="Items"||std::string(row.category)=="Shops & services") {
     ++migrated;if(row.readOnly){rejects([&]{all.setValue(row.id,all.value(row.id)==0?1:0);},"T04 mode restriction");continue;}
     all.setValue(row.id,all.value(row.id)==row.maximum?row.minimum:row.maximum);
     rejects([&]{all.setValue(row.id,row.maximum+1);},"T04 range validation");
 }
 check(migrated==79,"T04 covers all 79 remaining controls");all.validate();check(OverrideProfile::parse(all.json())==all,"all T04 settings self-contained roundtrip");
 for(const auto &line:all.changesFrom(original))check(line.find("Imported setting")==std::string::npos,"all migrated review labels readable");
 auto &s=*items.run;
 check(items.overrideSettingContext("moms_eye_chance_multiplier").find("chance 0.0%")!=std::string::npos,"unowned chance context is zero");
 // Deliberate test kit only. Apply must never grant any of these items itself.
 for(uint32_t id:{1U,4U,32U,196U,343U,255U,55U,119U,8U,10U})s.grant({"isaac",ItemKind::Collectible,id});
 s.grant(YumHeartKey);s.activeItem->charge=2;s.player.hp=3;s.player.soulHearts=0;
 s.bookProtectionRemaining=2.75;s.ivBagCooldown=.35;s.heldTrinket=CancerKey;s.pills.consumed[14]=1;
 Projectile oldShot{};oldShot.velocity={2,0,3};oldShot.damage=7;s.projectiles.push_back(oldShot);
 items.applyOverrides(original,items.overrideEditRevision());const auto before=snapshot(items);const auto stats=s.effectivePlayerStats();
 auto tuned=items.currentOverrides();
 for(const auto &[id,v]:std::vector<std::pair<std::string,double>>{
 {"sad_onion_strength",0},{"cricket_head_strength",0},{"wire_coat_hanger.tears_strength",0},{"squeezy.tears_strength",0},{"latch_key.luck_strength",150},{"screw.tears_strength",0},{"screw.shot_speed_strength",0},{"moms_eye_chance_multiplier",50},{"trinkets.cancer_strength",0},{"pills.stat_strength",0},{"temperance.blood_bag_strength",0},
 {"yum_heart.healing",1.5},{"yum_heart.recharge",2},{"yum_heart.binding",2},{"book_of_shadows.duration",7.3},{"book_of_shadows.recharge",2},{"temperance.iv_cooldown",1.25},
 {"brother_bobby.damage",150},{"brother_bobby.interval",175},{"brother_bobby.movement",80},{"brother_bobby.shot_speed",70},{"halo_of_flies.orbit_speed",125},{"halo_of_flies.orbit_radius",110},{"halo_of_flies.contact_radius",90},
 {"coin_beggar.cost",3},{"coin_beggar.outcome",5},{"coin_donation.outcome",2},{"temperance.outcome",3},{"keeper.outcome",4},{"blood_machine_explosions.outcome",2},{"grab_bags.price",9},{"shop_heart_price",7},{"batteries.charges",2}})tuned.setValue(id,v);
 check(snapshot(items)==before&&!items.overridesNeedRebuild(tuned),"T04 draft is pure and live settings do not rebuild");items.applyOverrides(tuned,items.overrideEditRevision());
 const auto effective=s.effectivePlayerStats();check(effective.tearsPerSecond<stats.tearsPerSecond&&effective.damage==s.player.attributes.damage&&effective.speed==s.player.attributes.speed&&effective.shotSpeed==s.player.attributes.shotSpeed,"owned modifiers reach actual effective stats independently");
 check(effective.luck==s.player.attributes.luck+1.5f&&items.overrideSettingContext("moms_eye_chance_multiplier").find("chance 32.5%")!=std::string::npos,"applied effective Luck/probability context");
 check(s.brotherBobby.damage==1.5f&&s.brotherBobby.interval==1.75f&&s.haloOfFlies.orbitRadius==1.1f,"companion consumers receive values");
 check(s.activeItem->charge==2&&s.player.hp==3&&s.bookProtectionRemaining==2.75&&s.ivBagCooldown==.35&&s.projectiles.back().damage==7,"Apply preserves charge, health, running timers and flying shots");
 const auto file=dir/"t04-experiment.json";tuned.save(file);check(OverrideProfile::load(file)==tuned,"T04 file roundtrip");
 items.applyOverrides(original,items.overrideEditRevision());check(snapshot(items)==before,"T04 Apply and restore preserves exact inventory, resources, RNG, actors, timers, pending rewards and geometry");
 items.applyOverrides(tuned,items.overrideEditRevision());s.bookProtectionRemaining=0;s.ivBagCooldown=0;s.activeItem->charge=4;
 check(s.useActiveItem()&&s.player.hp==6&&s.activeItem->charge==0,"ordinary active use consumes charge and selected 1.5-heart healing");
 clear(items,combats(items)[0]);check(s.activeItem->charge==2,"ordinary eligible clear uses selected recharge");
 s.jumpDebug(0);s.activeItem->charge=0;check(s.spawnBattery(s.player.position),"physical battery fixture");
 auto disabled=tuned;disabled.setValue("batteries.enabled",0);items.applyOverrides(disabled,items.overrideEditRevision());for(int i=0;i<180;++i)s.step({});check(s.activeItem->charge==0,"disabled battery remains uncollected");
 items.applyOverrides(tuned,items.overrideEditRevision());s.step({});check(s.activeItem->charge==2,"same battery collects selected charge after enable");
 items.restartExhibition(false);check(items.currentOverrides()==tuned&&items.run->items.empty(),"retry keeps settings without granting test-kit items");
 std::cout<<"PASS T04 141-leaf coverage, 79 typed controls, validation/files, readable reviews, pure drafts, exact live-state preservation, effective owned stats, context, active use/recharge, battery and retry\n";
 }
 {
 Game shop(dir/"t04-shop.save");configure(shop);auto p=shop.currentOverrides();p.setValue("shop_level_override",5);p.setValue("shop_collectible_pool",0);p.setValue("shop_upgrade_price",9);
 shop.applyOverrides(p,shop.overrideEditRevision(),true);check(shop.balancePreset.shopUpgradePrice==9&&shop.balancePreset.shopLevelOverride==-1&&shop.overridesNeedRebuild(p),"price applies while shop generation waits");
 shop.applyOverrides(p,shop.overrideEditRevision());auto &s=*shop.run;check(s.shopLevel==4&&s.shopCollectiblePool==0&&!s.upgradedShop.empty(),"named shop-level/pool choices generate real stock");
 s.jumpDebug(s.arena.shopRoom);s.moneyCollected=99;s.grant({"isaac",ItemKind::Collectible,64});
 auto price=p;price.setValue("shop_upgrade_price",11);shop.applyOverrides(price,shop.overrideEditRevision());
 check(s.shopPrice(11,-1)==sourceShopDiscountPrice(11,1),"real owned discount resolves updated base price");
 check(shop.overrideSettingContext("shop_upgrade_price").find("stock prices")!=std::string::npos,"current stock price context");
 const int slot=0;const int cost=s.upgradedShopPrice(slot);const auto money=s.money();check(s.canBuyUpgradedShop(slot)&&s.payUpgradedShop(slot)&&s.money()==money-cost&&s.upgradedShop[slot].sold,"ordinary purchase pays resolved price once");check(!s.payUpgradedShop(slot),"sold stock cannot pay twice");
 std::cout<<"PASS T04 staged shop pool/level, live price, real owned discount and once-only purchase\n";
 }
 {
 Game service(dir/"t04-service.save");configure(service);auto &s=*service.run;
 auto at=s.player.position;at.z+=1;s.moneyCollected=20;
 s.coinDonationMachines.push_back({at,s.room,42});auto never=service.currentOverrides();never.setValue("coin_donation.outcome",1);service.applyOverrides(never,service.overrideEditRevision());
 for(int i=0;i<4&&s.coinDonationMachines.back().phase==CoinDonationMachine::Phase::Idle;++i)s.step({});
 check(s.money()==19&&s.coinDonationMachines.back().phase==CoinDonationMachine::Phase::Inserting,"ordinary contact starts paid donation");
 const auto cycle=s.coinDonationMachines.back().cycle;auto jam=never;jam.setValue("coin_donation.outcome",2);jam.setValue("coin_donation.cycle_speed",200);jam.setValue("coin_donation.enabled",0);service.applyOverrides(jam,service.overrideEditRevision());
 check(s.coinDonationMachines.back().cycle==cycle,"paid donation keeps committed tuning");s.player.position.z-=4;for(int i=0;i<90;++i)s.step({});
 check(s.donation.bank==1&&!s.donation.jammed&&s.money()==19,"paid cycle completes with old outcome once; disabled prevents new payments");
 jam.setValue("coin_donation.enabled",1);service.applyOverrides(jam,service.overrideEditRevision());s.player.position=at;s.player.position.z-=1;for(int i=0;i<90;++i)s.step({});
 check(s.donation.bank==2&&s.donation.jammed&&s.money()==18,"next real payment uses new forced jam");
 std::cout<<"PASS T04 paid service snapshot, disable gate, next-cycle forced outcome and no Apply payment\n";
 }
 {
 Game combined(dir/"t04-combined.save"),split(dir/"t04-split.save");configure(combined);configure(split);
 auto p=combined.currentOverrides();p.setValue("room_size_scale",111);p.setValue("wire_coat_hanger.available",0);p.setValue("squeezy.available",0);p.setValue("latch_key.available",0);p.setValue("shop_level_override",4);p.setValue("shop_collectible_pool",3);p.setValue("coin_beggar.cost",2);p.setValue("grab_bags.price",10);
 split.applyOverrides(p,split.overrideEditRevision(),true);split.applyOverrides(p,split.overrideEditRevision());combined.applyOverrides(p,combined.overrideEditRevision());
 check(snapshot(combined)==snapshot(split),"mixed item eligibility/shop/service Apply equals live-then-map exactly");
 std::cout<<"PASS T04 mixed generation and live settings retain deterministic state\n";
 }
 // T05: rendering settings own a separate baseline and v3 file section.
 {
 Game viewGame(dir/"t05-view.save");configure(viewGame);auto original=viewGame.currentOverrides();
 const auto before=snapshot(viewGame);const auto viewBefore=viewGame.currentOverrideView();
 auto v=original;for(const auto &[id,value]:std::vector<std::pair<std::string,double>>{{"view.vegetation_percent",351},{"view.ground_detail",0},{"view.shot_size_percent",22},{"view.visual_helpers",1},{"view.style",7},{"view.sandstorm",1},{"view.fps_cap",73}})v.setValue(id,value);
 check(original.json().find("combat_effects")==std::string::npos && OverrideProfile::parse(original.json())==original,
       "older View files use the standard combat effects");
 check(original.value("view.extend_cliffs")==1 && original.json().find("extend_cliffs")==std::string::npos,
       "older View files enable cliff extension");
 v.setValue("view.extend_cliffs",0);
 check(original.value("view.background_cliff_percent")==8 && original.json().find("background_cliff_percent")==std::string::npos,
       "older View files use the approved eight percent lift");
 for(double value:{-1.,8.5,9.})
     rejects([&]{v.setValue("view.background_cliff_percent",value);},"background cliff lift range");
 v.setValue("view.background_cliff_percent",0);
 check(OverrideProfile::parse(v.json()).value("view.background_cliff_percent")==0,
       "zero lift survives experiment export");
 v.setValue("view.background_cliff_percent",4);
 check(original.value("view.breakable_cover")==2 && original.json().find("breakable_cover")==std::string::npos,
       "unconfigured visual profiles default to dried buffalo dung");
 for(double value:{-1.,.5,3.})
     rejects([&]{v.setValue("view.breakable_cover",value);},"invalid cover choice");
 for(int style:{0,1,2}) {
     v.setValue("view.breakable_cover",style);
     auto saved=OverrideProfile::parse(v.json());
     check(saved.value("view.breakable_cover")==style && saved.baselineValue("view.breakable_cover")==2,
           "cover selection and original baseline survive export");
     auto settings=viewGame.visualSettings;
     saved.view->applyVisuals(settings);
     const auto path=dir/"cover.cfg";
     check(int(settings.breakableCover)==style && saveVisualSettings(path,settings) &&
           loadVisualSettings(path)==settings,"cover survives visual settings roundtrip");
 }
 check(original.value("view.passage_scenery")==4 && original.value("view.creek_erosion")==1 &&
       original.value("view.creek_dried_mud")==1 && original.json().find("creek_")==std::string::npos,
       "fresh floors enable mixed scenery with both creek surfaces");
 auto oldView=nlohmann::json::parse(original.json());
 oldView["base"]["view"].erase("passage_scenery");
 oldView["settings"]["view"].erase("passage_scenery");
 auto legacyBanks=OverrideProfile::parse(oldView.dump());
 check(legacyBanks.value("view.passage_scenery")==0 && legacyBanks.baselineValue("view.passage_scenery")==0 &&
       legacyBanks.json().find("passage_scenery")==std::string::npos,"legacy Original stays off");
 check(original.value("view.dry_lakes")==1 && original.json().find("dry_lakes")==std::string::npos,
       "older creek profiles include lake beds");
 check(original.value("view.mountain_passes")==0 && original.value("view.riverbank_trails")==0 &&
       original.json().find("mountain_passes")==std::string::npos &&
       original.json().find("riverbank_trails")==std::string::npos,"preserve pre-C3 profiles");
 check(original.value("view.wind_arch")==1 && original.json().find("wind_arch")==std::string::npos,
       "older View files inherit the selected wind arch");
 check(original.value("view.riverbank_plants")==1 && original.json().find("riverbank_plants")==std::string::npos,
       "older View files inherit the riverbank shrubs");
 check(original.value("view.cliff_stones")==1 && original.value("view.riverbank_stones")==1 &&
       original.json().find("_stones")==std::string::npos,"older View files inherit both stone treatments");
 check(original.value("view.continuous_creeks")==1 && original.json().find("continuous_creeks")==std::string::npos,
       "older View files inherit continuous dry creeks");
 check(original.value("view.mine_approach")==1 && original.json().find("mine_approach")==std::string::npos,
       "older View files inherit mine approach props");
 check(original.value("view.wagon_wreck")==1 && original.value("view.flood_debris")==1 &&
       original.json().find("wagon_wreck")==std::string::npos && original.json().find("flood_debris")==std::string::npos,
       "older View files inherit both roadside and dry creek scenes");
 check(original.value("view.prospector")==1 && original.json().find("prospector")==std::string::npos,
       "older View files inherit washing stations");
 check(original.value("view.overnight_camp")==1 && original.json().find("overnight_camp")==std::string::npos,
       "older View files inherit sheltered camps");
 check(original.value("view.watering_stop")==1 && original.json().find("watering_stop")==std::string::npos,
       "older View files inherit watering stops");
 check(original.value("view.cactus_valley")==0 && original.json().find("cactus_valley")==std::string::npos,
       "older View files preserve existing vegetation");
 check(original.value("view.dry_river_basin")==0 && original.json().find("dry_river_basin")==std::string::npos,
       "older View files preserve existing creek mouths");
 check(original.value("view.abandoned_settlement")==1 && original.json().find("abandoned_settlement")==std::string::npos,
       "old presets inherit the accepted settlement");
 check(original.value("canyon.room_relief")==0 && original.baselineValue("canyon.room_relief")==0 &&
       original.json().find("canyon.room_relief")==std::string::npos,"ordinary rooms stay flat by default");
 for(int amount:{1,50,100}) {
     auto edited=original;
     edited.setValue("canyon.room_relief",amount);
     check(OverrideProfile::parse(edited.json())==edited && edited.landscape.roomRelief==amount,
           "room slopes lost in export");
 }
 check(original.value("view.wind_exposed_plateau")==0 && original.json().find("wind_exposed_plateau")==std::string::npos,
       "old presets keep the wind-exposed plateau off");
 check(original.value("view.ancient_ruins")==0 && original.json().find("ancient_ruins")==std::string::npos,
       "old presets keep the ruins off");
 check(original.value("view.eroded_sandstone")==0 && original.json().find("eroded_sandstone")==std::string::npos,
       "old presets keep the unweathered cliff");
 check(original.value("view.desert_oasis")==0 && original.json().find("desert_oasis")==std::string::npos,
       "old presets should keep the playable spring off");
 check(original.value("view.collapsed_canyon")==1 && original.json().find("collapsed_canyon")==std::string::npos,
       "older View files inherit collapsed canyon");
 check(original.value("view.open_vistas")==1 && original.json().find("open_vistas")==std::string::npos,
       "older View files inherit open vistas");
 {
     auto prefs=viewGame.visualSettings;
     prefs.creekStyles.openVistas=false;
     check(saveVisualSettings(dir/"closed.cfg",prefs) && loadVisualSettings(dir/"closed.cfg")==prefs,
           "closed cliffs survive saving with otherwise default visual preferences");
 }
 check(original.value("view.vista_limit")==2 && original.value("view.vista_ridges")==0 &&
       original.value("view.vista_open_banks")==1 && original.value("view.vista_join")==1 &&
       original.value("view.vista_chance")==100 && original.json().find("vista_")==std::string::npos,
       "default vista options stay sparse");
 for(int chance:{0,1,37,99,100}) {
     auto trial=original;
     trial.setValue("view.open_vistas",1);
     trial.setValue("view.vista_chance",chance);
     trial.setValue("view.vista_scale",3);
     trial.setValue("view.vista_limit",1);
     trial.setValue("view.vista_mine",0);
     check(OverrideProfile::parse(trial.json())==trial && !viewGame.overridesNeedRebuild(trial),
           "vista chance changed the map or failed to reload");
     auto prefs=viewGame.visualSettings;
     trial.view->applyVisuals(prefs);
     check(prefs.creekStyles.vistas.chance==chance && saveVisualSettings(dir/"chance.cfg",prefs) &&
           loadVisualSettings(dir/"chance.cfg")==prefs,"lost vista chance in visual settings");
 }
 for(double bad:{-1.,2.5,101.}) {
     auto invalid=oldView;
     invalid["settings"]["view"]["vista_chance"]=bad;
     rejects([&]{OverrideProfile::parse(invalid.dump());},"invalid vista chance in JSON");
     rejects([&]{v.setValue("view.vista_chance",bad);},"invalid vista chance in editor");
 }
 {
     auto preview=nlohmann::json::parse(original.json());
     preview["settings"]["view"]["vista_town"]=true;
     auto restored=OverrideProfile::parse(preview.dump());
     check(restored==original && restored.json().find("vista_town")==std::string::npos,
           "retired vista should be read once and discarded");
     auto prefs=viewGame.visualSettings;
     prefs.creekStyles.openVistas=true;
     prefs.creekStyles.vistas.chimney=false;
     prefs.creekStyles.vistas.enabled={false,true,false,false,true};
     const auto path=dir/"retired.cfg";
     check(saveVisualSettings(path,prefs),"write v26 fixture");
     std::ifstream input(path);
     std::string text((std::istreambuf_iterator<char>(input)),{});
     input.close();
     check(text.starts_with("DEATHWARD_VISUAL 26"),"expected v26 fixture");
     text.replace(text.find("26"),2,"27");
     // v27 had an additional scene switch before Cactus Valley and the life controls.
     const auto end=text.rfind('\n',text.rfind('\n',text.size()-2)-1);
     text.insert(end," 1");
     std::ofstream(path)<<text;
     check(loadVisualSettings(path)==prefs,"retired bit shifted other scene settings");
 }
 {
     auto basin=original;
     basin.setValue("view.dry_river_basin",1);
     auto preview=nlohmann::json::parse(basin.json());
     preview["settings"]["view"]["mine_excavation"]=false;
     auto restored=OverrideProfile::parse(preview.dump());
     check(restored==basin && restored.json().find("mine_excavation")==std::string::npos,
           "retired excavation should not disable collapsed canyon");
     preview["settings"]["view"]["collapsed_canyon"]=true;
     check(OverrideProfile::parse(preview.dump())==basin,"explicit preview setting remains enabled");
     auto disabled=basin;
     disabled.setValue("view.collapsed_canyon",0);
     check(nlohmann::json::parse(disabled.json()).at("settings").at("view").at("collapsed_canyon")==false &&
           disabled.view->revision()!=basin.view->revision(),"disabled collapse must export and change revision");
     auto prefs=viewGame.visualSettings;
     basin.view->applyVisuals(prefs);
     const auto path=dir/"retired-cliff.cfg";
     check(saveVisualSettings(path,prefs),"write v32 fixture");
     std::ifstream input(path);
     std::string text((std::istreambuf_iterator<char>(input)),{});
     input.close();
     check(text.starts_with("DEATHWARD_VISUAL 32"),"expected v32 fixture");
     text.replace(text.find("32"),2,"33");
     std::ofstream(path)<<text<<"0\n";
     check(loadVisualSettings(path)==prefs,"retired v33 scene must not disable new scenery");
     text.replace(text.find("33"),2,"34");
     std::ofstream(path)<<text<<"1\n";
     check(loadVisualSettings(path)==prefs,"explicit v34 preview must still load");
 }
 check(original.value("view.vista_scale")==0,"old presets keep the original valley size");
 for (int scale=0;scale<=4;++scale) {
     auto trial=original;
     trial.setValue("view.vista_join",scale>1);
     trial.setValue("view.vista_open_banks",scale%2);
     trial.setValue("view.vista_scale",scale);
     check(OverrideProfile::parse(trial.json())==trial && !viewGame.overridesNeedRebuild(trial),
           "valley scale must survive export and apply live");
     auto prefs=viewGame.visualSettings;
     trial.view->applyVisuals(prefs);
     check(prefs.creekStyles.vistas.openBanks==bool(scale%2) && prefs.creekStyles.vistas.join==(scale>1) &&
           saveVisualSettings(dir/"depth.cfg",prefs) && loadVisualSettings(dir/"depth.cfg")==prefs,
           "valley scale preference did not round trip");
 }
 for(double bad:{-1.,1.5,5.}) {
     auto invalid=oldView;
     invalid["settings"]["view"]["vista_scale"]=bad;
     rejects([&]{OverrideProfile::parse(invalid.dump());},"invalid valley scale in JSON");
     rejects([&]{v.setValue("view.vista_scale",bad);},"invalid valley scale in editor");
 }
 for(int mask=0;mask<4096;++mask) {
     auto trial=original;
     int bit=1;
     for(auto id:{"view.vista_cabin","view.vista_ranch","view.vista_mine","view.vista_oasis",
                  "view.vista_canyon","view.vista_ridges","view.vista_eagle","view.vista_chimney","view.vista_horses",
                  "view.vista_windmill","view.vista_campfire"}) {
         trial.setValue(id,(mask&bit)!=0);
         bit<<=1;
     }
     trial.setValue("view.vista_limit",1+(mask>>11));
     check(OverrideProfile::parse(trial.json())==trial&&!viewGame.overridesNeedRebuild(trial),
           "vista choices must survive export and apply live");
     auto prefs=viewGame.visualSettings;
     trial.view->applyVisuals(prefs);
     check(saveVisualSettings(dir/"vistas.cfg",prefs)&&loadVisualSettings(dir/"vistas.cfg")==prefs,
           "vista scenes survive visual preferences");
 }
 for(int limit:{0,3})rejects([&]{v.setValue("view.vista_limit",limit);},"invalid vista limit");
 for(int mask=0;mask<16384;++mask) {
     auto trial=original;
     trial.setValue("view.cactus_valley",(mask>>6)&1);
     trial.setValue("view.dry_river_basin",(mask>>7)&1);
     trial.setValue("view.collapsed_canyon",(mask>>8)&1);
     trial.setValue("view.desert_oasis",(mask>>9)&1);
     trial.setValue("view.eroded_sandstone",(mask>>10)&1);
     trial.setValue("view.abandoned_settlement",(mask>>11)&1);
     trial.setValue("view.ancient_ruins",(mask>>12)&1);
     trial.setValue("view.wind_exposed_plateau",mask>>13);
     trial.setValue("view.wagon_wreck",mask&1);
     trial.setValue("view.flood_debris",(mask>>1)&1);
     trial.setValue("view.prospector",(mask>>2)&1);
     trial.setValue("view.overnight_camp",(mask>>3)&1);
     trial.setValue("view.watering_stop",(mask>>4)&1);
     trial.setValue("view.open_vistas",(mask>>5)&1);
     check(OverrideProfile::parse(trial.json())==trial&&!viewGame.overridesNeedRebuild(trial),
           "each scene switches live and survives export independently");
     auto prefs=viewGame.visualSettings;
     trial.view->applyVisuals(prefs);
     check(saveVisualSettings(dir/"stories.cfg",prefs)&&loadVisualSettings(dir/"stories.cfg")==prefs,
           "scene switches survive visual preferences");
 }
 for(int mask=0;mask<2048;++mask) {
     auto trial=original;
     trial.setValue("view.creek_erosion",mask&1);
     trial.setValue("view.creek_dried_mud",(mask>>1)&1);
     trial.setValue("view.dry_lakes",(mask>>2)&1);
     trial.setValue("view.mountain_passes",(mask>>3)&1);
     trial.setValue("view.riverbank_trails",(mask>>4)&1);
     trial.setValue("view.wind_arch",(mask>>5)&1);
     trial.setValue("view.riverbank_plants",(mask>>6)&1);
     trial.setValue("view.cliff_stones",(mask>>7)&1);
     trial.setValue("view.riverbank_stones",(mask>>8)&1);
     trial.setValue("view.continuous_creeks",(mask>>9)&1);
     trial.setValue("view.mine_approach",mask>>10);
     check(OverrideProfile::parse(trial.json())==trial&&!viewGame.overridesNeedRebuild(trial),
           "creek switches are live and survive export");
     auto prefs=viewGame.visualSettings;
     trial.view->applyVisuals(prefs);
     check(saveVisualSettings(dir/"creek.cfg",prefs)&&loadVisualSettings(dir/"creek.cfg")==prefs,
           "creek switches survive visual preferences");
 }
 for(const char *id:{"view.creek_erosion","view.creek_dried_mud","view.dry_lakes","view.mountain_passes","view.riverbank_trails","view.wind_arch","view.riverbank_plants",
                     "view.cliff_stones","view.riverbank_stones","view.continuous_creeks","view.mine_approach",
                     "view.wagon_wreck","view.flood_debris","view.prospector","view.overnight_camp","view.watering_stop","view.open_vistas","view.cactus_valley","view.dry_river_basin","view.collapsed_canyon","view.desert_oasis","view.eroded_sandstone","view.abandoned_settlement","view.ancient_ruins","view.wind_exposed_plateau",
                     "view.vista_open_banks","view.vista_cabin","view.vista_ranch","view.vista_mine","view.vista_oasis",
                     "view.vista_canyon","view.vista_ridges","view.vista_eagle","view.vista_chimney","view.vista_horses",
                  "view.vista_windmill","view.vista_campfire"}) {
     rejects([&]{v.setValue(id,2);},"creek switches are boolean");
     auto invalid=oldView;
     invalid["settings"]["view"][std::string(id).substr(5)]=1;
     rejects([&]{OverrideProfile::parse(invalid.dump());},"creek switches require boolean JSON");
 }
 v.setValue("view.creek_erosion",0);
 v.setValue("view.dry_lakes",0);
 check(original.json().find("trail_")==std::string::npos,"default trail tuning stays sparse");
 for (const auto &row:overrideSettings()) if(std::string_view(row.id).starts_with("view.trail_")) {
     for(double bad:{row.minimum-1,row.minimum+.5,row.maximum+1}) {
         rejects([&]{v.setValue(row.id,bad);},"whole values in trail ranges");
         auto file=oldView;
         file["settings"]["view"][row.id+5]=bad;
         rejects([&]{OverrideProfile::parse(file.dump());},"invalid trail import");
     }
     v.setValue(row.id,row.kind==OverrideValueKind::Choice?2:row.maximum);
 }
 check(v.view->creekStyles.placement==TrailTuning{2,2,150,100,150,5},"all trail settings");
 auto trailPrefs=viewGame.visualSettings;
 v.view->applyVisuals(trailPrefs);
 check(saveVisualSettings(dir/"trail.cfg",trailPrefs)&&loadVisualSettings(dir/"trail.cfg")==trailPrefs,
       "trail preferences survive restart");
 trailPrefs.creekStyles.placement.slideLimit=5;
 check(!saveVisualSettings(dir/"trail.cfg",trailPrefs),"reject out of range trail preferences");
 for(double mode:{-1.,1.5,7.})
     rejects([&]{v.setValue("view.passage_scenery",mode);},"passage scenery choice");
 for(int mode:{1,2,3,4,5,6}){
     v.setValue("view.passage_scenery",mode);
     check(OverrideProfile::parse(v.json()).value("view.passage_scenery")==mode,
           "each passage mode survives export");
 }
 v.setValue("view.passage_scenery",4);
 for(const std::string group:{"dodge","hit","death"}) {
     const auto key="view."+group+"_";
     v.setValue(key+"count",group=="dodge"?3:group=="hit"?9:22);
     v.setValue(key+"intensity_percent",group=="dodge"?0:group=="hit"?65:90);
     v.setValue(key+"size_percent",group=="dodge"?50:group=="hit"?101:180);
     v.setValue(key+"lifetime_percent",group=="dodge"?200:group=="hit"?90:25);
     rejects([&]{v.setValue(key+"count",group=="dodge"?9:49);},"effect count limit");
     rejects([&]{v.setValue(key+"intensity_percent",101);},"effect opacity limit");
     rejects([&]{v.setValue(key+"size_percent",24);},"effect size limit");
     rejects([&]{v.setValue(key+"lifetime_percent",25.5);},"whole lifetime percent");
 }
 check(v.view->combatEffects==CombatEffects{{3,0,50,200},{9,65,101,90},{22,90,180,25}},"independent controls");
 check(snapshot(viewGame)==before&&viewGame.currentOverrideView()==viewBefore&&!viewGame.overridesNeedRebuild(v),"View editing stays pure and never rebuilds geometry");
 for(const auto &[id,value]:std::vector<std::pair<std::string,double>>{{"view.vegetation_percent",501},{"view.vegetation_percent",30.5},{"view.shot_size_percent",14},{"view.fps_cap",0},{"view.fps_cap",1001},{"view.style",17}})rejects([&]{v.setValue(id,value);},"View numeric bounds");
 for(const auto &row:overrideSettings())if(row.viewRead&&row.kind==OverrideValueKind::Choice)check(std::string(row.choices).find('/')==std::string::npos,"flat named choices must not create FLTK submenus");
 auto invalid=v;invalid.balance->roomMinHalfTiles=10;invalid.balance->roomMaxHalfTiles=5;rejects([&]{viewGame.applyOverrides(invalid,viewGame.overrideEditRevision());},"invalid mixed map/View rejected before apply");check(snapshot(viewGame)==before&&viewGame.currentOverrideView()==viewBefore,"invalid mixed apply leaves both owners unchanged");
 viewGame.applyOverrides(v,viewGame.overrideEditRevision());check(viewGame.currentOverrideView()==*v.view&&viewGame.visualSettings.canyonRiver==true&&viewGame.exhibition->visuals.vegetation==351,"selected View reaches real visual/style/weather/FPS owners without river mutation");
 auto unchanged=decodeExpedition(snapshot(viewGame),viewGame.run->summary());auto old=decodeExpedition(before,viewGame.run->summary());unchanged.run->developmentOverrideProfile=old.run->developmentOverrideProfile;
 check(encodeExpedition(*unchanged.run,old.applied,old.draft,old.next,old.hub)==before,"View Apply preserves exact simulation, birth shots, RNG, collision, geometry, health and inventory");
 check(viewGame.currentOverrides().viewBaseline==original.viewBaseline,"View Reset baseline remains immutable");
 auto bytes=nlohmann::json::parse(v.json());check(bytes["schema_version"]==3&&bytes["settings"]["view"]["style"]=="woodcut"&&bytes["settings"]["view"]["fps_cap"]==73,"v3 separate View section uses named style and explicit FPS");
 check(OverrideProfile::parse(v.json())==v,"v3 exact file roundtrip");
 {
     auto bad=bytes;
     bad["settings"]["view"]["extend_cliffs"]=1;
     rejects([&]{OverrideProfile::parse(bad.dump());},"cliff extension requires a boolean");
     for(const auto &mode:{nlohmann::json(7),nlohmann::json(-1),nlohmann::json(0.5),nlohmann::json(true),nlohmann::json(4294967297ULL)}) {
         bad=bytes;
         bad["settings"]["view"]["passage_scenery"]=mode;
         rejects([&]{OverrideProfile::parse(bad.dump());},"invalid passage scenery mode");
         bad=bytes;
         bad["settings"]["view"]["breakable_cover"]=mode;
         rejects([&]{OverrideProfile::parse(bad.dump());},"invalid breakable cover model");
     }
     for(const auto &lift:{nlohmann::json(9),nlohmann::json(-1),nlohmann::json(0.5),nlohmann::json(4294967297ULL)}) {
         bad=bytes;
         bad["settings"]["view"]["background_cliff_percent"]=lift;
         rejects([&]{OverrideProfile::parse(bad.dump());},"invalid background cliff lift");
     }
     bad=bytes;
     bad["settings"]["canyon.room_relief"]=101;
     rejects([&]{OverrideProfile::parse(bad.dump());},"room slope too steep");
     bad["settings"]["canyon.room_relief"]=false;
     rejects([&]{OverrideProfile::parse(bad.dump());},"room slope needs an integer");
     bad=bytes;
     bad["settings"]["canyon.rock_shelves"]=0;
     rejects([&]{OverrideProfile::parse(bad.dump());},"rock shelves require a boolean");
 }
 const auto prefs=dir/"effects.cfg";
 check(saveVisualSettings(prefs,viewGame.visualSettings)&&loadVisualSettings(prefs)==viewGame.visualSettings,
       "visual preferences retain combat effects");
 for(const auto &value:{nlohmann::json(9),nlohmann::json(0.5),nlohmann::json(4294967297ULL)}) {
     auto bad=bytes;
     bad["settings"]["view"]["combat_effects"]["dodge"]["count"]=value;
     rejects([&]{OverrideProfile::parse(bad.dump());},"bad effect count");
 }
 auto customBase=v;
 customBase.viewBaseline=v.view;
 customBase.view=original.view;
 check(OverrideProfile::parse(customBase.json())==customBase,"custom effect baseline survives a reset and export");
 for(const auto &badValue:{nlohmann::json(-1),nlohmann::json(1001),nlohmann::json(4294967356ULL),nlohmann::json(60.5),nlohmann::json("60")}){auto bad=bytes;bad["settings"]["view"]["fps_cap"]=badValue;rejects([&]{OverrideProfile::parse(bad.dump());},"strict FPS JSON rejects overflow, fractional and string input");}
 {auto bad=bytes;bad["settings"]["view"]["ground_detail"]=1;rejects([&]{OverrideProfile::parse(bad.dump());},"strict boolean View parse");bad=bytes;bad["base"]["view"]["style"]="unknown";rejects([&]{OverrideProfile::parse(bad.dump());},"unknown baseline style");bad=bytes;bad["settings"]["view"]["unknown"]=1;rejects([&]{OverrideProfile::parse(bad.dump());},"unknown View field");}
 const auto file=dir/"t05-view-experiment.json";v.save(file);Game fresh(dir/"t05-fresh.save");configure(fresh);fresh.loadOverrides(file);check(fresh.currentOverrides()==v,"fresh game loads one v3 file");fresh.restartExhibition(false);check(fresh.currentOverrides()==v&&fresh.currentOverrideView()==*v.view,"retry retains all selected View settings and baseline");
 // Legacy files contain no View owner, so import retains current values and reset baseline.
 auto legacy=v;legacy.view.reset();legacy.viewBaseline.reset();check(nlohmann::json::parse(legacy.json())["schema_version"]==2,"v2 fixture");auto imported=fresh.prepareOverrides(OverrideProfile::parse(legacy.json()));check(imported.view==v.view&&imported.viewBaseline==v.viewBaseline,"v2 keeps current View and selected reset baseline");
 OverrideProfile one;one.baseRevision=fresh.overrideBaseRevision();one.extraDynamiteChance=5;auto importedOne=fresh.prepareOverrides(OverrideProfile::parse(one.json()));check(importedOne.view==v.view,"v1 keeps current View");
 auto oldPreset=fresh.prepareOverrides(OverrideProfile::parse(original.balance->json()));check(oldPreset.view==v.view,"old balance presets retain current View");
 const auto stale=fresh.overrideEditRevision();fresh.setDevelopmentFrameCap(90);const auto afterExternal=snapshot(fresh);rejects([&]{fresh.applyOverrides(v,stale);},"external FPS change invalidates editor draft");check(snapshot(fresh)==afterExternal,"stale display draft rejection is pure");
 fresh.restartExhibition(false);check(fresh.exhibition->frameCap==90&&fresh.currentOverrides().view->frameCap==90,"existing pause FPS shortcuts survive retry after an experiment");
 auto unlimited=fresh.currentOverrides();unlimited.setValue("view.fps_mode",1);check(unlimited.value("view.fps_cap")==0,"Uncapped is a named mode");fresh.applyOverrides(unlimited,fresh.overrideEditRevision());fresh.restartExhibition(false);check(fresh.currentOverrides()==unlimited&&fresh.exhibition->frameCap==0,"Uncapped file/current/retry identity");
 auto reset=unlimited;for(const auto &row:overrideSettings())if(row.viewRead){if(std::string(row.id)=="view.fps_cap"&&reset.view->frameCap==0)continue;reset.setValue(row.id,reset.baselineValue(row.id));}check(reset.view==original.viewBaseline,"group reset restores exact selected View defaults");
 // Live-only includes display edits and retains the generation draft.
 auto mixed=reset;mixed.setValue("room_size_scale",112);mixed.setValue("view.vegetation_percent",312);fresh.applyOverrides(mixed,fresh.overrideEditRevision(),true);check(fresh.visualSettings.vegetation==312&&fresh.overridesNeedRebuild(mixed),"live-only applies View while map stays pending");fresh.applyOverrides(mixed,fresh.overrideEditRevision());check(fresh.run->roomSizeScale==1.12f&&fresh.visualSettings.vegetation==312,"full Apply retains selected View across regeneration");
 std::cout<<"PASS T05 pure View drafts, exact simulation equality, validation/strict v3, legacy v1/v2/preset imports, immutable display baseline, real owners, stale checks, retry/FPS/Uncapped and mixed map Apply\n";
 }
 std::cout<<"PASS T01 independent player/shooting/view consumers, immutable baseline, pure drafts, old imports, v2 one-file/retry, map import, stale/patch validation\n";
 std::cout<<"PASS exact seeded state/RNG and ordinary rewards, chance thresholds, order independence, collection, no retroactive reroll, snapshots, retries, deferred delivery, file validation, booth isolation\n";
 }
 checkCanyonTuning(dir);
 CloseWindow();std::filesystem::remove_all(dir);return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<" artifacts="<<dir<<'\n';return 1;}
}
