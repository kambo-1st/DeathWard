#include "overrides/OverrideProfile.hpp"
#include "content/Mechanics.hpp"
#include <nlohmann/json.hpp>
#include <array>
#include <algorithm>
#include <chrono>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include "world/Dungeon.hpp"
#include <set>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif
namespace dw {
namespace {
using Json=nlohmann::json;
constexpr auto decimal=OverrideValueKind::Decimal;
// Scale the float's shortest decimal spelling, not its binary approximation.
// Six decimal percentage places preserve the supported float tuning ranges.
double displayPercent(float value) {
    char buf[64];auto result=std::to_chars(buf,buf+64,value);double decimal=0;
    std::from_chars(buf,result.ptr,decimal);
    return std::round(decimal*100000000.)/1000000.;
}
template<BurstStyle CombatEffects::*group, int BurstStyle::*field>
constexpr OverrideSetting effectField(const char *id, const char *label, const char *section,
                                      const char *help, int low, int high) {
    return {id, "View", label, "combat particles sparks dust glow flecks debris", help,
        field == &BurstStyle::count ? "cubes" : "%", "After Apply, visuals only",
        OverrideValueKind::Integer, double(low), double(high), 1, nullptr, nullptr, nullptr,
        section, "", false, false, 0, nullptr,
        +[](const OverrideView &v) -> double { return (v.combatEffects.*group).*field; },
        +[](OverrideView &v, double x) { (v.combatEffects.*group).*field = int(x); }};
}
template<int TrailTuning::*field>
constexpr OverrideSetting trailField(const char *id,const char *label,const char *keywords,const char *help,
                                     int lo,int hi,const char *units="%") {
    constexpr bool limit=field==&TrailTuning::creekLimit || field==&TrailTuning::slideLimit;
    return {id,"View",label,keywords,help,limit ? "" : units,"After Apply, scenery only",
        limit ? OverrideValueKind::Choice : OverrideValueKind::Integer,double(lo),double(hi),1,
        nullptr,nullptr,nullptr,"Trail placement",limit ? "Off|Up to 1|Up to 2|Up to 3|Automatic" : "",
        false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.placement.*field;},
        +[](OverrideView &v,double x){v.creekStyles.placement.*field=int(x);}};
}
template<VistaKind kind>
constexpr OverrideSetting vistaField(const char *id,const char *label,const char *help) {
    return {id,"View",label,"open vistas valley overlook canyon",help,"","Requires Open vistas",
        OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Vista scenes","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.vistas.enabled[size_t(kind)];},
        +[](OverrideView &v,double x){v.creekStyles.vistas.enabled[size_t(kind)]=bool(x);}};
}
template<bool VistaSettings::*field>
constexpr OverrideSetting vistaLife(const char *id,const char *label,const char *help) {
    return {id,"View",label,"open vistas valley overlook canyon life",help,"","Requires Open vistas",
        OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Vista scenes","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.vistas.*field;},
        +[](OverrideView &v,double x){v.creekStyles.vistas.*field=bool(x);}};
}
constexpr std::array registry{
    OverrideSetting{"player_speed","Player & weapons","Movement speed","walk move speed player", "Base walking speed. Higher values move faster; owned-item modifiers still apply. Eight-direction controls and dodge are unchanged.","stat","Next movement step",decimal,.1,2,.01,&BalancePreset::playerSpeed,nullptr,nullptr,"Movement and shooting"},
    OverrideSetting{"tears_per_second","Player & weapons","Fire rate","tears shooting frequency attacks", "Base shots per second. Higher values fire more often. Owned items still modify the rate; the current cooldown finishes normally.","shots/sec","Next firing cooldown",decimal,.1,10,.01,&BalancePreset::tearsPerSecond,nullptr,nullptr,"Movement and shooting"},
    OverrideSetting{"shot_speed","Player & weapons","Bullet speed","shot speed projectile tears", "Higher values make new bullets travel faster. Firing frequency and maximum distance stay independent. Bullets already flying keep their birth settings.","stat","New shots only",decimal,.1,3,.01,&BalancePreset::shotSpeed,nullptr,nullptr,"Movement and shooting"},
    OverrideSetting{"range_tiles","Player & weapons","Bullet range","range distance flight tiles", "Maximum base bullet travel distance in source-scale tiles. Higher values reach farther. Owned-item modifiers still apply; existing bullets keep their range.","tiles","New shots only",decimal,.5,20,.25,&BalancePreset::rangeTiles,nullptr,nullptr,"Movement and shooting"},
    OverrideSetting{"player_damage","Player & weapons","Bullet damage","damage attack strength hp", "Base damage of new player shots, before owned-item modifiers. Higher values hurt enemies more. Existing bullets and enemy health remain unchanged.","damage","New shots only",decimal,.1,50,.1,&BalancePreset::playerDamage,nullptr,nullptr,"Movement and shooting"},
    OverrideSetting{"player_luck","Player & weapons","Luck","luck chance rewards effects", "Base Luck used by supported reward and owned-item chance rules. Higher values improve effects that use Luck; this is not a universal drop percentage. Earlier rolls are retained.","stat","Future eligible rolls",decimal,-3,20,1,&BalancePreset::playerLuck,nullptr,nullptr,"Movement and shooting"},
    OverrideSetting{"default_zoom_percent","View","Default zoom","camera view zoom magnification", "Default camera zoom. Higher percentages bring the camera closer. Apply updates this view and the next retry; it does not change room geometry.","%","Immediately after Apply",decimal,25,500,1,&BalancePreset::defaultZoomPercent,nullptr,nullptr,"Camera"},
    OverrideSetting{"room_clear.extra_dynamite_chance","Loot","Extra dynamite chance","bomb dynamite reward drop chance probability percent room clear", "Independent extra roll after the first ordinary room clear. 0 keeps normal drops. No bonus when the normal reward is dynamite; already cleared rooms are never rerolled. This is a testing override.","%","Future first room clears",decimal,0,100,1,nullptr,nullptr,nullptr,"Extra dynamite"},
    OverrideSetting{"canyon.rooms","Rooms","Rooms per floor","generated canyon number rooms count temple pass","Includes both bridge fights, shop, upgrades and boss. Floors of 13–15 rooms have one to three lookouts. On 9–14 room floors a bend can become Temple Pass. Changing the count returns you to the entrance.","rooms","Rebuild floor",OverrideValueKind::Integer,9,15,1,nullptr,nullptr,nullptr,"Size and routes","",true},
#define PLATEAU_OPTION(key, member, low, high, kind, label, units, group, help) OverrideSetting{"canyon." key,"Rooms",label,"elevation plateau bridge terrain frequency","" help,units,"Rebuild floor",OverrideValueKind::kind,low,high,1,nullptr,nullptr,nullptr,group,"",true},
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
    OverrideSetting{"canyon.elevated_size","Rooms","Elevated room size","plateau lookout ridge perch sun temple pass slope stairs scale","Changes the width and depth of Temple Pass and standalone lookouts. 100% restores the original size. The trestle, path width and climbing height stay fixed. A crowded site keeps its original size.","%","Rebuild floor",OverrideValueKind::Integer,75,150,1,nullptr,nullptr,nullptr,"Size and routes","",true},
    OverrideSetting{"canyon.growth","Rooms","Grow on later floors","generated canyon number rooms progression growth schedule","Use Rooms per floor for the first floor. Add Roughshod’s usual floor increments up to 15. Turn off to repeat the selected count on every floor.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Size and routes","",true},
    OverrideSetting{"canyon.room_outlines","Rooms","Irregular room edges","wild canyon terrain canyon.room_outlines",
        "Adds pockets to dry clearings. Keeps combat space, elevated rooms and mine entrances clear.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Canyon terrain","",true},
    OverrideSetting{"canyon.rock_shelves","Rooms","Layered rock shelves","wild canyon terrain canyon.rock_shelves",
        "Runs sandstone ledges along the canyon with shallow gullies between them.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Canyon terrain","",true},
    OverrideSetting{"canyon.passage_banks","Rooms","Varied passage banks","wild canyon terrain canyon.passage_banks",
        "Adds bends and wider shoulders beside existing routes. Door positions stay fixed.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Canyon terrain","",true},
    OverrideSetting{"canyon.room_relief","Rooms","Shallow room slopes","canyon.room_relief subtle ground elevation hollow eroded bank ordinary dry room terrain",
        "Add a shallow hollow and bank in one suitable dry combat room. 0% keeps flat ground. At 100% the bank rises up to 11 cm and the hollow dips up to 8 cm. Rebuild returns to the entrance.","%","Rebuild floor",OverrideValueKind::Integer,0,100,1,nullptr,nullptr,nullptr,"Canyon terrain","",true},
    OverrideSetting{"canyon.river","Rooms","Canyon river","water ford banks stream shallows river canyon","Use the original Roughshod river for this seed. It follows the canyon boundary or winds through three rooms. Light water is shallow. Deep water blocks movement. Turn off to keep the same layout dry.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Size and routes","",true},
    OverrideSetting{"canyon.population","Rooms","Enemy population","generated canyon enemy count copies difficulty density","Copies of each ordinary enemy group, including plateau fights. Bosses and hazards keep their normal counts.","times","Rebuild floor",OverrideValueKind::Integer,1,4,1,nullptr,nullptr,nullptr,"Size and routes","",true},
    OverrideSetting{"room_size_scale","Rooms","Room size","room size scale Room size","Scales canyon rooms after their nominal size is chosen. Higher makes rooms bigger; canyon outlines and connection shapes stay in use.","%","Rebuild floor",OverrideValueKind::Decimal,75,150,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.roomSizeScale);},+[](BalancePreset&b,double v){b.roomSizeScale=float(v/100.);},"Size and routes","",true,false,0,+[](BalancePreset&b,const BalancePreset&o){b.roomSizeScale=o.roomSizeScale;}},
    OverrideSetting{"room_size_mode","Rooms","Generated size range","room size mode Generated size range","Automatic uses the generation pacing range. Custom enables minimum and maximum nominal room spans before Room size scale. A rebuild resets this floor.","","Rebuild floor",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.roomMinHalfTiles?1:0;},+[](BalancePreset&b,double v){if(v==0){b.roomMinHalfTiles=0;b.roomMaxHalfTiles=0;}else if(!b.roomMinHalfTiles){b.roomMinHalfTiles=5;b.roomMaxHalfTiles=10;}},"Size and routes","Automatic|Custom range",true,false,0},
    OverrideSetting{"room_min_half_tiles","Rooms","Minimum nominal size","room min half tiles Minimum nominal size","Lower nominal room span before Room size scale. Custom range allows 10-20 tiles in two-tile steps; minimum cannot exceed maximum. Automatic uses the pacing profile.","tiles","Rebuild floor",OverrideValueKind::Integer,0,20,2,nullptr,+[](const BalancePreset&b)->double{return double(float(b.roomMinHalfTiles*2.f));},+[](BalancePreset&b,double v){b.roomMinHalfTiles=int(v/2.);},"Size and routes","",true,false,2},
    OverrideSetting{"room_max_half_tiles","Rooms","Maximum nominal size","room max half tiles Maximum nominal size","Upper nominal room span before Room size scale. Custom range allows 10-20 tiles in two-tile steps; minimum cannot exceed maximum. These are nominal spans, not exact irregular wall-to-wall measurements.","tiles","Rebuild floor",OverrideValueKind::Integer,0,20,2,nullptr,+[](const BalancePreset&b)->double{return double(float(b.roomMaxHalfTiles*2.f));},+[](BalancePreset&b,double v){b.roomMaxHalfTiles=int(v/2.);},"Size and routes","",true,false,2},
    OverrideSetting{"route_length_scale","Rooms","Connection length","route length scale Connection length","Scales the travel routes between rooms. Higher makes connections longer; passage width does not change.","%","Rebuild floor",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.routeLengthScale);},+[](BalancePreset&b,double v){b.routeLengthScale=float(v/100.);},"Size and routes","",true,false,0,+[](BalancePreset&b,const BalancePreset&o){b.routeLengthScale=o.routeLengthScale;}},
    OverrideSetting{"source_floor_contents","Rooms","Whole-room contents","source floor contents Whole-room contents","Uses the supported complete opening-floor room-content pool. Turning it off selects the older composition for comparison; canyon room geometry stays unchanged.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceFloorContents);},+[](BalancePreset&b,double v){b.sourceFloorContents=bool(v);},"Layout selection","",true,false,0},
    OverrideSetting{"source_combat_room","Rooms","Recorded combat formations","source combat room Recorded combat formations","Enables supported recorded enemy formations on the opening floor. Complete room contents and compatible layout choices also govern which formations can appear.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceCombatRoom);},+[](BalancePreset&b,double v){b.sourceCombatRoom=bool(v);},"Layout selection","",true,false,0},
    OverrideSetting{"room_heart_layouts","Rooms","Preplaced pickup layouts","room heart layouts Preplaced pickup layouts","Selects preplaced pickups and obstacles, including supported hearts, coins, keys and chests. The full/half pair is a forced test layout, separate from room-clear rewards.","","Rebuild floor",OverrideValueKind::Choice,0,2,1,nullptr,+[](const BalancePreset&b)->double{return double(b.roomHeartLayouts);},+[](BalancePreset&b,double v){b.roomHeartLayouts=int(v);},"Layout selection","Off|Supported layouts|TEST: full and half hearts",true,false,0},
    OverrideSetting{"room_props.layouts","Rooms","Breakable layouts","room props.layouts Breakable layouts","Selects fire and breakable pile layouts. Test both forces the review arrangement; it is not a random spawn probability.","","Rebuild floor",OverrideValueKind::Choice,0,2,1,nullptr,+[](const BalancePreset&b)->double{return double(b.roomProps.layouts);},+[](BalancePreset&b,double v){b.roomProps.layouts=int(v);},"Layout selection","Legacy comparison|Supported layouts|TEST: both prop types",true,false,0},
    OverrideSetting{"room_props.fire_damage_half_hearts","Rooms","Fire contact damage","room props.fire damage half hearts Fire contact damage","Health lost when touching a lit fireplace or the entrance campfire. Set zero for no player damage. Monster damage stays unchanged.","hearts","Future fire hits",OverrideValueKind::Decimal,0,3,0.5,nullptr,+[](const BalancePreset&b)->double{return double(float(b.roomProps.fireDamageHalfHearts*0.5f));},+[](BalancePreset&b,double v){b.roomProps.fireDamageHalfHearts=int(v/0.5);},"Doors and breakables","",false,false,0.5},
    OverrideSetting{"room_props.rewards","Rooms","Breakable drops","room props.rewards Breakable drops","Allows normal drops on future supported prop destructions. Previously destroyed props and resolved rewards are retained.","","Future prop destructions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.roomProps.rewards);},+[](BalancePreset&b,double v){b.roomProps.rewards=bool(v);},"Doors and breakables","",false,false,0},
    OverrideSetting{"source_room_locks","Rooms","Room-lock policy","source room locks Room-lock policy","Uses the existing stage-dependent special-room locks. Legacy comparison selects the older lock policy; connection geometry stays unchanged.","","Rebuild floor",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceRoomLocks);},+[](BalancePreset&b,double v){b.sourceRoomLocks=bool(v);},"Doors and breakables","Legacy comparison|Current rules",true,false,0},
    OverrideSetting{"keyed_door_cost","Rooms","Keys per locked door","keyed door cost Keys per locked door","Ordinary keys spent on future locked-door openings. Zero is a free-door experiment. Already open doors stay open; golden-key rules remain.","keys","Future door openings",OverrideValueKind::Integer,0,5,1,nullptr,+[](const BalancePreset&b)->double{return double(b.keyedDoorCost);},+[](BalancePreset&b,double v){b.keyedDoorCost=int(v);},"Doors and breakables","",false,false,0},
    OverrideSetting{"canyon.mine_map","Rooms","Prospector's Key marks mines","secret rooms mines map artifact marker latch key prospectors","When you own the Prospector's Key, both maps mark old mine entrances. The marks do not open the mines or change where they spawn. Ordinary keys do not count.","","Live",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Special rooms and rewards"},
    OverrideSetting{"source_secret_rooms","Rooms","Hidden mine-room access","source secret rooms Hidden mine-room access","Enables supported hidden-room generation and access. Entrances remain hidden until discovered with dynamite; applying this does not reveal them.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceSecretRooms);},+[](BalancePreset&b,double v){b.sourceSecretRooms=bool(v);},"Special rooms and rewards","",true,false,0},
    OverrideSetting{"source_super_secret_rooms","Rooms","Second hidden-room access","source super secret rooms Second hidden-room access","Enables the supported second hidden-room category and contents. These rooms still require discovery.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceSuperSecretRooms);},+[](BalancePreset&b,double v){b.sourceSuperSecretRooms=bool(v);},"Special rooms and rewards","",true,false,0},
    OverrideSetting{"source_sacrifice_rooms","Rooms","Offering rooms","source sacrifice rooms Offering rooms","Disabled by the GDS-based short-development mode. This read-only status cannot re-enable offering rooms or payments.","","Disabled in this mode",OverrideValueKind::Boolean,0,0,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceSacrificeRooms);},+[](BalancePreset&b,double v){b.sourceSacrificeRooms=bool(v);},"Special rooms and rewards","",false,true,0},
    OverrideSetting{"source_treasure_upgrade","Rooms","Treasure reward style","source treasure upgrade Treasure reward style","Selects a single collectible pedestal or the earlier relic-choice presentation. No item is granted by Apply; the treasure pool applies to collectible pedestals.","","Rebuild floor",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceTreasureUpgrade);},+[](BalancePreset&b,double v){b.sourceTreasureUpgrade=bool(v);},"Special rooms and rewards","Legacy choices|Collectible pedestal",true,false,0},
    OverrideSetting{"boss_reward_item","Rooms","Boss reward","boss reward item Boss reward","Chooses the supported reward for the rebuilt boss room. A rebuild resets the encounter and its uncollected reward; already owned items are retained.","","Rebuild floor",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.bossRewardItem==255?1:0;},+[](BalancePreset&b,double v){b.bossRewardItem=v==1?255:25;},"Special rooms and rewards","Prairie Tonic|Gunsmith's Bolt",true,false,0},
    OverrideSetting{"red_heart_clear_rewards","Loot","Red-heart clear drops","red heart clear rewards Red-heart clear drops","Allows this category through the existing first-clear reward roll. On is not a guaranteed drop; disabled outcomes are not rerolled. Existing rewards and earlier clear decisions stay fixed.","","Future first-clear decisions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.redHeartClearRewards);},+[](BalancePreset&b,double v){b.redHeartClearRewards=bool(v);},"Room-clear rewards","",false,false,0},
    OverrideSetting{"coin_clear_rewards","Loot","Coin clear drops","coin clear rewards Coin clear drops","Allows this category through the existing first-clear reward roll. On is not a guaranteed drop; disabled outcomes are not rerolled. Existing rewards and earlier clear decisions stay fixed. This gate also affects preplaced coins on the next generation/rebuild; existing coins remain until then.","","Future first-clear decisions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.coinClearRewards);},+[](BalancePreset&b,double v){b.coinClearRewards=bool(v);},"Room-clear rewards","",false,false,0},
    OverrideSetting{"key_clear_rewards","Loot","Key clear drops","key clear rewards Key clear drops","Allows this category through the existing first-clear reward roll. On is not a guaranteed drop; disabled outcomes are not rerolled. Existing rewards and earlier clear decisions stay fixed.","","Future first-clear decisions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.keyClearRewards);},+[](BalancePreset&b,double v){b.keyClearRewards=bool(v);},"Room-clear rewards","",false,false,0},
    OverrideSetting{"bomb_clear_rewards","Loot","Dynamite clear drops","bomb clear rewards Dynamite clear drops","Allows this category through the existing first-clear reward roll. On is not a guaranteed drop; disabled outcomes are not rerolled. Existing rewards and earlier clear decisions stay fixed.","","Future first-clear decisions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.bombClearRewards);},+[](BalancePreset&b,double v){b.bombClearRewards=bool(v);},"Room-clear rewards","",false,false,0},
    OverrideSetting{"chest_clear_rewards","Loot","Chest clear drops","chest clear rewards Chest clear drops","Allows this category through the existing first-clear reward roll. On is not a guaranteed drop; disabled outcomes are not rerolled. Existing rewards and earlier clear decisions stay fixed.","","Future first-clear decisions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.chestClearRewards);},+[](BalancePreset&b,double v){b.chestClearRewards=bool(v);},"Room-clear rewards","",false,false,0},
    OverrideSetting{"trinkets.clear_rewards","Loot","Trinket clear drops","trinkets.clear rewards Trinket clear drops","Allows this category through the existing first-clear reward roll. On is not a guaranteed drop; disabled outcomes are not rerolled. Existing rewards and earlier clear decisions stay fixed.","","Future first-clear decisions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.trinkets.clearRewards);},+[](BalancePreset&b,double v){b.trinkets.clearRewards=bool(v);},"Room-clear rewards","",false,false,0},
    OverrideSetting{"red_heart_appearance_speed","Loot","Heart appearance speed","red heart appearance speed Heart appearance speed","Speed of newly emitted red-heart appearance animations. Higher makes them collectible sooner. Existing hearts retain their birth timing; layout hearts start collectible.","%","New emitted hearts",OverrideValueKind::Decimal,25,400,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.redHeartAppearanceSpeed);},+[](BalancePreset&b,double v){b.redHeartAppearanceSpeed=float(v/100.);},"Pickups and chests","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.redHeartAppearanceSpeed=o.redHeartAppearanceSpeed;}},
    OverrideSetting{"golden_chests.enabled","Loot","Locked-chest opening","golden chests.enabled Locked-chest opening","Allows future opening of supported locked chests. Does not spawn, open or remove chests on Apply.","","Future opening attempts",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.goldenChests.enabled);},+[](BalancePreset&b,double v){b.goldenChests.enabled=bool(v);},"Pickups and chests","",false,false,0},
    OverrideSetting{"golden_chests.key_cost","Loot","Locked-chest key cost","golden chests.key cost Locked-chest key cost","Ordinary keys spent on a locked chest. Zero is free opening; the existing golden-key rule still permits free opening. Opening must be enabled.","keys","Future opening attempts",OverrideValueKind::Integer,0,5,1,nullptr,+[](const BalancePreset&b)->double{return double(b.goldenChests.keyCost);},+[](BalancePreset&b,double v){b.goldenChests.keyCost=int(v);},"Pickups and chests","",false,false,0},
    OverrideSetting{"source_wooden_chest_loot","Loot","Wooden-chest loot policy","source wooden chest loot Wooden-chest loot policy","Selects the supported wooden-chest contents policy or earlier comparison. Existing chests retain the policy and contents selected at creation.","","New chest creation",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceWoodenChestLoot);},+[](BalancePreset&b,double v){b.sourceWoodenChestLoot=bool(v);},"Pickups and chests","Previous comparison|Current rules",false,false,0},
    OverrideSetting{"source_chest_pool_history","Loot","Chest item-pool history","source chest pool history Chest item-pool history","Uses current item-pool exclusions and remaining weights. Opening consumes a draw, collection excludes the item, room entry clears temporary exclusions. Apply never clears history; existing chests retain their chosen policy.","","New chest creation",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return double(b.sourceChestPoolHistory);},+[](BalancePreset&b,double v){b.sourceChestPoolHistory=bool(v);},"Pickups and chests","Previous draws|Current history",false,false,0},
    OverrideSetting{"treasure_collectible_pool","Loot","Treasure collectible pool","treasure collectible pool Treasure collectible pool","Selects the supported treasure pool or a forced test item. Requires collectible-pedestal reward style. This changes rebuilt offerings, never items already owned.","","Rebuild floor",OverrideValueKind::Choice,0,7,1,nullptr,+[](const BalancePreset&b)->double{return double(b.treasureCollectiblePool);},+[](BalancePreset&b,double v){b.treasureCollectiblePool=int(v);},"Treasure pool","TEST: Quicksilver Bulb|Supported seven-item pool|TEST: Frontier Relic|TEST: Eagle Companion|TEST: Restorative Flask|TEST: Bee Guard|TEST: Ward Scroll|Recorded: Lookout Lantern",true,false,0},
    OverrideSetting{"regular_health_multiplier","Enemies","Ordinary enemy health"," regular_health_multiplier","Scales supported ordinary enemy health. Living and resident enemies keep their remaining-health proportion; no healing or revival. Bosses use their own health controls.","%","Living enemies and future spawns",decimal,5,400,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.regularHealthMultiplier);},+[](BalancePreset&b,double v){b.regularHealthMultiplier=float(v/100.);},"Common health","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.regularHealthMultiplier=o.regularHealthMultiplier;}},
    OverrideSetting{"gaper_movement_multiplier","Enemies","Movement","Gaper thug gaper_movement_multiplier","Changes the ordinary Western pursuer drive and its supported headless form. Existing momentum settles normally; lowering this does not change player speed.","%","Next steering update",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.gaperMovementMultiplier);},+[](BalancePreset&b,double v){b.gaperMovementMultiplier=float(v/100.);},"Western pursuer","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.gaperMovementMultiplier=o.gaperMovementMultiplier;}},
    OverrideSetting{"frowning_movement_multiplier","Enemies","Movement","Frowning Gaper thug_02 frowning_movement_multiplier","Changes the head-lowering Western pursuer drive. Existing momentum and the current behavior phase remain.","%","Next steering update",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.frowningMovementMultiplier);},+[](BalancePreset&b,double v){b.frowningMovementMultiplier=float(v/100.);},"Head-lowering pursuer","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.frowningMovementMultiplier=o.frowningMovementMultiplier;}},
    OverrideSetting{"spider_movement_multiplier","Enemies","Movement","Spider 85 spider_movement_multiplier","Changes spider burst drive. Current target, momentum and idle timing remain; higher means faster bursts.","%","Next steering update",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.spiderMovementMultiplier);},+[](BalancePreset&b,double v){b.spiderMovementMultiplier=float(v/100.);},"Red spider","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.spiderMovementMultiplier=o.spiderMovementMultiplier;}},
    OverrideSetting{"attack_fly_movement_multiplier","Enemies","Movement","Attack Fly 18 attack_fly_movement_multiplier","Changes ordinary attacking honeybee movement. Queen offspring and death-burst bees have separate controls. Existing momentum settles normally.","%","Next steering update",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.attackFlyMovementMultiplier);},+[](BalancePreset&b,double v){b.attackFlyMovementMultiplier=float(v/100.);},"Attacking honeybee","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.attackFlyMovementMultiplier=o.attackFlyMovementMultiplier;}},
    OverrideSetting{"pooter_movement_multiplier","Enemies","Movement","Pooter 14 pooter_movement_multiplier","Changes ordinary shooting bumblebee wandering. Shot speed and attack delay remain separate; current momentum is retained.","%","Next steering update",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.pooterMovementMultiplier);},+[](BalancePreset&b,double v){b.pooterMovementMultiplier=float(v/100.);},"Shooting bumblebee","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.pooterMovementMultiplier=o.pooterMovementMultiplier;}},
    OverrideSetting{"full_fly.movement","Enemies","Movement","Full Fly 249 full_fly.movement","Changes pursuit and recoil movement of the red death-burst bee. Its death volley has a separate speed control.","%","Next steering update",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.fullFly.movement);},+[](BalancePreset&b,double v){b.fullFly.movement=float(v/100.);},"Death-burst red bee","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.fullFly.movement=o.fullFly.movement;}},
    OverrideSetting{"pooter_shot_speed_multiplier","Enemies","Bullet speed","Pooter pooter_shot_speed_multiplier","Speed of newly selected attacks. Current attacks and flying bullets retain their speed. Higher makes bullets faster, not more frequent.","%","Next selected attack",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.pooterShotSpeedMultiplier);},+[](BalancePreset&b,double v){b.pooterShotSpeedMultiplier=float(v/100.);},"Shooting bumblebee","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.pooterShotSpeedMultiplier=o.pooterShotSpeedMultiplier;}},
    OverrideSetting{"pooter_attack_interval_multiplier","Enemies","Attack delay","Pooter cooldown pooter_attack_interval_multiplier","Waiting time between attacks. Higher means slower firing; 50% is half the normal delay. The current selected attack and its delay finish unchanged.","%","Next selected attack",decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.pooterAttackIntervalMultiplier);},+[](BalancePreset&b,double v){b.pooterAttackIntervalMultiplier=float(v/100.);},"Shooting bumblebee","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.pooterAttackIntervalMultiplier=o.pooterAttackIntervalMultiplier;}},
    OverrideSetting{"full_fly.shot_speed","Enemies","Death-volley bullet speed","Full Fly full_fly.shot_speed","Speed selected when this bee dies. Already queued death volleys and emitted bullets retain their speed.","%","Newly selected death volleys",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.fullFly.shotSpeed);},+[](BalancePreset&b,double v){b.fullFly.shotSpeed=float(v/100.);},"Death-burst red bee","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.fullFly.shotSpeed=o.fullFly.shotSpeed;}},
    OverrideSetting{"round_worm.cycle_speed","Enemies","Cycle speed","Round Worm 244 round_worm.cycle_speed","Speed of the hide/emerge/attack cycle. Higher advances phases faster. The current phase finishes with its old speed.","%","Next phase boundary",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.roundWorm.cycleSpeed);},+[](BalancePreset&b,double v){b.roundWorm.cycleSpeed=float(v/100.);},"Burrowing meerkat","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.roundWorm.cycleSpeed=o.roundWorm.cycleSpeed;}},
    OverrideSetting{"round_worm.shot_speed","Enemies","Bullet speed","Round Worm round_worm.shot_speed","Speed selected at emergence. Existing emergence attacks and flying bullets retain their speed; the cycle speed is separate.","%","Next emergence",decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.roundWorm.shotSpeed);},+[](BalancePreset&b,double v){b.roundWorm.shotSpeed=float(v/100.);},"Burrowing meerkat","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.roundWorm.shotSpeed=o.roundWorm.shotSpeed;}},
    OverrideSetting{"monstro.health","Enemies","Health","Monstro 20 monstro.health","Scales this boss type only. Living and resident bosses retain their remaining-health proportion. Does not select or spawn a boss.","%","Living bosses and future spawns",decimal,10,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.monstro.health);},+[](BalancePreset&b,double v){b.monstro.health=float(v/100.);},"Wild boar boss","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.monstro.health=o.monstro.health;}},
    OverrideSetting{"monstro.movement","Enemies","Movement","Monstro 20 monstro.movement","Scales this boss controller movement. Higher is faster; the current fight phase and targets remain. Does not select or spawn a boss.","%","Next movement update",decimal,10,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.monstro.movement);},+[](BalancePreset&b,double v){b.monstro.movement=float(v/100.);},"Wild boar boss","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.monstro.movement=o.monstro.movement;}},
    OverrideSetting{"duke.health","Enemies","Health","Duke of Flies 67 duke.health","Scales this boss type only. Living and resident bosses retain their remaining-health proportion. Does not select or spawn a boss.","%","Living bosses and future spawns",decimal,10,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.duke.health);},+[](BalancePreset&b,double v){b.duke.health=float(v/100.);},"Queen bee boss","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.duke.health=o.duke.health;}},
    OverrideSetting{"duke.movement","Enemies","Movement","Duke of Flies 67 duke.movement","Scales this boss controller movement. Higher is faster; the current fight phase and targets remain. Does not select or spawn a boss.","%","Next movement update",decimal,10,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.duke.movement);},+[](BalancePreset&b,double v){b.duke.movement=float(v/100.);},"Queen bee boss","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.duke.movement=o.duke.movement;}},
    OverrideSetting{"monstro.shot_speed","Enemies","Bullet speed","Monstro monstro.shot_speed","Speed of newly selected boar volleys. Current queued volleys and flying bullets keep their speed.","%","Next selected volley",decimal,10,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.monstro.shotSpeed);},+[](BalancePreset&b,double v){b.monstro.shotSpeed=float(v/100.);},"Wild boar boss","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.monstro.shotSpeed=o.monstro.shotSpeed;}},
    OverrideSetting{"duke.fly_speed","Enemies","Offspring movement","Duke of Flies children duke.fly_speed","Scales queen-born bees separately from ordinary attacking bees. Existing child velocity and pending birth impulses are scaled immediately; future births use the new speed.","%","Existing offspring and future births",decimal,10,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.duke.flySpeed);},+[](BalancePreset&b,double v){b.duke.flySpeed=float(v/100.);},"Queen bee boss","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.duke.flySpeed=o.duke.flySpeed;}},
    OverrideSetting{"inventory_bombs.fuse_multiplier","Player & weapons","Fuse duration"," inventory_bombs.fuse_multiplier","Time before ordinary placed or thrown dynamite explodes. Higher gives more escape time. Lit charges retain their fuse; special item bombs retain their own rules.","%","New charges",decimal,25,400,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.inventoryBombs.fuseMultiplier);},+[](BalancePreset&b,double v){b.inventoryBombs.fuseMultiplier=float(v/100.);},"Dynamite","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.inventoryBombs.fuseMultiplier=o.inventoryBombs.fuseMultiplier;}},
    OverrideSetting{"inventory_bombs.radius_multiplier","Player & weapons","Blast radius"," inventory_bombs.radius_multiplier","Scales the radius derived from blast damage. Higher reaches farther. Lit charges retain their radius; see the resulting radius below.","%","New charges",decimal,25,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.inventoryBombs.radiusMultiplier);},+[](BalancePreset&b,double v){b.inventoryBombs.radiusMultiplier=float(v/100.);},"Dynamite","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.inventoryBombs.radiusMultiplier=o.inventoryBombs.radiusMultiplier;}},
    OverrideSetting{"inventory_bombs.damage","Player & weapons","Blast damage","bomb dynamite damage","Damage to enemies from ordinary dynamite. Also determines the automatic base radius and self-damage shown below. Lit charges retain all birth values.","damage","New charges",decimal,1,500,1,nullptr,+[](const BalancePreset&b)->double{return b.inventoryBombs.damage;},+[](BalancePreset&b,double v){b.inventoryBombs.damage=float(v);},"Dynamite"},
    OverrideSetting{"inventory_bombs.self_damage_mode","Player & weapons","Self-damage mode","bomb injury automatic","Automatic derives player injury from blast damage. Override enables half-heart amounts; zero is an explicit no-self-damage test.","","New charges",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.inventoryBombs.selfDamageHalfHearts<0?0:1;},+[](BalancePreset&b,double v){if(v==0)b.inventoryBombs.selfDamageHalfHearts=-1;else if(b.inventoryBombs.selfDamageHalfHearts<0)b.inventoryBombs.selfDamageHalfHearts=b.inventoryBombs.selfDamage();},"Dynamite","Automatic|Override hearts"},
    OverrideSetting{"inventory_bombs.self_damage_half_hearts","Player & weapons","Self-damage","bomb injury hearts","Player hearts lost to an admitted ordinary blast. Dodge and existing damage immunity still apply. Lit charges retain their selected amount; zero prevents self-injury.","hearts","New charges",decimal,0,6,.5,nullptr,+[](const BalancePreset&b)->double{return b.inventoryBombs.selfDamageHalfHearts/2.;},+[](BalancePreset&b,double v){b.inventoryBombs.selfDamageHalfHearts=int(v*2);},"Dynamite","",false,false,.5},
    OverrideSetting{"inventory_bombs.rocks_block_blast","Player & weapons","Rocks shield other rocks","dynamite rocks blast comparison","Historical rock-to-rock shielding comparison. Off lets nearby plain rocks break together; walls still obstruct blasts. The policy is selected at charge creation.","","New charges",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.inventoryBombs.rocksBlockBlast;},+[](BalancePreset&b,double v){b.inventoryBombs.rocksBlockBlast=bool(v);},"Dynamite"},
    OverrideSetting{"boss_selection","Rooms","Opening boss","seeded_bosses monstro.enabled duke.enabled Monstro Duke boar queen","Selects the supported seeded two-boss pool, a fixed boar or queen, or the legacy floor-profile choice. Rebuild resets encounters and pickups. Other boss flags in imported presets remain intact until you change this choice.","","Rebuild floor",OverrideValueKind::Choice,0,3,1,nullptr,+[](const BalancePreset&b)->double{return b.seededBosses?0:b.duke.enabled?2:b.monstro.enabled?1:3;},+[](BalancePreset&b,double v){b.seededBosses=v==0;b.monstro.enabled=v==0||v==1;b.duke.enabled=v==2;},"Boss selection","Seeded: boar or queen|TEST: wild boar|TEST: queen bee|Legacy: floor-profile boss",true,false,0,+[](BalancePreset&b,const BalancePreset&o){b.seededBosses=o.seededBosses;b.monstro.enabled=o.monstro.enabled;b.duke.enabled=o.duke.enabled;}},
    OverrideSetting{"sad_onion_strength","Items","Tear-stat strength","sad_onion_strength Sad Onion","100% uses the normal +0.7 tear-stat contribution per copy; 0 removes that contribution. Higher fires faster, subject to the ordinary tear cap. Requires ownership; Apply never grants the item.","%","Next owned-item effect",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.sadOnionStrength);},+[](BalancePreset&b,double v){b.sadOnionStrength=float(v/100.);},"Quicksilver Bulb","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.sadOnionStrength=o.sadOnionStrength;}},
    OverrideSetting{"cricket_head_strength","Items","Damage strength","cricket_head_strength Cricket Head","Scales the supported damage bonus and multiplier. 100% is its normal effect; 0 removes the effect. Flying bullets keep their damage. Requires ownership; Apply never grants the item.","%","New player shots",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.cricketHeadStrength);},+[](BalancePreset&b,double v){b.cricketHeadStrength=float(v/100.);},"Frontier Relic","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.cricketHeadStrength=o.cricketHeadStrength;}},
    OverrideSetting{"wire_coat_hanger.available","Items","Chest pool eligibility","wire_coat_hanger.available Wire Coat Hanger","Allows this item in newly born golden-chest pools. Existing chests retain their birth eligibility; owned copies and fixed test treasure selections are unaffected. Rebuilding can create new chests.","","New golden chests",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.wireCoatHanger.available;},+[](BalancePreset&b,double v){b.wireCoatHanger.available=bool(v);},"Lucky Stirrup","",false,false,0,nullptr},
    OverrideSetting{"wire_coat_hanger.tears_strength","Items","Tear-stat strength","wire_coat_hanger.tears_strength Wire Coat Hanger","Scales this item's normal per-copy tear-stat bonus; higher fires faster, subject to the ordinary tear cap. Requires ownership; Apply never grants the item.","%","Next owned-item effect",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.wireCoatHanger.tearsStrength);},+[](BalancePreset&b,double v){b.wireCoatHanger.tearsStrength=float(v/100.);},"Lucky Stirrup","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.wireCoatHanger.tearsStrength=o.wireCoatHanger.tearsStrength;}},
    OverrideSetting{"squeezy.available","Items","Chest pool eligibility","squeezy.available Squeezy","Allows this item in newly born golden-chest pools. Existing chests retain their birth eligibility; owned copies and fixed test treasure selections are unaffected. Rebuilding can create new chests.","","New golden chests",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.squeezy.available;},+[](BalancePreset&b,double v){b.squeezy.available=bool(v);},"Rabbit Charm","",false,false,0,nullptr},
    OverrideSetting{"squeezy.tears_strength","Items","Tear-stat strength","squeezy.tears_strength Squeezy","Scales this item's normal per-copy tear-stat bonus; higher fires faster, subject to the ordinary tear cap. Requires ownership; Apply never grants the item.","%","Next owned-item effect",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.squeezy.tearsStrength);},+[](BalancePreset&b,double v){b.squeezy.tearsStrength=float(v/100.);},"Rabbit Charm","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.squeezy.tearsStrength=o.squeezy.tearsStrength;}},
    OverrideSetting{"latch_key.available","Items","Chest pool eligibility","latch_key.available Latch Key","Allows this item in newly born golden-chest pools. Existing chests retain their birth eligibility; owned copies and fixed test treasure selections are unaffected. Rebuilding can create new chests.","","New golden chests",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.latchKey.available;},+[](BalancePreset&b,double v){b.latchKey.available=bool(v);},"Prospector's Key","",false,false,0,nullptr},
    OverrideSetting{"squeezy.soul_hearts","Items","Ward-heart drops","squeezy.soul_hearts ","Number of whole ward-heart pickups emitted on future collection. Existing pending drops retain their count; Apply adds no health. Requires ownership; Apply never grants the item.","whole pickups","Future item collections",OverrideValueKind::Integer,0,4,1,nullptr,+[](const BalancePreset&b)->double{return b.squeezy.soulHearts;},+[](BalancePreset&b,double v){b.squeezy.soulHearts=int(v);},"Rabbit Charm","",false,false,0,nullptr},
    OverrideSetting{"latch_key.luck_strength","Items","Luck strength","latch_key.luck_strength ","100% gives the normal +1 Luck per copy; 0 removes this modifier. Earlier chance rolls stay resolved. Requires ownership; Apply never grants the item.","%","Next owned-item effect",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.latchKey.luckStrength);},+[](BalancePreset&b,double v){b.latchKey.luckStrength=float(v/100.);},"Prospector's Key","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.latchKey.luckStrength=o.latchKey.luckStrength;}},
    OverrideSetting{"latch_key.keys","Items","Key drops","latch_key.keys ","Key pickups emitted on future item collection. Existing inventory and queued rewards remain unchanged. Requires ownership; Apply never grants the item.","key pickups","Future item collections",OverrideValueKind::Integer,0,4,1,nullptr,+[](const BalancePreset&b)->double{return b.latchKey.keys;},+[](BalancePreset&b,double v){b.latchKey.keys=int(v);},"Prospector's Key","",false,false,0,nullptr},
    OverrideSetting{"latch_key.soul_half_hearts","Items","Ward health","latch_key.soul_half_hearts ","Ward health granted on future collection, in half-heart steps. This is health, unlike Rabbit Charm's whole pickup count. Requires ownership; Apply never grants the item.","hearts","Future item collections",OverrideValueKind::Decimal,0,2,0.5,nullptr,+[](const BalancePreset&b)->double{return b.latchKey.soulHalfHearts/2.;},+[](BalancePreset&b,double v){b.latchKey.soulHalfHearts=int(v*2);},"Prospector's Key","",false,false,.5,nullptr},
    OverrideSetting{"screw.tears_strength","Items","Tear-stat strength","screw.tears_strength Screw","Scales the normal per-copy tear-stat bonus; higher fires faster, subject to its cap. Existing shots retain birth values. Requires ownership; Apply never grants the item.","%","New player shots",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.screw.tearsStrength);},+[](BalancePreset&b,double v){b.screw.tearsStrength=float(v/100.);},"Gunsmith's Bolt","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.screw.tearsStrength=o.screw.tearsStrength;}},
    OverrideSetting{"screw.shot_speed_strength","Items","Bullet-speed strength","screw.shot_speed_strength Screw","Scales the normal per-copy bullet-speed bonus; higher makes new shots faster. Existing shots retain birth values. Requires ownership; Apply never grants the item.","%","New player shots",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.screw.shotSpeedStrength);},+[](BalancePreset&b,double v){b.screw.shotSpeedStrength=float(v/100.);},"Gunsmith's Bolt","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.screw.shotSpeedStrength=o.screw.shotSpeedStrength;}},
    OverrideSetting{"moms_eye_chance_multiplier","Items","Chance multiplier","moms_eye_chance_multiplier Moms Eye","Scales (50% + 10% per effective Luck), bounded to 0-100% probability. This multiplier is not the final chance. Existing volleys remain unchanged. Requires ownership; Apply never grants the item.","%","Future player volleys",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.momsEyeChanceMultiplier);},+[](BalancePreset&b,double v){b.momsEyeChanceMultiplier=float(v/100.);},"Lookout Lantern","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.momsEyeChanceMultiplier=o.momsEyeChanceMultiplier;}},
    OverrideSetting{"yum_heart.healing","Items","Healing per use","yum_heart.healing Yum Heart","Red health restored on future successful uses, limited by missing red health. Apply never heals or refills charges. Requires ownership; Apply never grants the item.","hearts","Future active-item uses",OverrideValueKind::Decimal,0.5,3,0.5,nullptr,+[](const BalancePreset&b)->double{return b.yumHeart.healing/2.;},+[](BalancePreset&b,double v){b.yumHeart.healing=int(v*2);},"Restorative Flask","",false,false,.5,nullptr},
    OverrideSetting{"yum_heart.recharge","Items","Charges per clear","yum_heart.recharge ","Charge gain on future eligible room clears, capped at four. Current charge stays unchanged; zero stops clear-based recharge. Requires ownership; Apply never grants the item.","charges/clear","Future eligible room clears",OverrideValueKind::Integer,0,4,1,nullptr,+[](const BalancePreset&b)->double{return b.yumHeart.recharge;},+[](BalancePreset&b,double v){b.yumHeart.recharge=int(v);},"Restorative Flask","",false,false,0,nullptr},
    OverrideSetting{"yum_heart.binding","Items","Use active item","yum_heart.binding ","Shared use key for Restorative Flask, Ward Scroll and Blood Bargain. Changing the key does not activate or grant an item.","","Next key press",OverrideValueKind::Choice,0,2,1,nullptr,+[](const BalancePreset&b)->double{return b.yumHeart.binding;},+[](BalancePreset&b,double v){b.yumHeart.binding=int(v);},"Active-item key","C|X|Z",false,false,0,nullptr},
    OverrideSetting{"book_of_shadows.duration","Items","Protection duration","book_of_shadows.duration Book of Shadows","Seconds of protection on the next successful use. An already running protection timer keeps its remaining time. Requires ownership; Apply never grants the item.","seconds","Future active-item uses",OverrideValueKind::Decimal,1,30,0.1,nullptr,+[](const BalancePreset&b)->double{return b.bookOfShadows.duration;},+[](BalancePreset&b,double v){b.bookOfShadows.duration=float(v);},"Ward Scroll","",false,false,0,nullptr},
    OverrideSetting{"book_of_shadows.recharge","Items","Charges per clear","book_of_shadows.recharge ","Charge gain on future eligible room clears, capped at three. Current charge stays unchanged. Requires ownership; Apply never grants the item.","charges/clear","Future eligible room clears",OverrideValueKind::Integer,0,3,1,nullptr,+[](const BalancePreset&b)->double{return b.bookOfShadows.recharge;},+[](BalancePreset&b,double v){b.bookOfShadows.recharge=int(v);},"Ward Scroll","",false,false,0,nullptr},
    OverrideSetting{"brother_bobby.movement","Items","Following speed","brother_bobby.movement Brother Bobby","Higher moves the eagle faster toward its owner; existing position and velocity are retained. Requires ownership; Apply never grants the item.","%","Next following update",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.brotherBobby.movement);},+[](BalancePreset&b,double v){b.brotherBobby.movement=float(v/100.);},"Eagle Companion","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.brotherBobby.movement=o.brotherBobby.movement;}},
    OverrideSetting{"brother_bobby.interval","Items","Attack delay","brother_bobby.interval Brother Bobby","Higher means slower companion firing. The current cooldown finishes unchanged. Requires ownership; Apply never grants the item.","%","Next companion cooldown",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.brotherBobby.interval);},+[](BalancePreset&b,double v){b.brotherBobby.interval=float(v/100.);},"Eagle Companion","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.brotherBobby.interval=o.brotherBobby.interval;}},
    OverrideSetting{"brother_bobby.damage","Items","Bullet damage","brother_bobby.damage Brother Bobby","Scales normal 3.5 damage. Existing companion bullets retain their damage. Requires ownership; Apply never grants the item.","%","New companion shots",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.brotherBobby.damage);},+[](BalancePreset&b,double v){b.brotherBobby.damage=float(v/100.);},"Eagle Companion","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.brotherBobby.damage=o.brotherBobby.damage;}},
    OverrideSetting{"brother_bobby.shot_speed","Items","Bullet speed","brother_bobby.shot_speed Brother Bobby","Higher makes companion bullets faster; existing bullets retain their speed. Requires ownership; Apply never grants the item.","%","New companion shots",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.brotherBobby.shotSpeed);},+[](BalancePreset&b,double v){b.brotherBobby.shotSpeed=float(v/100.);},"Eagle Companion","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.brotherBobby.shotSpeed=o.brotherBobby.shotSpeed;}},
    OverrideSetting{"halo_of_flies.orbit_speed","Items","Orbit speed","halo_of_flies.orbit_speed Halo of Flies","Higher makes the guards circle faster. 100% is the normal guard value. Requires ownership; Apply never grants the item.","%","Next guard update",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.haloOfFlies.orbitSpeed);},+[](BalancePreset&b,double v){b.haloOfFlies.orbitSpeed=float(v/100.);},"Bee Guard","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.haloOfFlies.orbitSpeed=o.haloOfFlies.orbitSpeed;}},
    OverrideSetting{"halo_of_flies.orbit_radius","Items","Orbit radius","halo_of_flies.orbit_radius Halo of Flies","Higher places guards farther from the player. 100% is the normal guard value. Requires ownership; Apply never grants the item.","%","Next guard update",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.haloOfFlies.orbitRadius);},+[](BalancePreset&b,double v){b.haloOfFlies.orbitRadius=float(v/100.);},"Bee Guard","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.haloOfFlies.orbitRadius=o.haloOfFlies.orbitRadius;}},
    OverrideSetting{"halo_of_flies.contact_radius","Items","Interception radius","halo_of_flies.contact_radius Halo of Flies","Higher enlarges each guard's projectile interception radius; visual body size is unchanged. 100% is the normal guard value. Requires ownership; Apply never grants the item.","%","Next guard update",OverrideValueKind::Decimal,25,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.haloOfFlies.contactRadius);},+[](BalancePreset&b,double v){b.haloOfFlies.contactRadius=float(v/100.);},"Bee Guard","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.haloOfFlies.contactRadius=o.haloOfFlies.contactRadius;}},
    OverrideSetting{"trinkets.cancer_strength","Items","Iron Crab strength","trinkets.cancer_strength Cancer","Requires holding Iron Crab. Scales its normal post-cap fire-rate effect; 0 removes the bonus. No trinket is granted.","%","New player cooldowns",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.trinkets.cancerStrength);},+[](BalancePreset&b,double v){b.trinkets.cancerStrength=float(v/100.);},"Trinkets","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.trinkets.cancerStrength=o.trinkets.cancerStrength;}},
    OverrideSetting{"trinkets.whip_strength","Items","Rawhide Cord strength","trinkets.whip_strength Whip Worm","Requires holding Rawhide Cord. Scales its normal bullet-speed modifier; 0 removes it. Existing shots stay unchanged.","%","New player shots",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.trinkets.whipStrength);},+[](BalancePreset&b,double v){b.trinkets.whipStrength=float(v/100.);},"Trinkets","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.trinkets.whipStrength=o.trinkets.whipStrength;}},
    OverrideSetting{"trinkets.binding","Items","Drop trinket key","trinkets.binding ","Supported key for dropping the held trinket. Apply does not drop it. Clear-drop eligibility is in Loot / Room-clear rewards.","","Next key press",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.trinkets.binding;},+[](BalancePreset&b,double v){b.trinkets.binding=int(v);},"Trinkets","U|Y",false,false,0,nullptr},
    OverrideSetting{"pills.binding","Items","Use / drop keys","pills.binding ","Shared consumable keys for medicine and Blood Contract cards. The first uses the held consumable; the second drops it. Apply does neither.","","Next key press",OverrideValueKind::Choice,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.pills.binding;},+[](BalancePreset&b,double v){b.pills.binding=int(v);},"Medicine","F use, H drop|N use, comma drop",false,false,0,nullptr},
    OverrideSetting{"pills.purse_count","Items","Medicine Case drops","pills.purse_count Mom Coin Purse","Pills emitted by future Medicine Case collections. Existing pending pills keep their count and identity.","pills","Future item collections",OverrideValueKind::Integer,1,8,1,nullptr,+[](const BalancePreset&b)->double{return b.pills.purseCount;},+[](BalancePreset&b,double v){b.pills.purseCount=int(v);},"Medicine","",false,false,0,nullptr},
    OverrideSetting{"pills.stat_strength","Items","Consumed-stat strength","pills.stat_strength ","Scales supported stat gains AND losses from already consumed and future stat medicines. 100% is normal; 0 removes their stat effects. Does not consume or reroll medicine.","%","Next effective-stat calculation",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.pills.statStrength);},+[](BalancePreset&b,double v){b.pills.statStrength=float(v/100.);},"Medicine","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.pills.statStrength=o.pills.statStrength;}},
    OverrideSetting{"source_shop_heart","Shops & services","Current stock policy","source_shop_heart ","Uses the supported shop-stock system; off selects the older shop comparison. A rebuild resets the floor and unsold stock.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.sourceShopHeart;},+[](BalancePreset&b,double v){b.sourceShopHeart=bool(v);},"Stock","",true,false,0,nullptr},
    OverrideSetting{"source_shop_key","Shops & services","Key stock eligibility","source_shop_key ","Allows keys in supported shop stock; the stock policy and selected layout also govern availability. A rebuild resets the floor and unsold stock.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.sourceShopKey;},+[](BalancePreset&b,double v){b.sourceShopKey=bool(v);},"Stock","",true,false,0,nullptr},
    OverrideSetting{"source_shop_variation","Shops & services","Stock variation","source_shop_variation ","Selects the supported category variation instead of the earlier fixed arrangement. A rebuild resets the floor and unsold stock.","","Rebuild floor",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.sourceShopVariation;},+[](BalancePreset&b,double v){b.sourceShopVariation=bool(v);},"Stock","",true,false,0,nullptr},
    OverrideSetting{"shop_collectible_pool","Shops & services","Collectible pool","shop_collectible_pool ","Selects the supported shop collectible pool. Fixed selections are tests, not chance boosts. Apply & rebuild resets the floor.","","Rebuild floor",OverrideValueKind::Choice,0,3,1,nullptr,+[](const BalancePreset&b)->double{return b.shopCollectiblePool;},+[](BalancePreset&b,double v){b.shopCollectiblePool=int(v);},"Stock","TEST: Trader's Favor|Supported pool|TEST: Powder Reserve|TEST: Medicine Case",true,false,0,nullptr},
    OverrideSetting{"shop_level_override","Shops & services","Shop level","shop_level_override ","Use earned progression or force level 0-4 for testing. Earned level comes from donation unlocks. This does not grant bank progress.","","Rebuild floor",OverrideValueKind::Choice,0,5,1,nullptr,+[](const BalancePreset&b)->double{return b.shopLevelOverride+1;},+[](BalancePreset&b,double v){b.shopLevelOverride=int(v)-1;},"Stock","Use earned shop level|TEST: level 0|TEST: level 1|TEST: level 2|TEST: level 3|TEST: level 4",true,false,0,nullptr},
    OverrideSetting{"shop_heart_price","Shops & services","Red heart","shop_heart_price ","Base price in whole coins before owned-item and slot discounts. Zero permits a free purchase. Unsold offers use the changed price; earlier purchases are retained.","coins","Future purchases",OverrideValueKind::Integer,0,15,1,nullptr,+[](const BalancePreset&b)->double{return b.shopHeartPrice;},+[](BalancePreset&b,double v){b.shopHeartPrice=int(v);},"Prices","",false,false,0,nullptr},
    OverrideSetting{"shop_key_price","Shops & services","Key","shop_key_price ","Base price in whole coins before owned-item and slot discounts. Zero permits a free purchase. Unsold offers use the changed price; earlier purchases are retained.","coins","Future purchases",OverrideValueKind::Integer,0,15,1,nullptr,+[](const BalancePreset&b)->double{return b.shopKeyPrice;},+[](BalancePreset&b,double v){b.shopKeyPrice=int(v);},"Prices","",false,false,0,nullptr},
    OverrideSetting{"shop_bomb_price","Shops & services","Dynamite","shop_bomb_price ","Base price in whole coins before owned-item and slot discounts. Zero permits a free purchase. Unsold offers use the changed price; earlier purchases are retained.","coins","Future purchases",OverrideValueKind::Integer,0,15,1,nullptr,+[](const BalancePreset&b)->double{return b.shopBombPrice;},+[](BalancePreset&b,double v){b.shopBombPrice=int(v);},"Prices","",false,false,0,nullptr},
    OverrideSetting{"shop_soul_heart_price","Shops & services","Ward heart","shop_soul_heart_price ","Base price in whole coins before owned-item and slot discounts. Zero permits a free purchase. Unsold offers use the changed price; earlier purchases are retained.","coins","Future purchases",OverrideValueKind::Integer,0,15,1,nullptr,+[](const BalancePreset&b)->double{return b.shopSoulHeartPrice;},+[](BalancePreset&b,double v){b.shopSoulHeartPrice=int(v);},"Prices","",false,false,0,nullptr},
    OverrideSetting{"shop_upgrade_price","Shops & services","Collectible","shop_upgrade_price ","Base price in whole coins before owned-item and slot discounts. Zero permits a free purchase. Unsold offers use the changed price; earlier purchases are retained.","coins","Future purchases",OverrideValueKind::Integer,0,30,1,nullptr,+[](const BalancePreset&b)->double{return b.shopUpgradePrice;},+[](BalancePreset&b,double v){b.shopUpgradePrice=int(v);},"Prices","",false,false,0,nullptr},
    OverrideSetting{"steam_sale_discounts","Shops & services","Trader's Favor discounts","steam_sale_discounts Steam Sale","Allows owned copies to discount shop prices. Current stock is retained. Turning it off leaves any ordinary slot discount in place.","","Future purchases",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.steamSaleDiscounts;},+[](BalancePreset&b,double v){b.steamSaleDiscounts=bool(v);},"Prices","",false,false,0,nullptr},
    OverrideSetting{"batteries.enabled","Shops & services","Collection enabled","batteries.enabled ","Allows collecting and purchasing batteries already present or emitted later. Does not add or remove stock; a compatible active item with missing charge is still required.","","Future battery collections",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.batteries.enabled;},+[](BalancePreset&b,double v){b.batteries.enabled=bool(v);},"Batteries","",false,false,0,nullptr},
    OverrideSetting{"batteries.charges","Shops & services","Charge gain","batteries.charges ","Charges restored on future battery collection, capped by the held active item. Applying never refills charges.","charges","Future battery collections",OverrideValueKind::Integer,1,12,1,nullptr,+[](const BalancePreset&b)->double{return b.batteries.charges;},+[](BalancePreset&b,double v){b.batteries.charges=int(v);},"Batteries","",false,false,0,nullptr},
    OverrideSetting{"batteries.price","Shops & services","Base price","batteries.price ","Whole-coin battery price before shop discounts. Existing unsold batteries use it; already paid purchases remain unchanged.","coins","Future purchases",OverrideValueKind::Integer,0,30,1,nullptr,+[](const BalancePreset&b)->double{return b.batteries.price;},+[](BalancePreset&b,double v){b.batteries.price=int(v);},"Batteries","",false,false,0,nullptr},
    OverrideSetting{"grab_bags.enabled","Shops & services","Purchase enabled","grab_bags.enabled ","Allows buying unopened bags. Bags already opened continue delivering their resolved contents; stock is not regenerated.","","Future bag purchases",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.grabBags.enabled;},+[](BalancePreset&b,double v){b.grabBags.enabled=bool(v);},"Grab bags","",false,false,0,nullptr},
    OverrideSetting{"grab_bags.golden_keys","Shops & services","Golden-key delivery","grab_bags.golden_keys ","Allows golden-key drops from bags, including previously resolved drops still awaiting placement. Off leaves those drops pending; it does not reroll them or remove a held golden key.","","Future drop admissions",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.grabBags.goldenKeys;},+[](BalancePreset&b,double v){b.grabBags.goldenKeys=bool(v);},"Grab bags","",false,false,0,nullptr},
    OverrideSetting{"grab_bags.price","Shops & services","Base price","grab_bags.price ","Whole-coin bag price before shop discounts. Current unsold bags use it; contents stay unresolved until ordinary purchase.","coins","Future purchases",OverrideValueKind::Integer,0,30,1,nullptr,+[](const BalancePreset&b)->double{return b.grabBags.price;},+[](BalancePreset&b,double v){b.grabBags.price=int(v);},"Grab bags","",false,false,0,nullptr},
    OverrideSetting{"grab_bags.bomb_fuse","Shops & services","Hazard fuse duration","grab_bags.bomb_fuse ","Scales the normal fuse of new bag bomb hazards. Higher gives more time to escape; already lit hazards retain their fuse.","%","New bag bomb hazards",OverrideValueKind::Decimal,25,400,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.grabBags.bombFuse);},+[](BalancePreset&b,double v){b.grabBags.bombFuse=float(v/100.);},"Grab bags","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.grabBags.bombFuse=o.grabBags.bombFuse;}},
    OverrideSetting{"grab_bags.bomb_movement","Shops & services","Hazard movement","grab_bags.bomb_movement ","Scales movement selected at bag bomb birth. Existing hazards retain their movement. Ordinary placed dynamite is separate.","%","New bag bomb hazards",OverrideValueKind::Decimal,10,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.grabBags.bombMovement);},+[](BalancePreset&b,double v){b.grabBags.bombMovement=float(v/100.);},"Grab bags","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.grabBags.bombMovement=o.grabBags.bombMovement;}},
    OverrideSetting{"coin_donation.enabled","Shops & services","Donations enabled","coin_donation.enabled ","Allows new donations to existing registers. Paid cycles finish unchanged. Does not create a register or restore a destroyed one.","","Future donations",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.coinDonation.enabled;},+[](BalancePreset&b,double v){b.coinDonation.enabled=bool(v);},"Donation register","",false,false,0,nullptr},
    OverrideSetting{"coin_donation.cycle_speed","Shops & services","Cycle speed","coin_donation.cycle_speed ","Scales the normal animation speed; higher completes new donations sooner. A paid cycle retains its selected speed.","%","Next donation start",OverrideValueKind::Decimal,25,400,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.coinDonation.cycleSpeed);},+[](BalancePreset&b,double v){b.coinDonation.cycleSpeed=float(v/100.);},"Donation register","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.coinDonation.cycleSpeed=o.coinDonation.cycleSpeed;}},
    OverrideSetting{"coin_donation.jam_scale","Shops & services","Jam chance multiplier","coin_donation.jam_scale ","Scales the normal jam threshold based on deposits this run. 100% is normal; 0 disables random jams. Forced outcomes override this. Paid cycles retain their rule.","%","Next donation start",OverrideValueKind::Decimal,0,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.coinDonation.jamScale);},+[](BalancePreset&b,double v){b.coinDonation.jamScale=float(v/100.);},"Donation register","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.coinDonation.jamScale=o.coinDonation.jamScale;}},
    OverrideSetting{"coin_donation.outcome","Shops & services","Jam outcome","coin_donation.outcome ","Normal uses deposit count and the chance multiplier. TEST options force future paid cycles; they do not unjam a register or change a committed cycle.","","Next donation start",OverrideValueKind::Choice,0,2,1,nullptr,+[](const BalancePreset&b)->double{return b.coinDonation.outcome;},+[](BalancePreset&b,double v){b.coinDonation.outcome=int(v);},"Donation register","Normal random roll|TEST: never jam|TEST: jam next cycle",false,false,0,nullptr},
    OverrideSetting{"coin_donation.destructible","Shops & services","Blast destruction","coin_donation.destructible ","Allows future blasts to destroy a register and resolve ordinary withdrawals. Previously destroyed registers stay destroyed.","","Future blast hits",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.coinDonation.destructible;},+[](BalancePreset&b,double v){b.coinDonation.destructible=bool(v);},"Donation register","",false,false,0,nullptr},
    OverrideSetting{"coin_beggar.enabled","Shops & services","Donations enabled","coin_beggar.enabled Coin Beggar","Allows new payments to an existing traveler. Paid cycles finish unchanged; Apply does not create, restore or pay a traveler.","","Future donations",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.coinBeggar.enabled;},+[](BalancePreset&b,double v){b.coinBeggar.enabled=bool(v);},"Traveler","",false,false,0,nullptr},
    OverrideSetting{"coin_beggar.cost","Shops & services","Donation cost","coin_beggar.cost ","Coins charged when the next cycle starts. Zero is a free-payment test. No refund or extra payment is made for a cycle already started.","coins","Next donation start",OverrideValueKind::Integer,0,10,1,nullptr,+[](const BalancePreset&b)->double{return b.coinBeggar.cost;},+[](BalancePreset&b,double v){b.coinBeggar.cost=int(v);},"Traveler","",false,false,0,nullptr},
    OverrideSetting{"coin_beggar.cycle_speed","Shops & services","Cycle speed","coin_beggar.cycle_speed ","Scales the normal donation animation; higher completes cycles sooner. Paid cycles retain their selected speed.","%","Next donation start",OverrideValueKind::Decimal,25,400,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.coinBeggar.cycleSpeed);},+[](BalancePreset&b,double v){b.coinBeggar.cycleSpeed=float(v/100.);},"Traveler","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.coinBeggar.cycleSpeed=o.coinBeggar.cycleSpeed;}},
    OverrideSetting{"coin_beggar.outcome","Shops & services","Donation outcome","coin_beggar.outcome ","Selects ordinary random rules or an explicit test result for a future payment. Committed cycles and resolved rewards retain their choices.","","Next donation start",OverrideValueKind::Choice,0,7,1,nullptr,+[](const BalancePreset&b)->double{return b.coinBeggar.outcome;},+[](BalancePreset&b,double v){b.coinBeggar.outcome=int(v);},"Traveler","Normal random roll|TEST: nothing|TEST: heart|TEST: key|TEST: dynamite|TEST: food item|TEST: Blood Contract|TEST: supported item pool",false,false,0,nullptr},
    OverrideSetting{"coin_beggar.destructible","Shops & services","Blast destruction","coin_beggar.destructible ","Allows future blasts to destroy travelers. Existing destruction and pending drops are retained.","","Future blast hits",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.coinBeggar.destructible;},+[](BalancePreset&b,double v){b.coinBeggar.destructible=bool(v);},"Traveler blasts","",false,false,0,nullptr},
    OverrideSetting{"coin_beggar.blast_rewards","Shops & services","Blast rewards","coin_beggar.blast_rewards ","Allows newly resolved destruction drops. Destruction must be enabled; previously resolved rewards stay queued.","","Future blast hits",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.coinBeggar.blastRewards;},+[](BalancePreset&b,double v){b.coinBeggar.blastRewards=bool(v);},"Traveler blasts","",false,false,0,nullptr},
    OverrideSetting{"coin_beggar.blast_outcome","Shops & services","Blast outcome","coin_beggar.blast_outcome ","Explicit test result for future eligible destruction. Requires destruction and rewards enabled; pending drops remain unchanged.","","Future blast hits",OverrideValueKind::Choice,0,9,1,nullptr,+[](const BalancePreset&b)->double{return b.coinBeggar.blastOutcome;},+[](BalancePreset&b,double v){b.coinBeggar.blastOutcome=int(v);},"Traveler blasts","Normal random roll|TEST: nothing|TEST: heart|TEST: two pennies|TEST: trinket|TEST: medicine|TEST: wooden chest|TEST: locked chest|TEST: key|TEST: dynamite",false,false,0,nullptr},
    OverrideSetting{"keeper.destructible","Shops & services","Blast destruction","keeper.destructible ","Allows future blasts to destroy this object. Applying does not damage or restore any object.","","Future blast hits",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.keeper.destructible;},+[](BalancePreset&b,double v){b.keeper.destructible=bool(v);},"Shopkeeper","",false,false,0,nullptr},
    OverrideSetting{"keeper.rewards","Shops & services","Blast rewards","keeper.rewards ","Allows newly resolved destruction rewards; destruction must also be enabled. Existing pending rewards retain their resolved identity.","","Future blast hits",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.keeper.rewards;},+[](BalancePreset&b,double v){b.keeper.rewards=bool(v);},"Shopkeeper","",false,false,0,nullptr},
    OverrideSetting{"keeper.outcome","Shops & services","Blast outcome","keeper.outcome ","Normal uses its random rules. TEST forces future destruction results when destruction and rewards are enabled. Pending rewards stay unchanged.","","Future blast hits",OverrideValueKind::Choice,0,4,1,nullptr,+[](const BalancePreset&b)->double{return b.keeper.outcome;},+[](BalancePreset&b,double v){b.keeper.outcome=int(v);},"Shopkeeper","Normal random roll|TEST: nothing|TEST: coins|TEST: spiders|TEST: Trader's Favor",false,false,0,nullptr},
    OverrideSetting{"blood_machine_explosions.destructible","Shops & services","Blast destruction","blood_machine_explosions.destructible ","Allows future blasts to destroy this object. Applying does not damage or restore any object.","","Future blast hits",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.bloodExplosions.destructible;},+[](BalancePreset&b,double v){b.bloodExplosions.destructible=bool(v);},"Blood-machine blasts","",false,false,0,nullptr},
    OverrideSetting{"blood_machine_explosions.rewards","Shops & services","Blast rewards","blood_machine_explosions.rewards ","Allows newly resolved destruction rewards; destruction must also be enabled. Existing pending rewards retain their resolved identity.","","Future blast hits",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.bloodExplosions.rewards;},+[](BalancePreset&b,double v){b.bloodExplosions.rewards=bool(v);},"Blood-machine blasts","",false,false,0,nullptr},
    OverrideSetting{"blood_machine_explosions.outcome","Shops & services","Blast outcome","blood_machine_explosions.outcome ","Normal uses its random rules. TEST forces future destruction results when destruction and rewards are enabled. Pending rewards stay unchanged.","","Future blast hits",OverrideValueKind::Choice,0,3,1,nullptr,+[](const BalancePreset&b)->double{return b.bloodExplosions.outcome;},+[](BalancePreset&b,double v){b.bloodExplosions.outcome=int(v);},"Blood-machine blasts","Normal random roll|TEST: nothing|TEST: full red heart|TEST: two pennies",false,false,0,nullptr},
    OverrideSetting{"temperance.card_price","Shops & services","Card base price","temperance.card_price Temperance","Whole-coin card price before shop discounts. Applies to current unsold offers; no card is granted.","coins","Future purchases",OverrideValueKind::Integer,0,30,1,nullptr,+[](const BalancePreset&b)->double{return b.temperance.cardPrice;},+[](BalancePreset&b,double v){b.temperance.cardPrice=int(v);},"Blood Contract","",false,false,0,nullptr},
    OverrideSetting{"temperance.health_cost","Shops & services","Health cost","temperance.health_cost ","Health paid by future blood-machine or Blood Bargain uses, in half-heart steps. Zero is a free-use test. Existing paid cycles are not charged again.","hearts","Next successful payment",OverrideValueKind::Decimal,0,2,0.5,nullptr,+[](const BalancePreset&b)->double{return b.temperance.healthCost/2.;},+[](BalancePreset&b,double v){b.temperance.healthCost=int(v*2);},"Blood machine","",false,false,.5,nullptr},
    OverrideSetting{"temperance.cycle_speed","Shops & services","Cycle speed","temperance.cycle_speed ","Scales normal machine animation speed. Higher completes new cycles sooner; paid cycles retain their selected speed.","%","Next paid cycle",OverrideValueKind::Decimal,25,400,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.temperance.cycleSpeed);},+[](BalancePreset&b,double v){b.temperance.cycleSpeed=float(v/100.);},"Blood machine","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.temperance.cycleSpeed=o.temperance.cycleSpeed;}},
    OverrideSetting{"temperance.payout_scale","Shops & services","Coin payout multiplier","temperance.payout_scale ","Scales ordinary coin count for future machine cycles and Blood Bargain uses. Whole-count rounding still applies; this is not a reward probability. Paid machine cycles retain their multiplier.","%","Next paid cycle or active use",OverrideValueKind::Decimal,0,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.temperance.payoutScale);},+[](BalancePreset&b,double v){b.temperance.payoutScale=float(v/100.);},"Blood machine","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.temperance.payoutScale=o.temperance.payoutScale;}},
    OverrideSetting{"temperance.break_scale","Shops & services","Prize chance multiplier","temperance.break_scale ","Scales the ordinary machine prize/break threshold (100% is about 1 in 15). Zero prevents random prize breaks. Forced outcomes override it; paid cycles keep their rule.","%","Next paid cycle",OverrideValueKind::Decimal,0,300,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.temperance.breakScale);},+[](BalancePreset&b,double v){b.temperance.breakScale=float(v/100.);},"Blood machine","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.temperance.breakScale=o.temperance.breakScale;}},
    OverrideSetting{"temperance.outcome","Shops & services","Cycle outcome","temperance.outcome ","Normal uses random payout/prize rules. TEST forces the next paid machine result; committed cycles and queued prizes are retained. Does not affect Blood Bargain active payouts.","","Next paid machine cycle",OverrideValueKind::Choice,0,3,1,nullptr,+[](const BalancePreset&b)->double{return b.temperance.outcome;},+[](BalancePreset&b,double v){b.temperance.outcome=int(v);},"Blood machine","Normal random roll|TEST: coins|TEST: Red Elixir|TEST: Blood Bargain",false,false,0,nullptr},
    OverrideSetting{"temperance.blood_bag_strength","Items","Speed bonus strength","temperance.blood_bag_strength Blood Bag","Scales the normal +0.3 speed per copy. Current owned copies change immediately; no health, item or healing is granted. Requires ownership; Apply never grants the item.","%","Next movement update",OverrideValueKind::Decimal,0,200,1,nullptr,+[](const BalancePreset&b)->double{return displayPercent(b.temperance.bloodBagStrength);},+[](BalancePreset&b,double v){b.temperance.bloodBagStrength=float(v/100.);},"Red Elixir","",false,false,0,+[](BalancePreset&b,const BalancePreset&o){b.temperance.bloodBagStrength=o.temperance.bloodBagStrength;}},
    OverrideSetting{"temperance.iv_cooldown","Items","Use cooldown","temperance.iv_cooldown IV Bag","Seconds between successful active uses. Current remaining cooldown finishes unchanged. Health cost and coin multiplier are in Shops & services / Blood machine. Requires ownership; Apply never grants the item.","seconds","Next successful active use",OverrideValueKind::Decimal,0.1,3,0.05,nullptr,+[](const BalancePreset&b)->double{return b.temperance.ivCooldown;},+[](BalancePreset&b,double v){b.temperance.ivCooldown=float(v);},"Blood Bargain","",false,false,0,nullptr},
    OverrideSetting{"sacrifice.enabled","Shops & services","Payments enabled","sacrifice.enabled ","Offering rooms and payments are disabled by short-development mode. This read-only control cannot enable them.","","Disabled in this mode",OverrideValueKind::Boolean,0,1,1,nullptr,+[](const BalancePreset&b)->double{return b.sacrifice.enabled;},+[](BalancePreset&b,double v){b.sacrifice.enabled=bool(v);},"Offerings (disabled)","",false,true,0,nullptr},
    OverrideSetting{"sacrifice.health_cost","Shops & services","Health cost","sacrifice.health_cost ","Read-only stored health cost. Offering payments are disabled by short-development mode; this amount is not charged.","hearts","Disabled in this mode",OverrideValueKind::Decimal,0,3,0.5,nullptr,+[](const BalancePreset&b)->double{return b.sacrifice.healthCost/2.;},+[](BalancePreset&b,double v){b.sacrifice.healthCost=int(v*2);},"Offerings (disabled)","",false,true,.5,nullptr},
    OverrideSetting{"view.vegetation_percent","View","Vegetation density","vegetation_percent rendering presentation","Density relative to normal canyon vegetation. Higher draws more plants and may cost rendering time. One-percent steps; the next scenery draw refreshes its visual cache. Collision, room geometry and seeded rewards stay unchanged.","%","After Apply; rendering only",OverrideValueKind::Integer,0,500,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,+[](const OverrideView&v)->double{return v.vegetation;},+[](OverrideView&v,double x){v.vegetation=int(x);}},
    OverrideSetting{"view.riverbank_plants","View","Riverbank plants","F1 shrubs shore water river vegetation banks foliage grass",
        "Group some of each river room's grass into low shrubs and tufts near water. Keeps the same plant count at each density. Turn off to restore scattered grass. Independent of Riverbank trails.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.riverbankPlants;},
        +[](OverrideView &v,double x){v.creekStyles.riverbankPlants=bool(x);}},
    OverrideSetting{"view.cliff_stones","View","Cliff stone fans","F2 loose rocks debris talus rubble",
        "Add groups of low rocks and smaller chips below exposed canyon walls. Turn off to keep just the original scattered stones. No effect on collision or landslides.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.cliffStones;},
        +[](OverrideView &v,double x){v.creekStyles.cliffStones=bool(x);}},
    OverrideSetting{"view.riverbank_stones","View","Riverbank stones","F2 rocks water gravel shore pebbles",
        "Place small groups of seven stones on dry banks away from crossings and boat landings. Turn off to keep the original river rocks. The stones have no collision.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.riverbankStones;},
        +[](OverrideView &v,double x){v.creekStyles.riverbankStones=bool(x);}},
    OverrideSetting{"view.ground_detail","View","Ground detail","ground_detail rendering presentation","Draws the existing detailed ground surface. Off simplifies presentation without changing collision, room size or navigation.","","After Apply; rendering only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,+[](const OverrideView&v)->double{return v.groundDetail;},+[](OverrideView&v,double x){v.groundDetail=bool(x);}},
    OverrideSetting{"view.breakable_cover","View","Breakable cover","pack rat nest tumbleweed cluster dried buffalo dung poop pile",
        "Changes the look of every shootable pile, including damaged piles and debris. Placement, collision, health and rewards stay the same.",
        "","After Apply, appearance only",OverrideValueKind::Choice,0,int(BreakableCover::BuffaloDung),1,nullptr,nullptr,nullptr,
        "Scenery","Pack rat nests|Tumbleweed clusters|Dried buffalo dung",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return int(v.breakableCover);},
        +[](OverrideView &v,double x){v.breakableCover=BreakableCover(int(x));}},
    OverrideSetting{"view.passage_scenery","View","Passage scenery","canyon gorge valley dry trails C1 C2 creek landslide gravel rubble",
        "Creeks and slides defaults to one of each on separate trails. Dry creek beds and Landslides show just one kind. Change limits in Trail placement. Original turns off all passage scenery.",
        "","After Apply, scenery only",OverrideValueKind::Choice,0,int(PassageScenery::Landslide),1,nullptr,nullptr,nullptr,
        "Scenery","Original|Mixed banks (C1)|Narrow gorges (C1)|Open valleys (C1)|Creeks and slides|Dry creek beds|Landslides",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return int(v.passageScenery);},
        +[](OverrideView &v,double x){v.passageScenery=PassageScenery(int(x));}},
    OverrideSetting{"view.creek_erosion","View","Creek A+ (erosion)","dry creek bed sand gravel channel banks",
        "Darker sand with eroded banks. With both styles on, the seed picks the first style and further creeks alternate. Turn both off to hide creeks and their gravel. Landslides stay in place.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.erosion;},
        +[](OverrideView &v,double x){v.creekStyles.erosion=bool(x);}},
    OverrideSetting{"view.creek_dried_mud","View","Creek B (dried mud)","dry creek bed clay cracked mud gravel",
        "Warm clay with small cracks. Leave only this style on for clay in every creek. Both creek styles need Creeks and slides or Dry creek beds. Enable Ground detail to see the surface.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.driedMud;},
        +[](OverrideView &v,double x){v.creekStyles.driedMud=bool(x);}},
    OverrideSetting{"view.continuous_creeks","View","Continuous dry creeks","F3 sweeping bends connected channels wash trails",
        "Let one dry creek curve around a clearing into a second passage where space allows. It still counts as one creek. Turn off to end each creek at the room edge. Requires Creeks and slides or Dry creek beds.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.continuousCreeks;},
        +[](OverrideView &v,double x){v.creekStyles.continuousCreeks=bool(x);}},
    OverrideSetting{"view.mine_approach","View","Mine approach","F4 mining supplies gold pan timbers lantern",
        "Place stacked timbers and a lantern beside a cliff on a public mine approach. A pan and box can appear in the preceding clearing. Hidden passages stay unmarked.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.mineApproach;},
        +[](OverrideView &v,double x){v.creekStyles.mineApproach=bool(x);}},
    OverrideSetting{"view.flood_debris","View","Flood debris","broken barrel fallen tree dry creek wash flood",
        "A fallen tree can trap a broken barrel at the edge of a dry creek bend. Requires a dry creek and Ground detail. The middle of the wash stays open.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.floodDebris;},
        +[](OverrideView &v,double x){v.creekStyles.floodDebris=bool(x);}},
    OverrideSetting{"view.wagon_wreck","View","Wagon wreck","overturned wagon sacks cargo road bend",
        "An overturned wagon with spilled sacks can appear on the outside of a sharp bend. Requires a visible road with a clear, dry shoulder.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.wagonWreck;},
        +[](OverrideView &v,double x){v.creekStyles.wagonWreck=bool(x);}},
    OverrideSetting{"view.cactus_valley","View","Cactus valley","cactus valley dry sandstone plants desert flowers terrain geography",
        "Group flowering cacti on dry ledges around one suitable clearing. Vegetation controls their density. No damage, collision or changes to encounters.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.cactusValley;},
        +[](OverrideView &v,double x){v.creekStyles.cactusValley=bool(x);}},
    OverrideSetting{"view.dry_river_basin","View","Dry river basin","creek wash fan gravel cracked mud sand geography",
        "Spread gravel and sediment along one suitable room edge where a dry creek ends. Uses the creek surface and leaves existing dry lake beds in place.",
        "","Requires dry creeks and Ground detail",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.dryRiverBasin;},
        +[](OverrideView &v,double x){v.creekStyles.dryRiverBasin=bool(x);}},
    OverrideSetting{"view.collapsed_canyon","View","Collapsed canyon","sandstone fractured cliff shelf fallen slabs rubble geology",
        "Show a fractured sandstone shelf and fallen slabs against one dry combat room wall. Clearings without a suitable cliff stay unchanged. Scenery only.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.collapsedCanyon;},
        +[](OverrideView &v,double x){v.creekStyles.collapsedCanyon=bool(x);}},
    OverrideSetting{"view.desert_oasis","View","Desert oasis (room)","spring water pool waterfall plants playable room",
        "Add one shallow spring beside a suitable dry combat room wall. Walk through the water at normal speed. The distant oasis has its own switch under Vista scenes.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.desertOasis;},
        +[](OverrideView &v,double x){v.creekStyles.desertOasis=bool(x);}},
    OverrideSetting{"view.eroded_sandstone","View","Eroded sandstone basin","wind weathered cliff ledges rock layers rim geography",
        "Add winding layers of weathered sandstone along one suitable dry combat room wall. The centre stays flat. If there is no suitable wall, the room stays unchanged.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.erodedSandstone;},
        +[](OverrideView &v,double x){v.creekStyles.erodedSandstone=bool(x);}},
    OverrideSetting{"view.abandoned_settlement","View","Abandoned frontier settlement","ghost town shop storefront well porch ledge geography",
        "Place the remains of a storefront and a well on one dry cliff shelf above a combat room. They are scenery only. A floor with no supporting shelf stays unchanged.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.abandonedSettlement;},
        +[](OverrideView &v,double x){v.creekStyles.abandonedSettlement=bool(x);}},
    OverrideSetting{"view.ancient_ruins","View","Ancient ruins","sun temple broken gate sandstone pillars rubble cliff ledge geography",
        "Place a ruined sun gate on a dry ledge above one combat room. The gate is scenery. The floor needs a free shelf with room for both pillars.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.ancientRuins;},
        +[](OverrideView &v,double x){v.creekStyles.ancientRuins=bool(x);}},
    OverrideSetting{"view.wind_exposed_plateau","View","Wind-exposed plateau","wind sand drift dust lookout ridge eroded rock temple pass elevated perch",
        "Weather raised rooms with wind-scoured rock, sheltered grass and blowing sand. The trestle, boss room, landings and gameplay heights stay unchanged.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.windExposedPlateau;},
        +[](OverrideView &v,double x){v.creekStyles.windExposedPlateau=bool(x);}},
    OverrideSetting{"view.open_vistas","View","Open vistas","canyon overlook ravine distant cliffs drop valley",
        "Open distant valleys behind eligible outer clearings. Select the count and landscapes in Vista scenes. The rim still blocks travel. Switch off to restore the cliffs.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.openVistas;},
        +[](OverrideView &v,double x){v.creekStyles.openVistas=bool(x);}},
    OverrideSetting{"view.vista_chance","View","Vista chance","open vistas floor frequency rarity probability chance",
        "Chance per floor with a suitable cliff. At 100% every eligible floor opens. At 0% all walls stay closed. The same seed keeps the same roll when you apply changes.",
        "%","Requires Open vistas",OverrideValueKind::Integer,0,100,1,nullptr,nullptr,nullptr,"Vista scenes","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.vistas.chance;},
        +[](OverrideView &v,double x){v.creekStyles.vistas.chance=int(x);}},
    OverrideSetting{"view.vista_limit","View","Vistas per floor","open vistas maximum frequency count",
        "Maximum of one or two, in separate clearings. Each selected scene can appear once. Unsuitable floors stay enclosed.",
        "","Requires Open vistas",OverrideValueKind::Integer,1,2,1,nullptr,nullptr,nullptr,"Vista scenes","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.vistas.limit;},
        +[](OverrideView &v,double x){v.creekStyles.vistas.limit=int(x);}},
    OverrideSetting{"view.vista_scale","View","Valley scale","vistas overlook canyon size depth width scale",
        "Wide adds space at the original depth. Intimate brings the bank closer. Expansive opens a deeper valley. Varied alternates the last two. Tight sites keep their original size.",
        "","Requires Open vistas",OverrideValueKind::Choice,0,4,1,nullptr,nullptr,nullptr,"Vista scenes",
        "Original|Intimate|Expansive|Varied|Wide",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return int(v.creekStyles.vistas.scale);},
        +[](OverrideView &v,double x){v.creekStyles.vistas.scale=VistaScale(int(x));}},
    vistaLife<&VistaSettings::openBanks>("view.vista_open_banks","Wider overlooks",
        "Pull the side cliffs and far bank back wherever the surrounding rock allows it. Works with a single vista. Switch off to restore the previous walls. Joined valleys keep their shared shape."),
    vistaLife<&VistaSettings::join>("view.vista_join","Join nearby vistas",
        "Prefer two overlooks into one valley when the limit is two. Search nearby cliff faces for a safe pair at the same depth. Two wet banks share a creek. Switch off to choose the sites independently."),
    vistaField<VistaKind::Cabin>("view.vista_cabin","Riverside cabin","A cabin with its porch and woodpile on a dry bank. Enable just this scene to preview it."),
    vistaField<VistaKind::Ranch>("view.vista_ranch","Riverside ranch","A barn and fenced pasture above a bend in the creek."),
    vistaField<VistaKind::Mine>("view.vista_mine","Abandoned mine","A boarded mine cut into the far wall with an old quarry yard. No entrance, loot or map marker."),
    vistaField<VistaKind::Oasis>("view.vista_oasis","Desert oasis","A waterfall fills a pool edged with trees and reeds. Vegetation controls plant density."),
    vistaField<VistaKind::Canyon>("view.vista_canyon","Deep canyon","A winding dry gorge with stepped sandstone ledges and isolated rock formations."),
    vistaLife<&VistaSettings::ridges>("view.vista_ridges","Continuous sandstone",
        "Carry ridges around the far side of the valley. Some streams turn behind a rock spur before reappearing downstream."),
    vistaLife<&VistaSettings::eagle>("view.vista_eagle","Circling eagle",
        "A distant eagle circles over the valley. It has no target, collision or combat behaviour."),
    vistaLife<&VistaSettings::chimney>("view.vista_chimney","Chimney smoke",
        "A drifting plume rises from the roof of a riverside cabin."),
    vistaLife<&VistaSettings::horses>("view.vista_horses","Grazing horses",
        "Horses graze on dry ground by the ranch fence. They are scenery and cannot be targeted."),
    vistaLife<&VistaSettings::windmill>("view.vista_windmill","Ranch windmill",
        "A Western wind pump turns slowly beside the barn where the bank has room."),
    vistaLife<&VistaSettings::campfire>("view.vista_campfire","Distant campfire",
        "A small fire burns outside the cabin on a clear patch of ground. It never deals damage or plays audio."),
    OverrideSetting{"view.watering_stop","View","Watering stop","horse water trough watering stop hitching rail post river wagon road",
        "Place a water trough and hitching post where the wagon road approaches the river. Requires Ground detail and a dry space for a horse. Scenery only.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.wateringStop;},
        +[](OverrideView &v,double x){v.creekStyles.wateringStop=bool(x);}},
    OverrideSetting{"view.overnight_camp","View","Last night's camp","overnight camp shelter cot folding bed mug cup log seat cliff recess",
        "Show one abandoned camp where a dry recess protects a bed and a log seat. The room must have a clear approach. This scenery has no fire, loot or collision.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.overnightCamp;},
        +[](OverrideView &v,double x){v.creekStyles.overnightCamp=bool(x);}},
    OverrideSetting{"view.prospector","View","Prospector's wash","prospector washing station gold panning pan screening table riverbank box",
        "Place a screening table, gold pan and wooden box on a low riverbank. Requires shallow water and enough dry ground away from bridges, landings and room entrances.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.prospector;},
        +[](OverrideView &v,double x){v.creekStyles.prospector=bool(x);}},
    OverrideSetting{"view.dry_lakes","View","Dry lake beds","creek wash basin mud shoreline gravel sand",
        "Some creeks widen into a dry basin just inside a room. Switch off to keep only the narrow channel. Basins use the same A+ or B surface and stay clear of room centers, roads and water.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.lakes;},
        +[](OverrideView &v,double x){v.creekStyles.lakes=bool(x);}},
    OverrideSetting{"view.wind_arch","View","Wind arch","C4 rock arches sandstone span overhead passage canyon",
        "Allow one sandstone arch over a dry trail in Creeks and slides. Both cliffs must support it. The stone fades around you as you pass underneath. Switch off to keep the route open to the sky.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Trail placement","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.placement.windArch;},
        +[](OverrideView &v,double x){v.creekStyles.placement.windArch=bool(x);}},
    OverrideSetting{"view.mountain_passes","View","Mountain passes","C3 slope temple incline uphill sandstone",
        "Show worn paths and exposed sandstone along elevated approaches. Both slopes of Temple Pass follow the current room size. Choose Creeks and slides in Scenery for this preview.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Trail placement","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.placement.mountainPasses;},
        +[](OverrideView &v,double x){v.creekStyles.placement.mountainPasses=bool(x);}},
    OverrideSetting{"view.riverbank_trails","View","Riverbank trails","C3 water shore path gravel bridge landing",
        "Add winding footpaths on dry, accessible banks. Cliffs, water, bridge decks and canoe stops limit their length. Choose Creeks and slides in Scenery for this preview.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Trail placement","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.creekStyles.placement.riverbankTrails;},
        +[](OverrideView &v,double x){v.creekStyles.placement.riverbankTrails=bool(x);}},
    trailField<&TrailTuning::creekLimit>("view.trail_creek_limit","Creeks per floor","dry creek frequency count",
        "Automatic allows one in Creeks and slides, or about one per three eligible trails in Dry creek beds. A higher limit still needs separate rooms, dry ground and an enabled creek style.",
        0,TrailTuning::Automatic),
    trailField<&TrailTuning::slideLimit>("view.trail_landslide_limit","Landslides per floor","landslide rubble frequency count",
        "Automatic allows one in Creeks and slides. The Landslides preview uses all suitable cliff faces. Off hides the slides without moving creeks. This only changes scenery.",
        0,TrailTuning::Automatic),
    trailField<&TrailTuning::reachPercent>("view.trail_reach_percent","Creek reach into rooms","creek length extension",
        "100% uses the usual room-scaled reach. Shorten or extend both ends. The central half of the room stays clear. If a creek cannot reach both rooms, the game skips it.",
        50,150),
    trailField<&TrailTuning::lakeChance>("view.trail_lake_chance","Dry lake chance","creek basin frequency",
        "Chance per creek to try a basin at one end. The default 67% preserves the original two-in-three roll. Even at 100%, a basin needs room to fit. Enable Dry lake beds in Scenery.",
        0,100),
    trailField<&TrailTuning::lakeSizePercent>("view.trail_lake_size_percent","Dry lake size","creek basin radius",
        "Scale the width and length of a dry basin. The game tries the other end if the first is too tight and skips the lake if neither fits.",
        50,150),
    trailField<&TrailTuning::extraGap>("view.trail_extra_gap","Extra road and river gap","creek basin water clearance",
        "Add clearance around roads, rivers and wet banks for creeks, lake beds and gravel. Zero keeps the normal safety margin. Larger gaps can rule out a trail.",
        0,5,"world units"),
    OverrideSetting{"view.extend_cliffs","View","Cliff extension","canyon plateau temple pass lookout rock shelf terrain",
        "Extends surrounding cliffs toward raised rooms on generated canyon floors. Turn off to see the original gap. Walking paths and shots stay the same.",
        "","After Apply, scenery only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.extendCliffs;},+[](OverrideView &v,double x){v.extendCliffs=bool(x);}},
    OverrideSetting{"view.background_cliff_percent","View","Background cliff lift","background cliff height ridge canyon scenery",
        "Raises distant rock behind rooms by up to this percentage at the normal camera angle. Use 0 for the original heights. Room edges, movement and aiming stay unchanged.",
        "%","After Apply, scenery only",OverrideValueKind::Integer,0,VisualSettings::MaxBackgroundCliffLift,1,
        nullptr,nullptr,nullptr,"Scenery","",false,false,0,nullptr,
        +[](const OverrideView &v)->double{return v.backgroundCliffLift;},+[](OverrideView &v,double x){v.backgroundCliffLift=int(x);}},
    OverrideSetting{"view.shot_size_percent","View","Projectile width","shot_size_percent rendering presentation","Visual width relative to the old friendly bullet size. Higher makes friendly projectiles wider; applies to visible bullets already flying. Hit geometry, speed, range and damage stay unchanged.","%","After Apply; rendering only",OverrideValueKind::Integer,15,100,1,nullptr,nullptr,nullptr,"Readability","",false,false,0,nullptr,+[](const OverrideView&v)->double{return v.shotSize;},+[](OverrideView&v,double x){v.shotSize=int(x);}},
    OverrideSetting{"view.visual_helpers","View","Helper guides","visual_helpers rendering presentation","Shows the existing assist lines, circles, spheres and warning guides. Off keeps the accepted clean view. This changes presentation only; attacks and physical collisions remain.","","After Apply; rendering only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Readability","",false,false,0,nullptr,+[](const OverrideView&v)->double{return v.visualHelpers;},+[](OverrideView&v,double x){v.visualHelpers=bool(x);}},
    OverrideSetting{"view.style","View","Visual style","style rendering presentation","Selects the existing rendering treatment. Some styles alter color, lighting or post-processing. Scene assets, collision and gameplay values stay unchanged.","","After Apply; rendering only",OverrideValueKind::Choice,0,16,1,nullptr,nullptr,nullptr,"Style and weather","Original|Cel-shaded|Western comic|Painted frontier|Wanted poster|Western noir|Retro 3D|Woodcut - linocut|Watercolor|Colored pencil|Ink wash|Miniature diorama|Spaghetti Western|CRT arcade|Spectral frontier|Sumi-e frontier|Matte frontier",false,false,0,nullptr,+[](const OverrideView&v)->double{return int(v.style);},+[](OverrideView&v,double x){v.style=VisualStyle(int(x));}},
    OverrideSetting{"view.sandstorm","View","Sandstorm","sandstorm rendering presentation","Enables the existing visual dust storm. It blends in or out while the renderer advances. This does not change enemy AI, room contents or collision.","","After Apply; rendering only",OverrideValueKind::Boolean,0,1,1,nullptr,nullptr,nullptr,"Style and weather","",false,false,0,nullptr,+[](const OverrideView&v)->double{return v.sandstorm;},+[](OverrideView&v,double x){v.sandstorm=bool(x);}},
    OverrideSetting{"view.fps_mode","View","Frame limit","fps_mode rendering presentation","Limited uses the typed rendering cap. Uncapped removes the requested limiter; driver, display and scene cost can still limit actual FPS. Simulation timing stays fixed.","","After Apply; rendering only",OverrideValueKind::Choice,0,1,1,nullptr,nullptr,nullptr,"Performance","Limited|Uncapped",false,false,0,nullptr,+[](const OverrideView&v)->double{return v.frameCap==0?1:0;},+[](OverrideView&v,double x){if(x==1)v.frameCap=0;else if(v.frameCap==0)v.frameCap=60;}},
    OverrideSetting{"view.fps_cap","View","FPS cap","fps_cap rendering presentation","Maximum requested rendered frames per second in Limited mode, from 1 to 1000. Lower can save rendering work; higher cannot guarantee that rate. Use Uncapped for performance testing.","frames/sec","After Apply; rendering only",OverrideValueKind::Integer,1,1000,1,nullptr,nullptr,nullptr,"Performance","",false,false,0,nullptr,+[](const OverrideView&v)->double{return v.frameCap;},+[](OverrideView&v,double x){v.frameCap=int(x);}},
    effectField<&CombatEffects::dodge, &BurstStyle::count>(
        "view.dodge_count", "Dodge particle count", "Dodge effects",
        "Sandy flecks per 60 Hz dodge pulse, moving or standing. Zero leaves just the dust.", 0, 8),
    effectField<&CombatEffects::dodge, &BurstStyle::intensity>(
        "view.dodge_intensity_percent", "Dodge intensity", "Dodge effects",
        "Opacity of the dust and flecks. Set to zero to switch this effect off.", 0, 100),
    effectField<&CombatEffects::dodge, &BurstStyle::size>(
        "view.dodge_size_percent", "Dodge size", "Dodge effects",
        "Visual size of the dust and flecks. Collision and damage stay unchanged.", 25, 200),
    effectField<&CombatEffects::dodge, &BurstStyle::lifetime>(
        "view.dodge_lifetime_percent", "Dodge lifetime", "Dodge effects",
        "Dust lasts 480 ms at 100%. Flecks last 140 to 420 ms. Changes only the effect duration.", 25, 200),
    effectField<&CombatEffects::hit, &BurstStyle::count>(
        "view.hit_count", "Enemy hit particle count", "Enemy hit effects",
        "Sparks on enemy hits and fragments on cover hits. Zero keeps the flash and dust.", 0, 48),
    effectField<&CombatEffects::hit, &BurstStyle::intensity>(
        "view.hit_intensity_percent", "Enemy hit intensity", "Enemy hit effects",
        "Opacity of the flash and particles on enemies and cover. Zero switches off this layer.", 0, 100),
    effectField<&CombatEffects::hit, &BurstStyle::size>(
        "view.hit_size_percent", "Enemy hit size", "Enemy hit effects",
        "Size of enemy and cover hit effects. Collision and damage stay unchanged.", 25, 200),
    effectField<&CombatEffects::hit, &BurstStyle::lifetime>(
        "view.hit_lifetime_percent", "Enemy hit lifetime", "Enemy hit effects",
        "Enemy and cover hit timing. At 100% the flash lasts 180 ms and flecks last 140 to 420 ms.", 25, 200),
    effectField<&CombatEffects::death, &BurstStyle::count>(
        "view.death_count", "Enemy death particle count", "Enemy death effects",
        "Extra debris when an enemy dies or cover breaks. Zero keeps the flash and dust.", 0, 48),
    effectField<&CombatEffects::death, &BurstStyle::intensity>(
        "view.death_intensity_percent", "Enemy death intensity", "Enemy death effects",
        "Opacity of extra effects on enemy death or cover destruction. Zero switches off this layer.", 0, 100),
    effectField<&CombatEffects::death, &BurstStyle::size>(
        "view.death_size_percent", "Enemy death size", "Enemy death effects",
        "Size of enemy death and cover destruction effects. Collision and damage stay unchanged.", 25, 200),
    effectField<&CombatEffects::death, &BurstStyle::lifetime>(
        "view.death_lifetime_percent", "Enemy death lifetime", "Enemy death effects",
        "Enemy death and cover destruction timing. At 100% the flash lasts 340 ms and debris lasts 140 to 420 ms.", 25, 200)
};
void require(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void keys(const Json &j,std::initializer_list<const char*> names) {
    require(j.is_object()&&j.size()==names.size(),"Unexpected override fields");
    for(auto n:names)require(j.contains(n),"Missing override field");
}
Json viewJson(const OverrideView &v) {
    Json result={{"vegetation_percent",v.vegetation},{"shot_size_percent",v.shotSize},{"fps_cap",v.frameCap},
        {"ground_detail",v.groundDetail},{"visual_helpers",v.visualHelpers},{"sandstorm",v.sandstorm},{"style",visualStyleSlug(v.style)}};
    if (!v.extendCliffs) result["extend_cliffs"]=false;
    if (v.breakableCover!=DefaultBreakableCover) result["breakable_cover"]=int(v.breakableCover);
    if (v.passageScenery!=PassageScenery::Original) result["passage_scenery"]=int(v.passageScenery);
    if (!v.creekStyles.erosion) result["creek_erosion"]=false;
    if (!v.creekStyles.driedMud) result["creek_dried_mud"]=false;
    if (!v.creekStyles.continuousCreeks) result["continuous_creeks"]=false;
    if (!v.creekStyles.mineApproach) result["mine_approach"]=false;
    if (!v.creekStyles.floodDebris) result["flood_debris"]=false;
    if (!v.creekStyles.wagonWreck) result["wagon_wreck"]=false;
    if (v.creekStyles.cactusValley) result["cactus_valley"]=true;
    if (v.creekStyles.dryRiverBasin) result["dry_river_basin"]=true;
    if (!v.creekStyles.collapsedCanyon) result["collapsed_canyon"]=false;
    if (v.creekStyles.desertOasis) result["desert_oasis"]=true;
    if (!v.creekStyles.abandonedSettlement) result["abandoned_settlement"]=false;
    if (v.creekStyles.windExposedPlateau) result["wind_exposed_plateau"]=true;
    if (v.creekStyles.ancientRuins) result["ancient_ruins"]=true;
    if (v.creekStyles.erodedSandstone) result["eroded_sandstone"]=true;
    if (!v.creekStyles.openVistas) result["open_vistas"]=false;
    const auto &vista=v.creekStyles.vistas;
    if(vista.chance!=100)result["vista_chance"]=vista.chance;
    if(vista.scale!=VistaScale::Original)result["vista_scale"]=int(vista.scale);
    if(vista.limit!=VistaSettings{}.limit)result["vista_limit"]=vista.limit;
    const OverrideView defaults;
    for(const auto &row:registry)
        if(std::string_view(row.id).starts_with("view.vista_") && row.kind==OverrideValueKind::Boolean &&
           row.viewRead(v)!=row.viewRead(defaults))
            result[row.id+5]=bool(row.viewRead(v));
    if (!v.creekStyles.wateringStop) result["watering_stop"]=false;
    if (!v.creekStyles.overnightCamp) result["overnight_camp"]=false;
    if (!v.creekStyles.prospector) result["prospector"]=false;
    if (!v.creekStyles.cliffStones) result["cliff_stones"]=false;
    if (!v.creekStyles.riverbankStones) result["riverbank_stones"]=false;
    if (!v.creekStyles.riverbankPlants) result["riverbank_plants"]=false;
    if (!v.creekStyles.lakes) result["dry_lakes"]=false;
    if (!v.creekStyles.placement.windArch) result["wind_arch"]=false;
    if (v.creekStyles.placement.mountainPasses) result["mountain_passes"]=true;
    if (v.creekStyles.placement.riverbankTrails) result["riverbank_trails"]=true;
    for (const auto &s : registry)
        if (std::string_view(s.id).starts_with("view.trail_") && s.viewRead(v)!=s.viewRead(defaults))
            result[s.id+5]=int(s.viewRead(v));
    if (v.backgroundCliffLift!=VisualSettings::MaxBackgroundCliffLift)
        result["background_cliff_percent"]=v.backgroundCliffLift;
    // Keep exports with the default effects readable by earlier View builds.
    if(v.combatEffects != CombatEffects{}) {
        const auto encode=[](const BurstStyle &s) {
            return Json{{"count",s.count},{"intensity_percent",s.intensity},
                        {"size_percent",s.size},{"lifetime_percent",s.lifetime}};
        };
        const auto &fx=v.combatEffects;
        result["combat_effects"]={{"dodge",encode(fx.dodge)},{"hit",encode(fx.hit)},{"death",encode(fx.death)}};
    }
    return result;
}
OverrideView readView(Json j) {
    OverrideView v;
    // Older v3 files omitted the passage key for an explicit Original view.
    v.passageScenery=PassageScenery::Original;
    auto readSwitch=[&](const char *key,bool &value) {
        if (!j.contains(key)) return;
        require(j.at(key).is_boolean(),"Trail switches must be true or false");
        value=j.at(key).get<bool>();
        j.erase(key);
    };
    readSwitch("creek_erosion",v.creekStyles.erosion);
    readSwitch("creek_dried_mud",v.creekStyles.driedMud);
    readSwitch("continuous_creeks",v.creekStyles.continuousCreeks);
    readSwitch("mine_approach",v.creekStyles.mineApproach);
    readSwitch("flood_debris",v.creekStyles.floodDebris);
    readSwitch("wagon_wreck",v.creekStyles.wagonWreck);
    readSwitch("cactus_valley",v.creekStyles.cactusValley);
    readSwitch("dry_river_basin",v.creekStyles.dryRiverBasin);
    readSwitch("collapsed_canyon",v.creekStyles.collapsedCanyon);
    readSwitch("desert_oasis",v.creekStyles.desertOasis);
    readSwitch("abandoned_settlement",v.creekStyles.abandonedSettlement);
    readSwitch("wind_exposed_plateau",v.creekStyles.windExposedPlateau);
    readSwitch("ancient_ruins",v.creekStyles.ancientRuins);
    readSwitch("eroded_sandstone",v.creekStyles.erodedSandstone);
    readSwitch("open_vistas",v.creekStyles.openVistas);
    // Import old experiments without retaining or re-exporting retired scenes.
    bool retired;
    readSwitch("vista_town",retired);
    readSwitch("mine_excavation",retired);
    for(const auto &row:registry) {
        if(!std::string_view(row.id).starts_with("view.vista_") || !j.contains(row.id+5))continue;
        if(row.kind==OverrideValueKind::Boolean) {
            bool value;
            readSwitch(row.id+5,value);
            row.viewWrite(v,value);
        } else {
            const auto &n=j.at(row.id+5);
            require(n.is_number_integer() && n.get<double>()>=row.minimum && n.get<double>()<=row.maximum,
                    std::string_view(row.id)=="view.vista_chance" ? "Choose a whole vista chance from 0 to 100" :
                    row.kind==OverrideValueKind::Choice ? "Invalid valley scale" : "Choose one or two vistas per floor");
            row.viewWrite(v,n.get<int>());
            j.erase(row.id+5);
        }
    }
    readSwitch("watering_stop",v.creekStyles.wateringStop);
    readSwitch("overnight_camp",v.creekStyles.overnightCamp);
    readSwitch("prospector",v.creekStyles.prospector);
    readSwitch("cliff_stones",v.creekStyles.cliffStones);
    readSwitch("riverbank_stones",v.creekStyles.riverbankStones);
    readSwitch("riverbank_plants",v.creekStyles.riverbankPlants);
    readSwitch("dry_lakes",v.creekStyles.lakes);
    readSwitch("wind_arch",v.creekStyles.placement.windArch);
    readSwitch("mountain_passes",v.creekStyles.placement.mountainPasses);
    readSwitch("riverbank_trails",v.creekStyles.placement.riverbankTrails);
    for (const auto &s : registry) {
        if (!std::string_view(s.id).starts_with("view.trail_")) continue;
        const auto key=s.id+5;
        if (!j.contains(key)) continue;
        const auto &n=j.at(key);
        require(n.is_number_integer() && n.get<double>()>=s.minimum && n.get<double>()<=s.maximum,
                "Trail placement expects a whole number in the allowed range");
        s.viewWrite(v,n.get<int>());
        j.erase(key);
    }
    if (j.contains("breakable_cover")) {
        const auto &style=j.at("breakable_cover");
        require(style.is_number_integer() && style.get<double>()>=0 && style.get<double>()<=int(BreakableCover::BuffaloDung),
                "Unknown breakable cover model");
        v.breakableCover=BreakableCover(style.get<int>());
        j.erase("breakable_cover");
    }
    if (j.contains("passage_scenery")) {
        const auto &mode=j.at("passage_scenery");
        require(mode.is_number_integer() && mode.get<double>()>=0 && mode.get<double>()<=int(PassageScenery::Landslide),
                "Unknown canyon passage scenery");
        v.passageScenery=PassageScenery(mode.get<int>());
        j.erase("passage_scenery");
    }
    if (j.contains("background_cliff_percent")) {
        const auto &lift=j.at("background_cliff_percent");
        require(lift.is_number_integer() && lift.get<double>()>=0 && lift.get<double>()<=VisualSettings::MaxBackgroundCliffLift,
                "Background cliff lift must be a whole percentage from 0 to 8");
        v.backgroundCliffLift=lift.get<int>();
        j.erase("background_cliff_percent");
    }
    if (j.contains("extend_cliffs")) {
        require(j.at("extend_cliffs").is_boolean(),"Cliff extension must be true or false");
        v.extendCliffs=j.at("extend_cliffs").get<bool>();
        j.erase("extend_cliffs");
    }
    if(j.contains("combat_effects")) {
        keys(j,{"vegetation_percent","shot_size_percent","fps_cap","ground_detail","visual_helpers","sandstorm","style","combat_effects"});
        const auto &fx=j.at("combat_effects");
        keys(fx,{"dodge","hit","death"});
        const auto decode=[](const Json &s) {
            keys(s,{"count","intensity_percent","size_percent","lifetime_percent"});
            for(const auto &n:s)
                require(n.is_number_integer() && n.get<double>()>=0 && n.get<double>()<=200,
                        "Combat effect values must be whole numbers in range");
            return BurstStyle{s.at("count").get<int>(),s.at("intensity_percent").get<int>(),
                              s.at("size_percent").get<int>(),s.at("lifetime_percent").get<int>()};
        };
        v.combatEffects={decode(fx.at("dodge")),decode(fx.at("hit")),decode(fx.at("death"))};
    } else keys(j,{"vegetation_percent","shot_size_percent","fps_cap","ground_detail","visual_helpers","sandstorm","style"});
    for(auto key:{"vegetation_percent","shot_size_percent","fps_cap"})require(j.at(key).is_number_integer()&&j.at(key).get<double>()>=0&&j.at(key).get<double>()<=1000,"View counts must be whole numbers in range");
    for(auto key:{"ground_detail","visual_helpers","sandstorm"})require(j.at(key).is_boolean(),"View switches must be true or false");
    require(j.at("style").is_string(),"View style must be a named style");const auto style=parseVisualStyle(j.at("style").get<std::string>());require(style.has_value(),"Unsupported View style");
    v.vegetation=j.at("vegetation_percent").get<int>();v.shotSize=j.at("shot_size_percent").get<int>();v.frameCap=j.at("fps_cap").get<int>();
    v.groundDetail=j.at("ground_detail").get<bool>();v.visualHelpers=j.at("visual_helpers").get<bool>();v.sandstorm=j.at("sandstorm").get<bool>();v.style=*style;v.validate();return v;
}
std::string number(double v){char b[64];auto r=std::to_chars(b,b+64,v);return {b,r.ptr};}
std::string identity(const BalancePreset &b,int copies){return "gds-"+b.revision()+"-copies"+std::to_string(copies);}
BalancePreset preset(const Json&j){return BalancePreset::parse(j.dump(),defaultMechanics()->fingerprint());}
}
std::span<const OverrideSetting> overrideSettings(){return registry;}
void OverrideProfile::bind(const BalancePreset &b,int copies){baseline=b;balance=b;enemyCopies=copies;baseRevision=identity(b,copies);importedBalance=false;}
int OverrideProfile::roomsOnFloor(const ExpeditionPlan &plan,int floor) const {
    return std::min(15,canyonRooms+(canyonGrowth?plan.roomsOnFloor(floor)-plan.roomsOnFloor(0):0));
}
bool OverrideProfile::operator==(const OverrideProfile&o)const {
    return name==o.name&&baseRevision==o.baseRevision&&extraDynamiteChance==o.extraDynamiteChance&&enemyCopies==o.enemyCopies&&canyonRooms==o.canyonRooms&&elevatedRoomPercent==o.elevatedRoomPercent&&canyonPopulation==o.canyonPopulation&&canyonMineMap==o.canyonMineMap&&canyonGrowth==o.canyonGrowth&&canyonRiver==o.canyonRiver&&landscape==o.landscape&&
        viewBaseline==o.viewBaseline&&view==o.view&&bool(baseline)==bool(o.baseline)&&bool(balance)==bool(o.balance)&&(!baseline||baseline->json()==o.baseline->json())&&(!balance||balance->json()==o.balance->json());
}
double OverrideProfile::value(const std::string&id)const {
#define PLATEAU_OPTION(key, member, low, high, kind, label, units, group, help) if(id=="canyon." key)return landscape.plateaus.member;
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
    if(id=="canyon.room_relief")return landscape.roomRelief;
    if(id=="canyon.room_outlines")return landscape.roomOutlines;
    if(id=="canyon.rock_shelves")return landscape.rockShelves;
    if(id=="canyon.passage_banks")return landscape.passageBanks;
    if(id=="canyon.river")return canyonRiver;
    if(id=="canyon.growth")return canyonGrowth;
    if(id=="canyon.mine_map")return canyonMineMap;
    if(id=="canyon.elevated_size")return elevatedRoomPercent;
    if(id=="canyon.rooms")return canyonRooms;
    if(id=="canyon.population")return canyonPopulation;
    for(const auto&s:registry)if(id==s.id){if(s.viewRead){require(bool(view),"Load View settings before editing");return s.viewRead(*view);}if(!s.member&&!s.read)return extraDynamiteChance;require(bool(balance),"Load a baseline before editing settings");return s.read?s.read(*balance):(*balance).*s.member;}
    throw std::runtime_error("Unsupported setting: "+id);
}
double OverrideProfile::baselineValue(const std::string&id)const {
#define PLATEAU_OPTION(key, member, low, high, kind, label, units, group, help) if(id=="canyon." key)return PlateauOptions{}.member;
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
    if(id=="canyon.room_relief")return 0;
    if(id=="canyon.room_outlines"||id=="canyon.rock_shelves"||id=="canyon.passage_banks")return 1;
    if(id=="canyon.growth"||id=="canyon.mine_map"||id=="canyon.river")return 1;
    if(id=="canyon.elevated_size")return 100;
    if(id=="canyon.rooms")return DefaultCanyonRooms;
    if(id=="canyon.population")return DefaultCanyonPopulation;
    for(const auto&s:registry)if(id==s.id){if(s.viewRead){require(bool(viewBaseline),"Missing View baseline");return s.viewRead(*viewBaseline);}if(!s.member&&!s.read)return 0;require(bool(baseline),"Missing baseline");return s.read?s.read(*baseline):(*baseline).*s.member;}
    throw std::runtime_error("Unsupported setting: "+id);
}
void OverrideProfile::setValue(const std::string&id,double v) {
    for(const auto&s:registry)if(id==s.id){
        const std::string label=std::string(s.label)+": ";
        if(!std::isfinite(v)||v<s.minimum||v>s.maximum)throw std::runtime_error(label+"allowed "+number(s.minimum)+" to "+number(s.maximum)+" "+s.units);
        if(s.kind!=OverrideValueKind::Decimal&&std::floor(v)!=v)throw std::runtime_error(label+"enter a whole number or select a named choice");
        if(s.quantum&&std::abs(v/s.quantum-std::round(v/s.quantum))>1e-6)throw std::runtime_error(label+"use steps of "+number(s.quantum)+" "+s.units);
        if(s.readOnly&&v!=value(id))throw std::runtime_error(label+"disabled in this mode");
#define PLATEAU_OPTION(key, member, low, high, kind, label, units, group, help) if(id=="canyon." key){landscape.plateaus.member=int(v);return;}
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
        if(id=="canyon.room_relief"){landscape.roomRelief=int(v);return;}
        if(id=="canyon.room_outlines"){landscape.roomOutlines=bool(v);return;}
        if(id=="canyon.rock_shelves"){landscape.rockShelves=bool(v);return;}
        if(id=="canyon.passage_banks"){landscape.passageBanks=bool(v);return;}
        if(id=="canyon.river"){canyonRiver=bool(v);return;}
        if(id=="canyon.growth"){canyonGrowth=bool(v);return;}
        if(id=="canyon.mine_map"){canyonMineMap=bool(v);return;}
        if(id=="canyon.elevated_size"){elevatedRoomPercent=int(v);return;}
        if(id=="canyon.rooms"){canyonRooms=int(v);return;}
        if(id=="canyon.population"){canyonPopulation=int(v);return;}
        if(s.viewWrite){require(bool(view),"Missing View settings");s.viewWrite(*view,v);return;}
        if(s.copyBaseline&&baseline&&v==baselineValue(id)){s.copyBaseline(*balance,*baseline);}else if(s.write){require(bool(balance),"Missing baseline");s.write(*balance,v);}else if(s.member){require(bool(balance),"Missing baseline");(*balance).*s.member=float(v);}else extraDynamiteChance=v;return;
    }
    throw std::runtime_error("Unsupported setting: "+id);
}
void OverrideProfile::validate()const {
#define PLATEAU_OPTION(key, member, low, high, kind, label, units, group, help) require(double(landscape.plateaus.member)>=low && double(landscape.plateaus.member)<=high,"Invalid " key);
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
    require(elevatedRoomPercent>=75&&elevatedRoomPercent<=150,"Invalid elevated room size");
    require(canyonRooms>=9&&canyonRooms<=15&&canyonPopulation>=1&&canyonPopulation<=4,"Invalid generated canyon counts");
    require(!name.empty()&&name.size()<=80&&name.find_first_of("\r\n\t")==std::string::npos,"Profile name must contain 1-80 characters on one line");
    require(!baseRevision.empty()&&baseRevision.size()<=128,"Missing or invalid baseline revision");
    require(std::isfinite(extraDynamiteChance)&&extraDynamiteChance>=0&&extraDynamiteChance<=100,"Extra dynamite chance must be a number from 0 to 100 percent");
    require(bool(viewBaseline)==bool(view),"Incomplete View baseline");
    if(view){require(bool(baseline),"View settings require an embedded balance baseline");viewBaseline->validate();view->validate();}
    require(bool(baseline)==bool(balance),"Incomplete experiment baseline");
    if(baseline){baseline->validate();balance->validate();require(enemyCopies>=1&&enemyCopies<=4,"Unsupported enemy population");require(baseRevision==identity(*baseline,enemyCopies),"Embedded baseline identity does not match its values");require(balance->mechanicsFingerprint==baseline->mechanicsFingerprint,"Experiment mechanics differ from baseline");}
}
std::string OverrideSetting::format(double v) const {
    if(std::string(id)=="view.fps_cap"&&v==0)return "Uncapped";
    if(kind==OverrideValueKind::Boolean)return v?"On":"Off";
    if(kind==OverrideValueKind::Choice){std::string options=choices;size_t start=0;for(int n=0;;++n){const auto end=options.find('|',start);if(n==int(v))return options.substr(start,end-start);if(end==std::string::npos)break;start=end+1;}}
    if(std::string(id)=="inventory_bombs.self_damage_half_hearts"&&v<0)return "Automatic";
    if((std::string(id)=="room_min_half_tiles"||std::string(id)=="room_max_half_tiles")&&v==0)return "Automatic";
    char buf[64];auto result=kind==OverrideValueKind::Decimal&&!copyBaseline?std::to_chars(buf,buf+64,float(v)):std::to_chars(buf,buf+64,v);return {buf,result.ptr};
}
std::vector<std::string> OverrideProfile::forcedOptions() const {
    std::vector<std::string> out;if(!balance)return out;
    for(const auto&s:registry)if((!s.viewRead||view)&&s.kind==OverrideValueKind::Choice&&s.format(value(s.id)).starts_with("TEST:"))out.push_back(std::string(s.group)+" / "+s.label+": "+s.format(value(s.id)));
    if(balance->inventoryBombs.selfDamageHalfHearts==0)out.emplace_back("Dynamite self-damage disabled");
    if(balance->keyedDoorCost==0)out.emplace_back("Free locked doors");
    if(balance->goldenChests.enabled&&balance->goldenChests.keyCost==0)out.emplace_back("Free locked chests");
    if(balance->coinBeggar.cost==0)out.emplace_back("Free traveler payments");
    if(balance->temperance.healthCost==0)out.emplace_back("Free blood-machine / Blood Bargain uses");
    return out;
}
std::vector<std::string> OverrideProfile::changesFrom(const OverrideProfile&o)const {
    std::vector<std::string> result;
    if(baseline&&o.baseline&&baseRevision!=o.baseRevision)result.emplace_back("Selected baseline changes (Reset will use the loaded baseline).");
    if(name!=o.name)result.emplace_back("Profile name: "+o.name+" -> "+name);
    if(balance&&o.balance){
        std::set<std::string> handled;
        for(const auto&s:registry){
            if(s.viewRead&&(!view||!o.view))continue;
            std::string path=s.id;std::replace(path.begin(),path.end(),'.','/');handled.insert("/"+path);
            if(std::string(s.id)=="room_size_mode"||std::string(s.id)=="inventory_bombs.self_damage_mode"||std::string(s.id)=="view.fps_mode")continue;
            if(std::string(s.id)=="boss_selection"){handled.insert("/seeded_bosses");handled.insert("/monstro/enabled");handled.insert("/duke/enabled");}
            if(value(s.id)!=o.value(s.id))result.push_back(((std::string(s.category)=="Enemies"||std::string(s.category)=="Items"||std::string(s.category)=="Shops & services")?std::string(s.group)+" / ":"")+s.label+": "+s.format(o.value(s.id))+" -> "+s.format(value(s.id))+" "+s.units+" ("+s.timing+")");
        }
        const auto a=Json::parse(o.balance->json()).at("resolved").flatten(),b=Json::parse(balance->json()).at("resolved").flatten();
        for(auto it=b.begin();it!=b.end();++it)if(!handled.contains(it.key())&&a.at(it.key())!=it.value())result.push_back(it.key().substr(1)+": "+a.at(it.key()).dump()+" -> "+it.value().dump()+" (Imported setting; see Advanced Tuning)");
        if(value("boss_selection")==o.value("boss_selection")&&(balance->seededBosses!=o.balance->seededBosses||balance->monstro.enabled!=o.balance->monstro.enabled||balance->duke.enabled!=o.balance->duke.enabled))result.emplace_back("Imported boss configuration changes; effective opening choice remains the same. Rebuild floor.");
    }else if(extraDynamiteChance!=o.extraDynamiteChance)result.emplace_back("Extra dynamite chance: "+number(o.extraDynamiteChance)+" -> "+number(extraDynamiteChance)+"%");
    if(viewBaseline!=o.viewBaseline)result.emplace_back("Selected View baseline changes; Reset uses the loaded display values.");
    if(view&&!o.view)result.emplace_back("View settings are included in this experiment.");
    return result;
}
std::string OverrideProfile::dynamiteSummary()const {
    if(!balance)return {};const auto&t=balance->inventoryBombs;std::ostringstream out;
    out<<std::fixed<<std::setprecision(3)<<t.fuseSeconds()<<" sec fuse | "<<t.radius()/FloorTile<<" floor tiles radius (centre to edge) | "<<std::setprecision(1)<<t.selfDamage()/2.f<<" hearts self-damage";
    return out.str();
}
std::string OverrideProfile::json()const {
    validate();auto settings=Json::object();auto base=Json{{"profile","gds"},{"revision",baseRevision}};
#define PLATEAU_OPTION(key, member, low, high, kind, label, units, group, help) if(landscape.plateaus.member!=PlateauOptions{}.member)settings["canyon." key]=landscape.plateaus.member;
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
    if(landscape.roomRelief)settings["canyon.room_relief"]=landscape.roomRelief;
    if(!landscape.roomOutlines)settings["canyon.room_outlines"]=false;
    if(!landscape.rockShelves)settings["canyon.rock_shelves"]=false;
    if(!landscape.passageBanks)settings["canyon.passage_banks"]=false;
    if(!canyonRiver)settings["canyon.river"]=false;
    if(!canyonGrowth)settings["canyon.growth"]=false;
    if(!canyonMineMap)settings["canyon.mine_map"]=false;
    if(elevatedRoomPercent!=100)settings["canyon.elevated_size"]=elevatedRoomPercent;
    if(canyonRooms!=DefaultCanyonRooms)settings["canyon.rooms"]=canyonRooms;
    if(canyonPopulation!=DefaultCanyonPopulation)settings["canyon.population"]=canyonPopulation;
    if(extraDynamiteChance!=0)settings["room_clear.extra_dynamite_chance"]=extraDynamiteChance;
    if(baseline){base["enemy_copies"]=enemyCopies;base["preset"]=Json::parse(baseline->json());settings["balance_patch"]=Json::diff(base["preset"],Json::parse(balance->json()));}
    if(view){base["view"]=viewJson(*viewBaseline);settings["view"]=viewJson(*view);}
    return Json{{"format","roughshod.overrides"},{"schema_version",view?3:baseline?2:1},{"name",name},{"base",base},{"settings",settings},{"room_additions",Json::array()}}.dump(2)+"\n";
}
OverrideProfile OverrideProfile::parse(const std::string &bytes) {
    require(bytes.size()<=262144,"Experiment file exceeds 256 KiB");
    std::vector<std::set<std::string>> objects;
    auto callback=[&](int,Json::parse_event_t event,Json &value){
        if(event==Json::parse_event_t::object_start)objects.emplace_back();
        if(event==Json::parse_event_t::key)require(objects.back().insert(value.get<std::string>()).second,"Duplicate override field");
        if(event==Json::parse_event_t::object_end)objects.pop_back();
        return true;
    };
    const auto j=Json::parse(bytes,callback);OverrideProfile p;
    if(j.at("format")=="deathward.balance"){p.bind(preset(j),4);p.name="Imported preset";p.importedBalance=true;return p;}
    keys(j,{"format","schema_version","name","base","settings","room_additions"});
    const auto version=j.at("schema_version");require(j.at("format")=="roughshod.overrides"&&version.is_number_integer()&&(version==1||version==2||version==3),"Unsupported override format/version");
    const auto&base=j.at("base");if(version==1)keys(base,{"profile","revision"});else if(version==2)keys(base,{"profile","revision","enemy_copies","preset"});else keys(base,{"profile","revision","enemy_copies","preset","view"});
    require(base.at("profile")=="gds","Unsupported override baseline");
    const auto &settings=j.at("settings");require(settings.is_object(),"Override settings must be an object");
    const auto &a=j.at("room_additions");require(a.is_array()&&a.empty(),"This build does not support fixed room additions");
    p.name=j.at("name").get<std::string>();p.baseRevision=base.at("revision").get<std::string>();
    if(version>=2){
        require(base.at("enemy_copies").is_number_integer(),"Enemy population must be an integer");p.enemyCopies=base.at("enemy_copies").get<int>();p.baseline=preset(base.at("preset"));
        const auto&patch=settings.at("balance_patch");require(patch.is_array()&&patch.size()<=1024,"Invalid balance patch");
        for(const auto&op:patch){const auto action=op.at("op").get<std::string>();if(action=="remove")keys(op,{"op","path"});else keys(op,{"op","path","value"});require(action=="replace"||action=="add"||action=="remove","Unsupported patch operation");const auto path=op.at("path").get<std::string>();require(path.starts_with("/resolved/")||path.starts_with("/overrides/")||path=="/overrides","Only balance values may be patched");}
        p.balance=preset(Json::parse(p.baseline->json()).patch(patch));
    }
    if(version==3){p.viewBaseline=readView(base.at("view"));p.view=readView(settings.at("view"));}
    for(auto it=settings.begin();it!=settings.end();++it){
#define PLATEAU_OPTION(optionKey, member, low, high, kind, label, units, group, help) if(version==3 && it.key()=="canyon." optionKey){require(high==1?it.value().is_boolean():it.value().is_number_integer(),"Invalid " optionKey);p.setValue(it.key(),high==1?double(it.value().get<bool>()):it.value().get<double>());continue;}
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
        if((it.key()=="canyon.mine_map"||it.key()=="canyon.growth"||it.key()=="canyon.river"||
            it.key()=="canyon.room_outlines"||it.key()=="canyon.rock_shelves"||it.key()=="canyon.passage_banks")&&version==3) {
            require(it.value().is_boolean(),"Canyon setting must be on or off");
            p.setValue(it.key(),it.value().get<bool>());
            continue;
        }
        if((it.key()=="canyon.room_relief"||it.key()=="canyon.elevated_size"||it.key()=="canyon.rooms"||it.key()=="canyon.population")&&version==3) {
            require(it.value().is_number_integer(),"Canyon sizes and counts must be integers");
            p.setValue(it.key(),it.value().get<double>());
            continue;
        }
        if(it.key()=="view"&&version==3)continue;
        if(it.key()=="balance_patch"&&version>=2)continue;
        require(it.key()=="room_clear.extra_dynamite_chance"&&it.value().is_number(),"Unsupported override setting");p.extraDynamiteChance=it.value().get<double>();
    }
    p.validate();return p;
}
OverrideProfile OverrideProfile::load(const std::filesystem::path &path) {
    std::ifstream in(path,std::ios::binary);if(!in)throw std::runtime_error("Cannot open experiment: "+path.string());
    std::string bytes(262145,'\0');in.read(bytes.data(),std::streamsize(bytes.size()));bytes.resize(size_t(in.gcount()));require(!in.bad(),"Cannot read experiment file");return parse(bytes);
}
void OverrideProfile::save(const std::filesystem::path &path)const {
    const auto bytes=json();require(!path.empty(),"Choose an override file");
    if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path());
    auto temp=path;temp+=".tmp-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    try {
        std::ofstream out(temp,std::ios::binary|std::ios::trunc);out.write(bytes.data(),std::streamsize(bytes.size()));out.close();require(bool(out),"Cannot write override file");
#ifdef _WIN32
        require(MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH),"Cannot replace override file");
#else
        std::filesystem::rename(temp,path);
#endif
    } catch(...) {std::error_code ec;std::filesystem::remove(temp,ec);throw;}
}
} // namespace dw
