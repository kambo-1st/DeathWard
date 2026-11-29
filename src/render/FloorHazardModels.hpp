#pragma once
#include "combat/Simulation.hpp"
#include "world/SourceSecretRoom.hpp"
#include "render/StaticPropModel.hpp"
namespace dw {
// Presentation only. Existing room state, contact tests and effects remain owners.
class FloorHazardModels {
 public:
    enum Slot {SpikesRaised,SpikesSpent,PlateRaised,PlateSpent,Count};
    struct Instance {int slot,room;Matrix transform;};
    bool prepare(int slot){return slot>=0&&slot<Count&&models_[size_t(slot)].prepare(std::string("props/hazard-models/")+Names[size_t(slot)]+".glb");}
    bool ready(int slot)const{return slot>=0&&slot<Count&&models_[size_t(slot)].ready();}
    void unload(){for(auto &m:models_)m.unload();}
    Box bounds(const Instance &i)const{return models_[size_t(i.slot)].bounds(i.transform);}
    void draw(const Instance &i,Shader shader={},Texture2D shadow={})const{if(ready(i.slot))models_[size_t(i.slot)].draw(i.transform,shader,shadow);}
    template<class Emit> static void visit(const Simulation &s,Emit emit){
        for(size_t room=0;room<s.arena.rooms.size();++room){const auto &site=s.arena.rooms[room];if(!site.sacrifice)continue;
            const bool active=s.sacrificeTuning.enabled&&s.sacrificeState.offerings<EnabledSacrificeOfferings;
            emit(Instance{active?SpikesRaised:SpikesSpent,int(room),MatrixTranslate(site.center.x,0,site.center.z)});
            if(site.yellowPlate.phase==YellowPlateState::Phase::Absent)continue;
            const bool up=site.yellowPlate.phase==YellowPlateState::Phase::Idle;
            const auto at=secretCell(site,0,0);const float scale=secretCellSize(site)*.92f/1.5f;
            // Room-scaled footprint, fixed low height; pressed surface remains visible.
            const float height=up?.2575f/.2675f:.15f/.1775f;
            emit(Instance{up?PlateRaised:PlateSpent,int(room),MatrixMultiply(MatrixScale(scale,height,scale),MatrixTranslate(at.x,0,at.z))});
        }
    }
 private:
    std::array<StaticPropModel,Count> models_;
    static constexpr std::array<const char *,Count> Names{{"spikes-iron","spikes-iron-spent","plate-iron","plate-iron-spent"}};
};
} // namespace dw
