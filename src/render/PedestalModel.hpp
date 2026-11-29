#pragma once
#include "combat/Simulation.hpp"
#include "render/StaticPropModel.hpp"

namespace dw {
// The complete stump fits the existing pedestal prism. Gameplay keeps ownership
// of collision, reward admission and the empty/spent pedestal lifetime.
class PedestalModel {
 public:
    bool prepare(){return model_.prepare("props/scene-models/pedestal-stump.glb");}
    bool ready()const{return model_.ready();}
    void unload(){model_.unload();}
    Box bounds(Vector3 p)const{return model_.bounds(MatrixTranslate(p.x,0,p.z));}
    void draw(Vector3 p,Shader shader={},Texture2D shadow={})const{model_.draw(MatrixTranslate(p.x,0,p.z),shader,shadow);}
    template<class Emit> static void visit(const Simulation &s,Emit emit){
        for(int i=0;i<s.arena.roomCount();++i){
            const auto &room=s.arena.rooms[size_t(i)];
            if((room.kind!=RoomKind::Power&&!s.rewardAvailable(i)&&!(s.hasSourceBoss(i)&&s.arena.bossRewardPedestal))||
               distance(s.player.position,s.rewardPosition(i))>60)continue;
            if(s.hasSourceBoss(i)&&!s.arena.bossRewardPedestal)continue;
            emit(s.rewardPosition(i));
        }
    }
 private:
    StaticPropModel model_;
};
} // namespace dw
