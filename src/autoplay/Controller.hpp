#pragma once
#include "autoplay/Profile.hpp"
#include <optional>

namespace dw::autoplay {
// A moving roll in Simulation::step covers 14 fixed steps at 3.4 x 6.
// Check the full lane and score the landing as protection wears off.
inline constexpr float RollTime=14*Tick;
inline constexpr float RollDistance=RollTime*3.4f*6.f;
// Only the adapter knows about maps, entities, input bindings and simulation state.
enum class Goal { Travel, Search, Close, Retreat, Strafe, Evade, Aim, Blocked,
                  Heal, Key, Upgrade, Unlock, Descend, Coin, Supply, Buy, Place, Escape, Browse, React,
                  Survey, Board, Ride, Activate, Throw };
enum class Tool { None, Heal, Shield, Trade };
enum class Stock { None, Heart, Armor, Power, Key, Dynamite, Battery, Bag };
struct Objective {
    Goal goal;
    Vector3 position;
    bool interact=false;
    Stock stock=Stock::None;
    int price=0;
    int canoe=-1;
    int value=0;
};
struct Exit {
    Vector3 approach;
    int legsToExplore;
    bool locked=false;
    int canoe=-1;
};
struct Threat {
    Vector3 position;
    float radius;
    bool clearShot, boss=false;
    EntityId id=0;
    bool spawner=false, closed=false, armored=false, flees=false;
    std::optional<Vector3> lead{};
    bool fastChaser=false, homingShooter=false, stationaryGrowth=false;
    Vector3 velocity{};
    bool frontalArmor=false;
};
// Only estimate motion between consecutive observations of the same visible body.
std::optional<Vector3> leadShot(const Threat &target,const std::vector<Threat> &previous,
                                float seconds,Vector3 shooter,Vector3 carry,float speed);
struct Danger {
    Vector3 position, velocity;
    float radius;
    bool homing=false;
    std::optional<Vector3> beamEnd{};
    bool charging=false;

    Vector3 nearest(Vector3 at) const {
        if(!beamEnd)return position;
        const auto line=sub(*beamEnd,position);
        const float t=dot(line,sub(at,position))/std::max(.0001f,dot(line,line));
        return add(position,mul(line,std::clamp(t,0.f,1.f)));
    }
};
struct Step {
    Vector3 heading;
    bool walk, dash, escape=false;
};
struct Contact {
    Vector3 position;
    float clearance;
};
struct View {
    Vector3 position{};
    std::array<Step,8> steps{};
    std::vector<Exit> exits;
    std::vector<Objective> objectives;
    std::vector<Threat> targets;
    std::vector<Danger> dangers;
    std::vector<Contact> paidContacts;
    std::optional<Danger> litCharge;
    uint64_t coins=0;
    int keys=0, dynamite=0;
    float health=0, blastRadius=0, fuse=0;
    bool canPlace=false;
    float pace=0, reach=0, interval=0;
    bool fighting=false, dodgeReady=false;
    Tool ready=Tool::None;
    bool carrying=false, testimony=false;
    int missingRed=0, healing=0;
    bool bossVisible() const {
        return std::any_of(targets.begin(),targets.end(),[](const Threat &t){return t.boss;});
    }
    bool homingShotVisible() const {
        return std::any_of(dangers.begin(),dangers.end(),[](const Danger &d){return d.homing;});
    }
    bool crowd() const { return testimony && targets.size()>1 && !bossVisible(); }
    float dodgeProbe() const { return testimony || bossVisible()?RollDistance:3.5f; }
};
struct Intent {
    Goal goal=Goal::Search;
    Vector3 direction{};
    std::optional<Vector3> aim;
    std::optional<size_t> exit;
    std::optional<Objective> objective;
    bool dodge=false, place=false, activate=false;
    const char *description() const;
};
class Controller {
    Vector3 lastDirection_{}, lastContact_{};
    bool searching_=false, usedCharge_=false, traded_=false, seekSpawner_=false;
    bool closePursuit_=false;
    int searchTicks_=0;

  public:
    static constexpr int TravelTicks=7;
    static int purchasePriority(const View &view,const Objective &offer);
    Intent decide(const View &view,const Profile &profile={},bool pursuit=false);
};
} // namespace dw::autoplay
