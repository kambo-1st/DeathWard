#pragma once
#include "world/Dungeon.hpp"
#include <span>
#include <string>

namespace dw {
// The signed alpha channel can hold two materials without reducing the
// resolution of the masks or reusing the wagon track channels.
enum class Sediment { None, Erosion, Clay, Sandstone };
struct GroundLayers {
    Sediment positive = Sediment::None, negative = Sediment::None;
    bool separateSlides = false, footpaths = false;
};

// A circular imprint in world space. The strength sign selects the layer.
enum class GroundMask { Soil, Slide, Footpath };
struct GroundDeposit {
    Vector3 centre;
    float radius, strength;
    GroundMask mask = GroundMask::Soil;
};

// Cosmetic material detail only. No mesh displacement or changes to navigation.
class GroundSurface {
  public:
    ~GroundSurface() {
        unload();
    }
    GroundSurface() = default;
    GroundSurface(const GroundSurface &) = delete;
    GroundSurface &operator=(const GroundSurface &) = delete;
    bool enabled = true;
    void prepare(const Arena &arena, std::span<const Box> rocks, std::span<const GroundDeposit> deposits = {});
    void unload();
    void bind(Shader shader, bool floor = true) const;
    Texture2D texture() const {
        return soil_;
    }
    Texture2D slideTexture() const { return slides_; }
    Texture2D trailTexture() const { return trails_; }
    static std::string withDetail(const char *fragment,bool stableCorners=false,GroundLayers layers={});

  private:
    Texture2D soil_{}, slides_{}, trails_{};
    bool roads_ = false;
    Vector4 rectangle_{};
    Vector2 seed_{};
};
} // namespace dw
