#pragma once
#include "combat/Simulation.hpp"
#include "render/StaticPropModel.hpp"

namespace dw {
// Immutable presentation instances shared by color/shadow passes and fuse cues.
// No motion, fuse, source/payload identity or room state is advanced here.
class BombModels {
 public:
    enum Slot {Ordinary,Super,Hot,Sad,Brimstone,Count};
    struct Instance {Slot slot;Matrix transform;};
    bool prepare(Slot slot){return models_[slot].prepare(std::string("props/scene-models/")+Names[slot]+".glb");}
    bool ready(Slot slot)const{return models_[slot].ready();}
    void unload(){for(auto &m:models_)m.unload();}
    Box bounds(const Instance &i)const{return models_[i.slot].bounds(i.transform);}
    void draw(const Instance &i,Shader shader={},Texture2D shadow={})const{models_[i.slot].draw(i.transform,shader,shadow);}
    static Vector3 fuse(const Instance &i){return Vector3Transform(i.slot==Brimstone?Vector3{.28f,.40f,0}:Vector3{.47f,.52f,0},i.transform);}
    static Matrix at(Vector3 p,float scale,float baseOffset,float yaw=0){
        return MatrixMultiply(MatrixMultiply(MatrixScale(scale,scale,scale),MatrixRotateY(yaw)),
                              MatrixTranslate(p.x,p.y+baseOffset,p.z));
    }
    static Instance boss(const Hazard &h){
        const float scale=h.secondary?.7f:1;
        return {Super,at(h.position,scale,-.18f,(h.settled?25:h.age*210)*DEG2RAD)};
    }
    static Instance supplied(const SuppliedBomb &b){
        // Keep the carried prop above the hat; resting bodies meet the floor at
        // the charge's existing .18 ground offset. Physics remains untouched.
        return {Ordinary,at(b.charge.position,.8f,(b.state==SuppliedBombState::Carried?.92f:0)-.18f)};
    }
    static Instance enemy(const EnemyBomb &b){
        const auto slot=b.configured&&b.rules.payload==EnemyBombPayload::Brimstone?Brimstone:
            b.bagBomb&&b.bagBomb->motion.variant==4?Super:
            b.configured&&b.rules.payload==EnemyBombPayload::Hot?Hot:
            b.configured&&b.rules.payload==EnemyBombPayload::Sad?Sad:Ordinary;
        return {slot,at(b.charge.position,slot==Brimstone?1.f:b.bagBomb?.9f:.6f,b.bagBomb?-.3f:-.18f)};
    }
    template<class Emit> static void visit(const Simulation &s,Emit emit){
        for(const auto &h:s.hazards)if(h.alive&&h.kind==HazardKind::BossCharge)emit(boss(h));
        for(const auto &b:s.suppliedBombs)if(b.room==s.room&&b.charge.alive)emit(supplied(b));
        for(const auto &b:s.enemyBombs)if(b.room==s.room&&b.charge.alive&&!b.detonated&&!b.blastMarker)emit(enemy(b));
    }
 private:
    std::array<StaticPropModel,Count> models_;
    static constexpr std::array<const char *,Count> Names{{"bomb-bundle","bomb-bundle-super","bomb-bundle-hot","bomb-bundle-sad","bomb-bundle-brimstone"}};
};
} // namespace dw
