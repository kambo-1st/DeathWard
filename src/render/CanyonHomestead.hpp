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
    enum Kind { Cabin, Barn, Fence, Logs, Barrel, Tower, Cactus, Bush, Shrub, Grass, Tree, Count };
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
                        piece.kind==Tower ? Vector2{1.3f,1.3f} :
                        piece.kind==Fence ? Vector2{1.6f,.11f} :
                        piece.kind==Logs ? Vector2{2.25f,.66f} : Vector2{.45f,.45f};
        for(int i=-2;i<=2;++i) for(int j=-2;j<=2;++j) {
            const float porch=piece.kind==Cabin ? 1.f : 0;
            const auto v=piece.point({size.x*i*.5f,0,porch+size.y*j*.5f});
            if(v.z<site.stream(v.x)+site.streamWidth(v.x)+.25f)return false;
            const auto hit=site.contact(view,v.x,v.z);
            if(!hit.hit || std::abs(hit.point.y-CanyonVista::Floor)>.04f)return false;
        }
        return true;
    }

    static CanyonHomestead plan(const CanyonVista &site,const CanyonAppearance &view) {
        CanyonHomestead yard;
        const float side=site.bankSide();
        constexpr auto floor=CanyonVista::Floor;
        const bool ranch=site.phase>Pi;
        auto place=[&](Kind kind,float x,float z,float yaw,float scale) {
            Piece piece{kind,{side*x,floor-.025f,z},side*yaw,scale};
            if(!supported(site,view,piece))return false;
            yard.pieces.push_back(piece);
            return true;
        };
        // Leave an open approach between the front door and the river.
        if(place(ranch?Barn:Cabin,5.6f,20.8f,.28f,ranch?.47f:.66f)) {
            if(ranch) place(Tower,1.f,22.35f,-.2f,.73f);
            else place(Logs,1.9f,20.2f,.56f,.6f);
            place(Barrel,2.4f,18.75f,.07f,.76f);
            place(Fence,9.5f,18.5f,-.41f,.84f);
            place(Fence,11.65f,17.1f,-.75f,.76f);
        }

        // Grow in clumps just above the waterline. Reserve a clear apron
        // around the yard and let the existing outcrops frame the bend.
        CliffRandom rng{uint32_t(view.seed)^0x42524f4fu};
        auto plant=[&](Kind kind,float x,float z,float scale,bool ledge=false) {
            if(std::abs(z-site.stream(x))<site.streamWidth(x)+.08f)return;
            if(!ledge && z>17.9f && side*x>-.4f)return;
            if(!ledge && side*x>12.f)return;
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
        plant(Tree,side*9.85f,17.4f,.79f);
        plant(Tree,-side*3.25f,21.1f,.8f);
        plant(Tree,-side*4.85f,20.4f,.56f);
        plant(Cactus,-side*1.1f,23.1f,.93f);
        plant(Cactus,side*8.15f,12.2f,.91f);
        for(int i=0;i<14;++i) {
            const float x=-13.f+2.f*i+float(rng());
            const float z=site.stream(x)+(i%2?1.f:-1.f)*(site.streamWidth(x)+.68f);
            for(int j=0;j<6;++j) {
                const float px=x+float(rng())*1.8f-.9f;
                const float pz=z+float(rng())*1.4f-.7f;
                const float size=.43f+float(rng())*.56f;
                plant(j>1?Grass:j?Shrub:Bush,px,pz,size);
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

    using Section=CanyonCrossing::Section;
    static constexpr float WaterLevel=CanyonVista::Floor+.045f;
    using Motion=crossingArt::RiverMotion;

    static constexpr float GlintScale=.71f;
    static constexpr float BankStep=.5f;
    static Vector3 bankPoint(const CanyonVista &site,float x,float side) {
        return site.world({x,WaterLevel,site.stream(x)+side*site.streamWidth(x)});
    }

    // Order the channel from the spring to the outlet on either bank.
    // On a bend the nearest shore can be upstream of the highlight. Fit
    // the swept corners against the actual bank segments once at load.
    static std::vector<RiverPoint> course(const CanyonVista &site) {
        std::vector<RiverPoint> points;
        std::vector<std::pair<Vector3,Vector3>> banks;
        for(float side:{-1.f,1.f})for(float x=-20;x<20;x+=BankStep) {
            const auto a=bankPoint(site,x,side);
            banks.emplace_back(a,sub(bankPoint(site,x+BankStep,side),a));
        }
        // layoutFord limits length to 1.9, width to .2 and yaw to .16.
        // RiverMotion stretches the long axis by at most 1.05.
        constexpr float halfLength=.95f*1.05f*GlintScale;
        constexpr float reach=halfLength+.1f*GlintScale*.16f;
        constexpr float lateral=.1f*GlintScale+halfLength*.16f;
        for(float d=0;d<=32.f;d+=.25f) {
            const float x=site.bankSide()*(13.9f-d);
            const auto p=bankPoint(site,x,0);
            float clearance=site.streamWidth(x);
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
        return points;
    }

    // Fit the ford's spring and moving spray to the existing cliff. The
    // watercourse is visual only, with no crossing or canoe to clear.
    static Motion::Falls spring(const CanyonVista &site,const crossingArt::Parts &parts,
                               const std::vector<PitTriangle> &rock,uint64_t seed,
                               Section &bank,Section &water,Motion &motion,
                               const std::vector<RiverPoint> &path) {
        const auto side=site.bankSide();
        const auto flow=add(mul(site.across(),-.9165f*side),mul(site.outward,-.4f));
        const Motion::Falls fall{path.front().position,flow,.81f,.88f,.82f};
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
    static Library load(const std::filesystem::path &path) {
        std::ifstream in(path);
        Library library;
        std::string name;
        int version=0;
        if(!(in>>name>>version) || name!="HOMESTEAD" || version!=1)
            throw std::runtime_error("Missing or invalid canyon homestead");
        constexpr const char *names[]={"cabin","barn","fence","woodpile","barrel","water_tower",
                                       "cactus_a","bush","green_bush","desert_grass","desert_tree"};
        static_assert(std::size(names)==Count);
        for(int i=0;i<Count;++i) {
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
        return library;
    }
    void append(Section &part,const CanyonVista &site,const Library &library,int vegetation) const {
        CliffRandom density{0x42555348u};
        for(const auto &piece:pieces) {
            if(piece.kind>=Cactus) {
                const int tier=piece.kind==Grass || piece.kind==Shrub ? 250 : 100;
                if(density()*tier>=vegetation)continue;
            }
            const auto &mesh=library[piece.kind];
            auto at=[&](Vector3 p){return site.world(piece.point(p));};
            for(size_t i=0;i<mesh.triangles.size();++i) {
                const auto &[a,b,c]=mesh.triangles[i];
                auto tint=mesh.colors[i];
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
