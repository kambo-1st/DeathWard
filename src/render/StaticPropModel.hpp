#pragma once
#include "platform/Assets.hpp"
#include "core/Types.hpp"
#include "render/PlayerOcclusion.hpp"
#include "raymath.h"
#include "rlgl.h"
#include <array>
#include <unordered_set>
namespace dw {
// Small owned meshes shared by actor presentation, with per-draw material state.
class StaticPropModel {
 public:
    StaticPropModel()=default;
    StaticPropModel(const StaticPropModel&)=delete;
    StaticPropModel& operator=(const StaticPropModel&)=delete;
    ~StaticPropModel(){unload();}
    static std::filesystem::path path(const std::filesystem::path &relative) {
#ifdef __EMSCRIPTEN__
        return std::filesystem::path("/assets")/relative;
#else
        auto p=sourceAssetDirectory()/relative;
        return std::filesystem::is_regular_file(p)?p:std::filesystem::path(GetApplicationDirectory())/"assets"/relative;
#endif
    }
    bool prepare(const std::filesystem::path &relative) {
        if(attempted_)return ready();
        attempted_=true;auto p=path(relative);
        if(!std::filesystem::is_regular_file(p))return false;
        model_=LoadModel(p.string().c_str());return ready();
    }
    bool ready()const{return model_.meshCount>0;}
    int meshCount() const { return model_.meshCount; }
    void unload() {
        std::unordered_set<unsigned> textures;
        if(ready()) {
            for(int i=0;i<model_.materialCount;++i){auto t=model_.materials[i].maps[MATERIAL_MAP_ALBEDO].texture;if(t.id&&t.id!=rlGetTextureIdDefault()&&textures.insert(t.id).second)UnloadTexture(t);}
            UnloadModel(model_);model_={};
        }
        attempted_=false;
    }
    Box bounds(Matrix transform=MatrixIdentity(),int part=-1)const {
        const auto b=part>=0 && part<model_.meshCount ? GetMeshBoundingBox(model_.meshes[part]) : GetModelBoundingBox(model_);
        transform=MatrixMultiply(model_.transform,transform);
        Box out{{1e20f,1e20f,1e20f},{-1e20f,-1e20f,-1e20f}};
        for(int i=0;i<8;++i){auto p=Vector3Transform({i&1?b.max.x:b.min.x,i&2?b.max.y:b.min.y,i&4?b.max.z:b.min.z},transform);out.min=Vector3Min(out.min,p);out.max=Vector3Max(out.max,p);}return out;
    }
    bool blocks(const PlayerOcclusion &occlusion, Matrix transform) const {
        transform = MatrixMultiply(model_.transform, transform);
        for (int i = 0; i < model_.meshCount; ++i)
            if (occlusion.blocks(model_.meshes[i], transform))
                return true;
        return false;
    }
    void draw(Matrix transform,Shader shader={},Texture2D shadow={},Color tint=WHITE,bool solid=false,int part=-1)const {
        if(!ready() || part>=model_.meshCount)return;
        transform=MatrixMultiply(model_.transform,transform);rlDrawRenderBatchActive();rlDisableBackfaceCulling();
        const int end=part<0?model_.meshCount:part+1;
        for(int i=part<0?0:part;i<end;++i){auto material=model_.materials[model_.meshMaterial[i]];std::array<MaterialMap,12> maps;std::copy_n(material.maps,maps.size(),maps.begin());material.maps=maps.data();
            auto &albedo=maps[MATERIAL_MAP_ALBEDO];albedo.color=solid?tint:ColorTint(albedo.color,tint);
            if(solid)albedo.texture={rlGetTextureIdDefault(),1,1,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            if(shader.id){material.shader=shader;maps[MATERIAL_MAP_METALNESS].texture=shadow;}
            DrawMesh(model_.meshes[i],material,transform);
        }
        rlEnableBackfaceCulling();
    }
 private:
    Model model_{};bool attempted_=false;
};
}
