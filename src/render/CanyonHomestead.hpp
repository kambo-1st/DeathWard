#pragma once
#include "render/CanyonVista.hpp"
#include "render/CanyonFordMesh.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace dw {
// A distant occupied bank. It has no interaction boxes, map icons or
// navigation links. Local coordinates are relative to the selected rim.
struct CanyonHomestead {
    enum Kind { Cabin, Barn, Fence, Logs, Barrel, Tower, Cactus, Bush, Shrub, Grass, Tree,
                Portal, Boards, Headframe, Shed, Timbers, Crate, DeadTree, Reeds, DesertTree, Sapling,
                Windmill, Rotor, Count };
    struct Piece {
        Kind kind;
        Vector3 position;
        float yaw, scale;
        Vector3 point(Vector3 p) const {
            // The Frontier door faces +Z. The near side of the wash is -Z.
            return add(position,rotateY(mul({p.x,p.y,-p.z},scale),yaw));
        }
    };
    std::vector<Piece> pieces;

    // One bank feeds both placement and the water mesh. Require a dry,
    // flat footprint under the whole building, including the front porch.
    static bool supported(const CanyonVista &site,const CanyonAppearance &view,const Piece &piece) {
        const auto size=piece.kind==Cabin ? Vector2{4.2f,4.2f} :
                        piece.kind==Barn ? Vector2{5.8f,6.f} :
                        piece.kind==Portal ? Vector2{2.04f,.66f} :
                        piece.kind==Boards ? Vector2{1.74f,.3f} :
                        piece.kind==Headframe ? Vector2{3.02f,3.02f} :
                        piece.kind==Shed ? Vector2{2.f,1.25f} :
                        piece.kind==Timbers ? Vector2{2.86f,.86f} :
                        piece.kind==Crate ? Vector2{.52f,.31f} :
                        piece.kind==Windmill ? Vector2{1.47f,1.61f} :
                        piece.kind==Tower ? Vector2{1.3f,1.3f} :
                        piece.kind==Fence ? Vector2{1.6f,.11f} :
                        piece.kind==Logs ? Vector2{2.25f,.66f} : Vector2{.45f,.45f};
        for(int i=-2;i<=2;++i) for(int j=-2;j<=2;++j) {
            const float porch=piece.kind==Cabin ? 1.f : 0;
            const auto v=piece.point({size.x*i*.5f,0,porch+size.y*j*.5f});
            if(site.hasWater() && v.z<site.stream(v.x)+site.streamWidth(v.x)+.25f)return false;
            const auto hit=site.contact(view,v.x,v.z);
            if(!hit.hit || std::abs(hit.point.y-site.bed())>.04f)return false;
        }
        return true;
    }

    static CanyonHomestead plan(const CanyonVista &site,const CanyonAppearance &view) {
        CanyonHomestead yard;
        const float side=site.bankSide();
        const auto floor=site.bed();
        const bool ranch=site.kind==VistaKind::Ranch;
        const bool settlement=ranch || site.kind==VistaKind::Cabin;
        const bool oasis=site.kind==VistaKind::Oasis;
        auto place=[&](Kind kind,float x,float z,float yaw,float scale) {
            Piece piece{kind,{side*x*site.span(),floor-.025f,site.along(z)},side*yaw,scale};
            if(!supported(site,view,piece))return false;
            yard.pieces.push_back(piece);
            return true;
        };
        // Leave an open approach between the front door and the river.
        const float door=site.scale==VistaScale::Intimate ? 22.05f : 20.8f;
        if(settlement && place(ranch?Barn:Cabin,5.6f,door,.28f,ranch?.47f:.66f)) {
            if(!ranch) place(Logs,1.9f,20.2f,.56f,.6f);
            place(Barrel,2.4f,18.75f,.07f,.76f);
            place(Fence,9.5f,18.5f,-.41f,.84f);
            place(Fence,11.65f,17.1f,-.75f,.76f);
        }

        // Embed the tunnel in the toe of the far wall. Only dress the yard
        // when both the frame and the boards have solid ground underneath.
        if(site.kind==VistaKind::Mine) {
            // The rock toe moves slightly with the jittered triangles. Walk
            // the portal out from the wall until both supporting posts fit.
            for(float z=19.65f;z>17.4f;z-=.15f) {
                if(!place(Portal,2.2f,z,0,1.08f))continue;
                if(!place(Boards,2.2f,z-.19f,0,1.08f)) {
                    yard.pieces.clear();
                    continue;
                }
                // On a short bank a rear post can land on the rock toe.
                // Try again slightly forward, still checking all four feet.
                if(!place(Headframe,7.05f,16.75f,-.2f,.59f) && site.scale==VistaScale::Intimate)
                    place(Headframe,7.05f,16.25f,-.2f,.59f);
                if(place(Shed,-3.65f,17.1f,.32f,1.08f)) {
                    place(Crate,-2.25f,15.05f,.24f,1.34f);
                    place(Barrel,-1.24f,15.2f,-.16f,.92f);
                    place(Timbers,-5.7f,14.f,.43f,.77f);
                }
                break;
            }
        }

        // Grow in clumps just above the waterline. Reserve a clear apron
        // around the yard and let the existing outcrops frame the bend.
        CliffRandom rng{uint32_t(view.seed)^0x42524f4fu};
        auto plant=[&](Kind kind,float x,float z,float scale,bool ledge=false) {
            const float margin=kind==DesertTree || kind==Sapling ? .6f : .08f;
            if(settlement && !ledge && z>17.9f && side*x>-.4f)return;
            if(!ledge && side*x>12.f)return;
            if(!ledge){ x*=site.span(); z=site.along(z); }
            if(site.hasWater() && std::abs(z-site.stream(x))<site.streamWidth(x)+margin)return;
            const auto hit=site.contact(view,x,z);
            if(!hit.hit || hit.normal.y<.85f)return;
            if(ledge ? hit.point.y<.26f || hit.point.y>1.3f :
                        std::abs(hit.point.y-floor)>.06f)return;
            for(const auto &p:yard.pieces) {
                const float radius=kind==Grass ? .18f : .45f;
                if(std::hypot(p.position.x-x,p.position.z-z)<radius)return;
            }
            yard.pieces.push_back({kind,{x,hit.point.y-.06f*scale,z},float(rng())*2*Pi,scale});
        };
        if(site.kind==VistaKind::Mine) {
            plant(DeadTree,-side*9.2f,17.7f,.98f);
            plant(DeadTree,side*10.f,12.5f,.69f);
            for(float edge:{-1.f,1.f})for(int i=0;i<18;++i) {
                const float x=edge*(8.4f+float(rng())*4.f);
                const float z=11.3f+float(rng())*7.f;
                plant(i%3?Grass:Bush,x,z,.64f);
            }
        }
        if(oasis) {
            for(auto p:std::array<Vector2,5>{{{-6.2f,23.1f},{-3.1f,23.6f},{3.3f,21.5f},
                                              {7.1f,19.1f},{-9.2f,13.2f}}}) {
                plant(DesertTree,side*p.x,p.y,1.16f);
                plant(Sapling,side*(p.x+1.25f),p.y+.6f,.85f);
            }
        }
        if(settlement) {
            plant(Tree,side*9.85f,17.4f,.79f);
            plant(Tree,-side*3.25f,21.1f,.8f);
            plant(Tree,-side*4.85f,20.4f,.56f);
            plant(Cactus,-side*1.1f,23.1f,.93f);
            plant(Cactus,side*8.15f,12.2f,.91f);
        }
        if(site.hasWater())for(int i=0;i<14;++i) {
            const float x=-13.f+2.f*i+float(rng());
            const float z=site.channel(x)+(i%2?1.f:-1.f)*(site.channelWidth(x)+.68f);
            for(int j=0;j<6;++j) {
                const float px=x+float(rng())*1.8f-.9f;
                const float pz=z+float(rng())*1.4f-.7f;
                const float size=.43f+float(rng())*.56f;
                plant(oasis && j%2 ? Reeds : j>1?Grass:j?Shrub:Bush,px,pz,size);
            }
        }
        for(float x:{-10.8f,-6.7f,5.1f,9.3f}) {
            if(std::abs(x)>8 && x*side<0)plant(Cactus,x,1.2f,.8f,true);
            for(int j=0;j<5;++j) {
                const float px=x+float(rng())*1.8f-.9f;
                const float pz=.9f+float(rng())*.82f;
                plant(j?(j==1?Shrub:Grass):Bush,px,pz,.51f+float(rng())*.39f,true);
            }
        }
        return yard;
    }

    // Place the small yard activity after the original structures and
    // vegetation. A failed footing check leaves the original bank intact.
    void populate(const CanyonVista &site,const CanyonAppearance &view,const VistaSettings &settings,
                  CanyonVistaLife &life) {
        const auto house=std::find_if(pieces.begin(),pieces.end(),[](auto p){return p.kind==Cabin || p.kind==Barn;});
        if(house==pieces.end())return;
        const float side=site.bankSide();
        auto ground=[&](float x,float z){return Vector3{side*x*site.span(),site.bed(),site.along(z)};};
        auto dry=[&](Vector3 p,float dx,float dz) {
            for(int i=-2;i<=2;++i)for(int j=-2;j<=2;++j) {
                const auto q=add(p,{i*dx*.5f,0,j*dz*.5f});
                if(q.z<site.stream(q.x)+site.streamWidth(q.x)+.25f)return false;
                const auto h=site.contact(view,q.x,q.z);
                if(!h.hit || std::abs(h.point.y-p.y)>.025f)return false;
            }
            return true;
        };
        if(house->kind==Cabin) {
            // Centre of the stone flue, transformed with the actual cabin.
            if(settings.chimney)life.chimney=site.world(house->point({4.16f,5.99f,0}));
            if(settings.campfire) {
                auto p=ground(-.35f,19.65f);
                if(dry(p,.75f,.75f))life.fire=site.world(p);
            }
            return;
        }
        if(settings.windmill) {
            const Piece mill{Windmill,ground(-1.98f,21.35f),side*.27f,.654f};
            if(supported(site,view,mill)) {
                // Keep the Joshua tree crown outside the timber braces.
                for(auto &p:pieces)if(p.kind==Tree && planarDistance(p.position,mill.position)<2) {
                    auto offset=ground(-4.38f,22.58f);
                    if(dry(offset,.35f,.35f))p.position={offset.x,p.position.y,offset.z};
                }
                pieces.push_back(mill);
                // Polygon Western's hub is offset from the tower towards
                // the stream. Rotate only the blade disc about this shaft.
                const auto centre=site.world(mill.point({-.01572f,9.43469f,1.00253f}));
                const auto axis=unit(sub(site.world(mill.point({0,0,1})),site.world(mill.position)));
                life.axle=CanyonVistaLife::Axle{centre,axis};
            }
        }
        if(!settings.horses)return;
        const Piece rail{Fence,ground(1.f,20.8f),side*.08f,.8f};
        if(!supported(site,view,rail))return;
        auto graze=[&](float x,float z,float facing,float size) {
            const auto p=ground(x,z);
            if(!dry(p,1.05f,.52f))return;
            const auto direction=unit(add(mul(site.across(),side*facing),mul(site.outward,-.24f)));
            life.horses.push_back({site.world(p),direction,size});
            for(int i=-1;i<=1;++i) {
                const auto tuft=ground(x+facing*.82f,z-.21f+i*.17f);
                pieces.push_back({Grass,add(tuft,{0,-.025f,0}),1.5f*i,.38f});
            }
        };
        graze(.84f,19.48f,1,.62f);
        graze(-1.38f,19.68f,-1,.59f);
        if(!life.horses.empty())pieces.push_back(rail);
    }

    using Section=CanyonCrossing::Section;
    static float waterLevel(const CanyonVista &site) { return site.bed()+.045f; }
    using Motion=crossingArt::RiverMotion;

    static constexpr float GlintScale=.71f;
    static constexpr float BankStep=.5f;
    static Vector3 bankPoint(const CanyonVista &site,float x,float side) {
        return site.world({x,waterLevel(site),site.stream(x)+side*site.streamWidth(x)});
    }

    static void addPoint(std::vector<RiverPoint> &points,
                         const std::vector<std::pair<Vector3,Vector3>> &banks,
                         Vector3 p,float clearance) {
        // layoutFord limits length to 1.9, width to .2 and yaw to .16.
        // RiverMotion stretches the long axis by at most 1.05.
        constexpr float halfLength=.95f*1.05f*GlintScale;
        constexpr float reach=halfLength+.1f*GlintScale*.16f;
        constexpr float lateral=.1f*GlintScale+halfLength*.16f;
        for(const auto &[a,edge]:banks) {
            const auto delta=sub(p,a);
            const float t=std::clamp(dot(delta,edge)/dot(edge,edge),0.f,1.f);
            clearance=std::min(clearance,length(sub(delta,mul(edge,t))));
        }
        const float radius=clearance-.07f; // interpolation and wet sand
        const float width=std::max(0.f,std::sqrt(std::max(0.f,radius*radius-reach*reach))-lateral);
        const float along=points.empty()?0.f:points.back().along+planarDistance(p,points.back().position);
        points.push_back({p,width,along});
    }
    // Build both sections of the old creek and the intervening bend as
    // one ordered strip. Its rows carry the real banks, so water colour,
    // downstream motion and foam all agree through the turn.
    struct Row {
        Vector3 p,half;
        Vector3 edge(float side) const {return add(p,mul(half,side));}
    };
    static std::vector<Row> riverRows(const CanyonVista &a,const CanyonVista &b) {
        const auto &valley=*a.valley;
        const float u=std::copysign(1.f,a.joinedX),v=std::copysign(1.f,-b.joinedX);
        auto row=[](const CanyonVista &s,float x,float side) {
            return Row{bankPoint(s,x,0),mul(s.outward,side*s.streamWidth(x))};
        };
        std::vector<Row> rows;
        for(float x=-u*a.waterEdge();u*x<=u*a.joinedX;x+=u*BankStep)rows.push_back(row(a,x,u));
        const auto first=rows.back(),last=row(b,b.joinedX,v);
        const auto t0=mul(a.across(),u),t1=mul(b.across(),v);
        const float handle=std::min(valley.length*.31f,16.f);
        const auto controlA=add(first.p,mul(t0,handle)),controlB=sub(last.p,mul(t1,handle));
        auto bend=[&](float t) {
            const float s=1-t, arc=16*s*s*t*t;
            auto p=add(add(mul(first.p,s*s*s),mul(last.p,t*t*t)),
                       add(mul(controlA,3*s*s*t),mul(controlB,3*s*t*t)));
            const float wave=std::sin(t*8.f+valley.phase);
            p=add(p,mul(valley.outside,arc*(2.45f+2.35f*wave)));
            p.y=first.p.y;
            return p;
        };
        const int steps=int(std::ceil(valley.length/BankStep));
        for(int i=1;i<steps;++i) {
            const float t=float(i)/steps;
            const auto dir=unit(sub(bend(t+.001f),bend(t-.001f)));
            const float width=std::lerp(length(first.half),length(last.half),t)+
                t*(1-t)*(.7f+1.4f*std::sin(t*18+valley.phase)+.56f*std::cos(t*51));
            rows.push_back({bend(t),mul({dir.z,0,-dir.x},width)});
        }
        for(float x=b.joinedX;v*x<=b.waterEdge();x+=v*BankStep)rows.push_back(row(b,x,v));
        return rows;
    }
    static std::vector<RiverPoint> joinedCourse(const std::vector<Row> &rows,float start,float end) {
        std::vector<std::pair<Vector3,Vector3>> banks;
        for(float sign:{-1.f,1.f})for(size_t i=1;i<rows.size();++i) {
            const auto a=rows[i-1].edge(sign);
            banks.emplace_back(a,sub(rows[i].edge(sign),a));
        }
        std::vector<RiverPoint> points;
        for(size_t i=0;i<rows.size();++i) {
            if(i*BankStep<start || (rows.size()-i-1)*BankStep<end)continue;
            const auto &row=rows[i];
            addPoint(points,banks,row.p,length(row.half));
        }
        return points;
    }

    // Order the channel from the spring to the outlet on either bank.
    // On a bend the nearest shore can be upstream of the highlight. Fit
    // the swept corners against the actual bank segments once at load.
    static std::vector<RiverPoint> course(const CanyonVista &site) {
        std::vector<RiverPoint> points;
        std::vector<std::pair<Vector3,Vector3>> banks;
        for(float side:{-1.f,1.f})for(float x=-site.waterEdge();x<site.waterEdge();x+=BankStep) {
            const auto a=bankPoint(site,x,side);
            banks.emplace_back(a,sub(bankPoint(site,x+BankStep,side),a));
        }
        for(float d=0;d<=32.f*site.span();d+=.25f) {
            const float x=site.bankSide()*(13.9f*site.span()-d);
            const auto p=bankPoint(site,x,0);
            addPoint(points,banks,p,site.streamWidth(x));
        }
        return points;
    }

    // Fit the ford's spring and moving spray to the existing cliff. The
    // watercourse is visual only, with no crossing or canoe to clear.
    static Motion::Falls spring(const CanyonVista &site,const crossingArt::Parts &parts,
                               const std::vector<PitTriangle> &rock,uint64_t seed,
                               Section &bank,Section &water,Motion &motion,
                               const std::vector<RiverPoint> &path) {
        const float side=site.valley && site.valley->river ? std::copysign(1.f,-site.joinedX) : site.bankSide();
        const auto flow=add(mul(site.across(),-.9165f*side),mul(site.outward,-.4f));
        const Motion::Falls fall{path.front().position,flow,.81f*site.span(),.88f*site.span(),.82f*site.span()};
        const Vector3 across{-flow.z,0,flow.x};
        motion.prepare(path);
        using P=crossingArt::FordPiece;
        int index=0;
        crossingArt::layoutFord(seed,[&](P kind,Color color,Vector3 centre,Vector3 size,float yaw,float roll) {
            if(kind==P::Glint) {
                // Narrower channel than the ford. Keep the same colour mix,
                // speed and angular shapes at the scale of the distant banks.
                motion.addGlints(centre,mul(size,GlintScale),yaw,index++,color,path.back().along);
                return;
            }
            if(index || (kind==P::Water && size.z>8))return;
            if(kind==P::Cascade)motion.streaks.push_back({size.y,centre.z});
            const bool stone=kind==P::Rock;
            const bool spray=kind==P::Foam;
            if(stone)size.y*=1.14f;
            else if(!spray)size.z*=1.15f;
            auto origin=add(fall.origin,add(mul(flow,fall.run*(centre.x+14.5f)),
                                            mul(across,fall.width*centre.z)));
            origin.y+=centre.y*fall.rise-(stone?.22f:0);
            auto offset=[&](Vector3 q) {
                Vector3 p{q.x*size.x,q.y*size.y,q.z*size.z};
                p=rotateY({p.x*std::cos(roll)-p.y*std::sin(roll),
                           p.x*std::sin(roll)+p.y*std::cos(roll),p.z},yaw);
                return add(add(mul(flow,fall.run*p.x),mul(across,fall.width*p.z)),{0,p.y*fall.rise,0});
            };
            if(spray) {
                auto &part=motion.foam.emplace_back();
                part.centre=origin;
                part.color=color;
                for(const auto &[a,b,c]:rock)part.faces.push_back({offset(a),offset(b),offset(c)});
                return;
            }
            const auto &faces=stone ? rock : parts.upright.triangles;
            auto &dst=stone ? bank : water;
            for(const auto &[a,b,c]:faces)dst.add(add(origin,offset(a)),add(origin,offset(b)),add(origin,offset(c)),color);
        });
        return fall;
    }

    using Library=std::array<Section,Count>;
    static void read(Library &library,const std::filesystem::path &path,int first,int end) {
        std::ifstream in(path);
        std::string name;
        int version=0;
        if(!(in>>name>>version) || name!="HOMESTEAD" || version!=1)
            throw std::runtime_error("Missing or invalid canyon homestead");
        constexpr const char *names[]={"cabin","barn","fence","woodpile","barrel","water_tower",
                                       "cactus_a","bush","green_bush","desert_grass","desert_tree",
                                       "portal","boards","headframe","shed","timbers","crate",
                                       "dead_tree","reeds","desert_tree_b","sapling","windmill","rotor"};
        static_assert(std::size(names)==Count);
        for(int i=first;i<end;++i) {
            size_t n=0,f=0;
            if(!(in>>name>>n>>f) || name!=names[i] || !n || n>50000 || !f || f>50000)
                throw std::runtime_error("Invalid homestead mesh");
            std::vector<Vector3> points(n);
            for(auto &p:points) {
                if(!(in>>p.x>>p.y>>p.z))throw std::runtime_error("Invalid homestead vertex");
                p=mul(p,.001f);
            }
            while(f--) {
                size_t a,b,c;
                unsigned colour;
                if(!(in>>a>>b>>c>>colour) || std::max({a,b,c})>=n || colour>0xffffff)
                    throw std::runtime_error("Invalid homestead face");
                library[i].add(points[a],points[b],points[c],cliffPalette(colour));
            }
        }
    }
    static Library load(const std::filesystem::path &path) {
        Library library;
        read(library,path,0,Portal);
        read(library,path.parent_path()/"overlook.mesh",Portal,Windmill);
        read(library,path.parent_path()/"windmill.mesh",Windmill,Count);
        return library;
    }
    void append(Section &part,const CanyonVista &site,const Library &library,int vegetation,Section *rotor=nullptr) const {
        CliffRandom density{0x42555348u};
        for(const auto &piece:pieces) {
            if((piece.kind>=Cactus && piece.kind<=Tree) || (piece.kind>=DeadTree && piece.kind<=Sapling)) {
                const int tier=piece.kind==Grass || piece.kind==Shrub ? 250 : 100;
                if(density()*tier>=vegetation)continue;
            }
            if(piece.kind==Windmill && rotor) {
                const auto &disc=library[Rotor];
                for(size_t i=0;i<disc.triangles.size();++i) {
                    const auto &[a,b,c]=disc.triangles[i];
                    rotor->add(site.world(piece.point(a)),site.world(piece.point(b)),site.world(piece.point(c)),
                               disc.colors[i],1.22f);
                }
            }
            const auto &mesh=library[piece.kind];
            auto at=[&](Vector3 p){return site.world(piece.point(p));};
            for(size_t i=0;i<mesh.triangles.size();++i) {
                const auto &[a,b,c]=mesh.triangles[i];
                auto tint=mesh.colors[i];
                if((piece.kind==DesertTree || piece.kind==Sapling || piece.kind==Reeds) && tint.g>tint.b*1.3f)
                    tint=ColorLerp(tint,cliffPalette(0x82a34b),.38f);
                if(piece.kind==Grass)tint=ColorLerp(tint,cliffPalette(0x9b912c),.58f);
                if(piece.kind==Shrub)tint=ColorLerp(tint,cliffPalette(0x83952e),.42f);
                if(piece.kind==Bush)tint=ColorLerp(tint,cliffPalette(0xc08a25),.56f);
                const float gain=piece.kind==Barn || piece.kind==Cabin ? 1.2f : 1.f;
                part.add(at(a),at(b),at(c),tint,gain);
            }
        }
    }
};
} // namespace dw
