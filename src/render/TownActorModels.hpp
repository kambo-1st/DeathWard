#pragma once
#include "platform/Assets.hpp"
#include "render/SkinnedModel.hpp"
#include "world/TownCharacters.hpp"
namespace dw {
class TownActorModels {
  public:
    bool artPoc = false;
    static std::filesystem::path cowgirlPath() {
        return modelPath("cowgirl");
    }
    static std::filesystem::path modelPath(const std::string &name) {
        if(name=="conductor") {
            auto source=sourceAssetDirectory()/"cinematic_cast/conductor.glb";
            return std::filesystem::exists(source)?source:std::filesystem::path(GetApplicationDirectory())/"assets/cinematic_cast/conductor.glb";
        }
#ifdef __EMSCRIPTEN__
        return "/assets/" + name + "/" + name + ".glb";
#else
        auto relative = std::filesystem::path(name) / (name + ".glb");
        auto source = sourceAssetDirectory() / relative;
        return std::filesystem::is_regular_file(source) ? source :
            std::filesystem::path(GetApplicationDirectory()) / "assets" / relative;
#endif
    }
    void unload() { cowgirl_.unload(); bandit_.unload(); conductor_.unload(); }
    void drawRailHands(Vector3 at,Shader shader,Texture2D shadow,bool tomOnly=false) {
        if(!bandit_.attempted() && bandit_.load(modelPath("bandit"),true)) {
            const auto bounds=GetModelBoundingBox(bandit_.model());
            banditScale_=2.05f/std::max(.1f,bounds.max.y-bounds.min.y);
        }
        if(bandit_.pose(0,0,0))bandit_.draw(add(at,{0,0,-1}),{.6f,0,.8f},banditScale_,shader,shadow);
        if(!tomOnly && bandit_.pose(.8f,0,0))bandit_.draw(add(at,{.6f,0,-1}),{-.3f,0,.95f},banditScale_,shader,shadow);
    }
    void prepare(const TownCharacters &characters) {
        for (const auto &c : characters.residents()) {
            auto &model = modelFor(c.definition.model);
            if (!model.attempted() && model.load(modelPath(c.definition.model), true) &&
                c.definition.model != "cowgirl") {
                const auto bounds = GetModelBoundingBox(model.model());
                (c.definition.model=="conductor"?conductorScale_:banditScale_) = 2.05f / std::max(.1f, bounds.max.y - bounds.min.y);
            }
        }
    }
    void draw(const TownCharacters &characters, Shader shader = {}, Texture2D shadow = {}) {
        prepare(characters);
        for (const auto &c : characters.residents()) {
            auto &model = modelFor(c.definition.model);
            const float scale = c.definition.scale * (c.definition.model == "bandit" ? banditScale_ : c.definition.model=="conductor"?conductorScale_:1);
            const auto &id = c.definition.id;
            const int costume = !artPoc                   ? 0
                                : id == "story-scout"     ? 2
                                : id == "story-commander" ? 3
                                : id == "story-wife"      ? 4
                                                          : 0;
            if (model.pose(c.phase, c.walking, c.alternate))
                model.draw(c.position, c.facing, scale, shader, shadow, costume);
        }
    }
  private:
    SkinnedModel cowgirl_, bandit_, conductor_;
    float banditScale_ = 1, conductorScale_ = 1;
    SkinnedModel &modelFor(const std::string &name) { return name=="bandit"?bandit_:name=="conductor"?conductor_:cowgirl_; }
};
}
