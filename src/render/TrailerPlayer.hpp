#pragma once
#include "raylib.h"
#include <filesystem>
#include <memory>
#include <cstdint>

namespace dw {
// Presentation-only, bounded streaming playback. No decoder or media is loaded
// until attract mode starts; ordinary gameplay does not retain its resources.
class TrailerPlayer {
  public:
    TrailerPlayer();
    ~TrailerPlayer();
    TrailerPlayer(const TrailerPlayer &) = delete;
    TrailerPlayer &operator=(const TrailerPlayer &) = delete;
    bool start(const std::filesystem::path &directory);
    void update(double dt, float volume);
    void draw(Rectangle bounds) const;
    void stop();
    bool playing() const;
    bool hasAudio() const;
    uint64_t frames() const;
    unsigned loops() const;
    double time() const;
    static Rectangle fit(Rectangle bounds, int width, int height);
  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
