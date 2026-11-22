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
        if(key.kind==ItemKind::Collectible){
            switch(key.number){
                case 195:return 0;case 4:return 2;case 55:return 3;
                case 250:return 4;case 25:return 5;case 64:return 6;
                case 22:return 7;case 23:return 8;case 24:return 9;case 26:return 10;
                case 119:return 11;case 135:return 12;case 45:return 13;
                case 1:return 14;case 58:return 15;case 255:return 16;
                case 32:return 17;case 196:return 18;
                default:return -1;
            }
        }
        if(key.kind==ItemKind::Trinket){if(key.number==27)return 1;if(key.number==39)return 19;}
        return -1;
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
    std::array<StaticPropModel,20> models_;
    static constexpr std::array<const char *,20> paths_{{
        "pickups/collectible-models/medicine-case.glb","pickups/collectible-models/whip-rope.glb",
        "pickups/collectible-models/cricket-relic.glb","pickups/collectible-models/eye-lamp.glb",
        "pickups/collectible-models/bogo-tnt-box.glb","pickups/collectible-models/breakfast-tonic.glb",
        "pickups/collectible-models/sale-register.glb","pickups/collectible-models/lunch-provisions.glb",
        "pickups/collectible-models/dinner-bowl.glb","pickups/collectible-models/dessert-milk.glb",
        "pickups/collectible-models/rotten-rations.glb","pickups/collectible-models/blood-tonic.glb",
        "pickups/collectible-models/iv-infusion.glb","pickups/collectible-models/yum-flask.glb",
        "pickups/collectible-models/sad-onion-bulb.glb","pickups/collectible-models/shadow-ward-scroll.glb",
        "pickups/collectible-models/screw-hardware-bolt.glb","pickups/collectible-models/hanger-stirrup.glb",
        "pickups/collectible-models/squeezy-rabbit.glb","pickups/collectible-models/cancer-crab.glb"}};
};
} // namespace dw
