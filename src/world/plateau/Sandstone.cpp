#include "world/plateau/Contours.hpp"
#include "world/CanyonShelves.hpp"
namespace dw::highRoutes {
namespace {
float ease(float a,float b,float x) {
    float t=std::clamp((x-a)/(b-a),0.f,1.f);
    return t*t*(3-2*t);
}

// Each corner has two heights. The upper one continues into the combat
// floor and the lower one meets the wash. In passes they become identical.
// The signed coordinate runs inwards from the toe, in world units.
struct Column {
    Vector3 pos;
    float foot,relief,d;
    banks::Sample road{};
    float landing=0,join=0;
};
struct Band {float distance,h;int palette;};
constexpr Band layers[]={
    {0,0,0},{.53f,.116f,1},{.74f,.312f,2},{.94f,.438f,3},
    {1.24f,.493f,4},{2.31f,.522f,5},{2.61f,.813f,6},
    {2.89f,.925f,7},{3.29f,.982f,8},{3.76f,1,8}
};
constexpr int N=std::size(layers);
float rise(float d) {
    if(d<=0)return 0;
    for(int i=1;i<N;i++) if(d<=layers[i].distance){
        const auto &a=layers[i-1],&b=layers[i];
        return std::lerp(a.h,b.h,(d-a.distance)/(b.distance-a.distance));
    }
    return 1;
}
Vector3 at(const Column& c){
    auto p=c.pos;
    float profile=rise(c.d);
    if(c.landing>0 && c.d>0 && c.d<layers[N-1].distance){
        // Keep a continuous sandy grade over the part you can walk on.
        // Each ledge reappears as its own steep face becomes impassable.
        float split=ease(layers[4].distance,layers[5].distance,c.d);
        float cutoff=std::lerp(banks::lowerCut(layers),banks::upperCut(layers),split);
        float open=c.landing*(1.f-ease(.84f,1.04f,c.relief/cutoff));
        profile=std::lerp(profile,ease(0,layers[N-1].distance,c.d),open);
    }
    float base=p.y+c.foot;
    p.y=base+c.relief*profile;
    if(c.join>0 && profile>0 && c.relief>0){
        // The two outcrops share a bed here. Use the higher surface instead
        // of stacking the new strata on top of a rising native face.
        float bank=(base+c.relief)*profile;
        float blend=std::max(0.f,.85f-std::abs(base-bank));
        float crown=std::max(base,bank)+blend*blend/(4*.85f)*ease(0,.5f,bank)*ease(0,.85f,c.relief);
        p.y=std::lerp(p.y,crown,c.join);
    }
    return p;
}
// Always go from lower to higher contour. Neighbouring native triangles
// then generate exactly the same new points even with reversed winding.
Column between(Column a,Column b,float d) {
    if(a.d>b.d)std::swap(a,b);
    float t=(d-a.d)/(b.d-a.d);
    return {add(a.pos,mul(sub(b.pos,a.pos),t)),std::lerp(a.foot,b.foot,t),
            std::lerp(a.relief,b.relief,t),d,{},std::lerp(a.landing,b.landing,t),
            std::lerp(a.join,b.join,t)};
}
struct Site {
    const Terrace &room;
    const outline::Footprint& shape;
    float w,h;

    float reach(Vector3 p)const{
        return shape.distance(p,shape.envelope.d(p));
    }
    std::vector<std::pair<Vector3,Vector3>> roads;
    float trail(Vector3 p)const{
        float d2=1e5f;
        for(auto& [a,v]:roads){
            auto diff=horizontal(sub(p,a));
            float t=std::clamp(dot(diff,v)/std::max(.0001f,dot(v,v)),0.f,1.f);
            auto delta=sub(diff,mul(v,t));
            d2=std::min(d2,dot(delta,delta));
        }
        return sqrtf(d2);
    }
};
// Ground level begins again at the adjacent clearing. Cut the last
// layers across the nose of the ridge instead of grading the cap down.
struct Apron {
    Vector3 centre;
    float w,h;
    float distance(Vector3 p)const{
        return (std::hypot((p.x-centre.x)/w,(p.z-centre.z)/h)-1.f)*std::min(w,h);
    }
};
struct Carve {
    const Surface& surface;
    Contours* contact;
    std::vector<Boulder>* talus;
    std::vector<Apron> clearings;
    const CanyonAppearance& source;
    std::vector<Site> sites;
    std::vector<Vector3> banks;
    std::map<std::array<float,3>,Column> cache;
    Carve(const Arena& a,const CanyonAppearance& m,const Surface& data,Contours* banksOut,std::vector<Boulder>* debris)
        :surface(data),contact(banksOut),talus(debris),source(m) {
        const auto& display=data.sites;
        for(auto& t:display){
            auto b=sub(a.rooms[t.id].bounds.max,t.origin);
            Site s{t,data.contours->find(t.id),b.x,b.z,{}};
            for(auto e:a.rooms[t.id].passages){
                if(e>=data.originalPassages)continue;
                auto& pts=a.canyon->trails.at(e);
                for(size_t i=0;i+1<pts.size();i+=3){
                    auto q=pts[std::min(i+3,pts.size()-1)];
                    if(planarDistance(pts[i],t.origin)<std::max(b.x,b.z)+28)
                        s.roads.emplace_back(pts[i],horizontal(sub(q,pts[i])));
                }
            }
            sites.push_back(std::move(s));
        }
        for(int i=0;i<a.roomCount();i++){
            if(std::any_of(display.begin(),display.end(),[&](auto& t){return t.id==i;}))continue;
            const auto& r=a.rooms[i];
            auto extent=sub(r.bounds.max,r.center);
            if(extent.x>0&&extent.z>0)clearings.push_back({r.center,extent.x,extent.z});
        }
        // The west stair can meet a fork outside both room bounds. Keep its
        // surveyed approach and steps clear of the neighbouring plateau bank.
        if(m.crossing)for(auto p:m.crossing->branches[0])
            if(p.z<=-CanyonCrossing::Ledge)clearings.push_back({p,1.6f,1.6f});
        const auto& g=m.surface;
        if(!m.waterCells.empty())for(int j=0;j<g.depth-1;++j)for(int i=0;i<g.width-1;++i){
            if(!m.waterCells[j*(g.width-1)+i])continue;
            Vector3 p{g.x+(i+.5f)*g.step,0,g.z+(j+.5f)*g.step};
            for(auto& s:sites)if(planarDistance(s.room.origin,p)<std::max(s.w,s.h)+32){banks.push_back(p);break;}
        }
    }
    float dry(Vector3 p)const{
        float d=100;
        for(auto q:banks){
            float dx=p.x-q.x,dz=p.z-q.z;
            d=std::min(d,dx*dx+dz*dz);
        }
        return ease(1.8f,9.5f,std::sqrt(d));
    }

    // The top of the local bed continues straight into the native cap.
    // Compress the buried strata, keeping all columns ordered in height.
    // The upper terraces beyond the roof have their original heights.
    static float mantle(float bed,float y) {
        float over=bed-.985f*std::max(0.f,y);
        if(over<=-.35f)return 0;
        if(over>=.35f)return over;
        return (over+.35f)*(over+.35f)/1.4f;
    }
    const Site& owner(Vector3 p)const{
        return *std::min_element(sites.begin(),sites.end(),[&](auto& a,auto& b){
            return a.reach(p)<b.reach(p);
        });
    }
    // Only keep a shelf across the end of a pass if it actually runs into
    // native rock. Measure from the unmodified mesh, before carving either
    // the render surface or its collision copy.
    float nativeShelfWeight(Vector3 p)const{
        const auto& g=source.surface;
        constexpr float radius=4.f;
        int x0=std::max(0,int(floorf((p.x-radius-g.x)/g.step)));
        int z0=std::max(0,int(floorf((p.z-radius-g.z)/g.step)));
        int x1=std::min(g.width-2,int(floorf((p.x+radius-g.x)/g.step)));
        int z1=std::min(g.depth-2,int(floorf((p.z+radius-g.z)/g.step)));
        float best=radius*radius;
        for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
            size_t cell=z*(g.width-1)+x;
            for(size_t i=source.queryBegin(cell);i<source.queryEnd(cell);i++){
                auto& face=source.triangles[source.queryTriangle(i)];
                if(!face.rock)continue;
                for(auto v:face.vertices){
                    if(v.y<.9f)continue;
                    float dx=p.x-v.x,dz=p.z-v.z;
                    best=std::min(best,dx*dx+dz*dz);
                    if(best<=4.f)return 1.f;
                }
            }
        }
        return 1-ease(2.f,radius,sqrtf(best));
    }
    Column evaluate(Vector3 p)const{
        float roadLift=0,bed=0,nearest=1e5f,tail=-100;
        for(auto& site:sites){
            float reach=site.reach(p);
            if(reach>21)continue;
            float drift=.72f*sinf(.20f*p.x+.17f*p.z)+.49f*cosf(.22f*p.z-.13f*p.x);
            float road=site.trail(p);
            nearest=std::min(nearest,road);
            float h=site.room.shape.height;
            float grade=h*(1-ease(-6.3f,9.2f,reach+.24f*drift));
            // Blending approaches may share a saddle but cannot build a spike.
            roadLift=std::max(roadLift,grade);
            // A joint in the underlying rock runs past the old room edge.
            // There is no cut at the room radius. Only the approaches and
            // the gulch beneath timber can expose this formation.
            float weather=.065f*sinf(.51f*p.x+.3f*p.z)+.055f*cosf(.53f*p.z-.37f*p.x);
            float top=h+weather*ease(-8.f,-1.f,reach);
            // Follow both banks to the next basin. Keep the top intact
            // until the rock actually meets a lower cliff or a clearing.
            const float carry=1-ease(7.9f,15.2f,road);
            const float native=1-ease(4.35f,13.f,reach+drift);
            const float tie=std::max(native,carry);
            bed=std::max(bed,top*tie*(1-ease(17.f,21.f,reach)));
            tail=std::max(tail,(18.25f-reach-.55f*drift)*1.54f);
        }
        if(bed<=.00001f)return {p,0,0,-20,{p,-20,0,p.y}};
        const float dryLand=dry(p);
        float clearance=dryLand;
        float apron=100;
        for(const auto& r:clearings){
            float distance=r.distance(p);
            apron=std::min(apron,distance);
            clearance*=ease(.4f,4.8f,distance);
        }
        if(clearance==0)return {p,0,0,-20,{p,-20,0,p.y}};
        const float floor=std::min(roadLift,bed);
        float low=mantle(floor,p.y);
        float high=mantle(bed,p.y);
        float notch=.46f*sinf(.50f*p.x+.32f*p.z)+.36f*cosf(.46f*p.x-.72f*p.z)
                   +.24f*sinf(p.x*1.35f+p.z*.72f);
        // Allow the toe to weather in and out along the road, leaving the
        // travel lane and the broad, walkable roof undisturbed.
        const float roadEdge=(nearest-2.84f)*1.14f;
        float d=roadEdge+notch*ease(1.95f,4.6f,nearest);
        d+=.29f*sinf(.6f*p.x+.88f*p.z)*ease(1.82f,2.95f,nearest)*(1-ease(4.f,5.4f,nearest));
        tail=std::min(tail,1.58f*(apron-.88f)+.55f*notch);
        // Round the point where the road-side beds turn into a basin.
        float blend=std::max(0.f,2.1f-std::abs(tail-d));
        float corner=blend*blend/(4.f*2.1f);
        d=std::min(d,tail)-corner;
        d=std::min(d,5.5f);
        const auto& site=owner(p);
        float cap=site.room.shape.height;
        float landing=clearance*ease(cap-.55f,cap-.25f,p.y+clearance*high);
        float channel=0,abutment=0;
        // Cut a channel below the bridge. The layered face turns down each side of the gap into solid stone.
        for(auto& l:surface.links)for(int side:{0,1}){
            const auto& r=l.end(side);
            if(!surface.lifted(side?r.to:r.from))continue;
            float across=std::abs(r.across(p));
            if(across>10)continue;
            bool start=!side;
            float along=start?r.along(p):r.length-r.along(p);
            if(along<-6.f||along>r.length+2.f)continue;
            float top=(start?r.a.y:r.b.y)-.045f;
            float mouth=ease(-5.4f,-1.7f,along)*(1-ease(3.35f,8.35f,across));
            if(across>3.35f)
                mouth*=std::lerp(1.f,ease(2.15f,5.55f,nearest),ease(3.35f,4.75f,across));
            if(mouth<=0)continue;
            abutment=std::max(abutment,mouth);
            if(along<.5f*r.length)channel=std::max(channel,mouth);
            landing=0;
            // Seat the centre planks on solid rock. The two outside faces
            // turn down at the first posts, leaving no ledge past the rails.
            float lip=.52f-.84f*ease(1.f,2.25f,across)+.055f*sinf(r.across(p)*1.57f);
            float end=3.76f+(lip-along)*1.61f;
            float sideCut=(across-3.54f)*1.04f+notch*ease(3.3f,6.3f,across);
            float pier=std::max(end,sideCut);
            float seat=std::max(0.f,top-.96f*std::max(0.f,p.y));
            // Where a pass and an abutment overlap, interpolate the two
            // actual surface heights. Mixing their contour coordinates
            // instead makes needle-like dips at the ends of the rock beds.
            if(mouth<1.f){
                float terrain=std::lerp(low,high,rise(d));
                float shoulder=std::lerp(terrain,seat*rise(pier),mouth);
                float blend=ease(.45f,.99f,mouth);
                low=shoulder*(1-blend);
                high=low+seat*blend;
                if(mouth<.45f)d=std::lerp(d,pier,ease(.04f,.45f,mouth));
                else d=pier;
            }else{
                low=0;
                high=seat;
                d=pier;
            }
        }
        // The contour already turns back at the clearing. Fading its
        // height there as well cuts a trench across the lower shelf.
        float join=0;
        if(apron<5.8f && d> -2.f && abutment<1.f){
            float end=ease(6.f,10.f,site.reach(p))*(1-ease(4.f,7.f,tail));
            float strength=end*ease(.45f,.85f,bed/cap)*dryLand*(1-abutment);
            if(strength>0)join=strength*nativeShelfWeight(p);
        }
        if(join>0){
            // Turn the beds along the original clearing. Fade the erosion
            // noise here so it cannot cut thin fins across the joint.
            float edge=1.38f*(apron-.78f);
            float turn=outline::blend(edge,roadEdge);
            d=std::lerp(d,turn,join*(1-ease(1.3f,4.8f,edge)));
        }
        float weight=std::lerp(clearance,dryLand,join);
        const float relief=weight*std::max(0.f,high-low);
        // The blocker and the mesh share both the toe and the new depth.
        float crown=join>0 ? p.y+clearance*low+relief : p.y+clearance*high;
        return {p,clearance*low,relief,d,{p,d,relief,crown,channel},landing,join};
    }
    Column column(Vector3 p){
        auto [i,added]=cache.try_emplace({p.x,p.z,p.y});
        if(added)i->second=evaluate(p);
        return i->second;
    }
    // Clip each original triangle to one contour interval at a time.
    // The points always come directly from the original edges.
    void shape(CanyonAppearance& m,const CanyonSurfaceTriangle& f) {
        bool close=false;
        for(auto& site:sites)if(planarDistance(site.room.origin,f.vertices[0])<std::max(site.w,site.h)+28)close=true;
        if(!close){m.triangles.push_back(f);return;}
        std::array<Column,3> c;
        float lo=999,hi=-999,active=0;
        bool moved=false;
        for(int i=0;i<3;i++){
            c[i]=column(f.vertices[i]);
            lo=std::min(lo,c[i].d);hi=std::max(hi,c[i].d);
            active=std::max(active,c[i].relief);
            if(c[i].foot!=0||c[i].relief>0)moved=true;
        }
        if(!moved){m.triangles.push_back(f);return;}
        if(contact)contact->record(c[0].road,c[1].road,c[2].road,owner(mul(add(add(c[0].pos,c[1].pos),c[2].pos),1.f/3)),layers);
        if(f.shelf)m.shelves[f.shelf-1].carved=true;
        if(!active || lo>=layers[N-1].distance || hi<=0 || hi==lo){
            auto& out=m.triangles.emplace_back(f);
            for(int i=0;i<3;i++)out.vertices[i]=at(c[i]);
            return;
        }
        for(int layer=-1;layer<N;layer++){
            float l=layer<0?-10000.f:layers[layer].distance;
            float h=layer==N-1?10000.f:layers[layer+1].distance;
            if(hi<=l||lo>=h)continue;
            Column poly[9];int count=0;
            for(int i=0;i<3;i++){
                auto a=c[i],b=c[(i+1)%3];
                if(a.d>=l&&a.d<=h)poly[count++]=a;
                auto edge=[&](float v){
                    if(v>std::min(a.d,b.d)&&v<std::max(a.d,b.d))poly[count++]=between(a,b,v);
                };
                if(a.d<b.d){edge(l);edge(h);}else{edge(h);edge(l);}
            }
            for(int k=2;k<count;k++){
                auto& out=m.triangles.emplace_back(f);
                out.vertices={at(poly[0]),at(poly[k-1]),at(poly[k])};
                float depth=(poly[0].relief+poly[k-1].relief+poly[k].relief)/3;
                // Preserve the native colour where it is still the exposed rock.
                bool covered=f.rock && (poly[0].join+poly[k-1].join+poly[k].join)/3>.5f &&
                    ((out.vertices[0].y-poly[0].pos.y)+(out.vertices[1].y-poly[k-1].pos.y)
                     +(out.vertices[2].y-poly[k].pos.y))/3<.16f;
                if(layer>=0 && layer<N-1 && depth>banks::fullFace && !covered){
                    auto tone=canyonRock::shelves[layers[layer].palette].colour;
                    auto p=out.vertices[0];
                    out.rock=true;
                    out.tint=cliffPalette(tone);
                    out.gain=.955f+.045f*sinf(.72f*p.x-.56f*p.z+.6f*layer);
                }
            }
        }
    }
    void roofMaterial(CanyonSurfaceTriangle& f)const{
        if(!f.rock)return;
        auto [a,b,c]=f.vertices;
        auto p=mul(add(add(a,b),c),1.f/3);
        if(p.y<3.6f||p.y>5.4f)return;
        for(auto& site:sites){
            float reach=site.reach(p);
            float diff=p.y-site.room.shape.height;
            float amount=ease(-.37f,-.08f,diff)*(1-ease(.33f,.92f,diff))*(1-ease(5.f,9.f,reach));
            if(amount<=0)continue;
            auto shade=cliffPalette(canyonRock::shelves[8].colour);
            auto mix=[&](unsigned char lo,unsigned char hi){return (unsigned char)std::lerp(float(lo),float(hi),amount);};
            f.tint={mix(f.tint.r,shade.r),mix(f.tint.g,shade.g),mix(f.tint.b,shade.b),255};
            f.gain=std::lerp(f.gain,.965f+.048f*sinf(1.1f*p.x+.7f*p.z),amount);
        }
    }
    void apply(CanyonAppearance& m){
        m.triangles.clear();
        for(size_t j=0;j+1<source.cellOffsets.size();j++){
            m.cellOffsets[j]=m.triangles.size();
            for(size_t i=source.cellOffsets[j];i<source.cellOffsets[j+1];i++)shape(m,source.triangles[i]);
        }
        m.cellOffsets.back()=m.triangles.size();
        for(auto& f:m.triangles)roofMaterial(f);
        m.indexFacets();
        if(!talus)return;
        // Fallen rock accumulates in short fans just below exposed ribs.
        CliffRandom rng{uint32_t(source.seed)^0x63617072u};
        std::vector<Vector3> fans;
        for(const auto& [key,v]:cache){
            bool upper=v.d>=3.88f && v.d<5.4f;
            if(v.relief<1.6f || v.pos.y!=0 || v.d>4.38f)continue;
            if(v.relief>3.1f && !upper && (v.d>.08f || v.d< -2.95f))continue;
            if(v.d< -.65f)continue;
            bool end=v.relief<3.7f;
            if(rng()>(end?.95:upper?.32:.44))continue;
            auto p=v.pos;
            if(std::any_of(fans.begin(),fans.end(),[&](Vector3 q){return planarDistance(p,q)<(end?2.45f:4.15f);}))continue;
            if(std::any_of(sites.begin(),sites.end(),[&](auto& t){return t.trail(p)<3.5f;}))continue;
            fans.push_back(p);
            for(int j=0;j<10;j++){
                float angle=float(rng()*6.283),r=j==0?.71f+.51f*rng():j<3?.46f:.095f+.18f*rng();
                if(upper)r*=.79f;
                float d=j?(j<3?.87f:1.27f)+.67f*rng():0;
                auto q=add(p,{d*cosf(angle),0,d*sinf(angle)});
                q.y=source.height(q.x,q.z);
                if(q.y>.04f||m.nearWater(q)||std::abs(m.height(q.x,q.z)-q.y)>.25f||surface.nearTimber(q,r,10.f))continue;
                talus->push_back({q,r,angle});
            }
        }
    }
};
}

float Surface::weathered(const CanyonAppearance& mesh,Vector3 p)const {
    auto original=&mesh;
    // At the rim the sand thins until the cap uses the adjacent shelf
    // palette and flat facet variation. The graded road retains its wear.
    float stone=0;
    for(const auto& site:sites){
        float radial=planarDistance(p,site.origin);
        if(radial>48.f)continue;
        float drift=1.08f*sinf(.4f*p.x+.19f*p.z)+.61f*cosf(.46f*p.z-.32f*p.x);
        auto& grid=original->surface;
        auto at=[&](int i,int j){return original->distanceToRock.empty() ? 32.f : original->distanceToRock.at(size_t(j*grid.width+i));};
        float x=std::clamp((p.x-grid.x)/grid.step,0.f,float(grid.width-1));
        float z=std::clamp((p.z-grid.z)/grid.step,0.f,float(grid.depth-1));
        int i=std::min(int(x),grid.width-2),j=std::min(int(z),grid.depth-2);
        float dist=std::lerp(std::lerp(at(i,j),at(i+1,j),x-i),
                             std::lerp(at(i,j+1),at(i+1,j+1),x-i),z-j);
        float rock=1-ease(1.75f,9.3f,dist-drift);
        float edge=std::max(rock,ease(7.f,16.f,radial+drift));
        float level=ease(.24f,1.f,p.y/site.shape.height);
        stone=std::max(stone,level*(.15f+.85f*edge));
    }
    return stone;
}
void carve(const Arena& a,const CanyonAppearance& m,const Surface& data,CanyonAppearance& result,Contours* contacts,std::vector<Boulder>* talus) {
    Carve(a,m,data,contacts,talus).apply(result);
}
}
