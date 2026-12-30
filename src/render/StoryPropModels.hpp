#pragma once
#include "render/StaticPropModel.hpp"
#include "world/Expedition.hpp"
namespace dw {
// Presentation only: existing quest sites retain their walkability and interactions.
class StoryPropModels {
 public:
    void unload(){case_.unload();map_.unload();gun_.unload();board_.unload();mount_.unload();}
    bool prepareSurvey(){return case_.prepare("props/scene-models/survey-case.glb")&&map_.prepare("props/scene-models/story-map.glb");}
    bool surveyReady()const{return case_.ready()&&map_.ready();}
    bool prepareEvidence(StoryRoom kind){return map_.prepare("props/scene-models/story-map.glb")&&(kind!=StoryRoom::DryCreek||gun_.prepare("props/scene-models/evidence-revolver.glb"));}
    bool evidenceReady(StoryRoom kind)const{return map_.ready()&&(kind!=StoryRoom::DryCreek||gun_.ready());}
    bool prepareBoard(){return board_.prepare("props/scene-models/mission-board.glb")&&mount_.prepare("props/scene-models/lantern-post.glb");}
    bool boardReady()const{return board_.ready()&&mount_.ready();}
    void survey(Vector3 at,Shader shader={},Texture2D shadow={})const{
        case_.draw(MatrixTranslate(at.x,at.y,at.z),shader,shadow);
        map_.draw(transform(add(at,{0,case_.bounds().max.y,0}),.65f),shader,shadow);
    }
    void evidence(Vector3 at,StoryRoom kind,Shader shader={},Texture2D shadow={})const{
        map_.draw(transform(add(at,{-.2f,0,-.1f}),.65f),shader,shadow);
        if(kind==StoryRoom::DryCreek)gun_.draw(transform(add(at,{.15f,0,.255f}),.8f),shader,shadow);
    }
    // Existing authored shell/survey cues stay separate from the owned bodies.
    // The railway mast and Mrs. Pike's lamp use the same shutter and brass rim.
    static void signalHead(Vector3 at,Vector3 facing,bool lit) {
        constexpr Color bronze{184,123,52,255}, iron{50,56,52,255};
        const auto tip=add(at,mul(facing,.37f));
        const auto across=Vector3{facing.z,0,-facing.x};
        DrawCylinder(add(at,{0,-.28f,0}),.21f,.27f,.10f,10,iron);
        DrawCylinder(add(at,{0,-.18f,0}),.18f,.18f,.36f,10,lit?Color{255,192,62,255}:Color{97,111,105,255});
        for(float sign:{-1.f,1.f})
            DrawCylinder(add(add(at,mul(across,sign*.19f)),{0,-.2f,0}),.023f,.023f,.42f,6,bronze);
        DrawCylinder(add(at,{0,.2f,0}),.08f,.29f,.14f,10,iron);
        DrawCylinderEx(at,tip,.16f,.25f,12,bronze);
        DrawCylinderEx(tip,add(tip,mul(facing,.027f)),.21f,.21f,12,lit?Color{255,248,184,255}:iron);
        for(int i=-1;i<=1;++i) {
            const auto bar=add(add(tip,mul(facing,.04f)),{0,i*.114f,0});
            DrawCylinderEx(sub(bar,mul(across,.19f)),add(bar,mul(across,.19f)),.014f,.014f,6,bronze);
        }
        if(lit) {
            DrawSphere(at,.22f,{255,227,111,255});
            DrawSphere(tip,.215f,{255,249,183,255});
            DrawSphere(tip,.57f,{255,182,55,52});
        }
    }
    // These small props mark a walkable inspection point, never a new obstacle.
    static void freight(Vector3 p,bool oil) {
        // Fort-marked tins sit on the back of the wagon. An empty rack survives a spent order.
        const Color iron{54,61,60,255},canvas{214,188,139,255};
        DrawCube(add(p,{-1.45f,1.1f,.79f}),1.42f,.11f,.48f,iron);
        if(oil)for(float x:{-1.92f,-1.46f,-1.f}) {
            DrawCube(add(p,{x,1.44f,.79f}),.38f,.62f,.34f,{92,122,116,255});
            DrawCube(add(p,{x,1.51f,.97f}),.26f,.18f,.035f,canvas);
            DrawCylinder(add(p,{x,1.75f,.79f}),.1f,.1f,.07f,8,iron);
        }
        // The stretcher bridges the shafts just beyond the canvas roof.
        DrawCube(add(p,{1.16f,.74f,0}),2,.18f,.72f,{92,57,38,255});
        DrawCube(add(p,{.99f,1,0}),1.6f,.37f,.65f,canvas);
        DrawSphere(add(p,{1.99f,1,0}),.21f,{159,107,74,255});
        DrawCube(add(p,{2.05f,1.12f,0}),.28f,.13f,.4f,RAYWHITE);
    }
    static void wheelSite(Vector3 p,StoryRoom site,bool seen,bool oil) {
        if(site==StoryRoom::WhiteStake||site==StoryRoom::Blockade) {
            DrawCube(add(p,{-.46f,.85f,-.41f}),.14f,1.7f,.14f,RAYWHITE);
            if(site==StoryRoom::WhiteStake) {
                DrawCube(add(p,{0,.08f,0}),1.25f,.07f,.84f,{233,210,167,255});
                DrawCube(add(p,{.35f,.13f,0}),.51f,.04f,.84f,{184,152,115,255});
            } else DrawCube(add(p,{-.18f,1.48f,-.41f}),.62f,.34f,.06f,seen?GREEN:MAROON);
        } else {
            if(site==StoryRoom::SpareWheel&&!seen)drainSite(p,StoryRoom::Homestead);
            else signalHead(add(p,{-.88f,.34f,-.5f}),{0,0,1},true);
            freight(add(p,{0,0,-2.5f}),oil);
        }
    }
    static void drainSite(Vector3 at,StoryRoom kind) {
        constexpr Color iron{54,61,60,255},brass{190,124,52,255},wood{105,61,32,255};
        auto p=[&](float x,float y,float z){return add(at,{x,y,z});};
        if(kind==StoryRoom::ShaftLadder) {
            for(float x:{-.43f,.43f})DrawCube(p(x,1.35f,-.5f),.1f,2.7f,.13f,wood);
            for(int i=0;i<7;++i)DrawCube(p(0,.2f+.37f*i,-.5f),.94f,.073f,.09f,i?wood:brass);
        } else if(kind==StoryRoom::Homestead) {
            DrawCube(p(-.85f,.7f,-.6f),.11f,1.4f,.12f,wood);
            signalHead(p(-.85f,1.53f,-.6f),{0,0,1},true);
            auto rim=[&](int i){return p(1+.64f*std::cos(i*Pi/8),.07f,.64f*std::sin(i*Pi/8));};
            for(int i=1;i<15;++i) {
                DrawCylinderEx(rim(i),rim(i+1),.065f,.065f,6,wood);
                if(i%2==0)DrawCylinderEx(p(1,.07f,0),rim(i),.032f,.032f,5,wood);
            }
            DrawCylinder(p(1,.05f,0),.12f,.14f,.22f,8,iron);
        } else {
            const bool camp=kind==StoryRoom::DrainCamp;
            auto base=p(-.66f,0,-.54f);
            DrawCylinder(base,.14f,.18f,1.18f,10,iron);
            DrawCylinder(add(base,{0,.82f,0}),.21f,.21f,.18f,10,brass);
            DrawCylinderEx(add(base,{0,1.1f,0}),p(-.22f,1.1f,-.54f),.1f,.1f,8,iron);
            if(camp) {
                DrawCylinder(p(.48f,0,0),.57f,.65f,.06f,10,GRAY);
                for(float x:{-.1f,1.06f})DrawCylinder(p(x,0,0),.04f,.05f,1.02f,6,wood);
                DrawCylinderEx(p(-.1f,1,0),p(1.06f,1,0),.035f,.035f,6,wood);
                DrawCylinder(p(.48f,.56f,0),.022f,.022f,.44f,6,iron);
                DrawCylinder(p(.48f,.23f,0),.29f,.22f,.36f,10,iron);
                DrawCylinder(p(.48f,.59f,0),.3f,.3f,.03f,10,brass);
            } else {
                DrawCylinderEx(p(-.72f,1.3f,-.54f),p(.58f,1.54f,-.54f),.055f,.06f,7,wood);
                DrawCylinder(p(-.66f,1.15f,-.54f),.07f,.11f,.22f,8,brass);
                DrawCylinder(p(-.08f,0,-.54f),.46f,.48f,.12f,10,iron);
            }
        }
    }
    void evidenceCues(Vector3 at,StoryRoom kind,bool flash)const{
        if(kind==StoryRoom::SignalMast) {
            DrawCube(add(at,{0,1.65f,-.5f}),.19f,3.3f,.19f,{106,67,40,255});
            DrawCube(add(at,{0,2.85f,-.5f}),1.6f,.14f,.15f,{89,54,30,255});
            for(float sign:{-1.f,1.f})
                DrawCylinderEx(add(at,{0,2.1f,-.5f}),add(at,{sign*.69f,2.83f,-.5f}),.054f,.054f,6,DARKBROWN);
            DrawCube(add(at,{0,2.18f,-.5f}),.21f,.32f,.21f,{239,227,190,255});
            signalHead(add(at,{0,3.32f,-.5f}),{0,0,1},flash);
        } else if(kind==StoryRoom::SignalCamp) {
            for(float sign:{-1.f,1.f})
                DrawCylinderEx(add(at,{-.46f,.11f,.15f*sign}),add(at,{.02f,.11f,-.15f*sign}),.025f,.025f,5,{151,48,24,255});
        } else if(kind==StoryRoom::RailwayCutting||kind==StoryRoom::SignalCutting){
            if(kind==StoryRoom::SignalCutting) {
                DrawCube(add(at,{0,.10f,.23f}),.99f,.035f,.46f,{245,222,167,255});
                const Color pencil{86,54,31,255};
                DrawCylinderEx(add(at,{-.36f,.132f,.31f}),add(at,{0,.132f,.10f}),.025f,.025f,5,pencil);
                DrawCylinderEx(add(at,{0,.132f,.10f}),add(at,{.36f,.132f,.31f}),.025f,.025f,5,pencil);
                DrawCube(add(at,{.19f,.13f,.15f}),.069f,.025f,.15f,pencil);
            } else for(int i=0;i<4;++i)DrawCylinderEx(add(at,{-.32f+i*.2f,.036f,.24f}),add(at,{-.3f+i*.2f,.036f,.40f}),.035f,.035f,6,{239,190,83,255});
        } else if(kind!=StoryRoom::DryCreek){
            DrawCube(add(at,{0,.012f,.25f}),.8f,.02f,.018f,{137,145,134,255});
            DrawCube(add(at,{.14f,.012f,.25f}),.018f,.02f,.30f,{137,145,134,255});
        }
    }
    void board(Vector3 at,Shader shader={},Texture2D shadow={})const{
        // The old marker can sit on a narrow rock/step. Mount the intact frame
        // on the accepted owned post at that point instead of implying that
        // its two frame edges must both meet the uneven terrain.
        const auto b=mount_.bounds();const float h=b.max.y-b.min.y;
        auto post=MatrixMultiply(MatrixScale(.8f,1.25f/h,.8f),MatrixTranslate(at.x,at.y,at.z-.18f));
        mount_.draw(post,shader,shadow);
        board_.draw(MatrixTranslate(at.x,at.y+.45f,at.z),shader,shadow);
    }
 private:
    static Matrix transform(Vector3 at,float scale){return MatrixMultiply(MatrixScale(scale,scale,scale),MatrixTranslate(at.x,at.y,at.z));}
    StaticPropModel case_,map_,gun_,board_,mount_;
};
}
