#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"

namespace dw::canyonRelief {
// Select an intact patch *after* the survey, roads, landing points and
// decorations. Work only on ordinary flat sand. No changes to layout RNG.
inline void build(const Arena &arena,CanyonAppearance &mesh) {
    if(!mesh.crossing || !mesh.landscape.roomRelief || !arena.isCanyonFloor() || arena.roomCount()<9)return;
    const auto &grid=mesh.surface;
    auto &crossing=*mesh.crossing;
    CliffRandom rng{uint32_t(arena.visualSeed)^0x91cfbc53u};
    const int first=int(rng()*arena.roomCount());
    for(int k=0;k<arena.roomCount();++k) {
        const int room=(first+k)%arena.roomCount();
        const auto &layout=arena.rooms[room];
        if(!room || layout.kind!=RoomKind::Combat || layout.secret || layout.vacantServiceSite ||
           layout.center.y!=.85f || layout.flooded || layout.sacrifice || crossing.rise(room) ||
           std::find(grid.riverRooms.begin(),grid.riverRooms.end(),room)!=grid.riverRooms.end()) continue;
        const auto span=sub(layout.bounds.max,layout.bounds.min);
        const float radius=std::min(span.x,span.z)*.5f;
        const int maxCells=std::clamp(int(1.1f*radius/grid.step),10,20);
        const float turn=float(rng()*2*Pi), phase=float(rng()*2*Pi);
        for(int n=maxCells;n>=9;--n)for(int attempt=0;attempt<7;++attempt) {
            // Search to either side of the centre before falling back to
            // a smaller patch. Leave the approaches and room boundary flat.
            const float angle=turn+attempt*2.4f;
            const float offset=attempt==6 ? 0.f : std::max(0.f,radius-.58f*n*grid.step-1.f);
            const int ix=int(std::lround((layout.center.x+offset*std::cos(angle)-grid.x)/grid.step-.5f*n));
            const int iz=int(std::lround((layout.center.z+offset*std::sin(angle)-grid.z)/grid.step-.5f*n));
            if(ix<1 || iz<1 || ix+n>=grid.width-1 || iz+n>=grid.depth-1)continue;
            const auto cell=[&](int x,int z){return size_t((iz+z)*(grid.width-1)+ix+x);};
            CanyonCrossing::Relief patch;
            patch.room=room;
            patch.cells=n;
            patch.step=grid.step;
            patch.origin={grid.x+ix*grid.step,0,grid.z+iz*grid.step};
            auto inner=[&](Vector3 p,float pad) {
                const auto q=sub(p,patch.origin);
                return std::min({q.x,q.z,n*grid.step-q.x,n*grid.step-q.z})>-pad;
            };
            bool good=true;
            for(int j:layout.passages) {
                const auto &link=arena.passages[j];
                if(inner(link.from,2) || inner(link.to,2))good=false;
            }
            if(!good)continue;
            // A jittered edge can reach into an adjacent cell. Reject sites
            // beside a carved face, even when every interior sample is dry.
            for(int z=-1;good && z<=n;++z)for(int x=-1;good && x<=n;++x) {
                if(x>=0 && x<n && z>=0 && z<n)continue;
                const auto id=cell(x,z);
                for(auto i=mesh.cellOffsets[id];i<mesh.cellOffsets[id+1];++i) {
                    const auto &face=mesh.triangles[i];
                    if(face.rock || face.shelf || std::any_of(face.vertices.begin(),face.vertices.end(),
                        [&](Vector3 p){return p.y!=0 || mesh.nearWater(p);}))good=false;
                }
            }
            if(!good)continue;
            // Each intact survey cell is the original pair (a,c,b), (b,c,d).
            // Clipped shelves, river cuts and incomplete cells cannot qualify.
            patch.vertices.resize(size_t((n+1)*(n+1)));
            auto put=[&](int x,int z,Vector3 p) {
                auto &slot=patch.vertices[size_t(z*(n+1)+x)];
                if(p.y!=0 || mesh.nearWater(p) ||
                   std::abs(p.x-patch.origin.x-x*grid.step)>.35f ||
                   std::abs(p.z-patch.origin.z-z*grid.step)>.35f)good=false;
                slot=p;
            };
            for(int z=0;good && z<n;++z)for(int x=0;good && x<n;++x) {
                const auto id=cell(x,z),start=mesh.cellOffsets[id];
                if(mesh.cellOffsets[id+1]!=start+2){good=false;break;}
                const auto &a=mesh.triangles[start],&b=mesh.triangles[start+1];
                if(a.rock || a.shelf || b.rock || b.shelf){good=false;break;}
                put(x,z,a.vertices[0]);put(x,z+1,a.vertices[1]);put(x+1,z,a.vertices[2]);
                put(x+1,z,b.vertices[0]);put(x,z+1,b.vertices[1]);put(x+1,z+1,b.vertices[2]);
            }
            if(!good)continue;
            const auto middle=add(patch.origin,{.5f*n*grid.step,0,.5f*n*grid.step});
            const float c=std::cos(turn),s=std::sin(turn);
            // Keep a flat collar around the patch. The winding lower channel
            // and its high outside bank meet at the same vertices as movement.
            const float amount=mesh.landscape.roomRelief*.01f;
            const auto smooth=[](float v) {v=std::clamp(v,0.f,1.f);return v*v*(3-2*v);};
            int raised=0,lowered=0;
            for(auto &p:patch.vertices) {
                const auto q=mul(sub(p,middle),2.f/(n*grid.step));
                const float taper=smooth((.79f-std::hypot(q.x,q.z))/.33f);
                if(!taper)continue;
                const float along=c*q.x+s*q.z;
                const float across=c*q.z-s*q.x+.105f*std::sin(5*along+phase);
                const float ridge=smooth(1-std::abs(across-.26f)/.33f);
                const float hollow=smooth(1-std::abs(across+.14f)/.39f);
                float y=(.109f*ridge-.079f*hollow)*taper;
                // Protect the trail shoulder and any crossing approach.
                const auto road=grid.roadSample(p);
                y*=smooth((road.distance-road.width-.65f)/1.2f);
                if(std::abs(crossing.floor(p,.48f).value_or(1.f))>.001f ||
                   (std::abs(p.x)<26 && std::abs(p.z)<14)) {good=false;break;}
                p.y=y;
                raised+=y>.043f;
                lowered+=y<-.032f;
            }
            if(!good || !raised || !lowered)continue;
            // Reject slivers that would turn a gentle bank into a steep step.
            const auto gentle=[](Vector3 a,Vector3 b,Vector3 c) {
                const auto u=sub(b,a),v=sub(c,a);
                const Vector3 norm{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
                return norm.y>.05f && norm.y>.955f*length(norm);
            };
            for(int z=0;good && z<n;++z)for(int x=0;good && x<n;++x) {
                const auto a=patch.at(x,z),b=patch.at(x+1,z),c=patch.at(x,z+1),d=patch.at(x+1,z+1);
                good=gentle(a,c,b) && gentle(b,c,d);
            }
            if(!good)continue;
            for(auto &p:patch.vertices)p.y*=amount;
            // Only Y changes. The survey's existing XZ spatial index remains valid.
            for(int z=0;z<n;++z)for(int x=0;x<n;++x) {
                const auto start=mesh.cellOffsets[cell(x,z)];
                mesh.triangles[start].vertices={patch.at(x,z),patch.at(x,z+1),patch.at(x+1,z)};
                mesh.triangles[start+1].vertices={patch.at(x+1,z),patch.at(x,z+1),patch.at(x+1,z+1)};
            }
            crossing.relief=std::move(patch);
            return;
        }
    }
}
} // namespace dw::canyonRelief
