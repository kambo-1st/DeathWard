#pragma once
#include "render/SkinnedModel.hpp"
#include "render/StaticPropModel.hpp"
#include "world/Dungeon.hpp"
namespace dw {
// Existing service presentation only. Animation consumes the saved run clock.
class SurgeonModel {
 public:
    void unload(){person_.unload();table_.unload();case_.unload();bottle_.unload();cup_.unload();attempted_=ready_=false;}
    bool ready()const{return ready_;}
    static Vector3 facing(const RoomLayout &site){
        auto direction=horizontal(sub(site.center,site.objective));
        if(Vector3LengthSqr(direction)<.25f)direction=horizontal(sub(site.entry,site.objective));
        return Vector3LengthSqr(direction)>.001f?unit(direction):Vector3{0,0,1};
    }
    bool prepare(){
        if(attempted_)return ready_;
        attempted_=true;
        if(!person_.load(StaticPropModel::path("npcs/surgeon/surgeon.glb"))||
           !table_.prepare("npcs/surgeon/table.glb")||!case_.prepare("npcs/surgeon/case.glb")||
           !bottle_.prepare("npcs/surgeon/bottle.glb")||!cup_.prepare("npcs/surgeon/cup.glb"))return false;
        if(!person_.poseCinematic(.4,false,false,false))return false;
        auto b=person_.bounds({},{0,0,1},1);scale_=2.2f/(b.max.y-b.min.y);
        center_={(b.max.x+b.min.x)*.5f*scale_,0,(b.max.z+b.min.z)*.5f*scale_};
        ready_=true;return true;
    }
    void draw(const RoomLayout &site,double seconds,bool talking,Shader shader={},Texture2D shadow={}){
        if(!ready())return;
        const Vector3 at{site.objective.x,0,site.objective.z},face=facing(site);
        const float yaw=std::atan2(face.x,face.z);
        const auto turn=MatrixRotateY(yaw);
        const auto transform=[&](Vector3 p){return MatrixMultiply(MatrixMultiply(translate(p),turn),translate(at));};
        person_.poseCinematic(seconds,false,false,talking);
        const auto b=person_.bounds({},face,scale_);
        const auto center=Vector3Transform(center_,turn);
        person_.draw(add(at,{-center.x,-b.min.y,-center.z}),face,scale_,shader,shadow);
        table_.draw(transform({0,0,1.1f}),shader,shadow);
        const float top=table_.bounds().max.y;
        case_.draw(transform({-.25f,top,1.1f}),shader,shadow);
        bottle_.draw(transform({.32f,top,1.04f}),shader,shadow);
        cup_.draw(transform({.56f,top,1.18f}),shader,shadow);
    }
    // Explicitly authored service badge; emitted in both primitive light/depth passes.
    void badge(const RoomLayout &site)const{
        if(!ready())return;
        const auto b=case_.bounds();
        const auto face=facing(site);
        const Vector3 p{-.25f,table_.bounds().max.y+(b.min.y+b.max.y)*.5f,1.1f+b.max.z-.018f};
        rlPushMatrix();rlTranslatef(site.objective.x,0,site.objective.z);rlRotatef(std::atan2(face.x,face.z)*RAD2DEG,0,1,0);
        DrawCube(p,.16f,.11f,.009f,{242,226,198,255});
        DrawCube(add(p,{0,0,.007f}),.032f,.085f,.009f,{66,120,110,255});
        DrawCube(add(p,{0,0,.008f}),.105f,.028f,.009f,{66,120,110,255});
        rlPopMatrix();
    }
 private:
    static Matrix translate(Vector3 p){return MatrixTranslate(p.x,p.y,p.z);}
    SkinnedModel person_;StaticPropModel table_,case_,bottle_,cup_;
    Vector3 center_{};float scale_=1;bool attempted_=false,ready_=false;
};
}
