#pragma once
#include "platform/Assets.hpp"
#include "world/ShopCartGeometry.hpp"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <unordered_set>
namespace dw {
// Owned Frontier mine entrance mesh/material, using the shared mission passes.
class MinePortalModel {
  public:
    ~MinePortalModel(){unload();}
    MinePortalModel()=default;
    MinePortalModel(const MinePortalModel &)=delete;
    MinePortalModel &operator=(const MinePortalModel &)=delete;
    bool ready()const{return model_.meshCount>0;}
    void unload() {
        std::unordered_set<unsigned> textures;
        if(model_.meshCount) {
            for(int i=0;i<model_.materialCount;++i) {
                const auto t=model_.materials[i].maps[MATERIAL_MAP_ALBEDO].texture;
                if(t.id&&t.id!=rlGetTextureIdDefault()&&textures.insert(t.id).second)UnloadTexture(t);
            }
            UnloadModel(model_);model_={};
        }
        attempted_=false;
    }
    bool prepare() {
        if(attempted_)return ready();
        attempted_=true;
#ifdef __EMSCRIPTEN__
        const auto path=std::filesystem::path("/assets/props/mine-portal/mine-portal.glb");
#else
        auto path=sourceAssetDirectory()/"props/mine-portal/mine-portal.glb";
        if(!std::filesystem::is_regular_file(path))path=std::filesystem::path(GetApplicationDirectory())/"assets/props/mine-portal/mine-portal.glb";
#endif
        if(!std::filesystem::is_regular_file(path)){TraceLog(LOG_ERROR,"Mine portal missing: %s",path.string().c_str());return false;}
        model_=LoadModel(path.string().c_str());return ready();
    }
    void draw(Vector3 center,Vector3 facing,Shader shader={},Texture2D shadowMap={},bool railGate=false) {
        if(!prepare())return;
        const auto rotation=MatrixRotateY(std::atan2(facing.x,facing.z));
        const auto shape=railGate?MatrixMultiply(model_.transform,MatrixScale(1.34f,1.34f,1.34f)):model_.transform;
        const auto transform=MatrixMultiply(MatrixMultiply(shape,rotation),MatrixTranslate(center.x,.02f,center.z));
        rlDrawRenderBatchActive();rlDisableBackfaceCulling();
        for(int i=0;i<model_.meshCount;++i) {
            // The final two-triangle blackout belongs to the secret mine.
            // A rail gate has moving doors and must open all the way.
            if(railGate&&model_.meshes[i].triangleCount==2)continue;
            auto material=model_.materials[model_.meshMaterial[i]];
            std::array<MaterialMap,12> maps;std::copy_n(material.maps,maps.size(),maps.begin());material.maps=maps.data();
            if(shader.id){material.shader=shader;maps[MATERIAL_MAP_METALNESS].texture=shadowMap;}
            DrawMesh(model_.meshes[i],material,transform);
        }
        rlEnableBackfaceCulling();
    }
  private:
    Model model_{};bool attempted_=false;
};
} // namespace dw
