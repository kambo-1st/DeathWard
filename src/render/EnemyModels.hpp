#pragma once
#include "combat/Simulation.hpp"
#include "platform/Assets.hpp"
#include "render/SkinnedModel.hpp"
#include "render/CanyonFooting.hpp"
#include "render/MountedGunModel.hpp"
#include "render/CanyonEnemyProps.hpp"
#include "rlgl.h"
#include <stdexcept>

namespace dw {
// Presentation only: source identities, collision radii and actor clocks remain
// owned by Simulation. Reuse the shipped pack meshes and embedded clips.
class EnemyModels {
  public:
    static constexpr size_t MaxCachedActors=128, MaxCachedPoseBytes=32*1024*1024;
    struct PoseCacheStats {size_t requests=0,hits=0,deformations=0,bytes=0,entries=0;};
    // Actors must remain immutable for this scope. No cached pose is valid
    // beyond it: simulation steps, ID reuse and camera/room changes are fresh.
    class PoseFrame {
      public:
        explicit PoseFrame(EnemyModels &owner):owner_(owner){owner_.startPoseFrame();}
        ~PoseFrame(){owner_.finishPoseFrame();}
        PoseFrame(const PoseFrame &)=delete;
        PoseFrame &operator=(const PoseFrame &)=delete;
      private: EnemyModels &owner_;
    };
    PoseFrame beginPoseFrame(){return PoseFrame(*this);}
    void setPoseCacheEnabled(bool enabled){cacheEnabled_=enabled;}
    const PoseCacheStats &poseCacheStats() const{return cacheStats_;}
    void setCanyonPresentation(bool enabled,const CanyonCrossing *crossing=nullptr,const MechanicsLibrary *rules=nullptr,
                               const CanyonFord *ford=nullptr) {
        props_.setRules(enabled?rules:nullptr);
        if(enabled && rules) {
            for(int i=0;i<5;++i)
                if(const auto *k=rules->knight(monsterId(41,i)))strideFrames_[i]=k->walkFrames;
            if(const auto *bee=rules->buzzFly(monsterId(14,1));bee&&bee->shot) {
                pairFire_=bee->shot->shootFrame;
                pairEnd_=bee->shot->attackFrames;
            }
        }
        crossing_=enabled?crossing:nullptr;
        ford_=enabled?ford:nullptr;
        canyon_=enabled;
        sentry_.setDisplayScale(enabled?1.494245f:1.f);
    }
    struct Selection {
        const char *asset; int slot; bool flying; float span; Color tint;
        const char *directory = "animals";
        bool humanoid = false;
        int referenceSlot = -1; // Cropped bodies inherit the full character's scale.
        bool burrower = false;
        bool swarmBoss = false;
        bool hoppingBoss = false;
        bool sentry = false;
        bool charger = false;
        bool quarryActor = false, propOnly = false;
        bool scurrying = false, carries = false;
        Color dye{0,0,0,0};
        bool attached() const { return carries||quarryActor; }
    };
    static std::optional<Selection> selection(const Enemy &e) {
        if (e.kind == EnemyKind::Boss && !e.railCarrier && e.monster == monsterId(67) && e.duke)
            return Selection{"bumblebee", 8, true, 2.85f, WHITE, "animals", false, -1, false, true};
        if (e.kind == EnemyKind::Boss && !e.railCarrier && e.monster == monsterId(20) && e.monstro)
            return Selection{"boar", 9, false, 3.8f/1.84615385f, WHITE, "animals", false, -1, false, false, true};
        if (e.kind != EnemyKind::Monster || e.railCarrier) return {};
        if (e.monster == monsterId(12)) {Selection s{"mounted_gun",-1,false,1,WHITE,"enemies/mounted-gun"};s.sentry=true;return s;}
        if (e.monster == monsterId(23)) {Selection s{"buffalo",10,false,1.8f/.6f,WHITE};s.charger=true;return s;}
        if (e.monster == monsterId(85)) return Selection{"spider_red", 0, false, 3.6f, WHITE};
        if (e.monster == monsterId(13)) return Selection{"honeybee", 1, true, 2.3f, {190,207,218,255}};
        if (e.monster == monsterId(18)) return Selection{"honeybee", 1, true, 2.8f, WHITE};
        if (e.monster == monsterId(222)) return Selection{"honeybee", 1, true, 3.2f, {160,200,255,255}};
        if (e.monster == monsterId(14)) return Selection{"bumblebee", 2, true, 2.8f, WHITE};
        if (e.monster == monsterId(249)) return Selection{"bumblebee", 2, true, 3.4f, {255, 130, 105, 255}};
        if (e.monster == monsterId(10, 1)) return Selection{"thug", 3, false, 10.f/3, WHITE, "enemies/western", true};
        if (e.monster == monsterId(10)) return Selection{"thug_02", 4, false, 10.f/3, WHITE, "enemies/western", true};
        if (e.monster == monsterId(244)) return Selection{"meerkat", 7, false, 1.12f/.39f, WHITE, "animals", false, -1, true};
        if (e.monster == monsterId(11) || e.monster == monsterId(11, 1)) {
            // Unmapped Gaper variants keep their procedural family appearance.
            if (e.visualOrigin.type == 10 && e.visualOrigin != monsterId(10) && e.visualOrigin != monsterId(10, 1)) return {};
            const bool second = e.visualOrigin == monsterId(10) ||
                (e.visualOrigin.type != 10 && e.monster.variant == 1);
            return Selection{second ? "thug_02_headless" : "thug_headless", second ? 6 : 5,
                             false, 10.f/3, WHITE, "enemies/western", true, second ? 4 : 3};
        }
        return {};
    }
    // The booth and legacy encounters retain the static selection above.
    static Selection outfitted(const Enemy &e,const canyonCast::Outfit &o) {
        using canyonCast::Body;
        const auto color=o.tint;
        const bool pile=CanyonEnemyProps::collapsed(e);
        if(o.fixed()||pile) {
            const char *name=pile?"fallen-load":o.body==Body::Drum?"mill-wheel":
                             o.body==Body::Stack?"walking-rock":o.body==Body::Bud?"pitaya":"signal-lamp";
            Selection prop{name,-1,false,1,WHITE};
            prop.propOnly=true;
            return prop;
        }
        // Keep the shared Western and meerkat rigs at their canonical span
        // regardless of the identity which happened to load the asset first.
        const float span=o.span/o.radius;
        Selection result{};
        switch(o.body) {
        case Body::Jacket:
        case Body::Coat:
            result={o.body==Body::Jacket?"thug_02":"thug",o.body==Body::Jacket?4:3,false,
                    10.f/3,color,"enemies/western",true};
            break;
        case Body::Bull:result={"buffalo",10,false,span,color};result.charger=true;break;
        case Body::Hawk:result={"eagle",20,true,span,color};break;
        case Body::Bumble:result={"bumblebee",2,true,span,color};break;
        case Body::Honey:result={"honeybee",1,true,span,color};break;
        case Body::Digger:result={"meerkat",7,false,1.12f/.39f,color,"animals",false,-1,true};break;
        case Body::WhiteHare:result={"rabbit_white",22,false,span,color};break;
        case Body::BrownHare:result={"rabbit_brown",21,false,span,color};break;
        case Body::PaleSpider:result={"spider_yellow",16,false,span,color};break;
        case Body::Beetle:result={"cockroach",18,false,span,color};break;
        case Body::Rat:result={"rat",17,false,span,color};break;
        default:throw std::logic_error("Missing canyon rig");
        }
        result.scurrying=!result.humanoid&&!result.charger&&!result.flying&&!result.burrower;
        result.carries=o.gear!=canyonCast::Gear::None;
        result.dye={color.r,color.g,color.b,static_cast<unsigned char>(result.humanoid?86:100)};
        return result;
    }
    std::optional<Selection> appearance(const Enemy &e) const {
        if(!canyon_)return selection(e);
        if(CanyonEnemyProps::isFreight(e)) {
            const char *name=CanyonEnemyProps::isCoal(e)?"hot-coal":e.monster.type==33?"cart-fire":
                e.railCarrier?"cart-crate":"powder-crate";
            Selection load{name,-1,false,1,WHITE};
            load.propOnly=true;
            return load;
        }
        if(e.railCarrier)return selection(e);
        // Use the pack's flying and spider rigs. The orbiting variant has
        // a larger collider than the shooting bee but shares its ranged fit.
        if(e.monster==monsterId(808))
            return Selection{"bumblebee",2,true,2.52f,{74,155,100,255}};
        if(e.monster==monsterId(207)||e.monster==monsterId(207,1))
            return Selection{"spider_green",15,false,e.monster.variant?3.05f:3.6f,{166,175,196,255}};
        if(e.monster==monsterId(206)||e.monster==monsterId(206,1))
            return Selection{"spider_yellow",16,false,e.monster.variant?3.05f:3.6f,{250,255,255,255}};
        if(e.monster==monsterId(884))
            return Selection{"spider_yellow",16,false,2.45f,
                             e.swarmSpider&&e.swarmSpider->airborne?WHITE:Color{255,142,88,255}};
        if(e.kind==EnemyKind::Monster) {
            const auto id=e.monster;
            if(const auto *o=canyonCast::outfit(id))return outfitted(e,*o);
            if(CanyonEnemyProps::trailProp(id)) {
                const auto name=id.type==60?"watch-lamp":id.type==300?"stone-flower":
                                id.type==57?"ore-carrier":id.variant==2?"rush-wheel":"ore-wheel";
                Selection prop{name,-1,false,1,WHITE};
                prop.propOnly=true;
                return prop;
            }
            if(CanyonEnemyProps::keeper(id)||CanyonEnemyProps::doubleCoat(id)||id==monsterId(16)) {
                const bool twin=id.type==53;
                const Color color=twin?(id.variant?Color{113,92,153,255}:Color{216,66,73,255}):
                                  id.type==16?Color{146,111,70,255}:id.variant?Color{57,161,188,255}:Color{224,145,48,255};
                Selection courier{twin?"thug_02":"thug",twin?4:3,false,10.f/3,color,"enemies/western",true};
                courier.dye={color.r,color.g,color.b,86};
                courier.carries=true;
                return courier;
            }
            if(CanyonEnemyProps::swift(id)) {
                const Color tint=id.variant==3?Color{242,119,51,255}:id.variant==1?Color{216,239,255,255}:Color{75,161,188,255};
                Selection bird{"eagle",20,true,5.9966f,tint};
                bird.dye={tint.r,tint.g,tint.b,114};
                bird.carries=true;
                return bird;
            }
            if(id==monsterId(54)) {
                Selection hare{"rabbit_brown",21,false,2.605f,{247,102,39,255}};
                hare.dye={238,78,27,84};
                hare.scurrying=true;
                return hare;
            }
            if(id==monsterId(25,3)||id==monsterId(25,3,1)||id==monsterId(25,4)||id==monsterId(25,5)) {
                const Color tint=id.variant==5?Color{130,178,41,255}:id.variant==4?Color{221,200,179,255}:
                                 id.subtype?Color{251,175,38,255}:Color{210,72,30,255};
                const float length=id.variant==5?1.05f:id.variant==4?1.236f:1.205f;
                Selection fly{"honeybee",1,true,length/.55f,tint};
                fly.carries=true;
                fly.dye={tint.r,tint.g,tint.b,90};
                return fly;
            }
            if(CanyonEnemyProps::pitcher(e)) {
                const bool wander=id.type==238;
                const Color coat=wander?Color{70,143,169,255}:id.variant?Color{194,86,39,255}:Color{119,148,65,255};
                Selection courier{wander?"thug_02_headless":id.variant?"thug_02":"thug",wander?6:id.variant?4:3,
                                  false,10.f/3,coat,"enemies/western",true,wander?4:-1};
                courier.carries=true;
                courier.dye={coat.r,coat.g,coat.b,72};
                return courier;
            }
            if(id==monsterId(34)||id==monsterId(34,1)) {
                Selection hare{id.variant?"rabbit_white":"rabbit_brown",id.variant?22:21,false,
                               2.605f,id.variant?Color{157,191,219,255}:Color{189,132,88,255}};
                hare.scurrying=true;
                return hare;
            }
            if(id==monsterId(29,1)) {
                Selection jumper{"spider_yellow",16,false,2.879f,{236,158,46,255}};
                jumper.scurrying=true;
                return jumper;
            }
            if(id==monsterId(855)) {
                Selection bull{"buffalo",10,false,1.8f/.6f,{181,113,80,255}};
                bull.charger=true;
                bull.dye={165,80,46,76};
                return bull;
            }
            if(id==monsterId(278)||id==monsterId(280)) {
                // Both actors use the very same cropped Frontier rig. The
                // other child takes the cattle mask away on its back.
                Selection coat{"thug_02_headless",6,false,10.f/3,{48,83,78,255},"enemies/western",true,4};
                coat.carries=id.type==278;
                coat.dye={33,83,75,30};
                return coat;
            }
            if(id==monsterId(279)) {
                Selection spider{"spider_green",15,false,3.55f,{118,139,145,255}};
                spider.scurrying=true;
                spider.carries=true;
                return spider;
            }
            if(const auto *p=props_.hostRule(e)) {
                const char *name=p->motion==HostMotion::Float?"floating-hatch":p->motion==HostMotion::Walk?
                    (p->armored?"rolling-hatch":"rolling-pot"):p->slam?"stamp":p->armored?"iron-hatch":"copper-pot";
                Selection hatch{name,-1,false,1,WHITE};
                hatch.propOnly=true;
                return hatch;
            }
            if(const auto *cycle=props_.rangedRule(id)) {
                if(id.type==56) {
                    Selection digger{"meerkat",7,false,1.12f/.39f,{165,101,64,255},"animals",false,-1,true};
                    digger.carries=true;
                    return digger;
                }
                if(id.type==26) {
                    const auto color=id.variant==2?Color{199,123,246,255}:
                                     id.variant==1?Color{255,68,31,255}:Color{219,181,125,255};
                    Selection bird{"eagle",20,true,id.variant==1?4.9655f:5.9966f,color};
                    bird.carries=cycle->stream>0;
                    bird.dye={color.r,color.g,color.b,static_cast<unsigned char>(id.variant?105:25)};
                    return bird;
                }
                Selection cart{cycle->paired?"twin-cart":cycle->walkEvent?"violet-cart":"ore-cart",-1,false,1,WHITE};
                cart.propOnly=true;
                return cart;
            }
            if(const auto *b=props_.bloom(e)) {
                if(!b->walking) {
                    Selection body{b->payload==BoilPayload::Spider?"nest":b->payload==BoilPayload::Ipecac?
                                    "flower-cactus":"barrel-cactus",-1,false,1,WHITE};
                    body.propOnly=true;
                    return body;
                }
                Selection walker{"cockroach",18,false,3.8f,{104,77,65,255}};
                walker.carries=true;
                walker.scurrying=true;
                return walker;
            }
            if(props_.millRule(e)) {
                Selection mill{"stone-wheel",-1,false,1,WHITE};
                mill.propOnly=true;
                return mill;
            }
            if(id.type==41 && id.variant>=0 && id.variant<=4) {
                const bool missing=id.variant==3,fast=id.variant==1;
                const Color color=fast?Color{191,112,52,255}:id.variant==4?Color{61,73,92,255}:
                                  id.variant==2?Color{202,113,84,255}:Color{121,153,179,255};
                Selection guard{missing?"thug_02_headless":fast?"thug":"thug_02",missing?6:fast?3:4,
                                false,10.f/3,color,"enemies/western",true,missing?4:-1};
                guard.carries=true;
                return guard;
            }
            if(id==monsterId(840)) {
                Selection loose{"rock-ore",-1,false,1,WHITE};
                loose.propOnly=true;
                return loose;
            }
            if(id==monsterId(55)||id==monsterId(55,1)||id==monsterId(55,2)||id==monsterId(854)) {
                const Color plumage=id.type==854?Color{163,139,112,255}:id.variant==1?Color{255,68,34,255}:
                                    id.variant==2?Color{189,227,255,255}:Color{134,153,173,255};
                Selection bird{"vulture",19,true,2.7613f,plumage};
                bird.dye=id.type==854?Color{200,145,98,118}:Color{145,160,169,100};
                if(id.variant==1)bird.dye={235,68,31,168};
                if(id.variant==2)bird.dye={185,214,222,85};
                return bird;
            }
            if(id==monsterId(96))return Selection{"honeybee",1,true,3.1462f,{182,218,237,255}};
            if(id==monsterId(14,1))return Selection{"bumblebee",2,true,2.5186f,{255,155,44,255}};
            if(CanyonEnemyProps::husk(e)||id==monsterId(870)) {
                const bool small=id.type==870;
                const auto color=small?Color{33,95,116,255}:id.type==871?Color{34,98,119,255}:
                                 id.variant?Color{132,98,174,255}:Color{110,57,20,255};
                Selection insect{"cockroach",18,false,small?1.8754f/.4f:2.f/.65f,color};
                insect.scurrying=true;
                insect.carries=!small;
                insect.dye={color.r,color.g,color.b,100};
                return insect;
            }
            if(CanyonEnemyProps::spurred(e)) {
                const auto color=id.variant==1?Color{62,42,90,255}:Color{80,55,43,255};
                Selection spider{"spider_red",0,false,2.38f, color};
                spider.carries=true;
                spider.scurrying=true;
                return spider;
            }
            if(id==monsterId(94)||id==monsterId(814)) {
                Selection spider{"spider_green",15,false,3.6f,
                                 id.type==94?Color{181,114,78,255}:Color{135,228,255,255}};
                spider.dye=id.type==94?Color{176,120,78,82}:Color{113,180,188,58};
                spider.scurrying=true;
                return spider;
            }
            if(id.type==818 && (id.variant==0||id.variant==2) && id.subtype>=0 && id.subtype<=3 && e.rockSpider) {
                Selection spider{"spider_red",0,false,3.2f,
                                 id.variant==2?Color{238,111,47,255}:Color{153,117,93,255}};
                spider.propOnly=e.rockSpider->phase==RockSpiderPhase::Rock;
                spider.carries=!spider.propOnly;
                spider.scurrying=true;
                return spider;
            }
            if(id==monsterId(39,22)&&e.returningBody) {
                Selection cart{"cart",-1,false,1,WHITE,"enemies/quarry"};
                cart.propOnly=true;
                return cart;
            }
            if(id.type==39 && id.variant>=0 && id.variant<=3 && id.subtype==0) {
                Selection keeper{"thug_02_headless",6,false,10.f/3,
                    id.variant==2?Color{95,68,36,255}:id.variant==0?Color{88,58,63,255}:Color{61,40,44,255},"enemies/western",true,4};
                keeper.carries=true;
                return keeper;
            }
            if(CanyonEnemyProps::thrower(e)) {
                // Both throwers retain their own windup. A cattle skull
                // replaces the missing head on the two Frontier coats.
                const bool dark=id.type==277;
                Selection body{dark?"thug_02_headless":"thug_headless",dark?6:5,false,10.f/3,
                               dark?Color{70,55,112,255}:Color{39,30,39,255},
                               "enemies/western",true,dark?4:3};
                body.carries=true;
                body.dye=dark?Color{91,58,136,12}:Color{0,0,0,0};
                return body;
            }
            if(id.type==61 && id.variant>=0 && id.variant<=7 && id.subtype==0) {
                // Keep the family's native relative sizes and colour cues.
                static constexpr Color palette[]={{215,52,61,255},{101,176,77,255},{103,181,255,255},
                    {96,69,143,255},{186,100,154,255},{255,202,67,255},{161,53,64,255},{164,112,85,255}};
                Selection fly{"bumblebee",2,true,1.043f/.5f,palette[id.variant]};
                static constexpr unsigned char lift[]={121,104,101,135,94,94,127,99};
                fly.dye=id.variant==3?Color{156,119,189,lift[id.variant]}:Color{226,118,92,lift[id.variant]};
                return fly;
            }
            if(id==monsterId(10,2)) {
                Selection burning{"thug",3,false,10.f/3,{252,117,54,255},"enemies/western",true};
                burning.dye={225,105,46,18};
                return burning;
            }
            if(id.type==10 && id.variant==3 && id.subtype>=0 && id.subtype<=5) {
                // Use both original coats, retaining the five subtype colours
                // and the independent walk cycle of the brood controller.
                static constexpr Color palette[]={{132,148,104,255},{113,117,147,255},
                    {163,137,92,255},{114,142,135,255},{150,100,108,255}};
                const auto color=palette[std::max(1,id.subtype)-1];
                const bool second=id.subtype==2||id.subtype==5;
                Selection brood{second?"thug_02":"thug",second?4:3,false,10.f/3,color,
                                "enemies/western",true};
                static constexpr unsigned char lift[]={114,206,116,124,228};
                brood.dye={color.r,color.g,color.b,lift[std::max(1,id.subtype)-1]};
                return brood;
            }
            if((id==monsterId(11)||id==monsterId(11,1)) && e.visualOrigin==monsterId(10,2)) {
                // The flame goes out on transformation. Keep the same coat
                // and use its complete parent for a cold-load size reference.
                return Selection{"thug_headless",5,false,10.f/3,{212,114,75,255},
                                 "enemies/western",true,3};
            }
            if(id==monsterId(310,1)&&e.leperFlesh) {
                Selection part{"rock-ore",-1,true,1,WHITE,"props/hazard-models"};
                part.propOnly=true;
                return part;
            }
            if(id.type==310&&id.variant==0&&id.subtype>=0&&id.subtype<=3) {
                // Use the full version of the same rig as this family's
                // headless outcome. The load comes off in the native phases.
                Selection bearer{"thug",3,false,10.f/3,{169,149,186,255},"enemies/western",true};
                bearer.carries=true;
                bearer.dye={183,142,163,135};
                return bearer;
            }
            if(id.type==23&&id.subtype==0&&id.variant>=1&&id.variant<=3) {
                const Color color=id.variant==1?Color{92,221,255,255}:
                                  id.variant==2?Color{139,114,169,255}:Color{255,201,127,255};
                Selection buffalo{"buffalo",10,false,(id.variant==3?1.722f:1.8f)/.6f,color};
                buffalo.dye=id.variant==1?Color{97,193,215,72}:
                            id.variant==2?Color{160,127,194,125}:Color{210,169,116,59};
                buffalo.charger=true;
                buffalo.carries=id.variant==3;
                return buffalo;
            }
            if(id==monsterId(25,1)) {
                Selection flyer{"bumblebee",2,true,1.042f/.55f,{255,85,81,255}};
                flyer.dye={255,111,85,108};
                return flyer;
            }
            if(id==monsterId(25)||id==monsterId(25,2)||id==monsterId(819)||id==monsterId(819,1)) {
                // Only the two explosive bounce variants carry a powder
                // crate. The red fly fires a volley instead. The smaller
                // following variant carries a separate bundle.
                Selection fly=id.type==819?Selection{"bumblebee",2,true,.985f/.45f,WHITE}:
                    Selection{"honeybee",1,true,1.05f/.55f,
                              id.variant==2?Color{102,219,251,255}:Color{207,187,209,255}};
                fly.carries=true;
                fly.dye=id.type==819?Color{226,162,94,49}:
                        id.variant==2?Color{75,188,234,59}:Color{210,174,136,52};
                return fly;
            }
            // Preserve a 1:2 scale between the small pursuer and adult
            // independent of which form populates the shared cache first.
            if(e.monster==monsterId(21)||e.monster==monsterId(853)) {
                Selection rat{"rat",17,false,2.8065f/.6f,WHITE};
                rat.scurrying=true;
                return rat;
            }
            constexpr Color shells[]={{140,156,198,255},{255,196,79,255},{178,132,108,255},{255,142,60,255}};
            const auto i=e.monster.variant;
            if(e.monster==monsterId(217,i)&&i>=0&&i<int(std::size(shells))) {
                Selection bug{"cockroach",18,false,1.8754f/.4f,shells[i]};
                bug.scurrying=true;
                return bug;
            }
        }
        if(CanyonEnemyProps::standalone(e)) {
            Selection choice{"quarry",-1,false,1,WHITE};
            choice.propOnly=true;
            return choice;
        }
        auto actor=[](const char *name,int slot,Color tint,const char *folder="enemies/western") {
            Selection choice{name,slot,false,1,tint,folder,true};
            choice.quarryActor=true;
            return choice;
        };
        if(e.monster==monsterId(68)||e.monster==monsterId(68,1)) {
            const Color tint=e.bossForm==BossForm::Green?Color{134,255,140,255}:
                e.bossForm==BossForm::Cyan?Color{128,228,255,255}:
                e.bossForm==BossForm::Yellow?Color{255,222,90,255}:
                e.monster.variant==1?Color{225,96,98,255}:Color{145,139,171,255};
            return actor("miner",11,tint);
        }
        if(e.monster==monsterId(69)||e.monster==monsterId(69,1))
            return e.bossHalf?actor("thug_02",13,{150,208,255,255}):actor("frontier_bandit",12,WHITE);
        if(e.monster==monsterId(906)||e.monster==monsterId(906,1)) {
            const Color tint=e.monster.variant==1?Color{235,182,117,255}:
                !e.phase&&e.bossAttack==4?Color{168,206,105,255}:Color{129,126,164,255};
            return actor("miner_01",14,tint,"npcs/coin-beggar");
        }
        return selection(e);
    }
    void unload() { props_.unload();poseCache_.clear();cacheUsed_=0;installedPose_.fill(NoPose);sentry_.unload(); for (auto &asset : assets_) { asset.model.unload(); asset.span = 1; asset.centerY = asset.groundY = 0; } }
    bool preparePassengerCarts() {return canyon_&&props_.prepareCart();}
    void drawPassengerCart(const RailCartRuntime &cart,Shader shader,Texture2D shadow) const {
        props_.passengerCart(cart,props_.draw(shader,shadow,WHITE,false));
    }
    bool prepare(const Enemy &e) {
        const auto choice = appearance(e);
        if (!choice) return false;
        if(choice->propOnly||choice->attached()) {
            if(!props_.prepare(e))return false;
            if(choice->propOnly)return true;
        }
        if (choice->sentry) return sentry_.prepare();
        if (choice->referenceSlot >= 0) {
            Enemy parent;
            parent.kind = EnemyKind::Monster;
            parent.monster = monsterId(10, choice->referenceSlot == 3 ? 1 : 0);
            if (!prepare(parent)) return false;
        }
        auto &asset = assets_[size_t(choice->slot)];
        if (!asset.model.attempted()) {
#ifdef __EMSCRIPTEN__
            const auto directory = std::filesystem::path("/assets") / choice->directory;
#else
            auto directory = sourceAssetDirectory() / choice->directory;
            if (!std::filesystem::is_directory(directory))
                directory = std::filesystem::path(GetApplicationDirectory()) / "assets" / choice->directory;
#endif
            if (asset.model.load(directory / (std::string(choice->asset) + ".glb"))) {
                asset.model.pose(0, choice->flying ? 1.f : 0.f);
                if(choice->slot==19||choice->slot==20)asset.model.poseBlend("Fly",0,"Fly",0,0);
                if(choice->charger)asset.model.poseBlend("Idle",.25f,"Idle",.25f,0);
                if (choice->burrower)
                    asset.model.poseBlend("IdleStanding",.35f,"IdleStanding",.35f,0);
                if (choice->swarmBoss)
                    asset.model.poseBlend("Fly",.25f,"Fly",.25f,0);
                if (choice->hoppingBoss)
                    asset.model.poseBlend("Idle",.25f,"Idle",.25f,0);
                const auto box = asset.model.bounds({}, {0, 0, 1}, 1);
                asset.span = choice->humanoid || choice->burrower ? std::max(box.max.y-box.min.y, .001f)
                    : std::max({box.max.x-box.min.x, box.max.z-box.min.z, .001f});
                asset.centerY = (box.min.y+box.max.y)*.5f;
                asset.groundY = box.min.y;
                asset.halfHeight=(box.max.y-box.min.y)*.5f;
                if(choice->slot==19||choice->slot==20) {
                    // Both wings point up on the first frame. Determine the
                    // clearance once over the full downstroke, without adding
                    // any pose-dependent jumps to the flight path.
                    float low=box.min.y,high=box.max.y;
                    for(int i=1;i<(choice->slot==20?128:64);++i) {
                        const char *clip=i<64?"Fly":"FlyingAttack";
                        asset.model.poseBlend(clip,(i%64)/64.f,clip,0,0);
                        const auto poseBox=asset.model.bounds({},{0,0,1},1);
                        low=std::min(low,poseBox.min.y);
                        high=std::max(high,poseBox.max.y);
                    }
                    asset.centerY=(low+high)*.5f;
                    asset.halfHeight=(high-low)*.5f;
                }
                if (choice->referenceSlot >= 0) {
                    const auto &parent=assets_[size_t(choice->referenceSlot)];
                    asset.span=parent.span;
                    asset.canyon=parent.canyon;
                } else asset.canyon=measureCanyonFit(asset,e,*choice);
            }
        }
        return asset.model.loaded();
    }
    bool ready(const Enemy &e) const {
        const auto choice = appearance(e);
        if(choice && choice->propOnly)return props_.ready(e);
        if(choice && choice->attached() && !props_.ready(e))return false;
        return choice && (choice->sentry ? sentry_.ready() : assets_[size_t(choice->slot)].model.loaded());
    }
    // A ground shadow belongs to the actor's support, never to a held
    // prop, a vehicle or the animated foot that happens to be lower.
    std::optional<Vector3> contactFeet(const Enemy &e) const {
        if(!canyon_ || !visible(e))return {};
        const auto choice=appearance(e);
        if(!choice || choice->propOnly || choice->sentry || props_.riding(e))return {};
        Vector3 p=e.position;
        p.y=choice->quarryActor ? props_.floorY(e) : p.y-.85f;
        return p;
    }
    bool playsBoarVolley(const Enemy &e) const {
        if(!canyon_ || !e.monstro || e.monstro->action!=MonstroAction::Spit)return false;
        const auto choice=appearance(e);
        if(!choice || !choice->hoppingBoss)return false;
        const auto &model=assets_[size_t(choice->slot)].model;
        return model.loaded() && model.clipDuration("Idle")>0 && model.clipDuration("Attack")>0;
    }
    std::optional<Box> conservativeBounds(const Enemy &e) const {
        const auto choice=appearance(e);
        if(!choice||choice->sentry||!ready(e))return {};
        if(choice->propOnly)return props_.bounds(e);
        const auto &asset=assets_[size_t(choice->slot)];
        const float radius=fitRadius(e,choice->carries);
        const float shrink=e.statuses?e.statuses->visualScale:1;
        const auto fit=canyon_?asset.canyon:Fit{};
        const float scale=choice->span*radius*e.championVisual*shrink/asset.span*fit.scale;
        const bool locomotion=!(choice->charger||choice->hoppingBoss||choice->swarmBoss||choice->burrower||
                                e.willo||e.longLegs||choice->scurrying||choice->slot==19||choice->slot==20||e.monster==monsterId(14,1));
        auto bound=asset.model.animationBounds({},props_.facing(e),scale,locomotion);
        if(!bound||scale<0||shrink<0)return {};
        auto b=*bound;auto at=add(e.position,{0,-.85f,0});
        if(choice->quarryActor) {
            // Animated palms can carry a lantern or a bundle outside the
            // character skin. Include the vehicle and its full travel height.
            at.y=props_.floorY(e);
            const float pad=std::max(2.f,2*radius);
            b.min=sub(b.min,{pad,pad,pad});b.max=add(b.max,{pad,pad,pad});
        }
        if(choice->scurrying) {
            // The pose is grounded in Y only. A tail must not shift the torso
            // away from the contact point when the creature changes direction.
            b.max.y-=b.min.y;
            b.min.y=0;
            at.y+=e.lift*shrink;
        } else if(choice->hoppingBoss) {
            // Actual placement recentres each posed box and grounds its bottom.
            const auto span=sub(b.max,b.min);
            b={{-span.x*.5f,0,-span.z*.5f},{span.x*.5f,span.y,span.z*.5f}};
            at.y+=(e.lift+.025f)*shrink;
        } else if(choice->swarmBoss) {
            // Both the geometry and the anchoring Root_M joint lie in b.
            const auto span=sub(b.max,b.min);b={mul(span,-1),span};
            at.y+=(radius*e.championVisual*1.6f+e.lift)*shrink;
        } else {
            if(choice->flying)at.y+=flightOffset(asset,e,scale,shrink);
            else at.y+=(e.lift+fit.offset*radius*e.championVisual)*shrink;
            if(choice->charger)at.y+=.025f*(radius/.6f)*e.championVisual*shrink-asset.groundY*scale;
            if(e.adultLeech)b.min.y-=burial(asset,e,scale,shrink);
            if(choice->burrower&&e.roundWorm)b.min.y-=(1-e.roundWorm->visibility())*std::max(0.f,b.max.y);
            if(e.lump)b.min.y=std::min(0.f,b.min.y);
        }
        b.min=add(b.min,at);b.max=add(b.max,at);
        if(choice->humanoid && CanyonFooting::at(crossing_,e.position,ford_))b.max.y+=CanyonFooting::MaxLift;
        else b.max.y+=boardLift(e,*choice);
        if(e.headless||e.monster==monsterId(10,2)) {
            const float pad=2*radius*e.championVisual*shrink+.1f*scale;
            b.min=sub(b.min,{pad,pad,pad});b.max=add(b.max,{pad,pad,pad});
        }
        // Keep attached cargo inside the culling envelope. Include the
        // physical rear marker separately from the forward-shifted skin.
        if(choice->carries) {
            if(choice->charger) {
                const auto shift=flankShift(e);
                b.min=add(b.min,shift);
                b.max=add(b.max,shift);
                props_.tail(e,props_.include(b));
            } else {
                const float pad=2.f*radius*e.championVisual*shrink;
                b.min=sub(b.min,{pad,pad,pad});
                b.max=add(b.max,{pad,pad,pad});
                if(e.linkedHead)props_.tether(e,props_.include(b));
            }
        }
        // Grounding/recentring and draw matrices round in a different order.
        const float epsilon=.01f+1e-5f*std::max(length(b.min),length(b.max));
        b.min=sub(b.min,{epsilon,epsilon,epsilon});b.max=add(b.max,{epsilon,epsilon,epsilon});
        return b;
    }
    bool draw(const Enemy &e, Shader shader = {}, Texture2D shadow = {}) {
        if (!prepare(e)) return false;
        if (!visible(e)) return true;
        const auto choice = *appearance(e);
        // Per-draw copies in SkinnedModel keep hit flashes/champions from leaking
        // between actors that share a mesh, or into Fort Mercy residents.
        // The pale fur nearly matches the luminance of the wagon trail.
        // The canyon retains the pack texture with darker chestnut shading.
        Color tint=canyon_ && choice.burrower && e.roundWorm ? Color{126,116,146,255} : choice.tint;
        if (e.champion >= 0) tint = e.champion == 25
            ? ColorFromHSV(std::fmod(e.age*90, 360.f), .6f, .85f) : e.championTint;
        if (e.affectedBy(EnemyStatus::Fear)) tint = ColorLerp(tint, {147,176,188,255}, .4f);
        if (e.affectedBy(EnemyStatus::Confusion)) tint = ColorLerp(tint, {186,142,201,255}, .35f);
        if (e.affectedBy(EnemyStatus::Charm)) tint = ColorLerp(tint, {232,118,161,255}, .6f);
        if (e.affectedBy(EnemyStatus::Slow)) tint = ColorLerp(tint, {177,154,93,255}, .55f);
        if (e.affectedBy(EnemyStatus::Poison)) tint = ColorLerp(tint, {118,177,76,255}, .6f);
        if (e.affectedBy(EnemyStatus::Burn)) tint = ColorLerp(tint, {218,103,48,255}, .55f);
        const bool midas = e.statuses && e.statuses->midas > 0;
        if (midas) tint = {225,175,61,255};
        if (e.affectedBy(EnemyStatus::Freeze)) tint = ColorLerp(tint, {133,204,235,255}, .65f);
        const bool orbitWarning=e.willo && e.willo->warning && (e.willo->attackFrame/2)%2==0;
        if(orbitWarning)tint={255,240,136,255};
        if (e.flash > 0) tint = {245,233,206,255};
        tint = ColorAlpha(tint, e.championVisibility());
        rlDrawRenderBatchActive();
        const bool plain=e.champion<0&&e.flash<=0&&!midas&&
                         tint.r==choice.tint.r&&tint.g==choice.tint.g&&tint.b==choice.tint.b;
        const bool casting=canyon_&&e.state==EnemyState::Windup&&props_.cast(e).charge()>0;
        const float amount=canyon_&&plain&&!casting?lightAdjustment(e):0;
        const int adjustment=amount&&shader.id?GetShaderLocation(shader,"canyonLightAdjustment"):-1;
        if(adjustment>=0)SetShaderValue(shader,adjustment,&amount,SHADER_UNIFORM_FLOAT);
        auto restore=[&] {
            if(adjustment>=0) {
                constexpr float clear=0;
                SetShaderValue(shader,adjustment,&clear,SHADER_UNIFORM_FLOAT);
            }
        };
        if(choice.propOnly) {
            const bool hatch=props_.hostRule(e)!=nullptr;
            const bool signal=hatch||CanyonEnemyProps::trailProp(e.monster);
            props_.visit(e,props_.draw(shader,shadow,tint,e.flash>0||midas,false,
                                       (props_.millRule(e)||hatch)?adjustment:-1,signal&&!midas));
            restore();
            return true;
        }
        if (choice.sentry) {sentry_.draw(e,shader,shadow,tint,e.flash>0||midas);return true;}
        auto &asset = assets_[size_t(choice.slot)];
        poseActor(asset,e,choice);
        const auto [position,scale]=placement(asset,e,choice);
        std::optional<float> clip;
        if(choice.burrower||e.adultLeech)clip=e.position.y-.85f+boardLift(e,choice);
        if(choice.attached()) {
            const bool cue=casting&&(e.maw||e.lump)&&!midas;
            const auto render=props_.draw(shader,shadow,tint,e.flash>0||midas,choice.carries,-1,cue);
            if(props_.riding(e)) {
                props_.visit(e,render);
                clip=props_.floorY(e)+.93f;
            }
            props_.attachments(e,asset.model,position,scale,render);
        }
        // Multiplication alone cannot lift a nearly black hide. Mix the
        // variant pigment into the albedo before the normal canyon lighting.
        // Leave hit flashes, champion colours and status effects untouched.
        // The pursuer in frontier.js has a pale head above a dark coat.
        // Carry its bone pigment on the felt of the existing Synty hat.
        const bool felt=canyon_ && (e.monster==monsterId(10) || e.monster==monsterId(10,1)) &&
                        !e.returningBody && !casting;
        const auto dye=felt?Color{246,216,161,214}:choice.dye;
        const int location=dye.a&&shader.id&&plain?GetShaderLocation(shader,felt?"canyonHatDye":"canyonDye"):-1;
        if(location>=0) {
            const Vector4 palette=ColorNormalize(dye);
            SetShaderValue(shader,location,&palette,SHADER_UNIFORM_VEC4);
        }
        asset.model.draw(position,props_.facing(e),scale,shader,shadow,0,tint,e.flash>0||midas||orbitWarning,clip);
        restore();
        if(location>=0) {
            const Vector4 clear{};
            SetShaderValue(shader,location,&clear,SHADER_UNIFORM_VEC4);
        }
        return true;
    }
    std::optional<Box> bounds(const Enemy &e) {
        if (!prepare(e) || !visible(e)) return {};
        const auto choice = *appearance(e);
        if(choice.propOnly)return props_.bounds(e);
        if(choice.sentry)return sentry_.bounds(e);
        auto &asset = assets_[size_t(choice.slot)];
        poseActor(asset, e, choice);
        const auto [position, scale] = placement(asset, e, choice);
        auto box = asset.model.bounds(position, props_.facing(e), scale);
        if(choice.attached()) {
            if(props_.riding(e)) {
                box.min.y=std::max(box.min.y,props_.floorY(e)+.93f);
                props_.visit(e,props_.include(box));
            }
            props_.attachments(e,asset.model,position,scale,props_.include(box));
        }
        if (choice.burrower||e.adultLeech) {
            box.min.y = std::max(box.min.y,e.position.y-.85f+boardLift(e,choice));
            if (box.max.y <= box.min.y) return {};
        }
        return box;
    }
    std::optional<Vector3> flameAnchor(const Enemy &e) {
        if(!canyon_||!visible(e))return {};
        if(CanyonEnemyProps::isFreight(e)&&ready(e))return props_.freightFlame(e);
        if(e.monster==monsterId(54)&&ready(e)) {
            const auto choice=*appearance(e);
            auto &asset=assets_[size_t(choice.slot)];
            poseActor(asset,e,choice);
            const auto [position,scale]=placement(asset,e,choice);
            return asset.model.jointPosition("actor:skin_Chest_M",{},position,e.facing,scale);
        }
        if(e.monster!=monsterId(10,2)||!ready(e))return {};
        const auto choice=*appearance(e);
        auto &asset=assets_[size_t(choice.slot)];
        poseActor(asset,e,choice);
        const auto [position,scale]=placement(asset,e,choice);
        return asset.model.jointPosition("Neck",{},position,e.facing,scale);
    }
    void drawEffects(const Enemy &e) {
        if(visible(e)&&e.monster==monsterId(12)&&ready(e)){sentry_.effects(e);return;}
        if (!visible(e) || !e.headless || e.monster!=monsterId(11) || !ready(e)) return;
        const auto choice = *appearance(e);
        auto &asset = assets_[size_t(choice.slot)];
        poseActor(asset, e, choice);
        const auto [position, scale] = placement(asset, e, choice);
        const auto neck = asset.model.jointPosition("Neck", {0,.04f,0}, position, e.facing, scale);
        if (!neck) return;
        const float radius = (e.statuses && e.statuses->unshrunkRadius > 0 ? e.statuses->unshrunkRadius : e.radius)
            * e.championVisual * (e.statuses ? e.statuses->visualScale : 1.f);
        // Retain Gusher's existing ten-frame continuous cue, attached to the
        // animated collar. It does not signal or produce a gameplay projectile.
        for (int n = 0; n < 3; ++n) {
            const float t = std::fmod(float(e.headless->animationTicks % 10)/10 + float(n)/3, 1.f);
            DrawSphereEx(add(*neck, {0,t*radius*1.5f,0}), radius*.17f*(1-t*.5f), 7, 10,
                         ColorAlpha({153,42,49,255}, e.championVisibility()));
        }
    }
  private:
    friend struct CanyonActorChecks;
    // Compare each material family with its role on the dressed crossing.
    // Keep attack flashes, champion colours and status effects independent.
    static float lightAdjustment(const Enemy &e) {
        const auto id=e.monster;
        if(const auto *o=canyonCast::outfit(id))return o->light;
        // The undyed hides share meshes with several tinted variants.
        // Only these three had a consistent bias across the crossing.
        if(id==monsterId(23))return .52f; // buffalo
        if(id==monsterId(18))return .20f; // honeybee
        if(id==monsterId(14))return -.145f; // bumblebee
        if(id.type==60)return -.704f;
        if(id.type==300)return -.426f;
        if(id.type==40)return id.variant?1.02f:.87f;
        if(id.type==57)return id.variant==2?-.80f:-.89f;
        if(id.type==16)return .22f;
        if(id.type==22)return id.variant?-.16f:-.30f;
        if(id.type==53)return id.variant?2.045f:1.846f;
        if(id.type==54)return .065f;
        if(id.type==25&&id.variant==3)return id.subtype?-.20f:.48f;
        if(id.type==25&&id.variant==4)return -.355f;
        if(id.type==25&&id.variant==5)return .045f;
        if(id.type==38)return id.variant==1?-.898f:id.variant==3?-.768f:-.761f;
        if(id.type==87)return id.variant?-.22f:-.405f;
        if(id.type==238)return -.38f;
        if(id.type==34)return id.variant?-.45f:1.75f;
        if(id==monsterId(29,1))return .68f;
        if(id.type==855)return 1.35f;
        if(id.type==278||id.type==280)return id.type==278?1.34f:3.08f;
        if(id.type==279)return -.14f;
        if(id.type==27)return id.variant==3?-.675f:id.variant==1?-.76f:-.867f;
        if(id.type==204||id.type==247)return id.type==204?-.931f:-.813f;
        if(id.type==859)return -.868f;
        if(id.type==26)return id.variant==1?-.054f:id.variant==2?-.765f:-.753f;
        if(id.type==56)return -.313f;
        if(id.type==31)return id.variant?-.68f:-.835f;
        if(id.type==243)return -.871f;
        if(id.type==41) {
            static constexpr float plates[]{.36f,.4f,.32f,.015f,.8f};
            return plates[id.variant];
        }
        if(CanyonEnemyProps::growthFamily(id)) {
            // The unfired charge stays bright if the projectile queue is full.
            if(e.state==EnemyState::Windup&&e.sack&&e.sack->frame>=0&&!e.sack->shake&&!e.sack->fired)return 0;
            static constexpr float light[]{-.885f,-.847f,-.77f,-.926f,-.907f,-.86f};
            return light[(id.type==88?3:0)+id.variant];
        }
        if(id.type==42)return id.variant==1?-.91f:id.variant==2?-.81f:-.925f;
        if(id.type==201)return -.79f;
        if(id.type==202)return id.variant==0?-.86f:-.96f;
        if(id.type==203)return -.8f;
        if(id.type==235||id.type==236)return -.9f;
        if(id.type==804)return -.82f;
        if(id.type==840)return -.47f;
        if(id.type==854)return 1.65f;
        if(id.type==55)return id.variant==1?1.69f:id.variant==2?.29f:1.09f;
        if(id.type==96)return .46f;
        if(id==monsterId(14,1))return -.49f;
        if(e.returningBody)return -.61f;
        if(CanyonEnemyProps::spurred(e)) {
            if(e.state==EnemyState::Windup)return 0;
            static constexpr float shell[]{-.79f,-.75f,-.84f,-.84f};
            return id.type==872?-.77f:shell[id.variant];
        }
        if(id==monsterId(808))return -.72f;
        if(id.type==206||id.type==207)return .33f;
        if(id.type==21||id.type==853)return .14f;
        if(id.type==25||id.type==819||id.type==310||(id.type==23&&id.variant>0))return .12f;
        if(id.type==217||id.type==61||(id.type==10&&(id.variant==2||id.variant==3)))return .08f;
        return 0;
    }
    CanyonEnemyProps props_;
    const CanyonCrossing *crossing_=nullptr;
    const CanyonFord *ford_=nullptr;
    bool canyon_=false;
    struct Fit { float scale=1,offset=0; };
    struct Asset {
        SkinnedModel model;
        float span=1, centerY=0, groundY=0, halfHeight=0;
        Fit canyon;
        // Part of the installed pose. Measuring the bent boots again would
        // lower the hips and push the supporting foot back into the step.
        float treadLift=0;
    };
    // main.js populate and frontier.js pose, ffc1a9f. Standing characters
    // use the actual posed height and sole clearance at spawn. Keep a single
    // transform through the entire animation, including cropped variants.
    Fit measureCanyonFit(Asset &asset,const Enemy &e,const Selection &choice) {
        if(choice.humanoid || choice.burrower) {
            Enemy idle;
            idle.id=31; // Zero mesh phase
            // The carrier shares the standing thug rig. Always fit that
            // rig from its ordinary reference, even if a carrier loads first.
            idle.monster=choice.slot==3?monsterId(10,1):choice.slot==4?monsterId(10):e.monster;
            if(choice.humanoid)idle.gaper.emplace();
            else {
                auto &worm=idle.roundWorm.emplace();
                worm.phase=RoundWormPhase::DigOut;
                worm.frame=17;
            }
            pose(asset,idle,choice);
            const auto body=asset.model.bounds({}, {0,0,1},1);
            // The Dust Devils boss at the reference pose is 4.22329 units
            // tall. Preserve each Roughshod variant's scale and joint ratios.
            const float height=choice.quarryActor?(e.monster.type==906?2.31468335f:4.22329f):
                choice.humanoid?2.01292566f:2.31468335f;
            const float radius=choice.quarryActor?(e.monster.type==906?.85f:e.monster.type==68?1.25f:1.05f):
                choice.humanoid?.6f:.39f;
            const float scale=height/std::max(.001f,body.max.y-body.min.y);
            const float sole=choice.quarryActor&&e.monster.type!=906?.000507026f:.000286425f;
            return {scale*asset.span/(choice.span*radius),(sole-body.min.y*scale)/radius};
        }
        // Dust Devils has no quadruped or flying equivalent. Match the area
        // of the unoccluded silhouette across eight yaws at the source lens.
        // sqrt(source pixels / native pixels), scripts/canyon-actor-metrics.py.
        // Variants of the same creature keep their native relative sizes.
        if(choice.swarmBoss)return {.859101f};
        if(choice.hoppingBoss)return {1.146799f};
        if(choice.charger)return {1.037316f};
        if(choice.slot==0||choice.slot==15||choice.slot==16)return {1.601126f};
        if(choice.slot==19||choice.slot==20)return {};
        if(choice.flying)return {choice.slot==1?1.423680f:1.462580f};
        return {};
    }
    static constexpr size_t AssetCount=23;
    std::array<int,5> strideFrames_{16,16,16,16,16};
    int pairFire_=14,pairEnd_=35;
    std::array<Asset,AssetCount> assets_;
    MountedGunModel sentry_;
    struct CachedPose {
        const Enemy *actor=nullptr;
        EntityId id=0;
        int slot=-1;
        float treadLift=0;
        SkinnedModel::PoseSnapshot pose;
    };
    static constexpr size_t NoPose=size_t(-1);
    std::vector<CachedPose> poseCache_;
    std::array<size_t,AssetCount> installedPose_{};
    size_t cacheUsed_=0;
    bool cacheEnabled_=true,frameActive_=false;
    PoseCacheStats cacheStats_;
    void startPoseFrame() {
        if(frameActive_)throw std::logic_error("Nested enemy pose frame");
        frameActive_=true;cacheUsed_=0;cacheStats_={};installedPose_.fill(NoPose);
    }
    void finishPoseFrame() {
        frameActive_=false;poseCache_.resize(cacheUsed_);installedPose_.fill(NoPose);
        cacheStats_.entries=cacheUsed_;
        crossing_=nullptr; // Borrowed from the arena for this drawWorld only.
        ford_=nullptr;
    }
    void poseActor(Asset &asset,const Enemy &e,const Selection &choice) {
        ++cacheStats_.requests;
        const auto slot=size_t(choice.slot);
        if(frameActive_&&cacheEnabled_)for(size_t i=0;i<cacheUsed_;++i) {
            const auto &entry=poseCache_[i];
            if(entry.actor!=&e||entry.id!=e.id||entry.slot!=choice.slot)continue;
            if(installedPose_[slot]==i||asset.model.restorePose(entry.pose)) {
                asset.treadLift=entry.treadLift;
                installedPose_[slot]=i;++cacheStats_.hits;return;
            }
            break;
        }
        installedPose_[slot]=NoPose;pose(asset,e,choice);++cacheStats_.deformations;
        asset.treadLift=0;
        if(choice.humanoid && !choice.quarryActor && crossing_) {
            const auto stair=CanyonFooting::at(crossing_,e.position,ford_);
            if(stair.fitsLegs()) {
                // Start with the unmodified pose and stance. Pose once before
                // caching so the shadow, attachments and colour use the same feet.
                auto [at,scale]=placement(asset,e,choice);
                auto &skin=asset.model.asset_;
                at.y+=skin.floor*scale;
                const auto facing=props_.facing(e);
                auto transform=MatrixMultiply(skin.model.transform,MatrixMultiply(MatrixMultiply(
                    MatrixScale(scale,scale,scale),MatrixRotateY(std::atan2(facing.x,facing.z))),
                    MatrixTranslate(at.x,at.y,at.z)));
                const float rise=stair.lift(skin.model,at,transform,false);
                transform.m13+=rise;
                const float extra=canyonRig::plantFeet(skin.model,skin.world,stair,transform,
                    [](Model &model,const auto &bones){SkinnedModel::applyPose(model,bones.data());});
                asset.treadLift=std::min(CanyonFooting::MaxLift,rise+extra);
            }
        }
        if(!frameActive_||!cacheEnabled_)return;
        const auto bytes=asset.model.poseByteSize();
        if(cacheUsed_>=MaxCachedActors||bytes>MaxCachedPoseBytes-cacheStats_.bytes)return;
        if(cacheUsed_==poseCache_.size())poseCache_.emplace_back();
        auto &entry=poseCache_[cacheUsed_];
        if(!asset.model.capturePose(entry.pose))return;
        entry.actor=&e;entry.id=e.id;entry.slot=choice.slot;entry.treadLift=asset.treadLift;
        installedPose_[slot]=cacheUsed_++;cacheStats_.bytes+=bytes;
    }
    static bool visible(const Enemy &e) {
        return e.alive && e.state != EnemyState::Buried && (e.baby?e.baby->visibility>0:e.state!=EnemyState::Teleporting)
            && (!e.lump||e.lump->visibility>0)
            && (!e.adultLeech||e.adultLeech->visibility>0)
            && (!e.roundWorm || e.roundWorm->phase != RoundWormPhase::Hidden);
    }
    void pose(Asset &asset, const Enemy &e, const Selection &choice) {
        // Actor time already holds during pause/inactive rooms and Freeze, and
        // accounts for Slow. Rendering never advances AI or fires an attack.
        const double phase = e.animationTime() + double(e.id % 31)*.071;
        if(choice.slot==20||e.lump||(choice.burrower&&!e.roundWorm)) {
            const bool bird=choice.slot==20;
            const auto shot=props_.cast(e);
            const auto *idle=bird?"Fly":"IdleStanding";
            // The meerkat shares the standing fit at frame 17 of DigOut.
            const float idleTime=float(std::fmod((bird?0:5.f/18.f)+phase/std::max(asset.model.clipDuration(idle),.001f),1.));
            if(e.baby&&(e.baby->phase==BabyPhase::DashStart||e.baby->phase==BabyPhase::Dashing))
                asset.model.poseBlend(idle,idleTime,"FlyingAttack",e.baby->phase==BabyPhase::DashStart?.12f:.4f,1);
            else if(!shot.active)asset.model.poseBlend(idle,idleTime,idle,0,0);
            else {
                // Reach the eagle's downstroke or the meerkat's lunge on
                // release. Both clips have their own start and landing poses.
                const float event=bird?.4f:.54f;
                const float t=event*shot.windup+(1-event)*shot.recovery;
                const float blend=std::min(shot.windup*1.6f,std::min(1.f,(1-shot.recovery)*2));
                asset.model.poseBlend(idle,idleTime,bird?"FlyingAttack":"Attack",t,blend);
            }
            return;
        }
        if(choice.slot==19) {
            // The default animal locomotion selects Walk before Fly.
            const float t=float(std::fmod(phase/std::max(asset.model.clipDuration("Fly"),.001f),1.));
            asset.model.poseBlend("Fly",t,"Fly",t,0);
            return;
        }
        if(e.monster==monsterId(14,1)&&e.buzz&&e.buzz->attackFrame>=0) {
            const float t=float(e.buzz->attackFrame);
            const float attack=t<=pairFire_?.45f*t/pairFire_:.45f+.55f*(t-pairFire_)/(pairEnd_-pairFire_);
            const float cycle=float(std::fmod(phase/std::max(asset.model.clipDuration("Fly"),.001f),1.));
            asset.model.poseBlend("Fly",cycle,"Attack",attack,std::clamp(std::min(t,pairEnd_-t)/5,0.f,1.f),"Root_M");
            return;
        }
        // Sample the controller clock. If a shot waits for capacity the
        // authored attack stays on the same frame until that event fires.
        if((e.willo&&e.willo->attackFrame>=0)||(e.longLegs&&e.longLegs->frame>=0)) {
            const float event=e.willo?24.f:e.monster.type==206?26.f:22.f;
            const float end=e.willo?36.f:45.f;
            const float t=float(e.willo?e.willo->attackFrame:e.longLegs->frame);
            const float poseTime=t<=event?.45f*t/event:.45f+.55f*(t-event)/(end-event);
            const float blend=std::clamp(std::min(t,end-t)/5.f,0.f,1.f);
            const char *rest=e.willo?"Fly":"Idle";
            const float cycle=float(std::fmod(phase/std::max(asset.model.clipDuration(rest),.001f),1.));
            asset.model.poseBlend(rest,cycle,"Attack",poseTime,blend,e.willo?"Root_M":nullptr);
            return;
        }
        if(choice.scurrying) {
            const auto time=[&](const char *name) {
                return float(std::fmod(phase/std::max(asset.model.clipDuration(name),.001f),1.));
            };
            // The controller already applies the entire jump to position.y,
            // including the long, high leap. Sample just the animal's pose.
            if(e.targetHop&&e.targetHop->airborne&&(choice.slot==21||choice.slot==22||e.monster.type==29)) {
                const float arc=std::clamp(e.targetHop->arc,0.f,1.f);
                const char *clip=(choice.slot==21||choice.slot==22)?"RabbitJumpUp":"Attack";
                asset.model.poseBlend("Idle",time("Idle"),clip,arc,std::min(1.f,6*std::min(arc,1-arc)));
                return;
            }
            if(CanyonEnemyProps::husk(e) && e.slide && e.slide->phase==1) {
                // Follow the committed slide frame, including a second dash.
                const float f=CanyonEnemyProps::windup(e);
                asset.model.poseBlend("Idle",time("Idle"),"Attack",f*.55f,std::min(1.f,f*4));
                return;
            }
            if(CanyonEnemyProps::spurred(e)&&e.state==EnemyState::Windup) {
                asset.model.poseBlend("Idle",time("Idle"),"Attack",.45f,.85f);
                return;
            }
            const float stride=e.animationSpeed()*.5f;
            if(choice.slot==0||choice.slot==15||choice.slot==16) {
                asset.model.poseBlend("Idle",time("Idle"),"Walk",time("Walk"),std::min(1.f,stride));
                return;
            }
            if(stride<=1)asset.model.poseBlend("Idle",time("Idle"),"Walk",time("Walk"),stride);
            else asset.model.poseBlend("Walk",time("Walk"),"Run",time("Run"),std::min(1.f,stride-1));
            return;
        }
        if(choice.charger) {
            const char *clip=e.state==EnemyState::Charging?"Run":"Walk";
            const float idle=float(std::fmod(phase/std::max(asset.model.clipDuration("Idle"),.001f),1.));
            const float move=float(std::fmod(phase/std::max(asset.model.clipDuration(clip),.001f),1.));
            asset.model.poseBlend("Idle",idle,clip,move,std::clamp(e.animationSpeed()*2,0.f,1.f));
            return;
        }
        if (choice.hoppingBoss) {
            const auto &r = *e.monstro;
            const float frame = float(r.frame);
            const auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
            // The pack has no jump/spit clips. Reuse its attack for the volley
            // cue and a running stride for the tucked leap/landing posture.
            // Only existing controller frames and e.lift move this presentation.
            if (r.action == MonstroAction::Spit) {
                const float attack = frame <= 21 ? frame/21*.45f : .45f+(frame-21)/21*.55f;
                const float blend = smooth(frame/6)*smooth((54-frame)/12);
                asset.model.poseBlend("Idle",.25f,"Attack",attack,blend);
            } else if (r.action == MonstroAction::Walk) {
                const float stride = .25f+.5f*std::clamp((frame-6)/16,0.f,1.f);
                asset.model.poseBlend("Idle",.25f,"Run",stride,smooth(frame/6)*smooth((30-frame)/8));
            } else if (r.action == MonstroAction::JumpUp)
                asset.model.poseBlend("Idle",.25f,"Run",.25f,smooth(frame/10));
            else if (r.action == MonstroAction::JumpDown) {
                if (frame < 32)
                    asset.model.poseBlend("Run",.25f,"Run",.75f,smooth(frame/32));
                else
                    asset.model.poseBlend("Run",.75f,"Idle",.25f,smooth((frame-32)/12));
            } else {
                const float idle = float(std::fmod(phase/std::max(asset.model.clipDuration("Idle"),.001f),1.));
                asset.model.poseBlend("Idle",idle,"Idle",idle,0);
            }
            return;
        }
        if (choice.swarmBoss) {
            const auto &r = *e.duke;
            const float duration = std::max(asset.model.clipDuration("Fly"), .001f);
            if (r.state != 13 && r.state != 14 && r.state != 8) {
                const float cycle = float(std::fmod(phase/duration, 1.));
                asset.model.poseBlend("Fly",cycle,"Fly",cycle,0);
            } else {
                // The controller increments frame after the event. Align the
                // authored attack pose to its visible post-AI frame and hold it
                // when a birth waits for capacity. Never advance a render clock.
                const float frame = std::clamp(float(r.frame-1), 0.f, 39.f);
                const float event = r.state == 13 ? 20.f : r.state == 14 ? 18.f : 17.f;
                const float attack = frame <= event ? frame/event*.45f
                    : .45f+(frame-event)/(39-event)*.55f;
                const auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
                const float blend = smooth(frame/6)*smooth((39-frame)/7);
                const float cycle = std::fmod(frame/(30*duration),1.f);
                asset.model.poseBlend("Fly",cycle,"Attack",attack,blend,"Root_M");
            }
            return;
        }
        if (choice.burrower && e.roundWorm) {
            const auto &r = *e.roundWorm;
            const float frame = float(r.frame);
            const auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
            // Reuse authored standing/attack clips. All phases derive from the
            // existing controller, including a capacity-held shot at frame 38.
            if (r.phase == RoundWormPhase::DigIn)
                asset.model.poseBlend("IdleStanding",0,"IdleStandingOut",frame/17,smooth(frame/4));
            else if (frame < 12)
                asset.model.poseBlend("IdleStandingIn",frame/12,"IdleStanding",0,smooth((frame-8)/4));
            else if (frame < 30)
                asset.model.poseBlend("IdleStanding",(frame-12)/18,"IdleStanding",0,0);
            else if (frame < 48) {
                const float attack = frame <= 38 ? (frame-30)/8*.45f : .45f+(frame-38)/10*.55f;
                asset.model.poseBlend("IdleStanding",0,"Attack",attack,smooth((frame-30)/4));
            } else
                asset.model.poseBlend("Attack",1,"IdleStanding",0,smooth((frame-48)/6));
            return;
        }
        if(choice.quarryActor) {
            const bool seated=CanyonEnemyProps::riding(e);
            const bool windup=e.state==EnemyState::Windup||e.state==EnemyState::Charging;
            const float walk=float(std::fmod(phase/std::max(asset.model.clipDuration("Walk"),.001f),1.));
            const float stride=seated?0.f:e.hop.active?.72f:std::clamp(e.animationSpeed()*.5f,0.f,1.f);
            asset.model.posePursuer(phase,walk,stride,windup?.18f:1.f);
            return;
        }
        if (choice.humanoid) {
            const auto *outfit=canyon_?canyonCast::outfit(e.monster):nullptr;
            if(CanyonEnemyProps::keeper(e.monster)||CanyonEnemyProps::doubleCoat(e.monster)||(outfit&&outfit->coat())) {
                const auto shot=props_.trailCast(e);
                const float lift=e.mirror?(e.mirror->pending?1.f:e.mirror->shootFrame/3.f):
                                 e.faceless&&e.faceless->frame>=0&&!e.faceless->fired?1.f:
                                 shot.fired?1.f-shot.recovery:shot.windup;
                const float walk=float(std::fmod(phase/std::max(asset.model.clipDuration("Walk"),.001f),1.));
                asset.model.posePursuer(phase,walk,std::clamp(e.animationSpeed()*.5f,0.f,1.f),
                                       choice.slot==3?1.f:0.f,.85f*lift);
                return;
            }
            if(e.knight && e.monster.type==41) {
                const auto &k=*e.knight;
                const float walk=float(k.walkFrame)/strideFrames_[e.monster.variant];
                asset.model.posePursuer(phase,walk,k.recovery?0.f:std::clamp(e.animationSpeed()*.5f,0.f,1.f),
                                       k.charging?.15f:choice.slot==3?1.f:0.f);
                return;
            }
            if(CanyonEnemyProps::pitcher(e)) {
                const float walk=float(std::fmod(phase/std::max(asset.model.clipDuration("Walk"),.001f),1.));
                asset.model.posePursuer(phase,walk,std::clamp(e.animationSpeed()*.5f,0.f,1.f),.55f,props_.armLift(e));
                return;
            }
            if(CanyonEnemyProps::thrower(e)) {
                const bool winding=e.state==EnemyState::Windup;
                const float lift=winding?.8f+.2f*std::clamp(e.stateTime*7.5f,0.f,1.f):
                    e.behavior.state?std::clamp((e.stateTime-.2f)*8,0.f,.8f):0.f;
                const float walk=float(std::fmod(phase/std::max(asset.model.clipDuration("Walk"),.001f),1.));
                asset.model.posePursuer(phase,walk,std::clamp(e.animationSpeed()*.5f,0.f,1.f),.55f,lift);
                return;
            }
            const bool headless = e.monster.type == 11;
            const float alert = e.monster==monsterId(16)?1.f:e.rottenGaper?(choice.slot==4?0.f:1.f):e.monster.type==310?1.f:headless ? (e.monster.variant == 0 ? 1.f : 0.f)
                : e.monster.variant == 0 ? (e.gaper ? e.gaper->eyeOpenness : 0.f) : 1.f;
            const float walk=e.blackGlobin?e.blackGlobin->walkPhase:e.leper?e.leper->walkPhase:e.rottenGaper?e.rottenGaper->walkPhase:e.gaper?e.gaper->walkPhase:
                float(std::fmod(phase / std::max(asset.model.clipDuration("Walk"), .001f), 1.));
            asset.model.posePursuer(phase, walk,
                                   std::clamp(e.animationSpeed()*.5f, 0.f, 1.f), alert);
            return;
        }
        asset.model.pose(phase, choice.flying ? 1.f : std::clamp(e.animationSpeed()*.5f, 0.f, 1.f));
    }
    float flightOffset(const Asset &asset,const Enemy &e,float scale,float shrink) const {
        const auto bob=.08f*std::sin(e.animationTime()*6+float(e.id));
        if(!canyon_)return (1.1f+e.lift+bob)*shrink-asset.centerY*scale;
        // Keep the larger wing envelope above the ground throughout the bob.
        const auto height=std::max(1.1f*shrink,asset.halfHeight*scale+.16f*shrink);
        // The paired shot's Attack clip dips below the ordinary Fly pose.
        const float extra=e.monster==monsterId(14,1)?.15f*e.championVisual:0.f;
        return height+(e.lift+bob+extra)*shrink-asset.centerY*scale;
    }
    float burial(const Asset &asset,const Enemy &e,float scale,float shrink) const {
        return (1-e.adultLeech->visibility)*(flightOffset(asset,e,scale,shrink)+
               (asset.centerY+asset.halfHeight)*scale);
    }
    float fitRadius(const Enemy &e,bool carries) const {
        const float radius=e.statuses&&e.statuses->unshrunkRadius>0?e.statuses->unshrunkRadius:e.radius;
        if(canyon_)if(const auto *o=canyonCast::outfit(e.monster)) {
            if(o->coat())return .6f*(radius/o->radius);
            if(o->body==canyonCast::Body::Digger)return .39f*(o->span/1.12f)*(radius/o->radius);
            return radius;
        }
        // The carrier shares the pursuer rig but has a .65 contact
        // radius. Preserve the reference height and exact boot clearance.
        // The masked rigs fit the ranged role, including the horn tips.
        if(carries&&CanyonEnemyProps::thrower(e))
            return radius*(.6f/.65f)*(e.monster.type==227?1.0891917f:1.035779f);
        if(carries&&e.monster.type==41)return radius*(.6f/.7f);
        if(carries&&e.monster.type==310)return radius*(.6f/.65f);
        if(carries&&e.monster.type==39)return radius*.95f*CanyonEnemyProps::kitFit(e);
        return carries?radius*CanyonEnemyProps::kitFit(e):radius;
    }
    static Vector3 flankShift(const Enemy &e) {
        return mul(unit(horizontal(e.facing)),.48f*e.radius);
    }
    float boardLift(const Enemy &e,const Selection &choice) const {
        // Non-human rigs already solve their paw, hop or burrow pose relative
        // to the floor. Translate that pose intact. Keep airborne actors and
        // the independent rail system at their own elevations.
        if(!ford_ || choice.humanoid || choice.flying || choice.quarryActor || std::abs(e.position.y-.85f)>.01f)
            return 0;
        return CanyonFooting::BoardTop*CanyonFooting::boardWeight(*ford_,e.position);
    }
    std::pair<Vector3, float> placement(const Asset &asset, const Enemy &e, const Selection &choice) const {
        const float radius=fitRadius(e,choice.carries);
        const float shrink = e.statuses ? e.statuses->visualScale : 1;
        const auto fit=canyon_?asset.canyon:Fit{};
        const float scale = choice.span*radius*e.championVisual*shrink/asset.span*fit.scale;
        const float deck=boardLift(e,choice);
        auto at = add(e.position, {0, -.85f+deck, 0});
        if (choice.hoppingBoss) {
            // Keep the fixed-scale body centered over its planar collider and
            // ground the pose before adding the existing jump height exactly once.
            const auto box = asset.model.bounds({},e.facing,scale);
            at = sub(at,{(box.min.x+box.max.x)*.5f,box.min.y,(box.min.z+box.max.z)*.5f});
            at.y += (e.lift+.025f)*shrink;
            return {at,scale};
        }
        if (choice.swarmBoss) {
            // The pack attack ascends several body lengths. Pin its body joint
            // to the actor, retaining the authored posture but not root travel.
            const auto root = asset.model.jointPosition("Root_M", {}, {}, e.facing, scale);
            at.y += (radius*e.championVisual*1.6f+e.lift)*shrink;
            if (root) at = sub(at,*root);
            return {at,scale};
        }
        if(choice.scurrying) {
            // Loader padding on this insect is over a tenth of its length.
            // Sample the lowest animated foot, preserving the simulation lift.
            at.y+=e.lift*shrink-asset.model.bounds({},e.facing,scale).min.y;
            return {at,scale};
        }
        if (choice.flying)
            at.y += flightOffset(asset,e,scale,shrink);
        else at.y += (e.lift+fit.offset*radius*e.championVisual)*shrink;
        if(e.adultLeech)at.y-=burial(asset,e,scale,shrink);
        if(choice.quarryActor) {
            at.y+=props_.floorY(e)-(e.position.y-.85f);
            if(props_.riding(e))at.y+=.14f;
            return {at,scale};
        }
        if(choice.humanoid) {
            // The ranged pose is taller than the pursuer. Its boot clearance
            // stays in world units, independent of the coat and carried prop.
            if(CanyonEnemyProps::pitcher(e))
                at.y+=.000286425f*(.6f-radius)/.6f*e.championVisual*shrink;
            const auto &skin=asset.model.asset_;
            const Vector3 origin=add(at,{0,skin.floor*scale,0});
            const auto facing=props_.facing(e);
            const auto floor=CanyonFooting::at(crossing_,e.position,ford_);
            at.y+=floor.fitsLegs()?asset.treadLift:floor.lift(skin.model,origin,std::atan2(facing.x,facing.z),scale);
        }
        if (choice.charger) {
            if(choice.carries)at=add(at,flankShift(e));
            // The buffalo uses a small source scale. Replace scaled loader
            // padding with world-space clearance, retaining authored stride lift.
            at.y += .025f*(radius/.6f)*e.championVisual*shrink - asset.groundY*scale;
        }
        if(choice.burrower&&e.lump) {
            const auto box=asset.model.bounds({}, {0,0,1},scale);
            const float sole=.000286425f*(radius/.39f)*e.championVisual*shrink;
            at.y=e.position.y-.85f+deck+sole-box.min.y-(1-e.lump->visibility)*(box.max.y-box.min.y+sole);
        }
        if (choice.burrower && e.roundWorm) {
            const auto box=asset.model.bounds({}, {0,0,1}, scale);
            at.y -= (1-e.roundWorm->visibility()) * std::max(0.f,box.max.y);
        }
        return {at, scale};
    }
};
} // namespace dw
