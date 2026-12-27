#pragma once
#include "core/VisualSettings.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include "render/StaticPropModel.hpp"

namespace dw {
// Presentation only. The existing bounds, health, fuse and destroyed state own
// collision and lifecycle; drawing never changes those values.
class BreakableModels {
  public:
    void setCoverStyle(BreakableCover style) {
        cover_ = validBreakableCover(int(style)) ? style : DefaultBreakableCover;
    }
    static int slot(BreakableKind kind) {
        switch(kind) {
        case BreakableKind::BasementAltRock:return 0;
        case BreakableKind::SourceTnt:return 1;
        case BreakableKind::PowderBarrel:return 2;
        case BreakableKind::CrackedRock:return 3;
        case BreakableKind::OreSeam:return 4;
        default:return -1;
        }
    }
    bool prepare(const Breakable &p) {
        if (p.kind == BreakableKind::Dung) {
            auto &model = covers_[size_t(cover_)];
            if (!model.ready()) model.prepare(CoverFiles[size_t(cover_)]);
            return ready(p);
        }
        const int i=slot(p.kind);if(i<0)return false;
        auto &a=assets_[size_t(i)];
        if(!a.attempted) {
            a.attempted=true;
            const std::string base=Names[size_t(i)];
            const auto broken=i==4?std::string(Names[3]):base;
            a.ready=a.intact.prepare(base+".glb")&&a.broken.prepare(broken+"-broken.glb");
            if(a.ready){a.bounds[0]=a.intact.bounds();a.bounds[1]=a.broken.bounds();}
        }
        return a.ready;
    }
    bool ready(const Breakable &p) const {
        if (p.kind == BreakableKind::Dung) return covers_[size_t(cover_)].meshCount() == 3 * Variations;
        const int i=slot(p.kind);return i>=0&&assets_[size_t(i)].ready;
    }
    void unload(){
        for (auto &model : covers_) model.unload();
        for(auto &a:assets_){a.intact.unload();a.broken.unload();a.attempted=a.ready=false;}
    }
    std::optional<Box> bounds(const Breakable &p, const Arena *arena=nullptr) {
        if(!prepare(p))return {};
        if (p.kind == BreakableKind::Dung)
            return covers_[size_t(cover_)].bounds(coverTransform(p,arena),coverPart(p));
        const auto &a=assets_[size_t(slot(p.kind))];
        return (p.destroyed?a.broken:a.intact).bounds(transform(p,a));
    }
    void draw(const Breakable &p,Shader shader={},Texture2D shadow={},unsigned char alpha=255,const Arena *arena=nullptr) const {
        if(!ready(p))return;
        if (p.kind == BreakableKind::Dung) {
            // The sun and warm fill both catch the pale upper sticks. Keep
            // the dry fibres matte without reducing the light on other props.
            const Color tint = cover_ == BreakableCover::PackRatNest ? Color{209,198,226,alpha} :
                               cover_ == BreakableCover::Tumbleweeds ? Color{188,187,247,alpha} :
                               Color{255,255,255,alpha};
            covers_[size_t(cover_)].draw(coverTransform(p,arena),shader,shadow,tint,false,coverPart(p));
            return;
        }
        const auto &a=assets_[size_t(slot(p.kind))];
        // Intact textures keep their identity; debris is slightly scorched for explosives.
        const Color tint=p.destroyed&&(p.kind==BreakableKind::SourceTnt||p.kind==BreakableKind::PowderBarrel)
            ?Color{157,143,127,alpha}:Color{255,255,255,alpha};
        (p.destroyed?a.broken:a.intact).draw(transform(p,a),shader,shadow,tint);
    }
  private:
    static constexpr int Variations = 4;
    static constexpr std::array<const char *,3> CoverFiles{
        "props/breakable-models/pack-rat-nest.glb",
        "props/breakable-models/tumbleweed-cluster.glb",
        "props/breakable-models/dried-buffalo-dung.glb"
    };
    BreakableCover cover_ = DefaultBreakableCover;
    std::array<StaticPropModel,CoverFiles.size()> covers_;

    // The exported GLBs store intact, damaged and remnant meshes in that order.
    // Stay on the same variation through damage, reloads and live style changes.
    static int coverPart(const Breakable &p) {
        const int stage = p.destroyed ? 2 : (2*p.health <= p.initialHealth ? 1 : 0);
        const auto id = p.id;
        return stage*Variations + int((id ^ (id>>4) ^ (id>>9)) % Variations);
    }
    static Matrix coverTransform(const Breakable &p, const Arena *arena) {
        const auto size = sub(p.bounds.max,p.bounds.min);
        auto base = mul(add(p.bounds.min,p.bounds.max),.5f);
        base.y = p.bounds.min.y;
        if (arena && arena->isCanyonJunction()) {
            if (arena->isCanyonCrossing())
                base.y = arena->canyon->basin()->crossing->floor(base,0).value_or(base.y);
            // The flat visual sand in CanyonScene is below the logical floor.
            if (base.y == 0) base.y = -.05f;
        }
        // Between authored stages, settle the surviving material on each hit.
        // A four-hit pile has full, compressed, torn, flattened and spent poses.
        const float fraction = float(p.health)/std::max(1,p.initialHealth);
        const float height = p.destroyed ? 1.f : (fraction > .5f ? .3f+.7f*fraction : .4f+1.2f*fraction);
        return MatrixMultiply(MatrixScale(size.x,size.y*height,size.z),MatrixTranslate(base.x,base.y,base.z));
    }
    struct Asset {StaticPropModel intact,broken;std::array<Box,2> bounds{};bool attempted=false,ready=false;};
    std::array<Asset,5> assets_;
    static constexpr std::array<const char *,5> Names{{"props/breakable-models/clay-pot","props/breakable-models/tnt-box","props/breakable-models/powder-barrel","props/hazard-models/rock-angular","props/hazard-models/rock-ore"}};
    static Matrix transform(const Breakable &p,const Asset &a) {
        const auto &b=a.bounds[p.destroyed?1:0];const auto extent=sub(b.max,b.min);
        const auto size=sub(p.bounds.max,p.bounds.min);const auto center=mul(add(p.bounds.min,p.bounds.max),.5f);
        const float footprint=p.destroyed?.72f:.98f;
        const bool rock=p.kind==BreakableKind::CrackedRock||p.kind==BreakableKind::OreSeam;
        const float height=p.destroyed?std::min(rock?.08f:.12f,size.y*.12f):std::max(.01f,size.y-.035f);
        const Vector3 scale{size.x*footprint/std::max(.001f,extent.x),height/std::max(.001f,extent.y),size.z*footprint/std::max(.001f,extent.z)};
        auto m=MatrixMultiply(MatrixTranslate(-(b.min.x+b.max.x)*.5f,-b.min.y,-(b.min.z+b.max.z)*.5f),MatrixScale(scale.x,scale.y,scale.z));
        return MatrixMultiply(m,MatrixTranslate(center.x,p.bounds.min.y+(p.destroyed?.012f:.025f),center.z));
    }
};
} // namespace dw
