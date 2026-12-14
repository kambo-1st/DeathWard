#include "combat/Simulation.hpp"
#include "combat/SourceTime.hpp"
#include "world/CanyonLandings.hpp"
#include "world/DungGeometry.hpp"

namespace dw {
void Simulation::updateBuzzFly(Enemy &e,float dt) {
    auto p=*content->buzzFly(e.monster);
    const bool tuned=tunedPooter(e), attack=tunedAttackFly(e);
    const bool full=e.monster==monsterId(249);
    const bool fullSkatole=full&&!e.friendly&&itemStacks(ItemKey{"isaac",ItemKind::Collectible,9})>0;
    if(tuned) {
        const float authoredScale=p.scale;
        p.scale=GaperMovementScale;
        p.pursuit*=pooterTuning->movement;p.jitter*=pooterTuning->movement;p.edge*=pooterTuning->movement;
        p.speedCap*=p.scale/authoredScale*pooterTuning->movement;
        if(p.shot) {
            p.shot->range*=p.scale/authoredScale;
            p.shot->speed*=p.scale/authoredScale*pooterTuning->shotSpeed;
            p.shot->cooldownFrames=std::max(1,int(std::round(p.shot->cooldownFrames*pooterTuning->attackInterval)));
        }
    }
    if(attack) {
        const float authoredScale=p.scale;
        p.scale=GaperMovementScale;
        p.jitter*=*attackFlyMovementMultiplier;p.edge*=*attackFlyMovementMultiplier;
        p.speedCap*=p.scale/authoredScale * *attackFlyMovementMultiplier;
    }
    if(e.dukeChild||full)p.scale=GaperMovementScale;
    if(full){p.jitter*=fullFlyTuning.movement;p.edge*=fullFlyTuning.movement;}
    const float motionScale=p.scale*30*(e.dukeChild?dukeTuning.flySpeed:1);
    if(!e.buzz)e.buzz=BuzzFlyRuntime{};
    auto &r=*e.buzz;
    auto requestContactDeath=[&] {
        if(std::any_of(queue_.begin(),queue_.end(),[&](const auto &event){return event.type==EventType::Damage&&event.target==e.id&&event.execution;}))return;
        Event death;death.type=EventType::Damage;death.target=e.id;death.position=e.position;
        death.damage=e.hp+1;death.execution=true;death.context.sourceEntity=e.id;queueRoot(death);
    };
    // A full queue must not let an already spent contact fly resume pursuit.
    if(e.selfDetonated){requestContactDeath();return;}
    if(!r.initialized) {
        r.tick=uint64_t(std::max(0.,std::floor((stats.duration-dt)*30+.00001)));
        r.momentum=mul(horizontal(e.velocity),1/motionScale);r.initialized=true;
    }
    r.momentum=mul(horizontal(e.velocity),1/motionScale);
    e.age+=dt;e.flash=std::max(0.f,e.flash-dt);e.fireContactCooldown=std::max(0.f,e.fireContactCooldown-dt);
    const bool suppressed=p.suppressor&&!e.friendly&&itemStacks(*p.suppressor)>0;
    const bool itemMorph=p.morphItem&&!e.friendly&&itemStacks(*p.morphItem)>0;
    if(!suppressed&&!tuned) {
        e.cooldown=std::max(0.f,e.cooldown-dt);
        // A source delay such as 63 frames must not miss the next seven-frame
        // acquisition check because repeated float subtraction leaves dust.
        if(e.cooldown<.00001f)e.cooldown=0;
    }
    e.lift=0;
    if(e.state==EnemyState::Stunned) {
        if(tuned&&!suppressed)e.cooldown=std::max(0.f,e.cooldown-dt);
        r.attackFrame=-1;r.fired=false;r.clock=0;r.momentum={};e.velocity={};e.stateTime-=dt;
        if(e.stateTime<=0)e.state=EnemyState::Ready;
        return;
    }
    const int sourceUpdates=sourceControllerUpdates(r.clock,dt,tuned||attack||full||bool(e.dukeChild)||(nativeBurstWanderReview&&e.monster==monsterId(14)));
    for(int sourceUpdate=0;sourceUpdate<sourceUpdates;++sourceUpdate) {++r.tick;
        if(r.healingTicks>0) {
            e.hp=std::min(e.maxHp,e.hp+e.maxHp/float(r.healingDivisor));--r.healingTicks;
        }
        if(itemMorph) {
            const auto *body=content->monster(p.itemMorph);
            e.monster=p.itemMorph;e.maxHp=content->monsterHealth(p.itemMorph,arena.profile.sourceStage);
            e.hp=std::min(e.hp,e.maxHp);e.radius=body->radius;
            e.cooldown=0;e.state=EnemyState::Ready;e.stateTime=0;e.path.clear();e.pathTime=0;e.behavior={};
            r.attackFrame=-1;r.fired=false;r.target={};r.targetReady=false;r.wander={};
            // Morph preserves identity, remaining HP, momentum and the live-
            // summon contact flag. It is not a death or a new reward source.
            return;
        }
        if(p.morphChance&&combatRng.bounded(unsigned(p.morphChance))==0) {
            // The native test checks grid type, including its destroyed remnant.
            // Hurt may do nothing to a spent pile; morphing does not depend on it.
            for(auto &prop:arena.breakables)if(prop.kind==BreakableKind::Dung&&prop.room==room&&
                e.position.x>=prop.bounds.min.x&&e.position.x<prop.bounds.max.x&&
                e.position.z>=prop.bounds.min.z&&e.position.z<prop.bounds.max.z) {
                hitBreakable(prop,1,false);
                const auto *body=content->monster(p.morph);
                e.monster=p.morph;e.hp=e.maxHp=content->monsterHealth(p.morph,arena.profile.sourceStage);
                e.radius=body->radius;e.cooldown=0;e.state=EnemyState::Ready;e.stateTime=0;
                e.path.clear();e.pathTime=0;e.behavior={};r.attackFrame=-1;r.fired=false;r.wander={};
                // Keep actor identity, realized momentum and reward accounting.
                // The new shooter's first update is the next fixed tick.
                particleEffect(ParticleEffect::Dirt,e.position,{0,1,0},.4f);return;
            }
        }
        float friction=1;
        if(p.shot) {
            const auto &s=*p.shot;
            if(r.attackFrame>=0) {
                if(r.attackFrame<s.shootFrame||r.fired||suppressed)++r.attackFrame;
                // An item acquired during the animation consumes its Shoot
                // event silently. Removing the item must not replay that event.
                if(suppressed&&r.attackFrame>=s.shootFrame)r.fired=true;
                if(r.attackFrame==s.shootFrame&&!r.fired&&!suppressed) {
                    const auto queued=std::count_if(queue_.begin(),queue_.end(),[](const auto &event){return event.type==EventType::Shot;});
                    const size_t count=!p.volley.empty()?p.volley.size():(p.paired?2:1);
                    // Reserve the whole volley before any member is queued;
                    // each root event also needs a chain slot.
                    if(queue_.size()+count<=limits.queuedEvents&&projectiles.size()+size_t(queued)+count<=limits.projectiles&&limits.eventsPerChain>0) {
                        // Retain 3D aiming for elevated canyon flyers. Flat
                        // encounters use the verified native planar direction.
                        auto aim=unit(sub(player.position,e.position));if(length(aim)<.001f)aim=e.facing;
                        for(size_t i=0;i<count;++i) {
                            auto velocity=mul(aim,tuned&&r.attackShotSpeed>0?r.attackShotSpeed:s.speed);
                            if(p.paired||!p.volley.empty()) {
                                const auto v=p.volley.empty()?Vector2{p.pairForward,i==0?p.pairSide:-p.pairSide}:p.volley[i];
                                velocity={s.speed*(v.x*aim.x-v.y*aim.z),velocity.y,
                                          s.speed*(v.x*aim.z+v.y*aim.x)};
                            }
                            Event shot;shot.hostile=true;shot.context.sourceEntity=e.id;
                            shot.position=shot.origin=e.position;shot.direction=unit(velocity);
                            shot.speed=length(velocity);shot.damage=s.damage;shot.projectileLife=s.life;
                            shot.projectileRadius=p.shotRadius;shot.projectileSplit=p.impactSplit;
                            shot.pooterFlight=tuned;
                            if(p.impactSplit)shot.projectileKind=ProjectileKind::SplitShot;
                            queueRoot(shot);
                        }
                        r.fired=true;audioCues.push(AudioCueKind::MonsterAttack,e.position);
                    }
                }
                if(r.attackFrame>=s.attackFrames){r.attackFrame=-1;r.fired=false;e.state=EnemyState::Ready;e.stateTime=0;}
                else {e.state=EnemyState::Windup;e.stateTime=float(s.attackFrames-r.attackFrame)/30;}
            }
            if(!suppressed&&r.attackFrame<0&&e.cooldown<=1e-6f&&(r.tick+e.id)%unsigned(s.checkFrames)==0&&
                planarDistance(e.position,player.position)<s.range&&arena.sight(e.position,player.position)) {
                r.attackFrame=0;r.fired=false;e.state=EnemyState::Windup;e.stateTime=float(s.attackFrames)/30;
                e.cooldown=float(s.cooldownFrames)/30;e.target=player.position;
                if(tuned){r.attackShotSpeed=s.speed;r.attackIntervalMultiplier=pooterTuning->attackInterval;}
                audioCues.push(AudioCueKind::Warning,e.position);
            }
            if(!suppressed&&e.cooldown>0){
                friction*=p.cooldownRetention;r.wander=mul(r.wander,p.cooldownWander);
                // Native Pooter checks acquisition first, then decrements its
                // delay (including the update that starts an attack).
                if(tuned){e.cooldown=std::max(0.f,e.cooldown-1.f/30);if(e.cooldown<.00001f)e.cooldown=0;}
            }
        }
        if(p.chase) {
            const auto &c=*p.chase;
            if(r.tick%unsigned(c.targetFrames)==0){r.target=player.position;r.targetReady=true;}
            if(r.targetReady&&r.tick%unsigned(c.forceFrames)==0) {
                auto delta=mul(horizontal(sub(r.target,e.position)),1/p.scale);
                if(full) {
                    r.momentum=add(r.momentum,mul(fullFlyPursuit(delta,fullSkatole),fullFlyTuning.movement*e.championSpeed/friction));
                } else {
                delta.z*=c.axisScale;
                if(e.dukeChild&&e.dukeChild->cohort) {
                    const auto *parent=findEnemy(e.dukeChild->parent);
                    if(parent&&parent->alive)delta=mul(delta,.2f);
                    else {e.dukeChild->cohort=false;e.dukeChild->parent=0;}
                }
                if(r.diesOnContact)friction*=r.contactRetention;
                const float distance=length(delta);
                if(distance>c.deadzone)r.momentum=add(r.momentum,mul(unit(delta),std::min((distance-c.deadzone)*c.gain,c.force)*e.championSpeed*(attack?*attackFlyMovementMultiplier:1.f)/friction));
                }
            }
        // Ordinary Fly/Pooter discard their temporary dung-search target. Their
        // actual pursuit is an intermittent impulse, not a path-following chase.
        } else if(combatRng.bounded(unsigned(p.pursuitChance))==0)
            r.momentum=add(r.momentum,mul(unit(horizontal(sub(player.position,e.position))),p.pursuit*e.championSpeed));
        if(full) {
            // Native grid impact supplies an outward collision vector. Canyon
            // flight supplies the rejected velocity; RNG remains the DW stream.
            if(length(r.fullFlyWallNormal)>.001f&&combatRng.bounded(3)==0)
                r.fullFlyRecoil=mul(unit(r.fullFlyWallNormal),-2-combatRng.real(0,1.5f));
            r.fullFlyWallNormal={};
            r.momentum=add(r.momentum,mul(fullFlyRecoil(r.fullFlyRecoil),fullFlyTuning.movement*e.championSpeed/friction));
        }
        if(r.tick%4==1)
            r.wander=mul(add(r.wander,rotateY({p.jitter,0,0},combatRng.real(0,2*Pi))),p.jitterRetention);
        if(r.tick%3==2) {
            const auto &bounds=arena.rooms[size_t(room)].bounds;
            const float margin=std::min(p.edgeMargin,std::min(bounds.max.x-bounds.min.x,bounds.max.z-bounds.min.z)*.25f);
            const bool sourceRoom=nativeBurstWanderReview&&e.monster==monsterId(14)&&
                std::abs(bounds.min.x)<.001f&&std::abs(bounds.min.z)<.001f&&
                std::abs(bounds.max.x-26)<.001f&&std::abs(bounds.max.z-14)<.001f;
            // Source normal room is x60..580/y140..420; edge thresholds
            // x80/540/y230/420. Preserve those offsets in adapted canyon rooms.
            const float left=sourceRoom?1:bounds.min.x+(tuned?20*p.scale:margin),right=sourceRoom?24:bounds.max.x-(tuned?40*p.scale:margin);
            const float top=sourceRoom?4.5f:bounds.min.z+(tuned?90*p.scale:margin),bottom=sourceRoom?14:bounds.max.z-(tuned?0:margin);
            if(e.spawnerType!=67) {
            if(e.position.x<left)r.wander.x+=p.edge;
            else if(e.position.x>right)r.wander.x-=p.edge;
            if(e.position.z<top)r.wander.z+=p.edge;
            else if(e.position.z>bottom)r.wander.z-=p.edge;
            }
            // AddVelocity divides its impulse by current friction before the
            // common movement update applies friction. Pooter's cooldown slows
            // existing momentum without suppressing the same-frame buzz force.
            r.momentum=add(r.momentum,mul(r.wander,2*e.championSpeed/friction));friction*=p.retention;
        }
        r.momentum=mul(r.momentum,friction);
    }
    auto velocity=mul(r.momentum,motionScale);
    if(!full&&!e.dukeChild&&length(velocity)>p.speedCap)velocity=mul(unit(velocity),p.speedCap);
    const auto previous=e.position;
    moveMonster(e,velocity,dt);
    if(full&&length(sub(velocity,e.velocity))>.01f)r.fullFlyWallNormal=sub(velocity,e.velocity);
    r.momentum=mul(horizontal(e.velocity),1/motionScale);
    if(length(horizontal(e.velocity))>.001f)e.facing=unit(horizontal(e.velocity));
    if(r.attackFrame>=0&&!r.fired)e.target=player.position;
    // Preserve vertical separation and test relative motion, including dodges.
    // Fly/Pooter are harmless; a morphed live Hive child still expires on touch.
    if(!e.friendly&&(p.chase||r.diesOnContact)&&
       segmentSphere(sub(previous,playerStepStart_),sub(e.position,player.position),{},e.radius+.48f)<=1&&
       arena.sight(e.position,player.position)) {
        if(p.chase&&!itemMorph&&!fullSkatole){Context source;source.sourceEntity=e.id;hurtPlayer(p.chase->contact,source);}
        if(r.diesOnContact){e.selfDetonated=true;requestContactDeath();}
    }
}

bool Simulation::flushFullFlyDeath(Enemy &e) {
    if(!e.buzz||!e.buzz->fullFlyDeathPending)return true;
    auto &r=*e.buzz;
    while(r.fullFlyDeathIndex<6) {
        const auto queued=std::count_if(queue_.begin(),queue_.end(),[](const Event &v){return v.type==EventType::Shot;});
        if(queue_.size()>=limits.queuedEvents||projectiles.size()+size_t(queued)>=limits.projectiles)return false;
        const auto velocity=fullFlyDeathVelocity(r.fullFlyDeathIndex,GaperMovementScale,r.fullFlyDeathSpeed);
        Event shot;shot.hostile=true;shot.context.sourceEntity=e.id;shot.position=shot.origin=e.position;
        shot.direction=unit(velocity);shot.speed=length(velocity);shot.damage=10;
        shot.pooterFlight=true;shot.fullFlyDeathShot=true;
        if(!queueRoot(shot))return false;
        ++r.fullFlyDeathIndex;
    }
    r.fullFlyDeathPending=false;return true;
}

void Simulation::prepareDung() {
    if(!content->dung()||!arena.profile.active())return;
    const auto &p=*content->dung();
    const float halfWidth=p.halfWidth*DungFootprintScale;
    if(arena.profile.band<p.firstBand||arena.profile.band>p.lastBand)return;
    Random rng(seed_^0x44554e4750524f50ULL);
    std::vector<int> candidates;
    for(int index=1;index<arena.roomCount()-1;++index)
        if(arena.rooms[size_t(index)].sourceCombatTemplate<0&&arena.rooms[size_t(index)].sourceObstacleTemplate<0&&arena.rooms[size_t(index)].kind==RoomKind::Combat&&arena.rooms[size_t(index)].story==StoryRoom::None)candidates.push_back(index);
    for(size_t i=0;i<candidates.size();++i)std::swap(candidates[i],candidates[i+rng.bounded(unsigned(candidates.size()-i))]);
    int placed=0;
    for(int index:candidates) {
        if(placed>=p.count)break;
        const auto &layout=arena.rooms[size_t(index)];
        for(int attempt=0;attempt<100;++attempt) {
            const float margin=halfWidth+1;
            if(layout.bounds.max.x-layout.bounds.min.x<margin*2||layout.bounds.max.z-layout.bounds.min.z<margin*2)break;
            Vector3 at{rng.real(layout.bounds.min.x+margin,layout.bounds.max.x-margin),.85f,rng.real(layout.bounds.min.z+margin,layout.bounds.max.z-margin)};
            const Box box=dungBounds({{at.x-p.halfWidth,0,at.z-p.halfWidth},{at.x+p.halfWidth,p.height,at.z+p.halfWidth}});
            bool clear=!arena.reservedSupplyCache(at,halfWidth+1)&&!arena.blocked(at,halfWidth+.6f);
            if(arena.supplyCache.room>=0&&(sphereBox(arena.supplyCache.approach,1.5f,box)||
                segmentBox(arena.supplyCache.approach,arena.supplyCache.reward,box,.6f).hit))clear=false;
            for(const auto &prop:arena.breakables)if(sphereBox(at,halfWidth+1,prop.bounds))clear=false;
            for(const auto &key:arena.keys)if(sphereBox(key.position,1.5f,box))clear=false;
            for(auto dest:{layout.entry,layout.exit,layout.objective})
                if(sphereBox(dest,1.4f,box)||segmentBox(layout.center,dest,box,1.25f).hit)clear=false;
            for(int link:layout.passages) {
                const auto dest=arena.doorApproach(link,arena.passages[size_t(link)].rooms[0]==index?0:1);
                if(sphereBox(dest,1.4f,box)||segmentBox(layout.center,dest,box,1.25f).hit)clear=false;
            }
            if(arena.canyon)for(float x:{box.min.x,box.max.x})for(float z:{box.min.z,box.max.z}) {
                const Vector3 point{x,.85f,z};const auto river=arena.canyon->riverSample(point);const auto road=arena.canyon->roadSample(point);
                if(std::abs(arena.canyon->height(x,z))>.035f||river.distance<river.width+1||road.distance<road.width+.7f)clear=false;
            }
            if(!clear||obstructsCanyonLanding(arena,index,box)||arena.path(layout.center,at,.48f).empty())continue;
            Breakable prop;prop.id=0xd0000000ULL+uint64_t(index);prop.lootSeed=seed_^prop.id;
            prop.kind=BreakableKind::Dung;prop.room=index;prop.bounds=box;prop.rewardPosition=at;prop.health=p.hits;prop.initialHealth=p.hits;
            arena.breakables.push_back(prop);arena.rebuildWalls();++placed;break;
        }
    }
}
} // namespace dw
