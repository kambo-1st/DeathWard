#pragma once
#include <memory>
namespace dw {
class Game;
// UI types stay out of gameplay and rendering headers. One lazily opened desktop
// window, in this process; all mutations run on the game's normal update thread.
class OverridesEditor {
public:
    OverridesEditor();
    ~OverridesEditor();
    void show(Game &game);
    void poll(Game &game);
    bool visible()const;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
