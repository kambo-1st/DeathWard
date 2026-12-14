#pragma once
#include "combat/StatueLanes.hpp"
#include "render/CanyonCast.hpp"
#include "render/StaticPropModel.hpp"
#include "render/SkinnedModel.hpp"

namespace dw {
// Shared visual props for the canyon actors. Attachment transforms are
// reused by the colour pass, shadows and bounds. Simulation owns hit areas.
class CanyonEnemyProps {
    enum Part { Engine, Cart, Ore, Lamp, Bundle, Crate, Powder, Stone, Tail, Skull, Bone, Pot, Lantern, Panel, Boulder, Wheel, Barrel, Flower, Nest, FireRing, Splinters, Count };
    static constexpr std::array<const char *,Count> names{{
        "enemies/quarry/engine.glb","enemies/quarry/cart.glb","enemies/quarry/ore.glb",
        "pickups/collectible-models/eye-lamp.glb","props/scene-models/bomb-bundle.glb",
        "props/actor-models/crate.glb","props/breakable-models/tnt-box.glb",
        "props/hazard-models/rock-ore.glb","props/hazard-models/rock-angular.glb",
        "props/actor-models/skull.glb","props/actor-models/bone.glb",
        "props/breakable-models/clay-pot.glb","props/actor-models/lantern.glb",
        "props/hazard-models/plate-iron.glb","props/hazard-models/rock-angular.glb",
        "props/actor-models/wheel.glb","props/actor-models/barrel-cactus.glb",
        "props/actor-models/flower-cactus.glb","pickups/grab-bag/grab-bag.glb",
        "props/campfire/campfire.glb","props/breakable-models/tnt-box-broken.glb"
    }};
    std::array<StaticPropModel,Count> parts_;
    std::array<Box,Count> boxes_{};
    float tailOffset_=0, tailRadius_=0;
    struct Volley { int count=0; float offset=0; };
    std::array<Volley,5> volleys_{};
    static float visualRadius(const Enemy &e) {
        const float full=e.statuses&&e.statuses->unshrunkRadius>0?e.statuses->unshrunkRadius:e.radius;
        return full*e.championVisual*(e.statuses?e.statuses->visualScale:1);
    }
    static constexpr Color exposedOre{255,63,38,255};
    static constexpr Color maskTint{109,243,216,255};
    static constexpr Color oreColor{117,47,98,255};

    static Matrix transform(Vector3 at,float yaw,float scale) {
        return MatrixMultiply(MatrixMultiply(MatrixScale(scale,scale,scale),MatrixRotateY(yaw)),
                              MatrixTranslate(at.x,at.y,at.z));
    }
    static Matrix centered(Vector3 at,float yaw,const Box &b,float width) {
        const auto size=sub(b.max,b.min);
        const auto mid=mul(add(b.max,b.min),.5f);
        return MatrixMultiply(MatrixTranslate(-mid.x,-mid.y,-mid.z),
                              transform(at,yaw,width/std::max({size.x,size.y,size.z,.001f})));
    }
    // Resolve the original definitions on every rules change. Keep copies
    // because setCanyonPresentation can outlive a restored run.
    // Only the visual timing is cached. An expedition restore can replace
    // the mechanics library, so no reference to a definition survives here.
    struct ShotCycle {
        int event=0,end=0,walkEvent=0,stream=0;
        bool paired=false;
    };
    std::array<ShotCycle,2> lobCycles_{};
    // Timings belong to the controller definitions. Snapshot only the
    // animation events here, since loading a save can replace the library.
    static constexpr MonsterId signalIds[]{
        monsterId(38),monsterId(38,1),monsterId(38,1,1),monsterId(38,3),
        monsterId(22),monsterId(22,1),monsterId(57),monsterId(57,1),monsterId(57,2),
        monsterId(817),monsterId(817,1),monsterId(205)
    };
    std::array<ShotCycle,std::size(signalIds)> signals_{};
    void setSignals(const MechanicsLibrary *rules) {
        signals_={};
        if(!rules)return;
        for(size_t i=0;i<signals_.size();++i) {
            const auto id=signalIds[i];
            if(const auto *p=rules->baby(id))signals_[i]={p->shot.shootFrame,p->shot.attackFrames};
            if(const auto *p=rules->evader(id))signals_[i]={p->shootFrame,p->attackFrames};
            if(const auto *p=rules->memBrain(id))signals_[i]={p->shootFrame,p->attackFrames};
        }
    }
    static constexpr MonsterId rangedIds[]{
        monsterId(56),monsterId(26),monsterId(26,1),monsterId(26,2),
        monsterId(31),monsterId(31,1),monsterId(243)
    };
    std::array<ShotCycle,std::size(rangedIds)> ranged_{};
    static int rangedIndex(MonsterId id) {
        if(id.type==26&&id.variant>=0&&id.variant<=2&&!id.subtype)return 1+id.variant;
        if(id.type==31&&id.variant>=0&&id.variant<=1&&!id.subtype)return 4+id.variant;
        if(id==monsterId(56))return 0;
        return id==monsterId(243)?6:-1;
    }
    void setRangedRules(const MechanicsLibrary *rules) {
        setSignals(rules);
        ranged_={};
        if(!rules)return;
        for(size_t i=0;i<ranged_.size();++i) {
            const auto id=rangedIds[i];
            if(const auto *p=rules->lump(id))
                ranged_[i]={p->shot.shootFrame,p->shot.attackFrames};
            if(const auto *p=rules->maw(id))
                ranged_[i]={p->shot.shootFrame,p->shot.attackFrames,0,p->shoots?1:0};
            if(const auto *p=rules->spitty(id))
                ranged_[i]={p->shootFrame,p->attackFrames,p->walkShootFrame,p->streamCount,
                            p->kind==SpittyKind::Conjoined};
        }
    }
    static constexpr MonsterId hostIds[]{
        monsterId(27),monsterId(27,1),monsterId(27,3),monsterId(204),monsterId(247),monsterId(859)
    };
    std::array<std::optional<HostDefinition>,std::size(hostIds)> hosts_{};
    struct Bloom { SackDefinition cycle; BoilPayload payload; bool walking; };
    std::array<std::optional<Bloom>,6> blooms_{};
    static constexpr MonsterId millIds[]{
        monsterId(42),monsterId(42,1),monsterId(42,2),monsterId(201),
        monsterId(202),monsterId(202,10),monsterId(202,10,1),monsterId(202,11),monsterId(202,11,1),
        monsterId(203),monsterId(235),monsterId(236),
        monsterId(804),monsterId(804,0,1),monsterId(804,0,2),monsterId(804,0,3)
    };
    std::array<std::optional<StatueDefinition>,std::size(millIds)> mills_{};
    // Projected area of the source ranged actor, averaged over eight views.
    static float millFit(StatueAttack mode) {
        switch(mode) {
        case StatueAttack::Triple:return .671f;
        case StatueAttack::Lob:return .6608f;
        case StatueAttack::Cross:return .6657f;
        case StatueAttack::Beam:case StatueAttack::RotatingBeam:return .668f;
        case StatueAttack::Attraction:return .674f;
        case StatueAttack::Quake:return .6596f;
        default:return .669f;
        }
    }
    template<typename F> bool required(const Enemy &e,F present) const {
        const auto id=e.monster;
        if(const auto *o=canyonCast::outfit(id)) {
            using canyonCast::Body;
            using canyonCast::Gear;
            if(collapsed(e))return present(id.type==889?Bone:Stone)&&present(id.type==889?Skull:Nest);
            switch(o->body) {
            case Body::Beacon:return present(Crate)&&present(Lamp)&&present(Stone);
            case Body::Drum:return present(Wheel)&&present(Stone)&&present(Boulder);
            case Body::Bud:return present(Barrel)&&present(Stone);
            case Body::Stack:return present(Boulder)&&present(Stone);
            default:break;
            }
            switch(o->gear) {
            case Gear::Box:return present(Powder);
            case Gear::Eggs:case Gear::Chain:return present(Stone);
            case Gear::Bones:return present(Bone);
            case Gear::Shield:return present(Panel);
            case Gear::Mask:return present(Skull);
            case Gear::Jug:return present(Pot);
            case Gear::Hive:case Gear::Sack:return present(Nest)&&present(Stone);
            case Gear::None:return true;
            }
        }
        if(trailProp(id)) {
            if(id.type==60)return present(Crate)&&present(Lamp)&&present(Stone);
            return present(Boulder)&&present(Stone)&&present(id.type==300?Flower:Wheel);
        }
        if(keeper(id)||id==monsterId(16))return present(Nest)&&present(Stone);
        if(doubleCoat(id)||swift(id))return present(Stone);
        if(id==monsterId(25,4))return present(Skull);
        if(id.type==25&&id.variant==3)return present(Stone);
        if(isFreight(e)) {
            if(isCoal(e))return present(Boulder)&&present(Stone)&&present(Tail);
            if(e.railCarrier&&!present(Cart))return false;
            return present(e.monster.type==33?FireRing:e.environment->spent?Splinters:Powder);
        }
        if(const auto *p=hostRule(e))
            return present(Crate)&&present(Panel)&&present(Pot)&&present(Stone)&&
                   (!p->slam||present(Boulder))&&(p->motion!=HostMotion::Walk||present(Wheel));
        if(e.monster==monsterId(278)||e.monster==monsterId(279))return present(Skull);
        if(rangedRule(e.monster)) {
            if(e.monster.type==31||e.monster.type==243)return present(Cart)&&present(Ore)&&present(Stone);
            return present(Stone);
        }
        if(const auto *b=bloom(e))
            return present(b->payload==BoilPayload::Spider?Nest:b->payload==BoilPayload::Ipecac?Flower:Barrel)&&present(Stone);
        if(const auto *def=millRule(e)) {
            const auto mode=def->attack;
            if(!present(Boulder)||!present(Wheel)||!present(Stone))return false;
            if(mode==StatueAttack::Beam||mode==StatueAttack::RotatingBeam)return present(Lantern);
            if(mode==StatueAttack::Lob)return present(Pot);
            return mode==StatueAttack::Quake||present(Tail);
        }
        if(e.monster.type==41)return present(Panel)&&(e.monster.variant==3||present(Stone));
        if(e.monster==monsterId(840))return present(Stone);
        if(e.monster==monsterId(39,22))return present(Cart)&&present(Lantern)&&present(Stone);
        if(e.monster.type==39)return present(Lantern)&&present(Stone);
        if(e.monster.type==818)return present(Tail);
        if(spurred(e))return present(Stone)&&present(Tail);
        if(husk(e))return present(Pot);
        if(pitcher(e))return present(vessel(e));
        if(thrower(e))return present(Skull)&&present(Bone);
        if(e.monster.type==310)return present(Stone);
        if(e.monster.type==25)return present(Powder);
        if(e.monster.type==819)return present(Bundle);
        if(e.monster==monsterId(23,3))return present(Tail);
        if(e.segmentedEncounter)return e.segmentHead?present(Engine):present(Cart)&&present(Ore);
        if(e.monster.type==68)return present(Lamp);
        if(e.monster.type==906)return present(Cart)&&present(Bundle);
        if(e.monster==monsterId(809))return present(Crate)&&present(Bundle);
        return true;
    }

  public:
    struct Cast {
        float windup=0,recovery=0;
        bool fired=false,active=false;
        float charge() const { return active&&!fired?.25f+.75f*windup:0.f; }
    };
    const ShotCycle *rangedRule(MonsterId id) const {
        const int i=rangedIndex(id);
        return i>=0&&ranged_[i].end>0?&ranged_[i]:nullptr;
    }
    Cast trailCast(const Enemy &e) const {
        if(e.state!=EnemyState::Windup||(!e.baby&&!e.evader&&!e.memBrain))return {};
        const auto it=std::find(std::begin(signalIds),std::end(signalIds),e.monster);
        if(it==std::end(signalIds))return {};
        const auto &timing=signals_[it-std::begin(signalIds)];
        if(timing.end<=0)return {};
        const auto pose=[&](const auto &r)->Cast {
            if(r.attackFrame<0)return {};
            const float t=r.attackFrame+30*r.clock;
            return {std::clamp(t/std::max(1,timing.event),0.f,1.f),
                    r.fired?std::clamp((t-timing.event)/std::max(1,timing.end-timing.event),0.f,1.f):0.f,
                    r.fired,true};
        };
        if(e.baby)return pose(*e.baby);
        if(e.evader)return pose(*e.evader);
        return pose(*e.memBrain);
    }
    Cast cast(const Enemy &e) const {
        if(e.baby)return trailCast(e);
        const auto *p=rangedRule(e.monster);
        if(!p||e.state!=EnemyState::Windup)return {};
        int frame=-1;
        float clock=0;
        bool fired=false;
        if(e.lump&&e.lump->phase==LumpPhase::Spitting) {
            frame=e.lump->frame;clock=e.lump->clock;fired=e.lump->fired;
        } else if(e.maw&&p->stream) {
            frame=e.maw->cast.attackFrame;clock=e.maw->cast.clock;fired=e.maw->cast.fired;
        } else if(e.spitty) {
            frame=e.spitty->attackFrame;clock=e.spitty->clock;fired=e.spitty->fired;
        }
        if(frame<0)return {};
        // A full queue holds the controller on its event frame. Keep the
        // cocked pose until the shot has actually entered the simulation.
        const float t=frame+30*clock;
        return {std::clamp(t/std::max(p->event,1),0.f,1.f),
                fired?std::clamp((t-p->event)/std::max(1,p->end-p->event),0.f,1.f):0.f,
                fired,true};
    }
    static bool growthFamily(MonsterId id) {
        return (id.type==30||id.type==88)&&id.variant>=0&&id.variant<3&&id.subtype==0;
    }
    const Bloom *bloom(const Enemy &e) const {
        if(e.kind!=EnemyKind::Monster||!growthFamily(e.monster))return nullptr;
        const auto &b=blooms_[(e.monster.type==88?3:0)+e.monster.variant];
        return b?&*b:nullptr;
    }
    const HostDefinition *hostRule(const Enemy &e) const {
        if(e.kind!=EnemyKind::Monster)return nullptr;
        for(size_t i=0;i<hosts_.size();++i)
            if(e.monster==hostIds[i])return hosts_[i]?&*hosts_[i]:nullptr;
        return nullptr;
    }
    const StatueDefinition *millRule(const Enemy &e) const {
        if(e.kind!=EnemyKind::Monster)return nullptr;
        for(size_t i=0;i<mills_.size();++i)
            if(e.monster==millIds[i])return mills_[i]?&*mills_[i]:nullptr;
        return nullptr;
    }
    // The vulnerable area is owned by the active charge definition. A
    // different tuning file must move the marker along with the hurtbox.
    void setRules(const MechanicsLibrary *rules) {
        setRangedRules(rules);
        for(int i=0;i<2;++i) {
            const auto *p=rules?rules->lobWalker(monsterId(87,i)):nullptr;
            lobCycles_[i]=p?ShotCycle{p->shootFrame,p->attackFrames}:ShotCycle{};
        }
        for(size_t i=0;i<hosts_.size();++i) {
            if(const auto *p=rules?rules->host(hostIds[i]):nullptr)hosts_[i]=*p;
            else hosts_[i].reset();
        }
        for(int i=0;i<6;++i) {
            const auto id=monsterId(i<3?30:88,i%3);
            blooms_[i].reset();
            if(!rules)continue;
            if(const auto *p=rules->boil(id))blooms_[i]=Bloom{p->cycle,p->payload,p->walking};
            else if(const auto *s=rules->sack(id))blooms_[i]=Bloom{*s,BoilPayload::Spider,false};
        }
        for(size_t i=0;i<mills_.size();++i) {
            if(const auto *def=rules?rules->statue(millIds[i]):nullptr)mills_[i]=*def;
            else mills_[i].reset();
        }
        const auto *d=rules?rules->charge(monsterId(23,3)):nullptr;
        tailOffset_=d?d->tailOffset:0;
        tailRadius_=d?d->tailRadius:0;
        // The behavior graph owns the volley. In particular the eight
        // stones stay fixed even though the legacy Ring attack rotates.
        for(int i=0;i<5;++i) {
            const auto id=i==4?monsterId(872):monsterId(15,i);
            const auto *def=rules?rules->monster(id):nullptr;
            const auto *graph=def?rules->behavior(def->behavior):nullptr;
            volleys_[i]=graph&&graph->projectilePattern==BehaviorPattern::Radial
                ? Volley{graph->projectileCount,graph->projectileAngle}:Volley{};
        }
    }
    // Measured with the same eight views used for the other canyon animals.
    // The parent and its carried pieces use one scale, including shrink.
    // The survey uses the ranged actor as the reference for fixed hazards
    // and the pursuer for the moving wheels. Fit each complete silhouette.
    static float trailScale(MonsterId id) {
        if(id.type==60)return .81707f;
        if(id.type==300)return .71368f;
        if(id.type==57)return .59716f;
        return .82013f;
    }
    static bool collapsed(const Enemy &e) {
        return e.state==EnemyState::Collapsed&&(e.monster.type==889||e.monster.type==24);
    }
    static bool trailProp(MonsterId id) {
        return id==monsterId(60)||id==monsterId(300)||
               ((id.type==40||id.type==57)&&id.variant>=0&&id.variant<3&&id.subtype==0);
    }
    static bool keeper(MonsterId id) {
        return id==monsterId(22)||id==monsterId(22,1);
    }
    static bool doubleCoat(MonsterId id) {
        return id==monsterId(53)||id==monsterId(53,1);
    }
    static bool swift(MonsterId id) {
        return id==monsterId(38)||id==monsterId(38,1)||id==monsterId(38,1,1)||id==monsterId(38,3);
    }
    static float ground(const Enemy &e) {
        return e.position.y-.85f+e.lift*(e.statuses?e.statuses->visualScale:1);
    }
    template<typename Emit> void trailBody(const Enemy &e,Emit emit) const {
        const auto id=e.monster;
        const auto *outfit=canyonCast::outfit(id);
        const float u=visualRadius(e)*(collapsed(e)?1.f:outfit?outfit->span:trailScale(id));
        const auto dir=facing(e);
        const auto yaw=std::atan2(dir.x,dir.z);
        const auto foot=Vector3{e.position.x,ground(e),e.position.z};
        auto at=[&](float x,float y,float z){return add(foot,rotateY(mul({x,y,z},u),yaw));};
        // Seat the actual mesh pivot instead of assuming a centred export.
        auto seat=[&](Part id,float y,float width,Color tint) {
            const auto &b=boxes_[id];
            const float scale=width/std::max(b.max.x-b.min.x,b.max.z-b.min.z);
            const auto center=mul(add(b.min,b.max),.5f);
            const auto move=MatrixTranslate(-center.x,-b.min.y,-center.z);
            emit(id,MatrixMultiply(move,transform(at(0,y,0),yaw,scale*u)),tint);
            return y+scale*(b.max.y-b.min.y);
        };
        if(collapsed(e)) {
            const bool bones=id.type==889;
            const auto part=bones?Bone:Stone;
            for(int i=0;i<5;++i) {
                const auto p=add(foot,rotateY({u*.6f,u*.17f,0},i*2.399963f));
                emit(part,centered(p,i*1.7f,boxes_[part],u*(bones?1.12f:.49f)),bones?WHITE:outfit->tint);
            }
            const auto center=bones?Skull:Nest;
            seat(center,0,1.12f,WHITE);
            return;
        }
        if(outfit&&outfit->body==canyonCast::Body::Stack) {
            // Damage strips the Hardy stack one layer at a time. Its low
            // windup and the raised top of a throw use the controller clock.
            const int layers=e.hardy?std::clamp(3-e.hardy->impacts,1,3):2;
            const float squash=e.hardy&&e.hardy->phase==1?.18f*std::sin(e.hardy->frame*Pi/36):0;
            const bool loaded=e.danny&&e.danny->frame>=0&&!e.danny->fired;
            float top=0;
            for(int i=0;i<layers;++i)
                top=seat(Boulder,top,1.96f-.27f*i,outfit->tint)*(1-squash)-.055f;
            emit(Stone,centered(at(0,top+.12f,.18f),yaw,boxes_[Stone],u*(loaded?.92f:.63f)),
                 loaded?Color{254,120,23,255}:id.type==823?Color{255,176,77,255}:Color{127,178,180,255});
            return;
        }
        if(outfit&&outfit->body==canyonCast::Body::Bud) {
            const bool armed=e.memBrain&&e.memBrain->attackFrame>=0&&!e.memBrain->fired;
            const float top=seat(Barrel,0,1.94f,outfit->tint);
            for(int i=0;i<3;++i) {
                const auto p=add(foot,rotateY({.44f*u,top*u,0},i*2*Pi/3));
                emit(Stone,centered(p,yaw,boxes_[Stone],u*(armed?.9f:.62f)),
                     armed?Color{255,180,47,255}:Color{213,75,63,255});
            }
            return;
        }
        if(id.type==60||id.type==812) {
            const bool armed=e.state==EnemyState::Windup;
            const float charge=armed?std::clamp(1-e.stateTime,.0f,1.f):0.f;
            const auto top=seat(Crate,0,1.45f,{137,115,91,255});
            const float lamp=seat(Lamp,top-.12f,1.08f,armed?Color{255,185,76,255}:WHITE);
            const auto y=(top+lamp)*.5f;
            // Keep the lens on the firing side. The two raised shutters
            // distinguish a locked beam even with the guide disabled.
            for(float side:{-1.f,1.f})
                emit(Stone,centered(at(side*.55f,y+charge*.4f,0),yaw,boxes_[Stone],.52f*u),
                     armed?Color{255,119,30,255}:Color{82,122,128,255});
            emit(Stone,centered(at(0,y,.51f),yaw,boxes_[Stone],u*(.5f+charge*.54f)),
                 armed?Color{255,225,65,255}:outfit?outfit->tint:Color{81,205,202,255});
            return;
        }
        if(id.type==300) {
            const float open=e.mushroom?e.mushroom->opening:0;
            const bool blocking=!e.mushroom||e.mushroom->blocking();
            // The flower retracts inside a collar of stones. The four
            // petals follow the fixed axes of the impending volley.
            const float cap=seat(Boulder,0,2.1f,{222,186,139,255});
            const float rise=cap*.27f+open*.82f;
            const float top=seat(Flower,rise,1.55f,blocking?Color{163,149,106,255}:WHITE);
            const float turn=e.mushroom&&e.mushroom->diagonal?Pi*.25f:0;
            for(int i=0;i<4;++i) {
                const float a=turn+i*Pi*.5f;
                const auto p=add(foot,rotateY(mul({0,top-.4f,.55f+.54f*open},u),a));
                emit(Stone,centered(p,a,boxes_[Stone],(.48f+.19f*open)*u),
                     blocking?Color{123,95,71,255}:Color{255,98,36,255});
            }
            return;
        }
        const bool large=id.type==57;
        const bool charging=e.guts?e.guts->charging:e.state==EnemyState::Charging;
        const bool ready=e.guts&&e.guts->windup>=0;
        const auto cast=trailCast(e);
        const auto accent=large?(id.variant==1?Color{248,178,72,255}:id.variant?Color{240,87,52,255}:Color{128,202,212,255}):
                          id.variant==2?Color{247,95,34,255}:id.variant?Color{182,77,65,255}:Color{248,178,72,255};
        const auto metal=ready||charging?Color{255,155,60,255}:Color{141,128,117,255};
        const float spin=2*Pi*(e.guts?e.guts->rollPhase:e.memBrain?e.memBrain->walkPhase:id.type==44?float(e.animationTime()*.8f):0);
        const auto &wheel=boxes_[Wheel];
        const auto center=mul(add(wheel.min,wheel.max),.5f);
        const auto local=MatrixMultiply(MatrixTranslate(-center.x,-center.y,-center.z),MatrixRotateX(spin));
        const float gap=large?.83f:.57f;
        for(float sign:{-1.f,1.f}) {
            const auto axle=at(sign*gap,1,0);
            emit(Wheel,MatrixMultiply(local,transform(axle,yaw,2*u/(wheel.max.y-wheel.min.y))),metal);
            emit(Stone,centered(axle,yaw,boxes_[Stone],u*(ready?.88f:.58f)),accent);
        }
        emit(Boulder,centered(at(0,1,0),yaw,boxes_[Boulder],(large?2.12f:1.75f)*u),metal);
        const float spread=cast.charge();
        if(large)for(int i=0;i<4;++i) {
            const auto t=i*Pi*.5f+spin;
            const auto p=add(at(0,1.68f+.3f*spread,0),rotateY({0,0,(.59f+.33f*spread)*u},t));
            emit(Stone,centered(p,t,boxes_[Stone],u*(.74f+.22f*spread)),accent);
        }
        if(ready||charging)
            emit(Stone,centered(at(0,1,1),yaw,boxes_[Stone],u*(ready?.78f:.62f)),{255,209,71,255});
    }
    static float kitFit(const Enemy &e) {
        if(keeper(e.monster))return .6f/.7f;
        if(swift(e.monster)&&e.baby)return e.baby->visibility;
        const auto id=e.monster;
        if(pitcher(e))return .6f/.65f*(id==monsterId(87)?1.1585582f:1.1306305f);
        if(id.type==279)return .655f;
        if(id.type==27)return id.variant==3?.7404f:id.variant==1?.7203f:.7896f;
        if(id.type==204||id.type==247)return id.type==204?.7712f:.7036f;
        if(id.type==859)return .7927f;
        if(id.type==56)return .39f/.6f;
        if(id.type==31)return id.variant?.60335f:.8023f;
        if(id.type==243)return .7404f;
        if(growthFamily(id)) {
            static constexpr float sizes[]{1.158f,1.252f,1.0944f,1.2495f,1.2332f,1.1826f};
            return sizes[(id.type==88?3:0)+id.variant];
        }
        if(husk(e))return .846f;
        if(spurred(e))return id.variant==2?1.044f:1.056f;
        if(id.type==818)return id.variant==2?.868f:.872f;
        if(id.type==39 && id.variant!=22)
            return (id.variant?.949043f:.956993f)*(.7f/(id.variant==3?.75f:.7f));
        return 1.f;
    }
    static bool pitcher(const Enemy &e) {
        return e.monster==monsterId(87)||e.monster==monsterId(87,1)||e.monster==monsterId(238);
    }
    static Part vessel(const Enemy &e) {
        return e.monster.type==238?Barrel:e.monster.variant?Lantern:Pot;
    }
    float armLift(const Enemy &e) const {
        // The wanderer fires without a warning. Keep its barrel in hand
        // throughout the walk. The two aimed variants have a Shoot event.
        if(e.monster.type==238)return .35f;
        if(!e.lob||e.lob->attackFrame<0)return .25f;
        const auto &cycle=lobCycles_[e.monster.variant];
        const float frame=float(e.lob->attackFrame);
        const float t=e.lob->fired?(cycle.end-frame)/std::max(1,cycle.end-cycle.event):
                                      frame/std::max(1,cycle.event);
        return .25f+.75f*std::clamp(t,0.f,1.f);
    }
    static bool thrower(const Enemy &e) {return e.monster==monsterId(227)||e.monster==monsterId(277);}
    static bool husk(const Enemy &e) {
        return e.monster==monsterId(220)||e.monster==monsterId(220,1)||e.monster==monsterId(871);
    }
    static bool spurred(const Enemy &e) {
        const auto id=e.monster;
        return (id.type==15&&id.subtype==0&&id.variant>=0&&id.variant<=3)||id==monsterId(872);
    }
    static float windup(const Enemy &e) {
        if(e.vis && e.vis->attackFrame>=0 && !e.vis->fired) {
            const float t=float(e.vis->attackFrame);
            return t/std::max(1.f,t+30*e.stateTime);
        }
        if(e.slide && e.slide->phase==1) {
            const float t=float(e.slide->frame);
            return t/std::max(1.f,t+30*e.stateTime);
        }
        return 0;
    }
    static Vector3 facing(const Enemy &e) {
        if(e.guts&&(e.guts->windup>=0||e.guts->charging)&&length(e.guts->chargeDirection)>.001f)
            return e.guts->chargeDirection;
        if((e.monster.type==60||e.monster.type==812||keeper(e.monster))&&e.state==EnemyState::Windup) {
            const auto aim=horizontal(sub(e.target,e.position));
            if(length(aim)>.001f)return unit(aim);
        }
        if(e.spitty&&e.spitty->attackFrame>=0)return e.spitty->attackDirection;
        if(e.monster==monsterId(14,1)&&e.buzz&&e.buzz->attackFrame>=0) {
            const auto aim=horizontal(sub(e.target,e.position));
            if(length(aim)>.001f)return unit(aim);
        }
        if(e.leech&&e.leech->charging&&length(e.leech->chargeDirection)>.001f)
            return unit(e.leech->chargeDirection);
        if(e.vis && e.vis->attackFrame>=0)return e.vis->heading;
        if(thrower(e)&&e.behavior.state) {
            const auto aim=horizontal(sub(e.target,e.position));
            if(length(aim)>.001f)return unit(aim);
        }
        return e.facing;
    }
    static bool standalone(const Enemy &e) {
        return e.segmentedEncounter || e.monster==monsterId(68,10) ||
               e.monster==monsterId(68,11) || e.monster==monsterId(809);
    }
    // The camouflage phase has no visible legs. The shell follows the
    // controller's bounce and then stays on the back of the running rig.
    template<typename Emit> void shell(const Enemy &e,Emit emit) const {
        const auto r=visualRadius(e)*kitFit(e);
        const auto &state=*e.rockSpider;
        const auto size=sub(boxes_[Tail].max,boxes_[Tail].min);
        const float width=1.98f*r;
        const float half=width*.5f*size.y/std::max({size.x,size.y,size.z});
        const float y=state.phase==RockSpiderPhase::Rock?half:std::max(half,1.04f*r);
        const float lift=e.lift*(e.statuses?e.statuses->visualScale:1);
        const auto centre=add(e.position,{0,-.85f+lift+y,0});
        const Color color=e.monster.variant==2?Color{154,51,28,255}:Color{148,87,59,255};
        emit(Tail,centered(centre,2*Pi*e.monster.subtype/3,boxes_[Tail],width),color);
    }
    static bool riding(const Enemy &e) {return e.monster.type==906&&!e.phase;}
    static float floorY(const Enemy &e) {
        // Vehicle origins are measured above the rail centreline. Wheels
        // sit on the .07 rail crown. Walking actors use the ground pivot.
        if(riding(e))return e.position.y-e.radius-.25f+.07f;
        if(e.monster.type==906)return e.position.y-.85f;
        return e.position.y-e.radius-.05f;
    }
    // The carrier owns the track position, including the short interval
    // between losing its load and breaking up. Keep the two meshes separate.
    static bool isCoal(const Enemy &e) {
        return e.monster.type==33&&e.monster.variant==11&&e.monster.subtype>=0&&e.monster.subtype<=3;
    }
    static bool isFreight(const Enemy &e) {
        return e.environment&&((e.railCarrier&&e.monster==monsterId(33))||
                               e.monster==monsterId(292)||isCoal(e));
    }
    bool preparePart(Part id) {
        if(parts_[id].ready())return true;
        if(!parts_[id].prepare(names[id]))return false;
        boxes_[id]=parts_[id].bounds();
        return true;
    }
    bool prepareCart() {return preparePart(Cart);}
    static constexpr float passengerScale() {
        // Both axles have tread edges at |x|=.340436 and .368664 on
        // the lowest vertices. Center those bands on the rails at +/- .55.
        return .55f/.35455f;
    }
    template<typename Emit> void passengerCart(const RailCartRuntime &cart,Emit emit) const {
        if(!cart.visible||!cart.intact)return;
        const float k=passengerScale();
        const auto origin=add(cart.position,{0,.07f-boxes_[Cart].min.y*k,0});
        emit(Cart,transform(origin,std::atan2(cart.direction.x,cart.direction.z),k),WHITE);
    }
    float cargoFloor(const Enemy &e) const {
        if(!e.railCarrier)return e.position.y-.85f+e.lift;
        // RailTraffic sets the rider centre a radius plus .25 above its cart.
        const float rail=e.position.y-e.radius-.25f;
        const auto &cart=boxes_[Cart];
        return rail+.07f+passengerScale()*(cart.max.y-cart.min.y);
    }
    template<typename Emit> void freight(const Enemy &e,Emit emit) const {
        const float base=cargoFloor(e);
        const float yaw=std::atan2(e.facing.x,e.facing.z);
        const auto r=visualRadius(e);
        const auto &state=*e.environment;
        auto seat=[&](Part id,float width,float inset,Color color) {
            const auto &box=boxes_[id];
            const float k=width/(box.max.x-box.min.x);
            const auto p=Vector3{e.position.x,base-inset-box.min.y*k,e.position.z};
            emit(id,transform(p,yaw,k),color);
        };
        if(isCoal(e)) {
            const int shape=std::max(1,e.monster.subtype);
            const float width=2.3f*r;
            const auto turn=float(shape)*43.f*Pi/180.f;
            const auto heat=std::clamp(e.hp/std::max(.01f,e.maxHp),0.f,1.f);
            const auto color=ColorLerp({104,41,21,255},{255,132,27,255},heat);
            auto rock=[&](Part id,Vector3 offset,float factor,Color tint) {
                const auto &box=boxes_[id];
                const float scale=factor*width/(box.max.x-box.min.x);
                const auto center=add({e.position.x,base,e.position.z},rotateY(mul(offset,r),turn));
                const auto fit=MatrixScale(scale*(shape==2?1.15f:1),scale*(shape==3?.78f:1),scale*(shape==1?.82f:1));
                emit(id,MatrixMultiply(MatrixMultiply(MatrixTranslate(0,-box.min.y,0),fit),transform(center,turn,1)),tint);
            };
            rock(Boulder,{},1,{90,71,66,255});
            if(shape!=1)rock(Tail,{.64f,0,.26f},.56f,{66,45,38,255});
            // Seat the incandescent core inside the upper face. Its brightness
            // reflects actual health even between the flame and ember particles.
            rock(Stone,{0,shape==3?.69f:.91f,0},.52f,color);
        } else if(e.monster.type==33) {
            seat(FireRing,1.94f*r,.12f,state.spent?Color{86,84,86,255}:WHITE);
        } else if(state.spent) {
            seat(Splinters,1.3f*r,0,WHITE);
        } else {
            seat(Powder,1.3f*r,e.railCarrier?.08f:0,e.hp<3?Color{210,148,119,255}:WHITE);
        }
    }
    std::optional<Vector3> freightFlame(const Enemy &e) const {
        if(e.monster.type!=33||e.environment->spent)return {};
        const float r=visualRadius(e);
        const float height=isCoal(e)?(e.monster.subtype==3?1.15f:1.55f)*r:.29f*r;
        return Vector3{e.position.x,cargoFloor(e)+height,e.position.z};
    }
    bool prepare(const Enemy &e) {
        if(e.monster==monsterId(23,3)&&tailRadius_<=0)return false;
        return required(e,[&](Part id){return preparePart(id);});
    }
    bool ready(const Enemy &e) const {
        if(e.monster==monsterId(23,3)&&tailRadius_<=0)return false;
        return required(e,[&](Part id){return parts_[id].ready();});
    }
    void unload(){for(auto &p:parts_)p.unload();}

    // Static pieces share placement between shadow, color, outline and
    // bounds. Attached props use actual posed palms supplied by the rig.
    // The cart wheel sits flat on the stone. Its spokes and stones turn
    // with the next lane, while the base stays planted. Every pass uses the
    // same transforms, including the moving shadow and culling bounds.
    template<typename Emit> void mill(const Enemy &e,const StatueDefinition &rule,Emit emit) const {
        const auto mode=rule.attack;
        const bool disabled=e.statueDisabled;
        const bool pull=mode==StatueAttack::Attraction;
        const bool active=!disabled&&(!pull||e.statuePullActive);
        const bool quake=mode==StatueAttack::Quake;
        const bool beam=mode==StatueAttack::Beam||mode==StatueAttack::RotatingBeam;
        const bool cross=mode==StatueAttack::Cross;
        const bool triple=mode==StatueAttack::Triple;
        const bool lob=mode==StatueAttack::Lob;
        const float radius=visualRadius(e)*millFit(mode);
        const auto foot=add(e.position,{0,-.85f+(disabled?0:e.lift),0});
        const float width=radius*2.35f;
        const auto &base=boxes_[Boulder];
        const float scale=width/std::max(base.max.x-base.min.x,base.max.z-base.min.z);
        const float high=(base.max.y-base.min.y)*scale;
        const auto centre=add(foot,{0,.5f*high,0});
        const float fixed=float(e.id%4)*Pi*.5f;
        const Color stone=disabled?Color{134,131,129,255}:quake?Color{189,128,88,255}:
                          pull?Color{140,169,177,255}:Color{202,186,174,255};
        emit(Boulder,centered(centre,fixed,base,width),stone);
        // Keep the active and dormant halves of the suction cycle legible
        // independently of the permanent pressure-plate shutdown.
        const auto direction=cross?statueLane(e,rule,0):e.facing;
        const float yaw=std::atan2(direction.x,direction.z);
        const float turn=pull?(active?e.age*4:0):yaw;
        const auto deck=add(foot,{0,high*1.02f,0});
        const auto &rim=boxes_[Wheel];
        const auto mid=mul(add(rim.min,rim.max),.5f);
        const auto local=MatrixMultiply(MatrixTranslate(-mid.x,-mid.y,-mid.z),MatrixRotateZ(Pi*.5f));
        const float span=2.12f*radius/(rim.max.y-rim.min.y);
        emit(Wheel,MatrixMultiply(local,transform(deck,turn,span)),disabled?Color{100,92,85,255}:WHITE);
        if(disabled)return;
        if(pull) {
            const auto hole=add(deck,{0,radius*.09f,0});
            emit(Tail,centered(hole,0,boxes_[Tail],.84f*radius),{54,39,42,255});
            if(active)for(int i=0;i<4;++i) {
                const float phase=std::fmod(e.age*1.35f+i*.25f,1.f);
                auto at=add(hole,rotateY({0,0,(1.18f-.98f*phase)*radius},turn+i*Pi*.5f));
                at.y+=radius*(.21f+.52f*(1-phase));
                emit(Stone,centered(at,turn,boxes_[Stone],(.35f-.18f*phase)*radius),{87,240,229,255});
            }
            return;
        }
        const float progress=e.state==EnemyState::Windup?
            1.f-std::clamp(e.stateTime/std::max(.001f,quake?rule.hopSeconds:rule.windup),0.f,1.f):0.f;
        const float charge=e.state==EnemyState::Windup?.42f+.58f*progress:0.f;
        const auto hub=add(deck,{0,.28f*radius,0});
        if(beam) {
            emit(Lantern,centered(add(hub,{0,.24f*radius,0}),yaw,boxes_[Lantern],1.28f*radius),WHITE);
        } else if(lob) {
            emit(Pot,centered(hub,yaw,boxes_[Pot],1.13f*radius),{147,200,94,255});
        } else if(quake) {
            emit(Boulder,centered(hub,fixed+Pi*.25f,base,1.56f*radius),{203,133,91,255});
        } else {
            emit(Tail,centered(hub,turn,boxes_[Tail],.95f*radius),{66,47,51,255});
        }
        const Color cold=lob?Color{148,231,53,255}:beam?Color{244,36,64,255}:
                         cross?Color{237,114,42,255}:mode==StatueAttack::Fixed?Color{253,103,54,255}:
                         Color{249,159,47,255};
        const Color hot=ColorLerp(cold,{255,246,170,255},charge);
        if(charge>0) {
            const float size=(.44f+.3f*charge)*radius;
            const auto p=add(hub,{0,radius*(beam?.25f:quake?.43f:.37f),0});
            emit(Stone,centered(p,yaw,boxes_[Stone],size),hot);
        }
        for(int i=0;i<statueLaneCount(mode);++i) {
            const auto axis=statueLane(e,rule,i);
            const float reach=triple?(i==1?1.13f:.96f):.94f;
            auto p=add(hub,mul(axis,reach*radius));
            p.y+=radius*(lob?.09f+charge*.16f:triple&&i==1?.04f:-.06f);
            const float size=radius*(triple?.26f:cross?.44f:.63f);
            emit(Stone,centered(p,std::atan2(axis.x,axis.z),boxes_[Stone],size),hot);
        }
    }
    // The enemy's health drives regeneration. The 30 Hz event frame can
    // stall while the simulation waits for space to release a spider or shot.
    template<typename Emit> void blossom(const Enemy &e,const Bloom &b,Vector3 foot,Emit emit) const {
        const auto &cycle=b.cycle;
        const bool acid=b.payload==BoilPayload::Ipecac;
        const bool nest=b.payload==BoilPayload::Spider;
        const float growth=b.walking||e.maxHp<=0?1.f:.55f+.45f*std::clamp(e.hp/e.maxHp,0.f,1.f);
        float charge=0,shake=0;
        if(e.sack&&e.sack->frame>=0&&e.state==EnemyState::Windup) {
            const auto &a=*e.sack;
            const float tick=float(a.frame)+30.f*a.clock;
            if(a.shake) {
                const float t=std::clamp(tick/std::max(1,cycle.shakeFrames),0.f,1.f);
                shake=.28f*std::sin(Pi*t)*std::sin(12*Pi*t);
            } else if(!a.fired) {
                charge=std::min(1.f,(1+tick)/float(1+cycle.eventFrame));
            }
        }
        const float radius=visualRadius(e)*kitFit(e)*growth;
        const float yaw=std::atan2(e.facing.x,e.facing.z)+shake;
        const Part part=nest?Nest:acid?Flower:Barrel;
        const auto &box=boxes_[part];
        const float width=radius*(nest?2.9f:acid?2.f:2.85f)*(b.walking?.74f:1.f)*(1+.12f*charge);
        const float height=width*(box.max.y-box.min.y)/(box.max.x-box.min.x);
        const auto centre=add(foot,{0,.5f*height,0});
        const float span=std::max(width,height);
        emit(part,centered(centre,yaw,box,span),
             nest?Color{129,74,175,255}:acid?Color{142,225,129,255}:Color{215,120,105,255});

        // Red buds for the scatter, one lime fruit for the lob, or
        // a cluster of violet eggs. A rejected birth only twists the sack.
        const int count=nest?3:acid?1:4;
        const Color cold=nest?Color{207,78,244,255}:acid?Color{172,255,44,255}:Color{255,63,38,255};
        const Color hot=ColorLerp(cold,{255,246,170,255},charge);
        const float fruit=width*(nest?.27f:acid?.48f:.23f)*(1+.62f*charge);
        for(int i=0;i<count;++i) {
            const float angle=yaw+i*2*Pi/count;
            const float reach=width*(nest?.15f:acid?0.f:.3f);
            const float up=height*(nest?.96f:acid?.97f:.72f)+fruit*.1f;
            const auto at=add(foot,rotateY({0,up,reach},angle));
            emit(Stone,centered(at,angle,boxes_[Stone],fruit),hot);
        }
    }
    // Keep the loaded end in the direction locked by the wander controller.
    // The paired cart has two active ends. Only the purple stream variant
    // has a second, independent attack during its walking cycle.
    template<typename Emit> void oreCart(const Enemy &e,const ShotCycle &cycle,Emit emit) const {
        const auto dir=facing(e);
        const float yaw=std::atan2(dir.x,dir.z);
        const auto &box=boxes_[Cart];
        const float span=2.5f*visualRadius(e)*kitFit(e);
        const float scale=span/(box.max.z-box.min.z);
        const float floor=e.position.y-.85f+e.lift*(e.statuses?e.statuses->visualScale:1);
        const Vector3 base{e.position.x,floor-box.min.y*scale,e.position.z};
        const auto state=cast(e);
        const float pull=state.charge();
        float surge=0;
        if(cycle.walkEvent&&e.spitty&&e.spitty->attackFrame<0&&e.state==EnemyState::Ready) {
            const auto &r=*e.spitty;
            const float wait=cycle.walkEvent-r.walkFrame-30*r.clock;
            surge=r.pendingBurst?1.f:wait>0?std::clamp(1-wait/4,0.f,1.f):0.f;
        }
        const float recoil=state.fired?std::max(0.f,1-3*state.recovery):0;
        const auto bed=add(base,{0,(.015f*std::sin(e.animationTime()*19)*std::min(1.f,length(e.velocity)*.2f)
                                  +.035f*pull+.08f*surge-.04f*recoil)*span,0});
        emit(Cart,transform(base,yaw,scale),cycle.paired?Color{134,183,195,255}:
                cycle.walkEvent?Color{130,83,195,255}:Color{200,134,85,255});
        emit(Ore,transform(bed,yaw,scale),ColorLerp(cycle.walkEvent?oreColor:WHITE,{255,176,83,255},surge));
        for(int i=0;i<(cycle.paired?2:1);++i) {
            const auto tip=add(add(bed,{0,box.max.y*scale,0}),mul(dir,(i?-1.f:1.f)*span*(.39f+.045f*pull-.07f*recoil)));
            const auto cold=cycle.walkEvent?Color{198,77,246,255}:cycle.paired?Color{73,226,254,255}:exposedOre;
            emit(Stone,centered(tip,yaw,boxes_[Stone],span*(.23f+.14f*pull)),
                 ColorLerp(cold,{255,249,168,255},pull));
        }
    }
    // The controller is authoritative even on the release frame. A queued
    // shot or slam can wait here indefinitely while the event pool is full.
    struct HatchPose {
        float rise=0,charge=0;
        bool vulnerable=false;
    };
    static HatchPose hatchPose(const Enemy &e,const HostDefinition &p) {
        const auto *h=e.host?&*e.host:nullptr;
        const bool open=h&&h->exposed;
        const bool aiming=h&&h->frame>=0&&!h->fired&&e.state!=EnemyState::Stunned;
        const float t=aiming?h->frame+30*h->clock:0.f;
        const float fraction=std::min(t/std::max(1,p.shootFrame),1.f);
        // Keep the lid seated until the first vulnerable frame. The red
        // variants have no armour, including during their idle cooldown.
        const float lift=open?1.f:aiming&&!p.slam?.12f*std::min(t/std::max(1,p.openFrame),1.f):0.f;
        return {p.armored?lift:.78f+.22f*lift,aiming?.25f+.75f*fraction:0.f,!p.armored||open};
    }
    static float hover(const Enemy &e) {
        return .39f+.075f*std::sin(e.animationTime()*5+float(e.id));
    }
    template<typename Emit> void hatch(const Enemy &e,const HostDefinition &p,Emit emit) const {
        const auto pose=hatchPose(e,p);
        const bool mobile=p.motion==HostMotion::Walk,air=p.motion==HostMotion::Float;
        const float radius=visualRadius(e)*kitFit(e);
        const float yaw=std::atan2(e.facing.x,e.facing.z);
        const auto forward=rotateY({0,0,1},yaw),side=rotateY({1,0,0},yaw);
        const auto foot=add(e.position,{0,-.85f+e.lift+(air?hover(e):0),0});
        const float axle=.58f;
        const auto at=[&](float y,float x=0.f,float z=0.f) {
            return add(foot,mul(add(add(mul(side,x),mul(forward,z)),{0,y,0}),radius));
        };
        // The working lift sits on a Western crate. The moving versions
        // ride on the original spoked wheels, with the rim on the ground.
        const Color iron=air?Color{105,180,215,255}:p.armored?Color{155,173,191,255}:Color{231,110,60,255};
        const float deck=mobile?.36f:0.f;
        if(mobile) {
            const auto &wheel=boxes_[Wheel];
            const auto mid=mul(add(wheel.min,wheel.max),.5f);
            const auto spin=MatrixRotateX(float(e.animationTime())*6);
            const auto local=MatrixMultiply(MatrixTranslate(-mid.x,-mid.y,-mid.z),spin);
            for(float sign:{-1.f,1.f})
                emit(Wheel,MatrixMultiply(local,transform(at(axle,.81f*sign),yaw,
                     2*axle*radius/(wheel.max.y-wheel.min.y))),WHITE);
        }
        emit(Crate,centered(at(deck+.73f),yaw,boxes_[Crate],1.46f*radius),iron);
        const float top=deck+1.46f;
        const float shake=e.host&&e.host->shake&&e.host->frame<0?.08f*std::sin(e.animationTime()*30):0.f;
        const float rise=.83f*pose.rise;
        const auto lid=at(top+.06f+rise,shake);
        emit(Panel,centered(lid,yaw,boxes_[Panel],1.85f*radius),iron);
        float crown=.065f*radius;
        if(p.slam) {
            const auto size=sub(boxes_[Boulder].max,boxes_[Boulder].min);
            const float span=1.6f*radius,half=.5f*span*size.y/std::max(size.x,size.z);
            emit(Boulder,centered(add(lid,{0,half+crown,0}),yaw,boxes_[Boulder],span),
                 {195,163,120,255});
            crown+=2*half;
        }
        if(pose.vulnerable)
            emit(Pot,centered(at(top+rise-.38f),yaw,boxes_[Pot],1.1f*radius),{255,117,63,255});
        // A front latch disappears behind the lid when facing upstage.
        // Set the stone into the crown so every camera yaw sees the state.
        const auto cap=add(lid,{0,crown+.115f*radius,0});
        emit(Stone,centered(cap,yaw,boxes_[Stone],.57f*radius),
             pose.vulnerable?exposedOre:Color{92,177,221,255});
        if(pose.charge<=0)return;
        const auto hot=ColorLerp({235,98,33,255},{255,244,119,255},pose.charge);
        if(p.slam) {
            emit(Stone,centered(at(top+rise+.57f,0,.7f),yaw,boxes_[Stone],(.4f+.41f*pose.charge)*radius),hot);
            return;
        }
        for(const auto v:p.volley) {
            const float angle=std::atan2(v.y,v.x);
            const auto dir=rotateY(forward,-angle*2.15f);
            const auto tip=add(lid,mul(add(mul(dir,.87f),{0,.17f,0}),radius));
            emit(Stone,centered(tip,yaw-angle,boxes_[Stone],(.2f+.17f*pose.charge)*radius),hot);
        }
    }
    template<typename Emit> void visit(const Enemy &e,Emit emit) const {
        const auto *o=canyonCast::outfit(e.monster);
        if(trailProp(e.monster)||(o&&o->fixed())||collapsed(e)) {
            trailBody(e,emit);
            return;
        }
        if(isFreight(e)) {
            freight(e,emit);
            return;
        }
        if(const auto *p=hostRule(e)) {
            hatch(e,*p,emit);
            return;
        }
        if(e.monster.type==31||e.monster.type==243) {
            if(const auto *cycle=rangedRule(e.monster))oreCart(e,*cycle,emit);
            return;
        }
        if(const auto *b=bloom(e)) {
            blossom(e,*b,add(e.position,{0,-.85f+e.lift,0}),emit);
            return;
        }
        if(const auto *rule=millRule(e)) {
            mill(e,*rule,emit);
            return;
        }
        const float yaw=std::atan2(e.facing.x,e.facing.z);
        const auto foot=add(e.position,{0,-.85f+.015f,0});
        if(e.monster==monsterId(840)) {
            // Hop height already lives in position.y, including the landing.
            const auto &box=boxes_[Stone];
            const auto span=sub(box.max,box.min);
            const float width=1.6921f*visualRadius(e);
            auto at=foot;
            at.y+=.5f*span.y*width/std::max({span.x,span.y,span.z});
            emit(Stone,centered(at,yaw,box,width),exposedOre);
            return;
        }
        if(e.monster==monsterId(39,22)) {
            // This child is its own moving body. The simulation changes its
            // heading on the return trip, independently of the parent.
            const auto &cart=boxes_[Cart];
            const auto scale=1.477145f*visualRadius(e)/(cart.max.z-cart.min.z);
            const auto wheels=add(e.position,{0,-.85f+.000286425f-cart.min.y*scale,0});
            emit(Cart,transform(wheels,yaw,scale),{96,62,54,255});
            const auto light=add(wheels,{0,(cart.max.y+.07f)*scale,0});
            emit(Lantern,centered(light,yaw,boxes_[Lantern],.94f*scale),{255,177,76,255});
            emit(Stone,centered(light,yaw,boxes_[Stone],.36f*scale),{255,176,68,255});
        } else if(e.rockSpider) {
            shell(e,emit);
        } else if(e.monster==monsterId(310,1)) {
            const auto &piece=*e.leperFlesh;
            const float spin=(piece.flip?-1.f:1.f)*(piece.shape*Pi/3+.18f*std::sin(piece.animation*2*Pi));
            const float width=visualRadius(e)*(1.686f+.08f*std::sin(piece.animation*2*Pi));
            emit(Stone,centered(e.position,spin,boxes_[Stone],width),oreColor);
        } else if(e.segmentedEncounter) {
            const bool shell=e.monster.variant==3;
            const Color accent=shell?Color{166,225,255,255}:Color{255,201,125,255};
            const bool armored=e.segmentArmor>0;
            if(e.segmentHead) {
                // A promoted segment immediately takes the lead. The shell
                // lead is invulnerable even when the tail has lost its ore.
                const float length=boxes_[Engine].max.z-boxes_[Engine].min.z;
                emit(Engine,transform(foot,yaw,2.85f*e.radius/length),armored||shell?accent:Color{255,88,62,255});
            } else {
                const auto t=transform(foot,yaw,2.15f*e.radius/(boxes_[Cart].max.z-boxes_[Cart].min.z));
                emit(Cart,t,armored?accent:Color{255,92,55,255});
                if(armored)emit(Ore,t,shell?Color{168,228,255,255}:WHITE);
            }
        } else if(e.monster.type==68) {
            const auto t=centered(e.position,yaw,boxes_[Lamp],2.22f*e.radius);
            emit(Lamp,t,e.monster.variant==11?Color{180,255,156,255}:WHITE);
        } else if(riding(e)) {
            const float length=boxes_[Cart].max.z-boxes_[Cart].min.z;
            emit(Cart,transform({e.position.x,floorY(e),e.position.z},yaw,2.12f*e.radius/length),e.monster.variant==1?Color{255,180,90,255}:WHITE);
        } else if(e.monster==monsterId(809)) {
            const float width=1.72f*e.radius;
            emit(Crate,centered(add(foot,{0,width*.5f,0}),yaw,boxes_[Crate],width),WHITE);
            emit(Bundle,centered(add(foot,{0,width+.25f,0}),yaw,boxes_[Bundle],.85f),WHITE);
        }
    }
    template<typename Emit> void tail(const Enemy &e,Emit emit) const {
        // Use the physical weak point even when the tail bone swings out
        // of line during the run cycle.
        const auto tip=add(e.position,mul(unit(horizontal(e.facing)),-tailOffset_*e.radius));
        const auto yaw=std::atan2(e.facing.x,e.facing.z);
        emit(Tail,centered(tip,yaw,boxes_[Tail],2*tailRadius_*e.radius),{255,86,143,255});
    }
    // These are the collision samples from the controller. A tether can
    // extend past the flying body, so include it in the shadow bounds too.
    template<typename Emit> void tether(const Enemy &e,Emit emit) const {
        if(!e.linkedHead)return;
        for(int i=0;i<e.linkedHead->neckCount;++i)
            emit(Stone,centered(e.linkedHead->neckPoints[i],i*Pi*.5f,boxes_[Stone],
                 2.4f*e.linkedHead->neckRadius),{190,140,75,255});
    }
    template<typename Emit> void equipment(const Enemy &e,const canyonCast::Outfit &o,const SkinnedModel &model,
                                            Vector3 position,float scale,Emit emit) const {
        using canyonCast::Gear;
        if(o.gear==Gear::Chain)return tether(e,emit);
        const auto direction=facing(e);
        const auto forward=unit(horizontal(direction));
        const auto yaw=std::atan2(direction.x,direction.z);
        const float u=visualRadius(e)/o.radius*.6f;
        const auto gear=[&](Part id,Vector3 pivot,float x,float y,float z,float size,Color color) {
            const auto p=add(pivot,rotateY(mul({x,y,z},u),yaw));
            emit(id,centered(p,yaw,boxes_[id],size*u),color);
        };
        if(o.gear==Gear::Eggs) {
            const auto pivot=model.jointPosition("joint2",{},position,direction,scale);
            if(pivot)for(int n=-1;n<=1;++n)
                gear(Stone,*pivot,n*.31f,.57f-std::abs(n)*.15f,-.21f,.54f,{255,226,156,255});
            return;
        }
        if(o.gear==Gear::Box&&!o.coat()) {
            const auto pivot=model.jointPosition("Tail2_M",{},position,direction,scale);
            if(pivot)gear(Powder,*pivot,0,.5f,0,1.20f,WHITE);
            return;
        }
        const auto hand=model.jointPosition("Hand_R",{},position,direction,scale);
        const auto neck=model.jointPosition("Neck",{},position,direction,scale);
        if(!hand||!neck)return;
        if(o.gear==Gear::Mask) {
            const bool open=e.faceless&&e.faceless->frame>=0;
            gear(Skull,*neck,0,open?.56f:.29f,.42f,1.63f,open?Color{235,144,61,255}:WHITE);
        } else if(o.gear==Gear::Shield) {
            const bool wide=e.creature&&e.creature->inflated;
            gear(Panel,*neck,0,-.63f,.44f,wide?1.74f:1.3f,wide?Color{255,152,55,255}:WHITE);
        } else if(o.gear==Gear::Box) {
            gear(Powder,*neck,0,-.46f,-.54f,1.14f,WHITE);
        } else if(o.gear==Gear::Jug) {
            gear(Pot,*hand,0,-.23f,.16f,1.14f,o.tint);
        } else if(o.gear==Gear::Bones) {
            for(float sign:{-1.f,1.f})gear(Bone,*neck,sign*.55f,0,0,.98f,WHITE);
        } else {
            const bool hive=o.gear==Gear::Hive;
            const auto pack=hive?add(*neck,mul(forward,-.6f*u)):*hand;
            gear(Nest,pack,0,hive?-.47f:-.22f,0,hive?1.55f:1.13f,o.tint);
            const auto charge=trailCast(e);
            if(!charge.fired&&e.monster.type!=16) {
                const float f=charge.charge();
                gear(Stone,pack,0,.21f+.46f*f,.4f*f,.5f+.33f*f,hive?Color{255,190,43,255}:o.tint);
            }
        }
    }
    template<typename Emit> void attachments(const Enemy &e,const SkinnedModel &model,Vector3 position,float scale,Emit emit) const {
        const auto direction=facing(e);
        const float yaw=std::atan2(direction.x,direction.z);
        const auto forward=unit(horizontal(direction));
        if(const auto *o=canyonCast::outfit(e.monster))return equipment(e,*o,model,position,scale,emit);
        const float radius=visualRadius(e)*kitFit(e);
        const auto id=e.monster;
        if(keeper(id)||id==monsterId(16)) {
            // The bag moves with the hand. On a birth frame the contents
            // disappear only once the spawn has been accepted.
            const auto palm=model.jointPosition("Hand_R",{},position,direction,scale);
            if(!palm)return;
            const auto charge=trailCast(e);
            const auto bag=add(*palm,{0,-.22f*radius,0});
            const Color tint=id.type==16?Color{153,124,96,255}:id.variant?Color{79,194,225,255}:Color{245,175,63,255};
            emit(Nest,centered(bag,yaw,boxes_[Nest],1.16f*radius),tint);
            if(keeper(id)&&!charge.fired) {
                const float f=charge.charge();
                const auto top=add(*palm,mul(add(mul(forward,.37f*f),{0,.23f+f*.42f,0}),radius));
                emit(Stone,centered(top,yaw,boxes_[Stone],(.44f+.32f*f)*radius),tint);
            }
            return;
        }
        if(doubleCoat(id)) {
            if(!e.mirror||!(e.mirror->pending||e.mirror->shootFrame>0))return;
            const auto palm=model.jointPosition("Hand_R",{},position,direction,scale);
            if(palm)emit(Stone,centered(*palm,yaw,boxes_[Stone],.63f*radius),{255,176,107,255});
            return;
        }
        if(swift(id)) {
            const auto release=trailCast(e);
            const bool dash=e.baby&&(e.baby->phase==BabyPhase::DashStart||e.baby->phase==BabyPhase::Dashing);
            const float f=dash?1.f:release.charge();
            if(f<=0)return;
            const auto head=model.jointPosition("Head_M",{},position,direction,scale);
            if(head)emit(Stone,centered(add(*head,mul(forward,.53f*radius)),yaw,boxes_[Stone],
                         radius*(.48f+f*.37f)),dash?Color{255,88,34,255}:Color{103,213,255,255});
            return;
        }
        if(id.type==25&&(id.variant==3||id.variant==4)) {
            const auto tail=model.jointPosition("Tail2_M",{},position,direction,scale);
            if(!tail)return;
            if(id.variant==4) {
                emit(Skull,centered(*tail,yaw,boxes_[Skull],1.46f*radius),WHITE);
            } else {
                const float turn=id.subtype?Pi*.25f:0;
                for(int n=0;n<4;++n) {
                    const auto a=turn+n*Pi*.5f;
                    auto tip=add(*tail,rotateY(mul({0,.16f,.48f},radius),a));
                    emit(Stone,centered(tip,a,boxes_[Stone],.41f*radius),{255,94,23,255});
                }
            }
            return;
        }
        if(e.monster==monsterId(279)) {
            // The mask rides on the running spider, including on an incline.
            // joint2 is the spider's thorax, parent of all eight legs.
            const auto back=model.jointPosition("joint2",{},position,direction,scale);
            if(back)emit(Skull,centered(add(*back,add(mul(forward,.30f*radius),{0,.73f*radius,0})),yaw,boxes_[Skull],2.65f*radius),maskTint);
            return;
        }
        if(e.monster.type==56||e.monster.type==26) {
            const float charge=cast(e).charge();
            if(charge<=0)return;
            const auto head=model.jointPosition("Head_M",{},position,direction,scale);
            if(!head)return;
            const bool triple=e.monster.type==56;
            const bool homing=e.monster==monsterId(26,2);
            const auto color=e.flash>0?(homing?Color{141,36,255,255}:Color{255,95,21,255}):
                                      (homing?Color{237,148,255,255}:Color{255,207,80,255});
            for(int i=triple?-1:0;i<=(triple?1:0);++i) {
                const auto point=add(*head,mul(rotateY(forward,i*.61f),radius*(.37f+.29f*charge)));
                emit(Stone,centered(point,yaw,boxes_[Stone],radius*(triple?.42f:.67f)*(.55f+charge*.55f)),color);
            }
            return;
        }
        if(const auto *b=bloom(e)) {
            const auto back=model.jointPosition("BackA_M",{},position,direction,scale);
            if(back)blossom(e,*b,add(*back,{0,.06f*radius,0}),emit);
            return;
        }
        if(e.monster.type==41) {
            // Simulation snaps the armour axis to the same cardinal facing
            // used to reject a hit. Only the original body has exposed ore.
            const auto chest=model.jointPosition("Spine_03",{},position,direction,scale);
            if(!chest)return;
            const auto &b=boxes_[Panel];
            const auto mid=mul(add(b.max,b.min),.5f);
            const auto local=MatrixMultiply(MatrixTranslate(-mid.x,-mid.y,-mid.z),MatrixRotateX(Pi*.5f));
            const float size=1.24f*radius/(b.max.x-b.min.x);
            const auto variant=e.monster.variant;
            const bool mirror=variant==4&&e.maskArmor&&e.maskArmor->turnGrace<=0;
            const Color tint=mirror?Color{105,232,255,255}:variant==1?Color{255,180,104,255}:WHITE;
            auto plate=[&](float side) {
                auto p=add(*chest,mul(forward,side*.47f*radius));
                p.y-=radius*(variant==3?.29f:.13f);
                emit(Panel,MatrixMultiply(local,transform(p,yaw,size)),tint);
            };
            plate(1);
            if(variant==3)plate(-1);
            else {
                const auto back=sub(*chest,mul(forward,.48f*radius));
                emit(Stone,centered(back,yaw,boxes_[Stone],radius*(variant==2?1.06f:.83f)),exposedOre);
            }
            return;
        }
        if(e.rockSpider) {
            shell(e,emit);
            return;
        }
        if(husk(e)) {
            const auto back=model.jointPosition("BackA_M",{},position,direction,scale);
            if(!back)return;
            const auto side=Vector3{forward.z,0,-forward.x};
            const Color tint=e.monster.type==871?Color{83,173,182,255}:
                e.monster.variant?Color{131,99,169,255}:Color{213,129,69,255};
            // Two clay vessels ride on the same joint. They leave with
            // the parent when the simulation spawns the two small bodies.
            for(float sign:{-1.f,1.f}) {
                const auto centre=add(*back,mul(add(mul(side,sign*.42f),{0,.45f,0}),radius));
                emit(Pot,centered(centre,yaw,boxes_[Pot],.83f*radius),tint);
            }
            return;
        }
        if(spurred(e)) {
            const int v=e.monster.variant;
            const bool dark=v==1;
            const auto centre=add(position,{0,.88f*radius,0});
            const bool armed=e.state==EnemyState::Windup;
            const Color core=e.monster.type==872?Color{61,41,20,255}:dark?Color{43,22,66,255}:
                v==2?Color{32,57,25,255}:v==3?Color{155,73,4,255}:Color{103,20,26,255};
            emit(Stone,centered(centre,yaw,boxes_[Stone],1.44f*radius),core);
            // The outer stones show the firing axes, even while the legs
            // turn. Light them for the whole native windup.
            const auto [count,offset]=volleys_[e.monster.type==872?4:v];
            for(int i=0;i<count;++i) {
                const float a=2*Pi*i/count+offset;
                const auto spur=add(centre,rotateY({0,.12f*radius,.67f*radius},a));
                emit(Tail,centered(spur,a,boxes_[Tail],(armed?.58f:.44f)*radius),
                     armed?Color{255,201,87,255}:ColorBrightness(core,.085f));
            }
            return;
        }
        if(e.monster.type==39) {
            const auto neck=model.jointPosition("Neck",{},position,direction,scale);
            if(!neck)return;
            const auto v=e.monster.variant;
            const auto light=add(*neck,{0,.32f*radius,0});
            const auto charge=windup(e);
            emit(Lantern,centered(light,yaw,boxes_[Lantern],1.34f*radius),v==2?Color{255,185,88,255}:WHITE);
            const Color flame=v==2?Color{245,136,35,255}:Color{204,51,39,255};
            emit(Stone,centered(light,yaw,boxes_[Stone],.45f*radius),ColorLerp(flame,WHITE,charge));
            if(!e.vis || e.vis->attackFrame<0 || e.vis->fired)return;
            const int count=v==1?2:v==3?4:1;
            const auto side=Vector3{-forward.z,0,forward.x};
            const Vector3 lanes[]{forward,mul(forward,-1),side,mul(side,-1)};
            for(int i=0;i<count;++i) {
                const auto tip=add(*neck,mul(add(mul(lanes[i],.44f+.3f*charge),{0,-.44f,0}),radius));
                const Color start=v==2?Color{224,133,42,255}:Color{162,38,51,255};
                emit(Stone,centered(tip,yaw,boxes_[Stone],radius*(.54f+.34f*charge)),
                     ColorLerp(start,{255,246,152,255},charge));
            }
            return;
        }
        if(pitcher(e)) {
            if(e.lob&&e.lob->fired)return;
            const auto palm=model.jointPosition("Hand_R",{},position,direction,scale);
            if(!palm)return;
            const auto part=vessel(e);
            const Color tint=part==Barrel?Color{60,179,213,255}:part==Pot?Color{161,205,76,255}:Color{255,142,36,255};
            emit(part,centered(*palm,yaw,boxes_[part],radius*(part==Lantern?1.03f:.84f)),tint);
            return;
        }
        if(thrower(e)||e.monster==monsterId(278)) {
            // The Western skull lies flat in the scenery pack. Turn the
            // muzzle down and mount it on the moving collar of the same rig.
            if(const auto neck=model.jointPosition("Neck",{},position,direction,scale)) {
                const bool split=e.monster.type==278;
                const auto at=add(*neck,mul(add(mul(forward,.14f),{0,split?.171525f:.35f,0}),radius));
                const auto box=boxes_[Skull];
                const auto mid=mul(add(box.min,box.max),.5f);
                const auto local=MatrixMultiply(MatrixTranslate(-mid.x,-mid.y,-mid.z),MatrixRotateX(1.34f));
                emit(Skull,MatrixMultiply(local,transform(at,yaw,(split?1.5f:1.8f)*radius/(box.max.x-box.min.x))),
                     split?maskTint:e.monster.type==277?Color{102,76,151,255}:Color{115,105,78,255});
            }
            if(thrower(e)&&e.state==EnemyState::Windup)
                if(const auto hand=model.jointPosition("Hand_R",{},position,direction,scale))
                    emit(Bone,centered(*hand,yaw+1.4f,boxes_[Bone],1.2f*radius),WHITE);
            return;
        }
        if(e.monster.type==310) {
            // The four forms carry four through one pieces. On the last
            // release the controller removes the body or changes its identity.
            const auto back=model.jointPosition("Spine_03",{},position,e.facing,scale);
            if(!back)return;
            const auto side=Vector3{forward.z,0,-forward.x};
            const float shake=e.leper&&e.leper->transition>0?.09f*std::sin(e.animationTime()*55):0;
            for(int i=e.monster.subtype;i<4;++i) {
                const auto at=add(*back,mul(add(add(mul(side,(i&1?.42f:-.42f)+shake),mul(forward,-.41f)),
                                               {0,i<2?.34f:-.19f,0}),radius));
                emit(Stone,centered(at,yaw+(i&1?-.3f:.3f),boxes_[Stone],.74f*radius),oreColor);
            }
            return;
        }
        if(e.monster.type==25||e.monster.type==819) {
            // The abdomen moves independently of the wing tips. Keep the
            // load seated on it and clear of the legs in the overhead view.
            const auto back=model.jointPosition("Tail2_M",{},position,e.facing,scale);
            if(!back)return;
            const bool crate=e.monster.type==25;
            const auto part=crate?Powder:Bundle;
            const auto at=add(*back,{0,(crate?.5f:.42f)*radius,0});
            emit(part,centered(at,yaw,boxes_[part],radius*(crate?1.20f:1.88f)),WHITE);
            return;
        }
        if(e.monster==monsterId(23,3)) {
            tail(e,emit);
            return;
        }
        const bool lanterns=e.monster.type==68;
        const bool carrying=riding(e)&&e.monster.variant==0&&e.state==EnemyState::Windup&&e.bossAttack!=4&&e.bossAttack!=5;
        if(!lanterns&&!carrying)return;
        for(int i=0;i<2;++i) {
            if(lanterns ? (e.bossParts&(1u<<i))!=0 : i!=0)continue;
            const auto palm=model.jointPosition(i?"Hand_L":"Hand_R",{},position,e.facing,scale);
            if(!palm)continue;
            const auto size=lanterns?.82f*e.radius:.66f;
            const auto at=add(*palm,{0,lanterns?-size*.36f:.1f,0});
            const auto part=lanterns?Lamp:Bundle;
            emit(part,centered(at,std::atan2(e.facing.x,e.facing.z),boxes_[part],size),WHITE);
        }
    }
    // A material copy isolates one actor's hit flash from the next draw.
    auto draw(Shader shader,Texture2D shadow,Color tint,bool solid,bool keepCargo=false,int housingLight=-1,bool keepSignal=false) const {
        return [this,shader,shadow,tint,solid,keepCargo,housingLight,keepSignal](Part id,Matrix t,Color color) mutable {
            // Mills and hatches emit coloured cues last. Only grade the housing.
            if(housingLight>=0&&id==Stone) {
                constexpr float clear=0;
                SetShaderValue(shader,housingLight,&clear,SHADER_UNIFORM_FLOAT);
                housingLight=-1;
            }
            // The ore and weak spot use the gameplay accent over the
            // faceted mesh. Their colour survives a champion palette swap.
            const bool accent=id==Tail||id==Stone;
            const bool cargo=keepCargo&&(id==Powder||id==Bundle||id==Skull||id==Bone||id==Lantern||id==Pot||id==Panel||id==Flower||id==Barrel||id==Nest);
            if(accent||cargo)color.a=tint.a;
            // Damage still flashes on the body while a live attack cue
            // keeps its own colour, even if a shot is waiting for capacity.
            const auto material=solid&&!(keepSignal&&id==Stone)?tint:(accent||cargo)?color:ColorTint(color,tint);
            parts_[id].draw(t,shader,shadow,material,solid||accent);
        };
    }
    auto include(Box &box) const {
        return [this,&box](Part id,Matrix t,Color) {
            const auto b=boxes_[id];
            for(int i=0;i<8;++i) {
                const auto p=Vector3Transform({i&1?b.max.x:b.min.x,i&2?b.max.y:b.min.y,i&4?b.max.z:b.min.z},t);
                box.min=Vector3Min(box.min,p);box.max=Vector3Max(box.max,p);
            }
        };
    }
    Box bounds(const Enemy &e) const {
        Box result{{1e6f,1e6f,1e6f},{-1e6f,-1e6f,-1e6f}};
        visit(e,include(result));
        // Rotating the wheel's square AABB puts its corners below the
        // road. Only the circular rim reaches the ground.
        if(e.monster.type==44||(trailProp(e.monster)&&(e.monster.type==40||e.monster.type==57)))
            result.min.y=ground(e);
        if(const auto *p=hostRule(e);p&&p->motion==HostMotion::Walk)
            result.min.y=e.position.y-.85f+e.lift;
        return result;
    }
};
}
