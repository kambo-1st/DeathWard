#pragma once
#include "autoplay/Controller.hpp"
#include "combat/Simulation.hpp"
#include "core/PlayerControls.hpp"
#include <filesystem>
#include <fstream>

namespace dw::autoplay {
inline constexpr char LegacyTraceHeader[]=
    "tick,segment,room,x,y,z,health,targets,dangers,reach,goal,w,a,s,d,mouse_x,mouse_y,rmb,space,shots,damage_dealt,health_lost,e,reward_key,keys,golden_key,upgrades,floor,place_dynamite,dynamite,wallet,coins_found,coins_spent,purchases,price,profile,behavior_seed,risk,decision,event";
inline const std::string TraceHeader=std::string(LegacyTraceHeader, sizeof(LegacyTraceHeader)-6)+
    "active_key,active_item,active_charge,canoe,reward_item,event";
// Session-only. The ordinary expedition save never retains control of the player.
struct Berth {
    int room,route;
    Vector3 shore;
    int destination=-1;
    bool blocked=false;
};
struct Observation {
    View view;
    std::vector<std::pair<int,int>> passages;
};
struct RewardDecision {
    int tick,floor,room,key;
    std::array<ItemKey,2> offers;
    PlayerControls controls;
    float health;
};
Observation observe(const Simulation &s,const Camera3D &camera,int width,int height,int combatTicks=7);

class Session {
  public:
    Profile profile;
    bool driving=false, frozen=false, overlay=true;
    bool collectAfterFight=false; // Scripted routes own the next crossing.
    int floorLimit=0, floorsCompleted=0;
    int clears=0, keysFound=0, doorsOpened=0, upgrades=0;
    uint64_t coinsFound=0, coinsSpent=0;
    int purchases=0, chargesFound=0, chargesPlaced=0;
    int crossings=0, activations=0, secondChoices=0;
    std::vector<RewardDecision> choices;
    float healed=0, healthLost=0;
    int ticks=0, decisions=0, segment=0, combatTicks=0, dodges=0;
    std::string result;
    std::filesystem::path file;
    std::filesystem::path profileFile;
    PlayerControls controls;
    Intent intent;
    Observation sample;
    bool active() const { return trace_.is_open(); }
    void start(const Simulation &s,const std::filesystem::path &save,bool automatic);
    void stop(const char *reason);
    void replan(bool rebuilt);
    void descended();
    void stepDecision();
    bool waiting() const { return driving && frozen && !stepTicks_; }
    void before(const Simulation &s,const Camera3D &camera,int width,int height);
    int rewardKey(const Simulation &s);
    void after(const Simulation &s,const Input &input,int reward=0);
  private:
    void resetNavigation(bool rebuilt);
    Controller controller_;
    Random aimRng_,dodgeRng_;
    int pendingDodge_=0;
    bool enteringFight_=false;
    int decisionTicks() const {return driving && fighting_?profile.combatTicks:Controller::TravelTicks;}
    std::ofstream trace_;
    int stepTicks_=0, hold_=0, idle_=0, startTick_=0, previousRoom_=-1, sampleTick_=0;
    float health_=0;
    uint64_t shots_=0, collected_=0, spent_=0;
    float damage_=0;
    bool fighting_=false, rewardTaken_=false, goldenKey_=false;
    int keys_=0, locked_=0, sold_=0, charges_=0;
    int shop_=-1;
    std::vector<Objective> rememberedOffers_;
    std::optional<Objective> destination_;
    std::vector<Objective> skipped_;
    std::vector<Berth> berths_;
    bool aboard_=false;
    int readyItem_=0;
    std::optional<Objective> survey_;
    void river(const Simulation &s,const Camera3D &camera,int width,int height);
    Vector3 anchor_{};
    std::optional<std::pair<int,int>> route_;
    std::vector<Vector3> waypoints_;
    size_t corner_=0;
    Vector3 walk(const Simulation &s);
    void pressKeys(const Camera3D &camera,Vector3 direction);
};
} // namespace dw::autoplay
