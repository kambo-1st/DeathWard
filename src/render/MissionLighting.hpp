#pragma once
#include "core/VisualStyle.hpp"
#include "world/Expedition.hpp"
#include "core/Types.hpp"
#include "render/ParticleEffects.hpp"
#include <functional>
#include <string>

namespace dw {
// One sun and one depth field shared by generated terrain, props and actors.
// Static casters are cached; animated casters are composited every frame.
class MissionLighting {
  public:
    ~MissionLighting();
    MissionLighting() = default;
    MissionLighting(const MissionLighting &) = delete;
    MissionLighting &operator=(const MissionLighting &) = delete;
    void unload();
    void setFireLights(const std::vector<ParticleLight> &lights,Vector4 camp={}) {
        fireLights_.assign(lights.begin(),lights.begin()+std::min(size_t(4),lights.size()));
        campLight_=camp;
    }
    Vector4 campLight() const { return campLight_; }
    void setVisualStyle(VisualStyle style) { visualStyle_ = style; }
    void invalidate() {
        dirty_ = true;
        prepared_ = false;
    }
    void prepare(const Camera3D &camera, const std::function<void(Shader, Shader)> &scenery,
                 const std::function<void(Shader, Shader)> &actors = {});
    // A fixed sun view for static landscape outside the moving shadow map.
    // The caller owns the returned depth target.
    RenderTexture2D bakeLandscape(Vector3 focus, float span, Matrix &projection,
                                  const std::function<void(Shader)> &draw) const;
    bool ready() const {
        return prepared_;
    }
    bool contains(Box bounds) const;
    Matrix shadowMatrix() const { return lightVP_; }
    Texture2D texture() const {
        return prepared_ ? shadow_.depth : Texture2D{};
    }
    Shader actorShader() const {
        return prepared_ ? actor_ : Shader{};
    }
    void bind(Shader shader) const;
    void beginPrimitives() const;
    void endPrimitives() const;
    void draw(Mesh mesh, Material material, Matrix transform) const;
    void drawInstanced(Mesh mesh, Material material, const Matrix *transforms, int count) const;
    static std::string withShadows(const char *fragment);
    static Vector3 sun(bool basin=false);
    float storyProgress() const { return survey() ? -1.f : storyProgress_; }
    WitnessAccount storyLead() const { return survey()?WitnessAccount::None:lead_; }
    float storyTime() const { return storyTime_; }
    bool setStoryLight(WitnessAccount lead,float progress,float time) {
        storyTime_=time;
        if(lead_==lead && storyProgress_==progress)return false;
        lead_=lead;
        storyProgress_=progress;
        invalidate();
        return true;
    }
    Vector3 canyonSunOffset() const {
        switch(storyLead()) {
        case WitnessAccount::Rourke:return {-18,11-3.5f*storyProgress(),6};
        case WitnessAccount::Eleanor:return {-15,9,-7};
        case WitnessAccount::Mercer:return {-8,23,4};
        default:return {-13,16,3};
        }
    }
    bool basinSun() const { return basinSun_; }
    bool originalCanyonView() const { return basinSun_ && !survey() && visualStyle_==VisualStyle::Original; }
    bool survey() const { return basinSun_ && surveyWidth_>0; }
    void setBasinFocus(Vector3 player,float surveyWidth=0) {
        basinFocus_={player.x,0,player.z};
        surveyWidth_=surveyWidth;
    }
    void setBasinSun(bool enabled) {
        if (basinSun_!=enabled) { basinSun_=enabled; invalidate(); }
    }

  private:
    static constexpr int Size = 2048;
    RenderTexture2D shadow_{}, staticShadow_{};
    std::vector<ParticleLight> fireLights_;
    Vector4 campLight_{};
    Shader instanceDepth_{}, meshDepth_{}, primitiveDepth_{}, actor_{}, primitive_{};
    Matrix view_{}, lightVP_{};
    Vector3 focus_{}, basinFocus_{};
    bool basinSun_ = false;
    WitnessAccount lead_=WitnessAccount::None;
    float storyTime_=0;
    float span_ = 0, surveyWidth_ = 0, storyProgress_ = -1;
    bool attempted_ = false, dirty_ = true, prepared_ = false;
    VisualStyle visualStyle_ = VisualStyle::Original;
    bool load();
};
} // namespace dw
