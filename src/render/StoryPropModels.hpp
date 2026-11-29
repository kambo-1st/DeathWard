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
    void evidenceCues(Vector3 at,StoryRoom kind)const{
        if(kind==StoryRoom::RailwayCutting){
            for(int i=0;i<4;++i)DrawCylinderEx(add(at,{-.32f+i*.2f,.036f,.24f}),add(at,{-.3f+i*.2f,.036f,.40f}),.035f,.035f,6,{239,190,83,255});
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
