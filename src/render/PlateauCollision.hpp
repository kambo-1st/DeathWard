#pragma once
#include <bit>
#include "world/plateau/Surface.hpp"
#include "world/PedestalGeometry.hpp"
#include "combat/Simulation.hpp"
#include "raymath.h"
#include <future>
#include <chrono>
#include <map>
#include <vector>

namespace dw::highRoutes {
// The diagnostic calls the same step function as the player without changing
// the player or advancing the simulation. Samples represent body centres.
struct CollisionView {
    static constexpr float bodyRadius=pedestalGeometry::PlayerRadius;
    const Simulation* live=nullptr;
    std::weak_ptr<const CanyonTerrain> field;
    bool upper=false;
    static constexpr float spacing=.24f;
    static constexpr int n=10;
    static constexpr float tile=n*spacing;
    static constexpr Color line{75,255,215,255}, stop{255,68,85,255}, ink{17,24,26,255};
    struct Edge{Vector3 a,b,outer;};
    using Key=std::pair<int,int>;
    using Patch=std::vector<Edge>;
    std::map<Key,Patch> cache;
    uint64_t revision=0;
    int count=0;
    bool pending=false;

    static Vector3 node(int x,int z){return {x*spacing,.85f,z*spacing};}

    bool open(Vector3 p,Vector3* floor=nullptr) {
        const auto& a=live->arena;
        constexpr Vector3 delta{.004f,0,.003f};
        auto from=sub(p,delta);
        from.y=.85f;
        if(a.isCanyonCrossing()){
            const auto& crossing=*a.canyon->basin()->crossing;
            if(upper)from.y=live->player.position.y;
            if(auto h=crossing.floor(from,CanyonCrossing::walkingPad(bodyRadius)))from.y=.85f+*h;
            else return false;
        }
        auto end=a.move(from,delta,bodyRadius);
        if(planarDistance(end,p)>.00035f)return false;
        if(floor){*floor=p;floor->y=end.y-.85f;}
        return true;
    }

    // Bisect between a valid centre and an invalid one, then project the
    // last valid floor height. Never drape a contact over the top of a wall.
    Vector3 cut(Vector3 yes,Vector3 no){
        for(int i=0;i<5;i++){
            auto mid=mul(add(yes,no),.5f);
            if(open(mid))yes=mid;else no=mid;
        }
        Vector3 floor=yes;
        open(yes,&floor);
        return floor;
    }
    void build(Patch& patch,int x0,int z0){
        struct Node{Vector3 p;bool free;};
        Node points[n+1][n+1];
        // Reuse the two intersections already computed in adjacent cells.
        Vector3 bottom[n]{},right{};
        for(int z=0;z<=n;z++)for(int x=0;x<=n;x++){
            auto p=node(x0*n+x,z0*n+z);
            points[z][x]={p,open(p)};
        }
        // March the sampled surface. Resolve saddle cells with a probe in
        // the centre so close props do not accidentally bridge a passage.
        for(int z=0;z<n;z++)for(int x=0;x<n;x++){
            Node p[]={points[z][x],points[z][x+1],points[z+1][x+1],points[z+1][x]};
            int bits=p[0].free+2*p[1].free+4*p[2].free+8*p[3].free;
            if(!bits||bits==15)continue;
            Vector3 hits[4]{};
            int idx[4],num=0;
            for(int j=0;j<4;j++){
                auto a=p[j],b=p[(j+1)%4];
                if(a.free==b.free)continue;
                if(j==0&&z>0)hits[j]=bottom[x];
                else if(j==3&&x>0)hits[j]=right;
                else hits[j]=a.free?cut(a.p,b.p):cut(b.p,a.p);
                if(j==2)bottom[x]=hits[j];
                idx[num++]=j;
            }
            right=hits[1];
            auto emit=[&](int i,int j){
                auto a=hits[i],b=hits[j],t=horizontal(sub(b,a));
                float size=length(t);
                if(size<.0005f || std::abs(a.y-b.y)>.48f)return;
                Vector3 out{-t.z/size,0,t.x/size};
                auto v=sub(p[(i+1)%4].p,p[i].p);
                if(dot(out,v)*(p[i].free?1.f:-1.f)<0)out=mul(out,-1);
                patch.push_back({a,b,out});
            };
            if(num==2)emit(idx[0],idx[1]);
            else if(num==4){
                bool mid=open(mul(add(p[0].p,p[2].p),.5f));
                for(int j=0;j<4;j++)if(p[j].free!=mid)emit((j+3)%4,j);
            }
        }
    }

    // Cache in world space. Keep views responsive while moving. Opening a
    // gate or breaking cover invalidates old lines even if the camera is fixed.
    uint64_t worldKey(){
        const auto& s=*live;
        uint64_t k=uint64_t(s.room+1)*2+s.roomClear;
        auto mix=[&](uint64_t i){k=(k^i)*1099511628211ULL;};
        auto point=[&](Vector3 p){for(auto x:{p.x,p.y,p.z})mix(std::bit_cast<uint32_t>(x));};
        auto boxes=[&](const auto& items){mix(items.size());for(auto& b:items){point(b.min);point(b.max);}};
        boxes(s.arena.walls);boxes(s.arena.movementBodies);boxes(s.arena.secretPits);
        if(s.arena.bossRewardPedestal)point(*s.arena.bossRewardPedestal);
        for(auto& room:s.arena.rooms)mix(room.keeper.destroyed);
        return k;
    }
    struct Segment {Vector2 a,b,d;};
    std::vector<Segment> strokes;
    void draw(const Simulation& run,Camera3D cam,bool legend=true,bool complete=false){
        live=&run;
        const bool above=run.player.position.y>2.85f;
        if(field.lock()!=run.arena.canyon||above!=upper)cache.clear();
        upper=above;field=run.arena.canyon;
        auto key=worldKey();
        if(revision!=key){cache.clear();revision=key;}
        auto player=live->player.position;player.y-=.85f;
        int cx=int(floorf(cam.target.x/tile)),cz=int(floorf(cam.target.z/tile));
        int radius=std::clamp(int(ceilf(cam.fovy*1.05f/tile)),5,complete?32:22);
        if(cache.size()>4500)cache.clear();
        // Prioritize visible areas closest to the feet and retain world
        // samples across zoom, rotation and ordinary camera movement.
        auto start=std::chrono::steady_clock::now();
        pending=false;strokes.clear();
        const auto front=unit(sub(cam.target,cam.position));
        const auto right=unit(Vector3CrossProduct(front,cam.up));
        const auto up=Vector3CrossProduct(right,front);
        float zoom=GetScreenHeight()/cam.fovy;
        auto project=[&](Vector3 p){
            auto v=sub(p,cam.target);
            return Vector2{GetScreenWidth()*.5f+dot(v,right)*zoom,GetScreenHeight()*.5f-dot(v,up)*zoom};
        };
        std::vector<Key> visible,missing;
        for(int z=cz-radius;z<=cz+radius;z++)for(int x=cx-radius;x<=cx+radius;x++){
            const Vector3 centre{(x+.5f)*tile,2.4f,(z+.5f)*tile};
            auto at=project(centre);
            float pad=(tile*.74f+1)*zoom;
            if(at.x< -pad||at.x>GetScreenWidth()+pad||at.y< -pad-5*zoom||at.y>GetScreenHeight()+pad+5*zoom)continue;
            Key id{x,z};visible.push_back(id);
            if(!cache.contains(id))missing.push_back(id);
        }
        if(!missing.empty()){
            auto dist=[&](Key k){
                float x=(k.first+.5f)*tile-player.x,z=(k.second+.5f)*tile-player.z;
                return x*x+z*z;
            };
            std::sort(missing.begin(),missing.end(),[&](Key a,Key b){return dist(a)<dist(b);});
            // Only pure movement queries run in parallel. Each worker writes
            // a separate tile. Join before any drawing or simulation ticks.
            size_t built=0;
            while(built<missing.size()){
                const int workers=std::min<size_t>(4,missing.size()-built);
                std::array<std::future<void>,3> tasks;
                for(int k=0;k<workers;k++){
                    auto id=missing[built++];
                    auto work=[this,id,out=&cache[id]]{build(*out,id.first,id.second);};
                    if(k+1==workers)work();else tasks[k]=std::async(std::launch::async,work);
                }
                for(int k=0;k+1<workers;k++)tasks[k].get();
                if(!complete&&std::chrono::steady_clock::now()-start>std::chrono::milliseconds(4))break;
            }
            pending=built<missing.size();
        }
        for(auto id:visible){
            auto it=cache.find(id);
            if(it==cache.end())continue;
            for(auto& e:it->second){
                auto a=project(e.a),b=project(e.b);
                if(a.x< -40||a.x>GetScreenWidth()+40||a.y< -40||a.y>GetScreenHeight()+40)continue;
                auto delta=Vector2Subtract(project(add(e.a,e.outer)),a);
                auto v=Vector2Subtract(b,a);
                auto len=Vector2Length(v);
                if(len<.04f)continue;
                Vector2 normal{-v.y/len,v.x/len};
                if(Vector2DotProduct(delta,normal)<0)normal=Vector2Scale(normal,-1);
                auto side=Vector2Scale(normal,std::clamp(zoom*.26f,6.f,14.f));
                strokes.push_back({a,b,side});
            }
        }
        count=int(strokes.size());
        for(auto& s:strokes){
            auto p=Vector2Add(s.a,s.d),q=Vector2Add(s.b,s.d);
            float cross=(s.b.x-s.a.x)*s.d.y-(s.b.y-s.a.y)*s.d.x;
            Color red{255,43,59,157};
            if(cross>0){DrawTriangle(s.a,p,q,red);DrawTriangle(s.a,q,s.b,red);}
            else {DrawTriangle(s.a,q,p,red);DrawTriangle(s.a,s.b,q,red);}
            DrawLineEx(p,q,1.35f,stop);
        }
        auto outlines=[&](float width,Color c){
            for(auto& s:strokes){
                auto v=Vector2Scale(Vector2Normalize(Vector2Subtract(s.b,s.a)),width*.21f);
                DrawLineEx(Vector2Subtract(s.a,v),Vector2Add(s.b,v),width,c);
            }
        };
        outlines(5.1f,ink);outlines(2.5f,line);
        auto at=project(player);
        for(int i=0;i<36;i++){
            auto vertex=[&](int j){
                float a=j*(2*PI/36);
                return project(add(player,{bodyRadius*cosf(a),0,bodyRadius*sinf(a)}));
            };
            DrawLineEx(vertex(i),vertex(i+1),1.5f,{255,255,253,208});
        }
        DrawCircleV(at,5.6f,ink);DrawCircleV(at,3.8f,WHITE);
        if(legend){
            int x=GetScreenWidth()-306,y=14;
            DrawRectangle(x,y,292,123,{19,24,25,240});
            DrawText(pending?"MAPPING COLLISION":"PLAYER COLLISION",x+14,y+11,17,WHITE);
            DrawText("F10",x+216,y+12,14,{207,215,210,255});
            DrawRectangle(x+15,y+42,23,4,line);
            DrawText("Limit for player centre",x+51,y+35,16,line);
            DrawRectangle(x+15,y+57,23,10,stop);
            DrawText("Blocked side",x+51,y+55,16,{255,142,137,255});
            DrawCircle(x+26,y+82,4,WHITE);
            DrawText("Player centre",x+51,y+75,16,WHITE);
            DrawText("F10 hides this overlay",x+15,y+100,15,{217,214,199,255});
        }
    }
};

}
