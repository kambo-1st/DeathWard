#include "world/plateau/Contours.hpp"
#include "world/CanyonCliff.hpp"
#include "combat/Simulation.hpp"

namespace dw::highRoutes {
namespace {
struct Planner {
    const Arena& arena;
    const CanyonAppearance& m;
    std::optional<Terrace> site(int id)const{
        const auto& r=arena.rooms[id];
        if(id<=0||r.kind!=RoomKind::Combat||r.secret||r.superSecret||r.center.y>2.85f||r.passages.empty())return {};
        const auto& river=arena.canyon->riverRooms;
        if(std::find(river.begin(),river.end(),id)!=river.end()||(m.ford&&m.ford->room==id))return {};
        const float w=r.bounds.max.x-r.center.x,h=r.bounds.max.z-r.center.z;
        if(std::min(w,h)<10)return {};
        Terrace t{id,horizontal(r.center),{},{}};
        for(int e:r.passages){
            auto& g=arena.passages[e];
            auto other=g.rooms[0]+g.rooms[1]-id;
            if(g.secret||arena.rooms[other].center.y>2.85f)return {};
            // Use each existing gate, including offset ones on bent paths.
            auto& box=g.gates[g.rooms[1]==id];
            auto dir=unit(horizontal(sub(mul(add(box.min,box.max),.5f),r.center)));
            t.exits.push_back(dir);
        }
        CliffRandom local{uint32_t(arena.visualSeed)^uint32_t(id)*0x314a8353u};
        t.shape.height=4.15f+.55f*float(local());
        float phase=float(local()*6.28);
        for(int j=0;j<88;++j){
            float a=2*Pi*j/88;
            float radius=.858f+.052f*sinf(3*a+phase)+.031f*cosf(5*a-phase)+.016f*sinf(8*a+phase*2);
            t.shape.rim.push_back({w*radius*cosf(a),h*radius*sinf(a)});
        }
        for(size_t j=0;j<t.shape.rim.size();++j){
            auto q=t.at(j),base=t.foot(j);
            for(float f=0;f<=1;f+=.125f){
                auto p=add(q,mul(sub(base,q),f));
                if(m.nearWater(p))return {};
                // The shoulders can meet rock. Keep the centre walk strip clear.
                if(t.road(q)<1.55f&&m.height(p.x,p.z)>.22f)return {};
            }
        }
        return t;
    }
};
float separation(const RoomLayout& a,const RoomLayout& b){
    auto gap=[](float x,float y,float u,float v){return std::max({0.f,x-v,u-y});};
    return std::hypot(gap(a.bounds.min.x,a.bounds.max.x,b.bounds.min.x,b.bounds.max.x),
                      gap(a.bounds.min.z,a.bounds.max.z,b.bounds.min.z,b.bounds.max.z));
}
 }
std::vector<Terrace> select(const Arena& a,const PlateauOptions& settings){
    const int limit=settings.sites(a.roomCount());
    if(!limit||!settings.chance||!a.isCanyonFloor())return {};
    Planner survey{a,*a.canyon->basin()};
    const auto& c=*survey.m.crossing;
    std::vector<Terrace> candidates;
    for(int id=1;id<a.roomCount();++id){
        const auto& r=a.rooms[id];
        if(r.flooded||r.bloodMachineSpawn||r.coinBeggarSpawn||r.sacrifice||r.service!=RoomService::None||
           (c.relief&&c.relief->room==id))continue;
        if(auto t=survey.site(id)){
            t->shape.height*=settings.height*.01f;
            // Keep space for the actual grade, even with adjacent combat rooms.
            bool fits=true;
            for(const auto& other:a.rooms)if(&other!=&r&&!other.secret&&!other.superSecret){
                if(separation(other,r)<2.f)fits=false;
            }
            if(fits)candidates.push_back(std::move(*t));
        }
    }
    // A separate roll per slot preserves the layout stream and ordering when
    // changing the chance. Candidate number never depends on decoration density.
    std::vector<Terrace> pool,out;
    for(auto& site:candidates){
        if(std::any_of(pool.begin(),pool.end(),[&](const auto& t){
            return separation(a.rooms[t.id],a.rooms[site.id])<settings.gap;
        }))continue;
        int slot=pool.size();
        CliffRandom rng{uint32_t(a.visualSeed)^0x84b2a065u^uint32_t(slot+1)*0x9e3779b9u};
        if(settings.chance==100||rng()*100.<settings.chance)out.push_back(site);
        pool.push_back(site);
        if(int(pool.size())>=limit)break;
    }
    return out;
}
namespace {
float distanceXZ(Vector3 p,const Box& b){
    return std::hypot(p.x-std::clamp(p.x,b.min.x,b.max.x),p.z-std::clamp(p.z,b.min.z,b.max.z));
}
bool reserved(const Surface& data,const Arena& a,Vector3 p,float r){
    if(data.nearTimber(p,r)||a.canyon->basin()->nearWater(p))return true;
    for(const auto& edge:a.passages)for(auto& b:edge.gates)if(distanceXZ(p,b)<r+1.6f)return true;
    for(const auto& line:a.canyon->trails)for(size_t i=1;i<line.size();++i){
        auto v=horizontal(sub(line[i],line[i-1])),d=horizontal(sub(p,line[i-1]));
        float t=std::clamp(dot(v,d)/std::max(.0001f,dot(v,v)),0.f,1.f);
        if(length(sub(d,mul(v,t)))<r+1.9f)return true;
    }
    for(auto& b:data.inputs.cover)if(distanceXZ(p,b)<r+1.25f)return true;
    for(auto q:data.inputs.occupants)if(planarDistance(p,q)<r+1.85f)return true;
    for(auto& room:a.rooms)for(auto q:{room.center,room.entry,room.exit,room.objective,room.reward})
        if(planarDistance(p,q)<r+2)return true;
    return false;
}
// Fixed local dimensions of the three Synty roots used in CanyonScene.
// Never derive simulation bodies from a renderer, camera or density setting.
void bodies(Surface& data,const Arena& a,const CanyonAppearance& source){
    using K=CanyonDecorationKind;
    for(auto& d:source.decorations){
        if(d.excluded!=CanyonDecoration::Exclusion::None || d.vegetationTier>0)continue;
        bool rock=d.kind==K::Rock,tree=d.kind==K::Tree;
        if(!rock&&!tree&&d.kind!=K::Cactus)continue;
        auto p=d.position;
        float h=data.ground(p);
        if(h<=.008f||std::abs(h-source.height(p.x,p.z))<.008f)continue;
        Vector3 native=rock?Vector3{.77866f,.686804f,.666809f}:tree?
            Vector3{3.07913f,5.51407f,4.77895f}:Vector3{.481848f,2.59549f,1.26287f};
        float yaw=d.yaw+(d.kind==K::Cactus?Pi*.5f:0),c=std::abs(cosf(yaw)),s=std::abs(sinf(yaw));
        float scale=rock?d.span/std::max(native.x,native.z):d.height/native.y;
        float width=scale*std::max(native.x*c+native.z*s,native.z*c+native.x*s),height=scale*native.y;
        if(rock?(width<.77f||height<.38f):height<.76f)continue;
        float radius=rock?.39f*width:std::clamp(.24f*width,.15f,.46f);
        if(reserved(data,a,p,std::max(radius,.5f*width)))continue;
        float lo=h,hi=h;
        for(int i=0;i<8;i++){
            float y=data.bare->height(p.x+radius*cosf(i*Pi/4),p.z+radius*sinf(i*Pi/4));
            lo=std::min(lo,y);hi=std::max(hi,y);
        }
        if(hi-lo>(rock?.20f+.26f*radius:.14f))continue;
        p.y=lo-.012f;
        data.props.push_back({p,radius,height});
    }
}
void install(Arena& a,Surface& data){
    auto raise=[&](Vector3& p){if(p.y<2.8f)p.y+=data.ground(p);};
    for(auto& t:data.sites){
        auto& r=a.rooms[t.id];
        for(auto* q:{&r.center,&r.entry,&r.exit,&r.objective,&r.reward})raise(*q);
        // The two halves are structural cover, dressed before promotion.
        // Use the surface under each half before rebuilding walls and flight cover.
        if(r.story==StoryRoom::SplitRock)for(auto& prop:a.storyProps){
            if(prop.kind!=StoryPropKind::SplitRock)continue;
            auto& box=prop.bounds;
            const float h=data.ground(mul(add(box.min,box.max),.5f));
            box.min.y+=h;
            box.max.y+=h;
        }
        auto spawn=[&](auto& list){for(auto& v:list)raise(v.preferred);};
        spawn(r.heartSpawns);spawn(r.coinSpawns);spawn(r.chestSpawns);spawn(r.bombSpawns);spawn(r.keySpawns);
        r.bounds.max.y+=t.shape.height;
    }
    for(auto& k:a.keys)raise(k.position);
    for(auto& b:a.breakables)if(data.lifted(b.room)){
        float h=data.ground(mul(add(b.bounds.min,b.bounds.max),.5f));
        b.bounds.min.y+=h;b.bounds.max.y+=h;raise(b.rewardPosition);
    }
    for(auto& p:a.passages){
        for(int side:{0,1})if(data.lifted(p.rooms[side])){
            auto& box=p.gates[side];
            float h=data.ground(mul(add(box.min,box.max),.5f));
            // Seals reach into both banks, even across a sloping approach.
            box.max.y+=h;
            raise(side?p.to:p.from);
        }
    }
    for(auto& line:a.canyon->trails)for(auto& p:line)raise(p);
    for(auto& link:data.links){
        Passage passage{};
        link.passage=int(a.passages.size());
        passage.rooms={link.from(),link.to()};
        std::vector<Vector3> line;
        for(auto& r:link.parts){
            for(int i=0,n=int(ceilf(r.length));i<=n;++i)line.push_back(r.point(r.length*i/n,0,.85f));
        }
        passage.from=line.front();passage.to=line.back();
        for(int side:{0,1}){
            a.rooms[passage.rooms[side]].passages.push_back(link.passage);
            auto v=link.outward(side),p=add(link.endpoint(side),mul(v,1.4f));
            Vector3 half{.26f+1.9f*std::abs(v.z),0,.26f+1.9f*std::abs(v.x)};
            passage.gates[side]={sub(p,half),add(add(p,half),{0,2.6f,0})};
        }
        a.passages.push_back(passage);
        a.canyon->trails.push_back(std::move(line));
    }
    a.rebuildWalls();
}
}
void restore(Arena& a,const PlateauOptions& options,SurveyInputs inputs){
    auto selected=select(a,options);
    if(selected.empty())return;
    auto source=*a.canyon->basin();
    source.stitchBanks();
    auto data=std::make_shared<Surface>();
    data->options=options;
    data->originalPassages=int(a.passages.size());
    data->inputs=std::move(inputs);
    data->sites=std::move(selected);
    while(!data->sites.empty()){
        data->contours=std::make_shared<Contours>();
        data->contours->prepare(a,source,*data);
        data->links.clear();
        chooseLinks(a,*data,options);
        auto build=[&]{
            data->bare=std::make_unique<CanyonAppearance>(source);
            data->talus.clear();
            carve(a,source,*data,*data->bare,data->contours.get(),&data->talus);
        };
        build();
        // Keep all original pickups and residents. If a recess or approach
        // would entomb one, prefer the existing route and omit that promotion.
        auto& bodies=data->inputs.occupants;
        auto bad=std::find_if(bodies.begin(),bodies.end(),[&](auto p){
            return p.y<2.25f&&data->bank(p,.48f);
        });
        if(bad==bodies.end())break;
        auto near=[&](const Terrace& t){return planarDistance(t.origin,*bad);};
        data->sites.erase(std::min_element(data->sites.begin(),data->sites.end(),
            [&](const Terrace& x,const Terrace& y){return near(x)<near(y);}));
    }
    if(data->sites.empty())return;
    bodies(*data,a,source);
    install(a,*data);
    attach(a,std::move(data));
}
void generate(Simulation& run){
    auto& a=run.arena;
    auto options=a.canyon->basin()->landscape.plateaus;
    SurveyInputs inputs;
    auto objects=[&](auto& visit){
        auto each=[&](auto& list){for(auto& x:list)visit(x.position);};
        each(run.enemies);each(run.hazards);each(run.heartPickups);each(run.moneyPickups);
        each(run.bombPickups);each(run.keyPickups);each(run.chests);
        for(auto& r:run.rooms)each(r.residents);
    };
    auto record=[&](Vector3& p){inputs.occupants.push_back(p);};
    objects(record);
    for(auto& k:a.keys)record(k.position);
    for(auto& b:a.breakables)inputs.cover.push_back(b.bounds);
    restore(a,options,std::move(inputs));
    if(auto* data=get(a)){
        auto lift=[&](Vector3& p){if(p.y<2.8f)p.y+=data->ground(p);};
        objects(lift);
        for(auto& site:data->sites){
            auto& room=run.rooms[site.id];
            for(auto& enemy:room.residents)lift(enemy.home);
            for(auto& pending:room.pendingSpawns)lift(pending.position);
        }
    }
}
}
