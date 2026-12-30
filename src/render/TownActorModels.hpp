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
    void drawTom(Vector3 at,Shader shader,Texture2D shadow) {
        if(!bandit_.attempted() && bandit_.load(modelPath("bandit"),true)) {
            const auto bounds=GetModelBoundingBox(bandit_.model());
            banditScale_=2.05f/std::max(.1f,bounds.max.y-bounds.min.y);
        }
        if(bandit_.pose(0,0,0))bandit_.draw(at,{-.35f,0,.94f},banditScale_,shader,shadow,1);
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
    void draw(const TownCharacters &characters, Shader shader = {}, Texture2D shadow = {}, bool signal = false) {
        prepare(characters);
        for (const auto &c : characters.residents()) {
            auto &model = modelFor(c.definition.model);
            const float scale = c.definition.scale * (c.definition.model == "bandit" ? banditScale_ : c.definition.model=="conductor"?conductorScale_:1);
            const auto &id = c.definition.id;
            const int costume = signal ? signalCostume(id)
                                : !artPoc                   ? 0
                                : id == "story-scout"     ? 2
                                : id == "story-commander" ? 3
                                : id == "story-wife"      ? 4
                                                          : 0;
            if (model.pose(c.phase, c.walking, c.alternate))
                model.draw(c.position, c.facing, scale, shader, shadow, costume);
        }
    }
  private:
    static int signalCostume(const std::string &id) {
        if(id=="tom-pike")return 1;
        if(id=="story-scout")return 2;
        if(id=="wheelwright")return 3;
        if(id=="mrs-pike")return 4;
        if(id=="story-outlaw")return 5;
        if(id=="lt-mercer")return 6;
        return 0;
    }
    SkinnedModel cowgirl_, bandit_, conductor_;
    float banditScale_ = 1, conductorScale_ = 1;
    SkinnedModel &modelFor(const std::string &name) { return name=="bandit"?bandit_:name=="conductor"?conductor_:cowgirl_; }
};
}
