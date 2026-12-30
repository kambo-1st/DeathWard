#pragma once
#include "render/StaticPropModel.hpp"
#include "render/ShopCartModel.hpp"
#include "world/Expedition.hpp"
namespace dw {
// Presentation only: existing quest sites retain their walkability and interactions.
class StoryPropModels {
 public:
    void unload(){case_.unload();map_.unload();gun_.unload();board_.unload();mount_.unload();bed_.unload();cup_.unload();lantern_.unload();}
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
    // Optional dressing uses the same ground pivots as the trail decorator.
    // These meshes only appear after the fight and never enter the obstacle list.
    void fieldDetails(Vector3 at,StoryRoom site,Shader shader,Texture2D shadow) {
        if(site==StoryRoom::DrainCamp) {
            if(bed_.prepare("props/actor-models/camp-bed.glb")) {
                auto pose=MatrixMultiply(MatrixScale(.76f,.76f,.76f),MatrixRotateY(1.38f));
                bed_.draw(MatrixMultiply(pose,MatrixTranslate(at.x-.43f,at.y,at.z-1.42f)),shader,shadow);
            }
            if(cup_.prepare("props/actor-models/camp-cup.glb"))
                cup_.draw(transform(add(at,{1.44f,.035f,.43f}),1.2f),shader,shadow);
        } else if(site==StoryRoom::ShaftLadder && lantern_.prepare("props/actor-models/lantern.glb")) {
            lantern_.draw(transform(add(at,{1.41f,1.98f,-1.23f}),1.15f),shader,shadow);
        }
    }
    static void wheelSite(Vector3 p,StoryRoom site,bool seen,bool broken,bool oil) {
        if(site==StoryRoom::WhiteStake||site==StoryRoom::Blockade) {
            constexpr Color wood{122,72,37,255},iron{53,57,51,255},paint{248,234,201,255};
            const auto post=add(p,{-1.03f,0,.26f});
            DrawCube(add(post,{0,.93f,0}),.17f,1.86f,.17f,wood);
            DrawCube(add(post,{0,1.18f,0}),.18f,1.27f,.18f,paint);
            for(float y:{.16f,.54f,1.72f})DrawCube(add(post,{0,y,0}),.205f,.067f,.205f,iron);
            if(site==StoryRoom::WhiteStake) {
                // The covered part of the survey stays blank until the inspection.
                const auto paper=add(p,{.68f,.13f,-.69f});
                DrawCube(add(paper,{0,-.071f,0}),1.64f,.116f,1.03f,wood);
                DrawCube(paper,1.53f,.028f,.94f,{240,216,167,255});
                auto mark=[&](float x,float z){return add(paper,{x,.028f,z});};
                DrawCylinderEx(mark(-.68f,.22f),mark(-.06f,.22f),.032f,.032f,6,iron);
                if(seen) {
                    DrawCylinderEx(mark(-.06f,.22f),mark(.44f,.22f),.032f,.032f,6,iron);
                    DrawCylinderEx(mark(.44f,.22f),mark(.62f,-.19f),.032f,.032f,6,iron);
                    DrawCylinderEx(mark(.62f,-.19f),mark(.08f,-.19f),.032f,.032f,6,iron);
                } else {
                    DrawCube(mark(.35f,0),.78f,.026f,.94f,{192,156,111,255});
                    DrawTriangle3D(mark(-.04f,-.47f),mark(-.04f,-.06f),add(mark(.31f,-.47f),{0,.17f,0}),paint);
                }
                DrawCylinder(mark(-.07f,.22f),.055f,.065f,.075f,8,MAROON);
            } else {
                // The raised arm changes the silhouette as well as the signal colour.
                const auto pivot=add(post,{0,1.43f,.15f});
                const auto tip=add(pivot,{seen?-.64f:-1.07f,seen?.93f:0,0});
                const Color flag=seen?Color{56,151,108,255}:Color{191,53,35,255};
                DrawCylinderEx(pivot,tip,.097f,.125f,6,flag);
                DrawCylinderEx(Vector3Lerp(pivot,tip,.72f),Vector3Lerp(pivot,tip,.85f),.13f,.13f,6,paint);
                DrawCylinderEx(add(pivot,{0,0,-.11f}),add(pivot,{0,0,.14f}),.135f,.135f,8,iron);
                signalHead(add(post,{0,2.1f,0}),{0,0,1},seen);
            }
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
            // Lean the ladder into a braced shaft frame, clear of the inspection point.
            for(float x:{-.21f,1.32f}) {
                DrawCube(p(x,1.29f,-1.52f),.17f,2.58f,.19f,wood);
                DrawCylinderEx(p(x,.08f,-2.16f),p(x,2.36f,-1.52f),.081f,.081f,6,wood);
                for(float y:{.18f,2.28f})DrawCube(p(x,y,-1.52f),.196f,.112f,.22f,iron);
            }
            DrawCube(p(.61f,2.58f,-1.52f),2.16f,.2f,.25f,wood);
            DrawCube(p(1.38f,1.93f,-1.25f),.52f,.1f,.5f,wood);
            for(float x:{.12f,.98f})
                DrawCylinderEx(p(x,.02f,-.57f),p(x,2.93f,-1.49f),.077f,.077f,7,{172,114,64,255});
            for(int i=0;i<7;++i) {
                const float y=.22f+.37f*i,z=-.57f-.316f*y;
                DrawCylinderEx(p(.07f,y,z),p(1.03f,y,z),.055f,.055f,7,i?Color{181,129,76,255}:brass);
                for(float x:{.12f,.98f})DrawCylinderEx(p(x,y,z),p(x,y+.012f,z+.091f),.036f,.036f,7,iron);
            }
        } else if(kind==StoryRoom::Homestead) {
            DrawCube(p(-.85f,.7f,-.6f),.11f,1.4f,.12f,wood);
            signalHead(p(-.85f,1.53f,-.6f),{0,0,1},true);
            wheel(p(1,.07f,0),.61f,true);
        } else {
            const bool camp=kind==StoryRoom::DrainCamp;
            const Color enamel{59,114,104,255};
            const auto base=p(-1.28f,0,.24f);
            auto ring=[&](float y,float radius,float height,Color color) {
                DrawCylinder(add(base,{0,y,0}),radius,radius,height,12,color);
            };
            ring(0,.35f,.13f,iron);
            ring(.13f,.184f,1.27f,camp?iron:enamel);
            ring(.94f,.235f,.24f,brass);
            for(float y:{.22f,.9f,1.17f,1.37f})ring(y,.255f,.067f,iron);
            for(int i=0;i<6;++i)
                DrawCylinder(add(base,{.285f*std::cos(i*Pi/3),.13f,.285f*std::sin(i*Pi/3)}),.035f,.04f,.05f,6,brass);
            DrawCylinderEx(p(-1.28f,1.25f,.24f),p(-.75f,1.25f,.24f),.11f,.11f,8,iron);
            DrawCylinder(p(-.75f,1.06f,.24f),.118f,.129f,.29f,8,iron);
            DrawCylinder(p(-.75f,1.04f,.24f),.132f,.132f,.072f,8,brass);
            if(camp) {
                // Cold ash, a full pot and an abandoned plate. Nothing here is a pickup.
                const auto pit=p(.93f,0,-.39f);
                DrawCylinder(pit,.54f,.56f,.049f,12,{77,69,62,255});
                for(int i=0;i<10;++i) {
                    auto rock=add(pit,{.55f*std::cos(i*Pi/5),.016f,.55f*std::sin(i*Pi/5)});
                    DrawSphereEx(rock,.14f+.024f*(i%2),3,5,i%2?Color{140,109,89,255}:Color{106,88,77,255});
                }
                for(float side:{-1.f,1.f}) {
                    DrawCylinderEx(add(pit,{-.33f,.081f,.21f*side}),add(pit,{.33f,.081f,-.21f*side}),.065f,.065f,5,iron);
                    DrawCylinder(add(pit,{.69f*side,0,0}),.042f,.062f,1.23f,6,wood);
                    DrawCylinderEx(add(pit,{0,.95f,0}),add(pit,{.33f*side,.69f,0}),.021f,.021f,6,iron);
                }
                DrawCylinderEx(add(pit,{-.8f,1.15f,0}),add(pit,{.8f,1.15f,0}),.052f,.052f,6,wood);
                DrawCylinder(add(pit,{0,.94f,0}),.025f,.025f,.22f,6,iron);
                DrawCylinder(add(pit,{0,.27f,0}),.35f,.245f,.39f,10,iron);
                DrawCylinder(add(pit,{0,.66f,0}),.366f,.366f,.055f,10,brass);
                DrawCylinder(add(pit,{0,.715f,0}),.30f,.30f,.012f,10,{122,64,33,255});
                DrawCylinder(p(.94f,.016f,.55f),.28f,.22f,.057f,10,{205,192,158,255});
                DrawCylinder(p(.94f,.073f,.55f),.21f,.21f,.02f,10,{156,85,42,255});
            } else {
                ring(1.43f,.115f,.245f,brass);
                DrawCylinderEx(p(-1.02f,1.72f,.24f),p(-1.89f,1.27f,.24f),.058f,.07f,7,iron);
                DrawCylinderEx(p(-1.89f,1.27f,.24f),p(-2.16f,.86f,.24f),.082f,.074f,7,wood);
                DrawCylinderEx(p(-1.28f,1.593f,.11f),p(-1.28f,1.593f,.37f),.087f,.087f,8,brass);
                // Open slats expose the dark drain without cutting the generated ground.
                DrawCube(p(-.68f,.048f,.24f),.98f,.09f,.91f,iron);
                for(int i=0;i<6;++i)DrawCube(p(-.99f+i*.144f,.112f,.24f),.067f,.04f,.84f,{128,133,118,255});
                for(float z:{-.21f,.69f})DrawCube(p(-.68f,.12f,z),1.04f,.085f,.1f,brass);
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
    StaticPropModel case_,map_,gun_,board_,mount_,bed_,cup_,lantern_;
};
}
