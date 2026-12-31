#include "autoplay/Controller.hpp"
#include "combat/PlayerTear.hpp"
#include <tuple>

namespace dw::autoplay {
const char *Intent::description() const {
    switch(goal) {
    case Goal::Travel: return "Following the trail";
    case Goal::Search: return "Looking for movement";
    case Goal::Close: return "Closing the distance";
    case Goal::Retreat: return "Keeping my distance";
    case Goal::Strafe: return "Finding a clear shot";
    case Goal::Evade: return "Dodging danger";
    case Goal::Aim: return "Holding a clear shot";
    case Goal::Heal: return "Picking up health";
    case Goal::Key: return "Collecting a key";
    case Goal::Upgrade: return "Taking an upgrade";
    case Goal::Unlock: return "Opening a locked passage";
    case Goal::Descend: return "Taking the floor exit";
    case Goal::Coin: return "Collecting coins";
    case Goal::Supply: return "Picking up dynamite";
    case Goal::Buy: return "Buying supplies";
    case Goal::Place: return "Placing dynamite";
    case Goal::Escape: return "Clearing the blast";
    case Goal::Throw: return "Throwing a supplied bomb";
    case Goal::Browse: return "Checking the shop";
    case Goal::React: return "Spotting danger";
    case Goal::Board: return "Boarding the canoe";
    case Goal::Ride: return "Riding the canoe";
    case Goal::Survey: return "Checking the riverbank";
    case Goal::Activate: return "Using the active item";
    case Goal::Blocked: return "No open route";
    }
    return "";
}
namespace {
// Compare the player's path and a moving threat at the same instant.
float clearance(const auto &threat,Vector3 position,Vector3 motion,float start,float horizon) {
    const auto relative=horizontal(sub(position,threat.position));
    const auto v=horizontal(sub(threat.velocity,motion));
    const float time=std::clamp(dot(relative,v)/std::max(.01f,dot(v,v)),start,horizon);
    return length(sub(relative,mul(v,time)))-threat.radius;
}

// A moving dodge can absorb an incoming homing shot before it circles back.
// Only count contact during the protected part of a clear roll.
constexpr float PlayerHitRadius=.48f;
float interceptGap(const View &view,const Step &step) {
    float gap=PlayerHitRadius;
    if(!step.walk || !step.dash)return gap;
    const auto motion=mul(step.heading,RollDistance/RollTime);
    for(const auto &shot:view.dangers)if(shot.homing &&
        dot(horizontal(sub(shot.position,view.position)),shot.velocity)<0)
        gap=std::min(gap,clearance(shot,view.position,motion,0,RollTime-2*Tick));
    return gap;
}

// During a roll only the exposed end of the move needs to be clear.
float dangerAt(const View &view,Vector3 position,float horizon,float start=0,Vector3 motion={}) {
    float risk=0;
    for(const auto &d:view.dangers) {
        if(d.beamEnd) {
            // Leave a charging lane on foot. Save the roll for live fire
            // or another threat arriving during the warning.
            const float gap=distance(position,d.nearest(position))-d.radius;
            risk+=std::max(0.f,2.5f-gap)*(d.charging?1.5f:6.f);
            continue;
        }
        const float gap=clearance(d,position,motion,start,horizon);
        risk+=std::clamp(1.25f-gap,0.f,2.f)*6;
    }
    for(const auto &body:view.targets) {
        // Stationary Boils and Sacks have no contact damage.
        if(body.stationaryGrowth)continue;
        const float gap=clearance(body,position,motion,start,horizon);
        risk+=std::max(0.f,2.1f-gap)*4;
    }
    return risk;
}

// Keep an exit on at least one side. A short step can be legal even if
// another step along the same heading will run into the canyon wall.
float crowdCost(const View &v,size_t i,Vector3 at,bool dash,float reaction,float buffer) {
    const auto &step=v.steps[i];
    const auto motion=mul(step.heading,v.pace);
    float cost=0;
    if(!dash) {
        cost=dangerAt(v,v.position,reaction,0,motion);
        if(!step.dash)cost+=1.3f;
    }
    if(!v.steps[(i+7)%8].dash && !v.steps[(i+1)%8].dash)cost+=1.6f;
    // Leave room to turn after the next key hold or roll. Several bodies
    // converging on one landing are worse than a single nearby target.
    for(const auto &body:v.targets)if(!body.stationaryGrowth) {
        const auto predicted=add(body.position,mul(body.velocity,dash?RollTime:reaction));
        const float gap=planarDistance(at,predicted)-body.radius;
        cost+=1.2f*std::max(0.f,buffer-gap);
        if(!dash && reaction<.45f && length(body.velocity)>v.pace) {
            // Keep moving across a fast pursuer's path. Backpedalling
            // directly away can leave the player in front of it.
            const float late=clearance(body,v.position,motion,reaction,.45f);
            cost+=6*std::max(0.f,1.3f-late);
        }
    }
    return cost;
}

std::optional<Vector3> nearestShot(const View &v) {
    std::optional<Vector3> aim;
    float nearest=v.reach;
    for(const auto &body:v.targets)if(body.clearShot) {
        const float gap=distance(v.position,body.position)-body.radius;
        if(gap<nearest){nearest=gap;aim=body.lead.value_or(body.position);}
    }
    return aim;
}

// Use a single ordinary charge against a group, boss or homing shooter. Require
// a clear lane long enough to walk out, without counting on a dodge.
std::optional<Vector3> escapeLane(const View &v) {
    const float safe=v.blastRadius+1.6f;
    if(!v.canPlace || v.dynamite<=0 || v.pace*(v.fuse-.35f)<safe)return {};
    int nearby=0;
    for(const auto &body:v.targets)
        if(body.clearShot && distance(v.position,body.position)<v.blastRadius+body.radius-.3f)
            nearby+=body.boss || (body.homingShooter && !v.bossVisible())?2:1;
    if(nearby<2)return {};
    float best=std::numeric_limits<float>::max();
    std::optional<Vector3> lane;
    for(const auto &step:v.steps)if(step.escape) {
        const auto half=add(v.position,mul(step.heading,safe*.5f));
        const auto end=add(v.position,mul(step.heading,safe));
        const auto risk=dangerAt(v,half,.3f)+dangerAt(v,end,.5f);
        if(risk<best && risk<1.f){best=risk;lane=step.heading;}
    }
    return lane;
}
}

// Smaller ranks win. A stock line only appears if the player can use it.
int Controller::purchasePriority(const View &v,const Objective &offer) {
    if(offer.price<0 || uint64_t(offer.price)>v.coins)return -1;
    switch(offer.stock) {
    case Stock::Heart: return v.health<=3?0:3;
    case Stock::Armor: return v.health<=3?1:4;
    case Stock::Power: return offer.value<0?-1:2;
    case Stock::Key: return !v.keys?5:-1;
    case Stock::Dynamite: return !v.dynamite?6:-1;
    case Stock::Battery: return 7;
    case Stock::Bag: return 8;
    default: return -1;
    }
}

std::optional<Vector3> leadShot(const Threat &target,const std::vector<Threat> &previous,
                                float seconds,Vector3 shooter,Vector3 carry,float speed) {
    if(!target.id || !target.clearShot || seconds<=0 || speed<=0)return {};
    const auto last=std::find_if(previous.begin(),previous.end(),[&](const auto &t){return t.id==target.id;});
    if(last==previous.end() || std::abs(last->position.y-target.position.y)>.2f)return {};
    const auto velocity=mul(horizontal(sub(target.position,last->position)),1/seconds);
    const float motion=length(velocity);
    if(motion<.5f || motion>20.f)return {};
    // Iterate the flight time with the player's own lateral bullet drift.
    // Cap extrapolation when a fast target could turn before impact.
    const auto offset=horizontal(sub(target.position,shooter));
    const float gap=length(offset);
    const float horizon=std::min(.45f,gap*.55f/motion);
    auto aim=offset;
    for(int i=0;i<3;++i) {
        const float flight=length(aim)/speed;
        const auto move=mul(velocity,std::min(horizon,flight));
        aim=sub(add(offset,move),mul(reviewTearInheritance(carry,aim),flight));
    }
    if(length(sub(aim,offset))<target.radius*.5f || dot(aim,offset)<=0)return {};
    return add(target.position,sub(aim,offset));
}

Intent Controller::decide(const View &v,const Profile &profile,bool pursuit) {
    Intent out;
    const auto here=v.position;
    const bool bossFight=v.bossVisible();
    const bool crowd=v.crowd();
    // A frontal shield requires a close pass. A mobile boss can leave
    // scattered escorts behind. Remember the sighting for this fight only,
    // so an ordinary pursuit doesn't pull the player into a swarm.
    if(!v.fighting)closePursuit_=false;
    else if(v.testimony && !closePursuit_)
        closePursuit_=std::any_of(v.targets.begin(),v.targets.end(),[](const Threat &t){
            return t.frontalArmor || (t.boss && t.spawner);
        });
    const bool bold=profile.risk==Risk::Bold,balanced=profile.risk==Risk::Balanced;
    const float risk=dangerAt(v,here,bold?.14f:balanced?.23f:.32f);
    const bool tracking=!bossFight && v.homingShotVisible();
    const bool intercept=tracking && v.dodgeReady && !profile.dodgeDelayTicks &&
        std::any_of(v.steps.begin(),v.steps.end(),[&](const Step &s){return interceptGap(v,s)<PlayerHitRadius;});
    // When surrounded, start walking early and keep the roll until
    // contact is possible within the next two observations.
    const float rollRisk=crowd && v.dangers.empty()?dangerAt(v,here,profile.combatTicks*Tick*1.5f):risk;
    const bool evade=intercept || (v.dodgeReady && rollRisk>=(bold?6.f:balanced?5.25f:4.5f));
    if(v.carrying) {
        // A supply pickup is already lit. Throw with the normal fire button,
        // favoring groups of armored segments within throwing distance.
        float best=-std::numeric_limits<float>::max();
        for(const auto &body:v.targets)if(body.armored) {
            const auto gap=planarDistance(here,body.position);
            float score=-std::abs(gap-v.reach*.75f);
            if(gap>v.reach)score-=v.reach;
            for(const auto &other:v.targets)if(other.armored &&
               planarDistance(other.position,body.position)<v.blastRadius)score+=v.blastRadius;
            if(score>best){best=score;out.aim=body.position;}
        }
        if(!out.aim) {
            for(const auto &step:v.steps)if(step.walk) {
                out.aim=add(here,mul(step.heading,v.reach*.8f));
                break;
            }
        }
        out.goal=Goal::Throw;
        return out;
    }
    if(v.litCharge) {
        // Even a just-cleared room can contain a live charge. Keep the
        // escape direction steady and wait outside the blast until it ends.
        out.goal=Goal::Escape;
        if(crowd)out.aim=nearestShot(v);
        const auto &charge=*v.litCharge;
        const auto gap=planarDistance(here,charge.position);
        if(gap<charge.radius+1.6f || (bossFight?risk:dangerAt(v,here,.3f))>0) {
            float best=-std::numeric_limits<float>::max();
            for(const auto &step:v.steps)if(step.walk) {
                const int ticks=v.fighting?profile.combatTicks:TravelTicks;
                // A boss or homing shot can overtake a walking retreat. Keep moving away
                // from the fuse and use Space only for an incoming threat.
                const bool dash=(bossFight || tracking || crowd) && evade && step.dash && dot(step.heading,sub(here,charge.position))>=0;
                const auto at=add(here,mul(step.heading,dash?RollDistance:std::max(.4f,v.pace*ticks*Tick)));
                float score=4*(planarDistance(at,charge.position)-gap)+dot(step.heading,lastDirection_)
                            -dangerAt(v,at,bossFight?.36f:.25f,dash?RollTime-Tick:0);
                // A faster shot can follow a straight retreat and catch the
                // player just after the roll. Cross its path on the way out.
                if(dash && tracking)for(const auto &shot:v.dangers)
                    if(shot.homing && dot(horizontal(sub(shot.position,here)),shot.velocity)<0)
                        score-=8*std::abs(dot(step.heading,unit(horizontal(shot.velocity))));
                if(score>best){best=score;out.direction=step.heading;out.dodge=dash;}
            }
            lastDirection_=out.direction;
        }
        return out;
    }
    if(profile.useActive && v.ready==Tool::Heal && v.missingRed>0 &&
       (v.missingRed>=v.healing || v.health<=3 || v.fighting) &&
       (v.fighting || std::none_of(v.objectives.begin(),v.objectives.end(),
                 [](const auto &o){return o.goal==Goal::Heal;}))) {
        out.activate=true;
        if(!v.fighting){out.goal=Goal::Activate;return out;}
    }
    if(!v.fighting) {
        // Resolve useful local pickups before leaving. A cleared boss site
        // has a definite exit, so never abandon it for another unknown trail.
        auto priority=[](Goal goal) {
            switch(goal) {
            case Goal::Upgrade:return 0;
            case Goal::Heal:return 1;
            case Goal::Key:return 2;
            case Goal::Coin:return 3;
            case Goal::Supply:return 4;
            case Goal::Browse:return 5;
            case Goal::Buy:return 6;
            default:return 7;
            }
        };
        auto pickupCost=[&](const Objective &site) {
            return std::tuple{priority(site.goal),purchasePriority(v,site),-site.value,site.price,planarDistance(here,site.position)};
        };
        for(const auto &site:v.objectives) {
            if(site.goal==Goal::Buy && purchasePriority(v,site)<0)continue;
            if(!out.objective || pickupCost(site)<pickupCost(*out.objective))out.objective=site;
        }
        if(out.objective) {
            out.goal=out.objective->goal;
            return out;
        }
        // Never gamble health repeatedly on an unknown payout. Only bridge
        // a small visible shortfall once all usable local pickups are gone.
        if(profile.useActive && v.ready==Tool::Trade && !traded_ &&
           std::any_of(v.objectives.begin(),v.objectives.end(),[&](const auto &o){
               return o.goal==Goal::Buy && o.stock==Stock::Power && o.value>=0 &&
                      o.price>int(v.coins) && o.price<=int(v.coins)+2;
           })) {
            traded_=out.activate=true;
            out.goal=Goal::Activate;
            return out;
        }
        std::tuple<int,int,float> best{std::numeric_limits<int>::max(),0,0.f};
        for(size_t i=0;i<v.exits.size();++i) {
            const auto &exit=v.exits[i];
            const auto cost=std::tuple{exit.legsToExplore,exit.canoe>=0 && profile.canoes==Canoes::Prefer?-1:0,
                                       planarDistance(here,exit.approach)};
            if(cost<best){best=cost;out.exit=i;}
        }
        if(!out.exit)out.goal=Goal::Blocked;
        else if(v.exits[*out.exit].canoe>=0) {
            const auto &boat=v.exits[*out.exit];
            out.goal=Goal::Board;
            out.objective=Objective{Goal::Board,boat.approach,true,Stock::None,0,boat.canoe};
        } else if(v.exits[*out.exit].locked) {
            out.goal=Goal::Unlock;
            out.objective=Objective{Goal::Unlock,v.exits[*out.exit].approach,true};
        } else out.goal=Goal::Travel;
        return out;
    }

    if(profile.useActive && v.ready==Tool::Shield &&
       (dangerAt(v,here,.4f)>0 || std::any_of(v.targets.begin(),v.targets.end(),[&](const auto &target){
           return target.boss && target.clearShot && distance(target.position,here)<=v.reach+target.radius;
       })))out.activate=true;
    // Swarms can keep growing around an armored boss. Concentrate on
    // exposed sections, or get a charge to uncover one.
    const bool siege=std::any_of(v.targets.begin(),v.targets.end(),[](const auto &t){return t.armored;});
    if(!v.targets.empty() && std::all_of(v.targets.begin(),v.targets.end(),[&](const auto &t){
        return t.armored || (siege && !t.boss);
    })) {
        for(const auto &site:v.objectives)if(site.goal==Goal::Supply &&
           (!out.objective || distance(here,site.position)<distance(here,out.objective->position)))
            out.objective=site;
        if(out.objective){out.goal=Goal::Supply;return out;}
    }
    // Placing a charge consumes the input that would otherwise start a dodge.
    if((!evade || !(bossFight || tracking || crowd)) && !usedCharge_)if(auto lane=escapeLane(v)) {
        usedCharge_=true;
        out.place=true;
        out.direction=lastDirection_=*lane;
        out.goal=Goal::Place;
        return out;
    }

    // Close on a mobile source of new waves while taking shots at nearby
    // threats when the source is out of range.
    const Threat *target=nullptr, *chaser=nullptr, *urgent=nullptr;
    float soonest=1.6f;
    // Scattered hits let stationary growths heal between rounds. During
    // pursuit, close on one in range and keep shooting until it falls.
    const auto finishGrowth=[&](const Threat &body) {
        return pursuit && !bossFight && body.stationaryGrowth && body.clearShot &&
               distance(here,body.position)<v.reach+body.radius;
    };
    float best=std::numeric_limits<float>::max();
    for(const auto &body:v.targets) {
        if(crowd && !body.stationaryGrowth && body.clearShot &&
           distance(here,body.position)<v.reach+body.radius) {
            const auto gap=clearance(body,here,{},0,.45f);
            if(gap<soonest){soonest=gap;urgent=&body;}
        }
        // Keep the movement goal independent. A fast pursuer can close
        // the gap before the next shot, but never chase it through cover.
        if(body.fastChaser && body.clearShot && distance(here,body.position)<v.reach+body.radius &&
           (!chaser || distance(here,body.position)<distance(here,chaser->position)))
            chaser=&body;
        const float score=distance(here,body.position)-body.radius
                         -(!bossFight && body.homingShooter?2*v.reach:0.f)
                         +(body.clearShot?0.f:v.reach)+(body.armored?2*v.reach:0.f)
                         -((pursuit && body.spawner) || finishGrowth(body)?2*v.reach:0.f)
                         -(siege && body.boss && !body.armored?v.reach:0.f);
        if(score<best){best=score;target=&body;}
    }
    if(urgent)
        out.aim=urgent->lead.value_or(urgent->position);
    else if(chaser)
        out.aim=chaser->lead.value_or(chaser->position);
    else if(target && target->clearShot && distance(here,target->position)<v.reach+target->radius)
        out.aim=target->lead.value_or(target->position);
    else if(crowd || (target && target->spawner)) {
        out.aim=nearestShot(v);
    }
    if(seekSpawner_ && (!target || !target->spawner) &&
       searchTicks_*Tick<3.f && planarDistance(here,lastContact_)>3.f) {
        // Keep walking towards the last sighting while shooting nearby threats.
        // Never aim at a remembered position.
        target=nullptr;
    } else seekSpawner_=false;
    if(target) {
        lastContact_=target->position;
        seekSpawner_=target->spawner;
        searching_=true;
        searchTicks_=0;
    } else {
        searchTicks_+=profile.combatTicks;
        if(searchTicks_*Tick>(pursuit || seekSpawner_?4.f:1.5f) || planarDistance(here,lastContact_)<1)searching_=false;
    }
    // Keep style independent of the reaction and motor settings. The
    // cautious policy retains the original distance and danger threshold.
    // Approach the shooter while a charge is available. The placement
    // decision still requires a clear shot and a safe walking escape.
    const bool closing=target && !bossFight && target->homingShooter && v.canPlace && !usedCharge_;
    // Inside blast range, a failed placement means we still need a clear
    // angle or escape lane. Strafe instead of crowding the shooter on cooldown.
    const float gap=target?planarDistance(target->position,here):0;
    const bool circle=closing && !v.dodgeReady && gap<v.blastRadius+target->radius;
    const float preferred=std::clamp(v.reach*(pursuit?.30f:.48f),1.f,4.2f)*(bold?.67f:balanced?.85f:1.f);
    const bool focus=target && finishGrowth(*target);
    const bool keepAway=crowd || (v.testimony && target && target->fastChaser);
    const float spacing=keepAway && !pursuit?std::max(preferred,std::min(8.f,v.reach*.76f)):preferred;
    const float standOff=focus?1.f:closing?(circle?v.blastRadius:2.5f):spacing+(target && target->boss?target->radius:0.f);
    out.goal=!target?Goal::Search:gap<standOff*.7f?Goal::Retreat:gap>standOff*1.2f?Goal::Close:Goal::Strafe;
    // Lateral movement carries into the bullet. Steady the shot when there
    // is room, but keep watching for incoming fire and approaching bodies.
    // A lone moving target can stay just inside the preferred range
    // indefinitely. Let the player settle before the next shot as long as
    // the target is outside retreat distance and the danger check is clear.
    const float steadyDistance=v.targets.size()==1?standOff*.7f:standOff;
    const bool incoming=keepAway && std::any_of(v.targets.begin(),v.targets.end(),[&](const Threat &t){
        return !t.stationaryGrowth && dot(t.velocity,sub(here,t.position))>0 &&
               clearance(t,here,{},0,.65f)<3.f;
    });
    const bool steady=!incoming && (focus?gap<=1.5f:gap>=steadyDistance && gap<=v.reach*(pursuit?.4f:.8f));
    if(!closing && !intercept && target && out.aim && risk==0 && steady) {
        out.goal=Goal::Aim;
        lastDirection_={};
        return out;
    }
    const float probe=v.dodgeProbe();
    const float stride=v.pace*std::clamp(v.interval,.2f,.38f);
    float winner=-std::numeric_limits<float>::max();
    for(size_t i=0;i<v.steps.size();++i) {
        const auto &step=v.steps[i];
        if(!step.walk)continue;
        const bool dash=evade && step.dash;
        const auto at=add(here,mul(step.heading,dash?probe:stride));
        float score=-dangerAt(v,at,.36f,dash && (bossFight || crowd)?RollTime-Tick:0)+.6f*dot(lastDirection_,step.heading);
        if(crowd)score-=crowdCost(v,i,at,dash,profile.combatTicks*Tick,
                                  pursuit && closePursuit_?preferred:6.f);
        if(bossFight && !dash && !v.dangers.empty())
            score-=dangerAt(v,here,profile.combatTicks*Tick,0,mul(step.heading,v.pace));
        // Prefer the nearer side of the beam over walking through it.
        if(!dash)for(const auto &d:v.dangers)if(d.beamEnd) {
            const auto side=sub(here,d.nearest(here));
            if(length(side)<d.radius+1.25f) {
                const auto axis=unit(sub(*d.beamEnd,d.position));
                score+=4*(length(side)>.001f?dot(step.heading,unit(side)):
                          1.f-std::abs(dot(step.heading,axis)));
            }
        }
        if(intercept && dash) {
            const float gap=interceptGap(v,step);
            if(gap<PlayerHitRadius)score+=16-10*gap;
        }
        if(closing || (focus && !dash)) {
            const float approach=dot(step.heading,unit(horizontal(sub(target->position,here))));
            score+=4*(circle?-std::abs(approach):approach);
        }
        // A charge outruns a walking retreat. Keep moving toward the
        // nearer side of its path until another dodge is available.
        if(!v.dodgeReady && !bossFight)for(const auto &body:v.targets)if(length(body.velocity)>2*v.pace &&
             dot(body.velocity,sub(here,body.position))>0) {
            const auto dir=unit(body.velocity);
            const auto offset=horizontal(sub(here,body.position));
            const auto side=sub(offset,mul(dir,dot(offset,dir)));
            // On the centreline either perpendicular direction works.
            const Vector3 across{-dir.z,0,dir.x};
            score+=4*(length(side)>.0001f?dot(step.heading,unit(side)):std::abs(dot(step.heading,across)));
        }
        if(searching_) {
            const float desired=target?standOff:0;
            score-=std::abs(planarDistance(at,lastContact_)-desired);
            if(target && !target->clearShot)
                score+=1.2f*(1-std::abs(dot(step.heading,unit(horizontal(sub(lastContact_,here))))));
        }
        if(dash)score+=1;
        if(score>winner) {
            winner=score;
            out.direction=step.heading;
            out.dodge=dash;
        }
    }
    if(out.dodge)out.goal=Goal::Evade;
    lastDirection_=out.direction;
    return out;
}
} // namespace dw::autoplay
