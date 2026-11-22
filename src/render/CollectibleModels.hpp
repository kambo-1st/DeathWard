#pragma once
#include "content/ContentId.hpp"
#include "render/StaticPropModel.hpp"
namespace dw {
// A single presentation lookup for the selected items across shops, treasure,
// dropped collectibles and trinkets. It never grants or updates an item.
class CollectibleModels {
 public:
    static int slot(const ItemKey &key){
        if(key.package!="isaac")return -1;
        if(key.kind==ItemKind::Collectible)return key.number==195?0:key.number==4?2:key.number==55?3:key.number==250?4:key.number==25?5:key.number==64?6:-1;
        return key.kind==ItemKind::Trinket&&key.number==27?1:-1;
    }
    bool prepare(const ItemKey &key){const int i=slot(key);return i>=0&&models_[size_t(i)].prepare(paths_[size_t(i)]);}
    bool ready(const ItemKey &key)const{const int i=slot(key);return i>=0&&models_[size_t(i)].ready();}
    bool draw(const ItemKey &key,Vector3 at,float scale=1,Shader shader={},Texture2D shadow={}){
        if(!prepare(key))return false;
        const Color tint=slot(key)==1?Color{132,91,55,255}:WHITE;
        if(scale>0)models_[size_t(slot(key))].draw(transform(at,scale),shader,shadow,ColorAlpha(tint,std::clamp(scale,0.f,1.f)));
        return true;
    }
    std::optional<Box> bounds(const ItemKey &key,Vector3 at,float scale=1){if(!prepare(key))return {};return models_[size_t(slot(key))].bounds(transform(at,scale));}
    void unload(){for(auto &m:models_)m.unload();}
 private:
    static Matrix transform(Vector3 at,float scale){return MatrixMultiply(MatrixScale(scale,scale,scale),MatrixTranslate(at.x,at.y,at.z));}
    std::array<StaticPropModel,7> models_;
    static constexpr std::array<const char *,7> paths_{{"pickups/collectible-models/medicine-case.glb","pickups/collectible-models/whip-rope.glb","pickups/collectible-models/cricket-relic.glb","pickups/collectible-models/eye-lamp.glb","pickups/collectible-models/bogo-tnt-box.glb","pickups/collectible-models/breakfast-tonic.glb","pickups/collectible-models/sale-register.glb"}};
};
} // namespace dw
