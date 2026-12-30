#pragma once
#include "render/StaticPropModel.hpp"
#include "render/ShopCartModel.hpp"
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
            for(int layer=1;layer<=5;++layer)
                DrawSphereEx(tip,.22f+layer*.076f,6,10,{255,182,55,12});
        }
    }
    // The litter and oil rack ride on the wagon even when its rear axle drops.
    static void freight(Vector3 at,bool oil,bool broken=false) {
        constexpr Color iron{54,61,60,255},canvas{235,215,166,255},brass{205,151,73,255};
        constexpr Color timber{129,78,43,255},leather{71,44,33,255},wool{153,58,39,255};
        rlPushMatrix();
        rlTranslatef(at.x,at.y,at.z);
        if(broken)rlRotatef(ShopCartModel::BrokenTilt*RAD2DEG,0,0,1);
        // Strapped cans leave an empty wooden cradle when the oil is spent.
        DrawCube({-1.42f,1.1f,.75f},1.53f,.09f,.58f,timber);
        for(float x:{-2.14f,-.7f}) {
            DrawCube({x,1.3f,.76f},.07f,.45f,.53f,iron);
            DrawCylinderEx({x,.82f,.42f},{x,1.08f,1},.04f,.04f,6,iron);
        }
        if(oil)for(float x:{-1.87f,-1.42f,-.97f}) {
            DrawCylinder({x,1.14f,.77f},.21f,.21f,.58f,10,{61,116,110,255});
            for(float y:{1.15f,1.66f})DrawCylinder({x,y,.77f},.22f,.22f,.05f,10,iron);
            DrawCylinder({x,1.71f,.77f},.09f,.19f,.065f,10,brass);
            DrawCylinder({x,1.77f,.77f},.078f,.078f,.065f,8,iron);
            DrawCylinderEx({x,1.5f,.95f},{x,1.5f,.99f},.095f,.095f,8,canvas);
        }
        DrawCube({-1.42f,1.31f,1.02f},1.52f,.095f,.065f,timber);
        for(float x:{-2.14f,-.7f})DrawCube({x,1.31f,1.06f},.065f,.07f,.02f,brass);

        DrawCube({1.22f,.72f,-.14f},2.12f,.1f,.78f,canvas);
        for(float z:{-.55f,.27f}) {
            DrawCylinderEx({.08f,.73f,z},{2.5f,.73f,z},.05f,.05f,7,timber);
            for(float x:{.3f,1.75f,2.2f})
                DrawCylinderEx({x,.73f,z},{x+.08f,.73f,z},.062f,.062f,7,leather);
        }
        for(float z:{-.26f,-.02f}) {
            DrawCylinderEx({.19f,.85f,z},{.53f,.85f,z},.09f,.105f,7,leather);
            DrawCylinder({.23f,.84f,z},.072f,.095f,.18f,7,leather);
        }
        // Taper the wool blanket from boots to shoulders, with a woven border.
        auto fold=[](float x,float end,float a,float b,Color color) {
            DrawCylinderEx({x,.84f,-.14f},{end,.84f,-.14f},a,b,10,color);
        };
        fold(.39f,.53f,.21f,.24f,wool);
        fold(.53f,.6f,.24f,.25f,canvas);
        fold(.6f,1.39f,.25f,.31f,wool);
        fold(1.39f,1.48f,.31f,.33f,canvas);
        fold(1.48f,1.57f,.33f,.32f,wool);
        fold(1.57f,1.61f,.32f,.31f,canvas);
        fold(1.61f,1.81f,.31f,.22f,wool);
        DrawCube({2,.82f,-.14f},.5f,.12f,.57f,{182,164,125,255});
        DrawSphereEx({1.98f,1.f,-.14f},.192f,6,10,{185,122,82,255});
        DrawSphereEx({2.07f,.982f,-.14f},.18f,6,10,leather);
        DrawCylinderEx({2,1,-.14f},{2.115f,1,-.14f},.205f,.18f,12,{246,235,201,255});
        rlPopMatrix();
    }
    static void wheel(Vector3 center,float radius,bool broken) {
        constexpr Color oak{144,84,38,255},iron{64,60,53,255};
        auto rim=[&](int i,float scale) {
            return add(center,{radius*scale*std::cos(i*Pi/8),0,radius*scale*std::sin(i*Pi/8)});
        };
        for(int i=broken?1:0;i<(broken?15:16);++i) {
            DrawCylinderEx(rim(i,1),rim(i+1,1),radius*.1f,radius*.1f,6,oak);
            DrawCylinderEx(rim(i,1.09f),rim(i+1,1.09f),radius*.05f,radius*.05f,6,iron);
            if(i%2==0)DrawCylinderEx(center,rim(i,1),.027f,.027f,5,oak);
        }
        DrawCylinder(add(center,{0,-.045f,0}),.096f,.12f,.15f,8,iron);
        DrawCylinder(add(center,{0,.105f,0}),.05f,.06f,.035f,8,{197,139,65,255});
    }
    static void workTable(Vector3 top,bool bench,bool compass,bool signedReport) {
        constexpr Color oak{129,80,48,255},dark{81,48,34,255},iron{46,54,55,255};
        constexpr Color brass{214,158,66,255},paper{233,211,164,255},red{167,46,26,255};
        auto p=[&](float x,float y,float z){return add(top,{x,y,z});};
        for(float x:{-1.f,1.f}) {
            for(float z:{-.39f,.39f})DrawCube(p(x,-.47f,z),.13f,.94f,.13f,dark);
            DrawCube(p(x,-.21f,0),.14f,.12f,.98f,oak);
        }
        DrawCube(p(0,-.12f,0),2.26f,.13f,.82f,dark);
        for(int i=0;i<4;++i) {
            const float z=(i-1.5f)*.25f;
            DrawCube(p(0,0,z),2.4f,.14f,.24f,i%2?oak:Color{113,68,43,255});
            for(float x:{-1.f,1.f})DrawCylinder(p(x,.07f,z),.023f,.023f,.012f,6,iron);
        }
        if(bench) {
            wheel(p(-.61f,.121f,0),.37f,false);
            DrawCylinderEx(p(-.05f,.112f,.36f),p(.14f,.112f,-.21f),.041f,.033f,6,dark);
            DrawCylinderEx(p(-.016f,.14f,-.28f),p(.29f,.14f,-.18f),.076f,.068f,5,iron);
            if(!compass)return;
            // Open the hinged lid beside the dial when the wheelwright reveals it.
            constexpr Color silver{195,204,205,255};
            DrawCube(p(.945f,.11f,0),.24f,.055f,.104f,{117,59,32,255});
            DrawCylinder(p(.62f,.074f,0),.24f,.24f,.09f,16,silver);
            DrawCylinder(p(.62f,.164f,0),.205f,.205f,.014f,16,iron);
            DrawCylinder(p(.62f,.179f,0),.177f,.177f,.009f,16,paper);
            DrawTriangle3D(p(.55f,.19f,-.154f),p(.577f,.19f,.021f),p(.663f,.19f,-.021f),red);
            DrawTriangle3D(p(.69f,.19f,.154f),p(.663f,.19f,-.021f),p(.577f,.19f,.021f),iron);
            DrawCylinder(p(.62f,.19f,0),.036f,.036f,.021f,8,brass);
            DrawCylinderEx(p(.62f,.34f,-.34f),p(.62f,.36f,-.3f),.224f,.224f,16,silver);
            DrawCylinderEx(p(.62f,.36f,-.3f),p(.62f,.37f,-.28f),.18f,.18f,16,{137,152,152,255});
        } else {
            DrawCube(p(.25f,.095f,0),.91f,.05f,.68f,paper);
            for(int i=0;i<4;++i)DrawCube(p(.21f,.123f,-.22f+.081f*i),i?.66f:.43f,.008f,.019f,dark);
            if(signedReport)DrawCylinder(p(.54f,.124f,.18f),.092f,.09f,.033f,9,red);
            DrawCylinder(p(-.57f,.07f,0),.088f,.138f,.18f,8,iron);
            DrawCylinder(p(-.57f,.25f,0),.09f,.09f,.041f,8,brass);
            DrawCylinderEx(p(-.57f,.285f,0),p(-.89f,.7f,-.1f),.018f,.03f,6,dark);
            DrawCylinderEx(p(-.77f,.54f,-.06f),p(-.99f,.84f,-.13f),.077f,.01f,5,paper);
        }
    }
    static void wheelSite(Vector3 p,StoryRoom site,bool seen,bool broken,bool oil) {
        if(site==StoryRoom::WhiteStake||site==StoryRoom::Blockade) {
            DrawCube(add(p,{-.46f,.85f,-.41f}),.14f,1.7f,.14f,RAYWHITE);
            if(site==StoryRoom::WhiteStake) {
                DrawCube(add(p,{0,.08f,0}),1.25f,.07f,.84f,{233,210,167,255});
                DrawCube(add(p,{.35f,.13f,0}),.51f,.04f,.84f,{184,152,115,255});
            } else DrawCube(add(p,{-.18f,1.48f,-.41f}),.62f,.34f,.06f,seen?GREEN:MAROON);
        } else {
            if(broken)drainSite(p,StoryRoom::Homestead);
            else signalHead(add(p,{-.88f,.34f,-.5f}),{0,0,1},true);
            freight(add(p,{0,0,-2.5f}),oil,broken);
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
            wheel(p(1,.07f,0),.61f,true);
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
