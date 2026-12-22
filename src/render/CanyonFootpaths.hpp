#pragma once
#include "render/CanyonTrailDetail.hpp"

namespace dw {
// Render-only footprints. The incline owns its grade and the river owns its
// shoreline. Neither trail enters the survey or adds a route to the room graph.
class CanyonFootpaths {
    const Arena &arena;
    const CanyonAppearance &view;
    CanyonTrailDetail &detail;
    std::vector<CanyonTrailDetail::Stone> &stones;
    const size_t existing;

    bool clear(Vector3 p,float pad) const {
        const auto road=view.surface.roadSample(p);
        if (road.distance<road.width+pad+.65f) return false;
        if (view.ford && view.ford->excludesPlant(p,pad+.3f)) return false;
        for (const auto &boat:view.canoes) for (const auto &stop:boat.stops)
            if (planarDistance(p,stop.shore)<pad+1.55f) return false;
        if (view.camp && (planarDistance(p,view.camp->ring)<pad+1.2f ||
                          planarDistance(p,view.camp->wood)<pad+.9f)) return false;
        for (const auto &prop:arena.floorProps) if (sphereBox(p,pad,prop.bounds)) return false;
        for (const auto &box:arena.obstacles) if (sphereBox(p,pad,box)) return false;
        for (size_t i=0;i<existing;++i) {
            const auto &d=detail.deposits[i];
            if (planarDistance(p,d.centre)<pad+d.radius+.3f) return false;
        }
        return true;
    }

    bool sand(Vector3 p,float pad) const {
        if (!view.insideSurvey(p) || std::abs(view.height(p.x,p.z))>.01f || !clear(p,pad)) return false;
        for (int i=0;i<8;++i) {
            const auto q=add(p,rotateY({pad,0,0},Pi*.25f*i));
            if (std::abs(view.height(q.x,q.z))>.01f) return false;
        }
        return true;
    }

    void gravel(Random &rng,Vector3 centre,Vector3 normal,float width,bool bank) {
        const float side=rng.real(0,1)<(bank?.76f:.5f) ? -1.f : 1.f;
        const auto edge=add(centre,mul(normal,width*side*rng.real(.72f,1.08f)));
        const int count=2+int(rng.bounded(5));
        for (int i=0;i<count;++i) {
            auto p=add(edge,{rng.real(-.55f,.55f),0,rng.real(-.55f,.55f)});
            float span=i ? rng.real(.09f,.24f) : rng.real(.27f,.46f);
            if (!sand(p,span*.6f)) continue;
            bool blocked=false;
            for (const auto &link:arena.passages) for (const auto &g:link.gates)
                if (sphereBox(p,.7f+span*.5f,g)) blocked=true;
            for (const auto &s:stones)
                if (planarDistance(p,s.position)<.4f*(span+s.span)) blocked=true;
            if (blocked) continue;
            constexpr unsigned shale[]{0x90503a,0xb06946,0xca8054,0xe29d68};
            constexpr unsigned ochre[]{0xb05731,0xc96a39,0xec9852,0xeeb26c};
            stones.push_back({p,span,rng.real(-Pi,Pi),rng.real(.52f,.87f),(bank?shale:ochre)[rng.bounded(4)]});
        }
    }

    void stamp(Vector3 p,float radius,float strength) {
        if (std::abs(strength)<.025f) return;
        detail.layers.footpaths=true;
        detail.deposits.push_back({p,radius,strength,GroundMask::Footpath});
    }

    void pass(const CanyonCrossing::Rise &rise,int side) {
        // Follow each leg independently, including the west exit of a
        // through-temple. The tread disappears beneath the last flagstones.
        constexpr float run=CanyonCrossing::Rise::Run;
        Random rng(arena.visualSeed ^ 0x7269646765ULL ^ (uint64_t(rise.room)<<8) ^ side);
        const float phase=rng.real(0,2*Pi);
        for (int i=0;i<=12;++i) {
            const float z=i*.5f;
            const auto p=rise.stairWorld(side,.2f*std::sin(.83f*z+phase),0,rise.lip()+z);
            const float fade=std::clamp((z-(rise.kind==9?1.9f:1.05f))/1.95f,0.f,1.f);
            stamp(p,1.66f+.18f*std::sin(z+phase),fade*.97f);
        }
        const auto toe=rise.stairWorld(side,0,0,rise.foot());
        const auto &room=arena.rooms[side?rise.west:rise.parent];
        const auto delta=horizontal(sub(room.center,toe));
        const auto along=unit(delta);
        const Vector3 normal{-along.z,0,along.x};
        const auto size=sub(room.bounds.max,room.bounds.min);
        const float span=std::min(19.f,length(delta)-.3f*std::min(size.x,size.z));
        std::vector<Vector3> approach;
        for (float d=.5f;d<span;d+=.5f) {
            const float bend=(.2f+std::min(.55f,d*.1f))*std::sin(.47f*d+run*.83f+phase);
            const auto p=add(add(toe,mul(along,d)),mul(normal,bend));
            if (!sand(p,1.86f) || view.nearWater(p)) break;
            approach.push_back(p);
        }
        for (size_t i=0;i<approach.size();++i) {
            const float fade=std::min(1.f,(approach.size()-i)/9.f);
            const float radius=1.65f+.2f*std::sin(.41f*i+phase);
            stamp(approach[i],radius,.96f*fade);
            if (i>=2 && rng.bounded(4)==0) gravel(rng,approach[i],normal,radius,false);
        }
    }

    void bank(int sign) {
        // Probe across each local section until the wet bed ends. Smooth the
        // resulting offset, then retest every interpolated stamp on land.
        const auto &river=view.surface.river;
        if (river.size()<3) return;
        Random rng(arena.visualSeed ^ 0x73686f7265ULL ^ (sign>0 ? 1 : 0));
        const float phase=rng.real(0,2*Pi);
        struct Sample { Vector3 p, normal; float distance; };
        std::vector<Sample> strip;
        std::vector<std::vector<Sample>> reaches;
        auto finish=[&] {
            if (!strip.empty() && strip.back().distance>=8.f) reaches.push_back(std::move(strip));
            strip.clear();
        };
        std::array<Vector3,3> points{};
        int used=0;
        Vector3 last{};
        constexpr float radius=1.35f;
        for (size_t i=1;i+1<river.size();++i) {
            const auto &r=river[i];
            const auto axis=unit(horizontal(sub(river[i+1].position,river[i-1].position)));
            const Vector3 normal{-axis.z*sign,0,axis.x*sign};
            const auto centre=horizontal(r.position);
            float d=0;
            while (d<r.width+4) {
                const auto p=add(centre,mul(normal,d));
                if (view.height(p.x,p.z)>=CanyonTerrain::WaterLevel) break;
                d+=.35f;
            }
            if (d==0 || d>=r.width+4) { finish(); used=0; continue; }
            // Drift inland around the dry side of a mooring or a rocky
            // projection. Stop rather than diverting into the room interior.
            Vector3 target{};
            bool found=false;
            const float edge=d+2.63f+.66f*std::sin(phase+r.along*.38f);
            for (float inset:{0.f,.65f,1.3f,1.95f,2.6f}) {
                target=add(centre,mul(normal,edge+inset));
                if (sand(target,radius+.46f)) { found=true; break; }
            }
            if (!found) { finish(); used=0; continue; }
            points[used%3]=target;
            if (++used<3) continue;
            const auto next=mul(add(add(points[0],points[1]),points[2]),1.f/3);
            const auto step=sub(next,last);
            last=next;
            if (used==3 || length(step)>2.6f) { finish(); continue; }
            const int count=std::max(1,int(std::ceil(length(step)/.5f)));
            for (int j=count-1;j>=0;--j) {
                const auto p=sub(next,mul(step,float(j)/count));
                if (!sand(p,radius+.12f)) { finish(); continue; }
                bool raised=false;
                for (const auto &rise:view.crossing->rises)
                    if (rise.distanceToRim(p)<CanyonCrossing::Rise::Run+radius) raised=true;
                if (raised) { finish(); continue; }
                const float along=strip.empty()?0.f:strip.back().distance+distance(p,strip.back().p);
                strip.push_back({p,normal,along});
            }
        }
        finish();
        // Keep long, legible stretches. Never bridge a gap at a pier or
        // advertise a dead end with an isolated patch of worn soil.
        std::stable_sort(reaches.begin(),reaches.end(),[](const auto &a,const auto &b){
            return a.back().distance>b.back().distance;
        });
        for (size_t k=0;k<std::min<size_t>(2,reaches.size());++k) {
            const auto &line=reaches[k];
            for (const auto &[p,normal,along]:line) {
                const float end=std::min(along,line.back().distance-along);
                const float fade=std::min(1.f,(end+.45f)/4.3f);
                const float width=radius+.11f*std::sin(along*.71f+phase)-.42f*(1-fade);
                stamp(p,width,-.96f*fade);
                if (rng.bounded(4)==0) gravel(rng,p,normal,width,true);
            }
        }
    }

  public:
    CanyonFootpaths(const Arena &a,const CanyonAppearance &v,CanyonTrailDetail &d,
                    std::vector<CanyonTrailDetail::Stone> &s)
        :arena(a),view(v),detail(d),stones(s),existing(d.deposits.size()) {}
    void build(const TrailTuning &t) {
        if (t.mountainPasses) for (const auto &rise:view.crossing->rises)
            for (int side=0;side<rise.stairCount();++side) pass(rise,side);
        if (t.riverbankTrails) for (int sign:{-1,1}) bank(sign);
    }
};
} // namespace dw
