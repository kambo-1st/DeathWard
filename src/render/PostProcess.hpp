#pragma once
#include "core/VisualStyle.hpp"
#include "core/CanyonDust.hpp"
#include "render/CanyonCamp.hpp"
#include "render/CanyonContact.hpp"
#include "render/CanyonLantern.hpp"
#include "raylib.h"
#include <array>
#include <functional>
#include <span>

namespace dw {
struct Arena;
struct CanyonAppearance;
// Owns the world-only render targets. UI is drawn after end(), in ordinary screen space.
class PostProcess {
  public:
    ~PostProcess();
    PostProcess() = default;
    PostProcess(const PostProcess &) = delete;
    PostProcess &operator=(const PostProcess &) = delete;
    // A positive focus distance enables depth fog around the 3D camera's focal plane.
    void begin(Color background, float focusDistance = 0, bool artPoc = false, VisualStyle visualStyle = VisualStyle::Original,
               bool basin = false);
    // Call inside BeginMode3D, before drawing models, to capture the world camera.
    // begin() resets the effect so menus and other views cannot inherit old weather.
    void sandstorm(float strength, float time);
    void basinLight(Texture2D depth, Matrix projection, Vector3 color) {
        basinDepth_ = depth;
        basinProjection_ = projection;
        basinSun_ = color;
    }
    // Last world pass, while the depth buffer and camera are still bound.
    void drawCamp(const CanyonCamp &camp,Texture2D glow);
    bool drawLanterns(std::span<const CanyonLantern> lamps,Texture2D glow,Vector3 fog);
    // Returns false when drawing directly or using an alternate style.
    bool drawTrestle(const std::function<void()> &draw);
    void drawContacts(std::span<const CanyonContact> contacts,Texture2D soft,Vector3 fog);
    void drawDust(const Arena &arena, const Camera3D &camera, double time, Texture2D glow);
    int dustCount() const { return dustCount_; }
    void end();
    // After end(): outline only silhouette edges hidden behind the rendered world depth.
    void outlineOccluded(const Camera3D &camera, const std::function<void()> &drawModels,
                         const std::function<void(Shader)> &drawMeshes = {});
    void unload();
    bool ready() const {
        return scene_.id && bloom_[0].id && bloom_[1].id && composite_.id && filter_.id;
    }

  private:
    friend struct CanyonDustChecks;
    friend struct CanyonCameraChecks;
    RenderTexture2D scene_{}, bloom_[2]{}, basinSamples_{};
    // Both layers borrow opaque scene depth, including each MSAA sample.
    struct Layer {
        Texture2D texture{};
        unsigned target=0, resolve=0, samples=0;
        bool visible=false;
        void unload();
        bool begin(const RenderTexture2D &world, bool multisampled, int format);
        void end(const RenderTexture2D &world);
    };
    Layer contacts_, trestle_;
    bool triedBasinSamples_ = false;
    void releaseBasinSamples();
    Shader lightResolve_{};
    int colorSamples_ = 0;
    void resolveLight();
    Shader composite_{}, filter_{}, dustShader_{}, campShader_{};
    Vector4 campSprite_{};
    Texture2D campGlow_{};
    static float dustFloor(const CanyonAppearance &mesh, float x, float z);
    void drawDustPoints(std::span<const Vector4> points, Texture2D glow);
    std::vector<Vector4> dustPoints_;
    unsigned int dustArray_=0, dustBuffer_=0;
    size_t dustCapacity_=0;
    int dustCount_=0;
    RenderTexture2D silhouette_{};
    Shader silhouetteShader_{}, outlineShader_{};
    int width_ = 0, height_ = 0;
    float focusDistance_ = 0;
    float sandstorm_ = 0, weatherTime_ = 0;
    Matrix inverseViewProjection_{}, basinProjection_{};
    Texture2D basinDepth_{};
    Vector3 basinSun_{};
    bool active_ = false, artPoc_ = false, basin_ = false, perspective_ = false;
    VisualStyle visualStyle_ = VisualStyle::Original;
    bool outlineAttempted_ = false;
    void resize(int width, int height);
    void filter(Texture2D source, RenderTexture2D target, int extract, Vector2 direction);
};
} // namespace dw
