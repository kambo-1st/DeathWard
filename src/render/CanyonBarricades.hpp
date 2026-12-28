#include "world/plateau/Surface.hpp"
#pragma once
#include "combat/Simulation.hpp"
#include "render/CanyonFooting.hpp"
#include "render/CanyonFordMesh.hpp"
#include "render/StaticPropModel.hpp"
#include "render/WesternScene.hpp"

namespace dw {
// Combat seals already belong to the simulation. The same saved timestamps
// drive the visible panels, their debris, and the one-shot impact sounds.
class CanyonBarricades {
  public:
    enum class Style { Timber, Rockfall };
    std::optional<Style> overrideStyle;
    void unload() {
        wheel_.unload();posts_.clear();boards_.clear();bolts_.clear();rocks_.clear();
        faces_.clear();wheels_.clear();effects_.clear();gates_.clear();
        terrain_.reset();settled_=false;room_=soundRoom_=-1;
    }

    struct Gate {
        Vector3 base, outward;
        float width;
        Style style;
        const highRoutes::Surface* slope=nullptr;
        Vector3 at(float u,float y,float depth) const {
            auto q=add(base,{u*outward.z+depth*outward.x,y,depth*outward.z-u*outward.x});
            if(slope)q.y=slope->ground(q)+y;
            return q;
        }
    };
    // Classify the actual seal. The stair foot can belong to either room,
    // and the trestle and the road below share the same horizontal position.
    Style style(const Arena &arena,const Passage &p,int side) const {
        if(p.secret)return Style::Timber;
        if(arena.isCanyonCrossing()) {
            const auto &mesh=*arena.canyon->basin();
            const auto &box=p.gates[side];
            const auto at=mul(add(box.min,box.max),.5f);
            const auto support=CanyonFooting::at(&*mesh.crossing,at,mesh.ford?&*mesh.ford:nullptr);
            if(support && !support.slope)return Style::Timber;
        }
        // The development comparison applies only to natural canyon cuts.
        return overrideStyle.value_or(Style::Rockfall);
    }
    Gate gate(const Arena &arena,const Passage &p,int side) const {
        if(p.secret) {
            // Mine gate boxes mark the dynamite target, not the span between
            // the posts. The portal's local normal points into the room.
            const auto facing=p.mineFacing[side];
            auto at=add(side?p.to:p.from,mul(facing,.27f));
            at.y=0;
            return {at,mul(facing,-1),2.08f,Style::Timber};
        }
        const auto &box=p.gates[side];
        const auto size=sub(box.max,box.min);
        const auto dir=side?sub(p.from,p.to):sub(p.to,p.from);
        const bool x=size.x<size.z;
        const auto center=mul(add(box.min,box.max),.5f);
        Gate g{center,x?Vector3{std::copysign(1.f,dir.x),0,0}:Vector3{0,0,std::copysign(1.f,dir.z)},
               std::max(size.x,size.z),style(arena,p,side)};
        // The tall padded collision boxes deliberately extend into the cliff.
        // Measure the exposed cut on this layer, including asymmetric bends.
        // Both stair seals are at the foot, even when the owner is upstairs.
        g.base.y=arena.isCanyonCrossing()?center.y-.85f:0;
        if(auto* routes=highRoutes::get(arena)){
            for(auto& l:routes->links)if(&arena.passages[l.passage]==&p)
                return {add(l.endpoint(side),mul(l.outward(side),1.4f)),l.outward(side),3.5f,Style::Timber};
            if(routes->lifted(p.rooms[side])){
                g.slope=routes;
                g.base.y=routes->ground(g.base);
            }
        }
        auto edge=[&](float sign) {
            float u=0;
            while(u+.125f<g.width*.5f && arena.contains(g.at(sign*(u+.125f),.85f,0)))u+=.125f;
            return std::min(g.width*.5f,u+.23f);
        };
        const float left=edge(-1),right=edge(1);
        if(left+right>=1) {
            g.base=g.at((right-left)*.5f,0,0);
            g.width=right+left;
        }
        return g;
    }
    static bool visible(const Passage &p,const Simulation &run) {
        return (!p.secret || (p.discovered && p.portalReady)) &&
               (run.roomClear || p.sealed[p.rooms[1]==run.room]);
    }
    static size_t visibleCount(const Simulation &run) {
        if(!run.arena.isCanyonJunction())return 0;
        if(run.roomClear && (run.roomClearedAt<=run.roomEnteredAt || run.stats.duration-run.roomClearedAt>=.6))
            return 0;
        const auto &links=run.arena.rooms[run.room].passages;
        return std::count_if(links.begin(),links.end(),[&](int link){return visible(run.arena.passages[link],run);});
    }
    static bool active(const Simulation &run) {return visibleCount(run)!=0;}

    // Only timber adds an impact to the normal room entry and clear cues.
    void audio(Simulation &run) {
        if(!active(run))return;
        const double start=run.roomClear?run.roomClearedAt:run.roomEnteredAt;
        const float age=float(run.stats.duration-start);
        if(soundRoom_!=run.room || soundStart_!=start || soundOpen_!=run.roomClear || age<soundAge_) {
            soundRoom_=run.room;soundStart_=start;soundOpen_=run.roomClear;soundAge_=-1;
        }
        const float time=run.roomClear?.1f:.31f;
        const bool impact=soundAge_<time && age>=time && age-time<.15f;
        soundAge_=age;
        if(!impact)return;
        // Use the nearest exit's own material. A distant stair must not
        // supply the sound for a rockfall at the player's feet.
        std::optional<Vector3> timberImpact;
        float best=1e9f;
        for(int link:run.arena.rooms[run.room].passages) {
            const auto &p=run.arena.passages[link];
            if(!visible(p,run))continue;
            const int side=p.rooms[1]==run.room;
            const auto &box=p.gates[side];
            const auto at=mul(add(box.min,box.max),.5f);
            const float d=distance(at,run.player.position);
            if(d>=best)continue;
            best=d;
            if(style(run.arena,p,side)==Style::Timber)timberImpact=at;
            else timberImpact.reset();
        }
        if(timberImpact)run.audioCues.push(AudioCueKind::Door,*timberImpact);
    }

    void prepare(const Simulation &run,const WesternScene &scene) {
        const auto count=visibleCount(run);
        if(!count || !scene.loaded()) {
            faces_.clear();wheels_.clear();effects_.clear();settled_=false;
            return;
        }
        const float age=float(run.stats.duration-(run.roomClear?run.roomClearedAt:run.roomEnteredAt));
        const bool settled=!run.roomClear && age>=.82f;
        const bool same=room_==run.room && terrain_.lock()==run.arena.canyon &&
                        count==gates_.size() && cachedOverride_==overrideStyle;
        if(same && settled && settled_)return;
        if(!same) {
            terrain_=run.arena.canyon;room_=run.room;cachedOverride_=overrideStyle;gates_.clear();
            for(int link:run.arena.rooms[run.room].passages) {
                const auto &p=run.arena.passages[link];
                const int side=p.rooms[1]==run.room;
                if(visible(p,run))gates_.push_back(gate(run.arena,p,side));
            }
        }
        if(posts_.empty()) {
            const CanyonCrossing empty{};
            const auto parts=crossingArt::loadPieces(WesternScene::assetDirectory()/"crossing.mesh",
                run.arena.isCanyonCrossing()?*run.arena.canyon->basin()->crossing:empty);
            posts_=parts.post.triangles;
            boards_=parts.tread.triangles;
            bolts_=parts.bolt.triangles;
            const auto &a=scene.assets_[size_t(WesternAsset::RockA)];
            rocks_=crossingArt::fordRock(scene.model(),a.firstMesh,a.meshCount,a.bounds);
            wheel_.prepare("props/actor-models/wheel.glb");
        }
        faces_.clear();wheels_.clear();effects_.clear();
        settled_=settled;
        for(const auto &g:gates_)pose(g,age,run.roomClear);
    }

    void drawSolids() const {
        if(faces_.empty())return;
        rlBegin(RL_TRIANGLES);
        for(const auto &face:faces_) {
            rlCheckRenderBatchLimit(3);
            rlColor4ub(face.tint.r,face.tint.g,face.tint.b,255);
            rlNormal3f(face.normal.x,face.normal.y,face.normal.z);
            for(auto p:face.vertices)rlVertex3f(p.x,p.y,p.z);
        }
        rlEnd();
    }
    void drawWheels(Shader shader,Texture2D shadow) const {
        for(auto transform:wheels_)wheel_.draw(transform,shader,shadow,{236,158,78,255},true);
    }
    void drawEffects(Camera3D camera,Texture2D soft) const {
        if(effects_.empty()||!soft.id)return;
        rlDrawRenderBatchActive();
        rlDisableDepthMask();
        for(bool flash:{false,true}) {
            if(flash)BeginBlendMode(BLEND_ADDITIVE);
            for(const auto &e:effects_)if(e.flash==flash)DrawBillboard(camera,soft,e.at,e.size,e.tint);
            if(flash)EndBlendMode();
        }
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
    }

  private:
    using Triangle=CanyonCrossing::Triangle;
    struct Face { Triangle vertices; Vector3 normal; Color tint; };
    struct Puff { Vector3 at; float size; Color tint; bool flash; };
    std::weak_ptr<CanyonTerrain> terrain_;
    int room_=-1,soundRoom_=-1;
    double soundStart_=-1;
    float soundAge_=-1;
    std::optional<Style> cachedOverride_;
    bool settled_=false,soundOpen_=false;
    std::vector<Gate> gates_;
    StaticPropModel wheel_;
    std::vector<Matrix> wheels_;
    std::vector<Triangle> boards_,posts_,bolts_,rocks_;
    std::vector<Face> faces_;
    std::vector<Puff> effects_;

    void part(const std::vector<Triangle> &mesh,Matrix parent,Color tint,Vector3 at,Vector3 size,Vector3 angles={}) {
        auto m=MatrixMultiply(MatrixScale(size.x,size.y,size.z),MatrixRotateXYZ(angles));
        m=MatrixMultiply(MatrixMultiply(m,MatrixTranslate(at.x,at.y,at.z)),parent);
        for(const auto &tri:mesh) {
            const auto a=Vector3Transform(tri[0],m),b=Vector3Transform(tri[1],m),c=Vector3Transform(tri[2],m);
            faces_.push_back({{a,b,c},Vector3Normalize(Vector3CrossProduct(sub(b,a),sub(c,a))),tint});
        }
    }
    void timber(Matrix m,int i,int count,float span) {
        constexpr Color pine{202,119,55,255},oak{107,51,32,255},iron{64,40,43,255};
        const float flip=i%2?-1.f:1.f;
        for(float side:{-1.f,1.f}) {
            part(posts_,m,oak,{side*.44f*span,.93f,0},{.17f,2.04f,.22f},{0,0,side*.15f});
            part(boards_,m,iron,{side*.44f*span,1.66f,0},{.24f,.11f,.29f});
        }
        for(int j=0;j<3;++j)part(boards_,m,j==0?oak:j==1?Color{180,91,39,255}:Color{144,69,34,255},
            {0,.4f+j*.49f,0},{span+.21f,.31f,.31f},{0,0,flip*(.16f-j*.14f)});
        part(boards_,m,pine,{0,.95f,0},{.21f,2.18f,.39f},{0,0,flip*.83f});
        // Keep the wheels inset from the cliff and its fringe of scrub.
        const bool mount=count<5?i==count/2:(i==1 || i==count-2 || (count>=8 && i==count/2));
        if(mount && wheel_.ready()) {
            // The Synty wheel has its pivot at ground level, axle along X.
            auto w=MatrixMultiply(MatrixScale(1.6f,1.53f,1.53f),MatrixRotateY(Pi*.5f));
            wheels_.push_back(MatrixMultiply(MatrixMultiply(w,MatrixTranslate(0,.02f,-.3f)),m));
            part(bolts_,m,iron,{0,.75f,-.42f},{.34f,.23f,.34f},{-Pi*.5f,0,0});
            part(bolts_,m,{246,175,79,255},{0,.75f,-.55f},{.15f,.05f,.15f},{-Pi*.5f,0,0});
        } else part(boards_,m,{167,48,30,255},{0,1.34f,0},{.31f,.63f,.42f},{0,0,flip*.18f});
    }
    void rockfall(Matrix m,int i,float span) {
        constexpr Color palette[]={{156,73,44,255},{212,109,55,255},{239,146,71,255},{117,55,42,255},{191,85,46,255}};
        constexpr Vector3 centers[]={{0,.52f,0},{.15f,1.38f,.06f},{-.45f,.23f,.65f},{.46f,.25f,-.56f},{-.25f,.27f,-.77f}};
        for(int j=0;j<5;++j) {
            const float s=j==0?1.f:j==1?.76f:.39f;
            auto at=centers[j];at.x*=span;
            part(rocks_,m,palette[j],at,mul({span*1.54f,1.86f+.36f*std::sin(i*9.f),1.88f},s),
                 {float(i+j),i*.8f,j*.48f});
        }
    }

    // Dust Devils barricades.js, timber and rock only. Reconstruct the pose
    // from simulation time so pausing, loading and shadow passes cannot advance it.
    void pose(const Gate &g,float age,bool opening) {
        const bool rock=g.style==Style::Rockfall;
        auto clamp=[](float v){return std::clamp(v,0.f,1.f);};
        const int count=int(std::ceil(g.width/1.6f));
        const float span=g.width/count;
        const auto root=MatrixMultiply(MatrixRotateY(std::atan2(g.outward.x,g.outward.z)),
                                       MatrixTranslate(g.base.x,g.base.y,g.base.z));
        for(int i=0;i<count;++i) {
            const float u=(i+.5f)*span-g.width*.5f;
            const float lag=std::fmod(i*.618f,1.f)*.11f;
            const float f=clamp((age-lag)/(opening?.46f:.34f));
            const float ease=f*f*(3-2*f),strength=opening?1-ease:ease;
            if(strength<=0)continue;
            const float fall=rock&&!opening?1-f*f:1-strength;
            const float scale=rock?(opening?strength:clamp(f*5)):clamp(strength*2);
            const float x=rock?u:u+((u>0)-(u<0))*fall*.8f;
            const float y=rock?fall*(opening?-1.3f:3.6f):0;
            const float tilt=rock?0:fall*(opening?1.5f:-1.5f);
            const float roll=fall*(rock?std::sin(i*5.f):.4f*std::sin(float(i)));
            auto m=MatrixMultiply(MatrixScale(scale,scale,scale),MatrixRotateXYZ({tilt,0,roll}));
            m=MatrixMultiply(MatrixMultiply(m,MatrixTranslate(x,y,0)),root);
            if(rock)rockfall(m,i,span);else timber(m,i,count,span);
        }
        if(rock&&!opening)for(int i=0;i<3;++i) {
            const float f=(age-i*.042f)/.23f;
            if(f>0 && f<1)effects_.push_back({g.at((i-1)*g.width*.33f,.78f,0),5.8f*std::sin(Pi*f),{255,127,33,255},true});
        }
        for(int i=0;i<int(std::ceil(g.width*4));++i) {
            const float f=(age-(opening?0:rock?.27f:.09f)-std::fmod(i*.07f,.13f))/.42f;
            if(f<=0||f>=1)continue;
            const float u=(std::fmod(i*.618f,1.f)-.5f)*g.width;
            const float y=.14f+(i%3?f:6*f*(1-f)),z=std::sin(i*7.f)*f*1.42f;
            const float s=std::sin(Pi*f);
            if(i%3)effects_.push_back({g.at(u,y,z),2.45f*s,ColorAlpha({247,177,106,255},.68f*(1-f)),false});
            else part(rock?rocks_:boards_,root,rock?Color{171,76,45,255}:Color{226,148,72,255},
                      {u,y,z},mul(rock?Vector3{.21f,.21f,.21f}:Vector3{.087f,.392f,.087f},s),{0,0,f*2*Pi});
        }
    }
};
} // namespace dw
