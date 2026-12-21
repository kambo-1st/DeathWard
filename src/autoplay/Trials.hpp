#pragma once
#include "autoplay/Profile.hpp"
#include <chrono>
#include <functional>
#include <memory>

namespace dw {
class Game;
struct OverrideProfile;
namespace autoplay {
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
class Budget {
    unsigned percent;
    Clock::time_point since=Clock::now();
  public:
    explicit Budget(unsigned target):percent(target){}
    void rest(bool flush=false);
};

std::unique_ptr<Game> startTrial(const fs::path &directory,const fs::path &preset,
                                 const OverrideProfile *overrides,uint64_t seed);
void play(Game &game,Budget &budget,const Profile &player,int floors,
          const std::function<void(const Game &)> &afterStep={});
void initExperiment(const fs::path &directory,const fs::path &preset,const fs::path &overrides);
int experiment(const fs::path &plan,const fs::path &output,unsigned cpu,unsigned workers,const fs::path &resume);
} // namespace autoplay
} // namespace dw
