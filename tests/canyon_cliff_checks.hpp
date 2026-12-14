#pragma once
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "render/CanyonLight.hpp"
#include "world/CanyonMesaDressing.hpp"
#include "world/CanyonPlan.hpp"
#include "render/PostProcess.hpp"
#include "render/WesternScene.hpp"
#include "rlgl.h"
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace dw {
// Render the real terrain and lens, omitting only actors and prop geometry
// which cannot be matched between asset libraries. No debug path in the game.
struct CanyonCliffCapture {
    static void frame(const std::filesystem::path &file) {
        rlDrawRenderBatchActive();
        Image image=LoadImageFromScreen();
        bool ok=ExportImage(image,file.string().c_str());
        UnloadImage(image);
        EndDrawing();
        if (!ok) throw std::runtime_error("Cannot export "+file.string());
    }
    static void verifyDressing(const WesternScene &scene,const Arena &arena,std::ofstream &locations) {
        using C=CanyonCrossing;
        for(auto room:{C::West,C::East}) {
            const auto center=arena.rooms[room].center;
            const float floor=center.y-.85f;
            std::vector<WesternPlacement> placements;
            for(const auto &p:scene.placements())
                if (p.decorationRoom==room && p.bounds.max.y>floor)
                    placements.push_back(p);
            size_t index=0;
            int outcrops=0;
            dressMesa(*arena.canyon->basin()->crossing,arena.visualSeed,room,[&](MesaAnchor anchor) {
                const auto &p=placements.at(index++);
                const bool plant=anchor.kind==MesaDetail::Cactus;
                const auto point=mul(add(p.bounds.min,p.bounds.max),.5f);
                if (p.asset!=(plant ? WesternAsset::FlowerCactus : WesternAsset::RockA) ||
                    planarDistance(point,add(center,anchor.local))>1.e-4f ||
                    p.bounds.min.y>=floor || p.bounds.max.y<=floor || arena.canyon->basin()->crossing->distanceToRim(room,point)>.0001f)
                    throw std::runtime_error("Unsupported or displaced plateau dressing");
                if(anchor.kind==MesaDetail::Outcrop) ++outcrops;
                if(locations.is_open())
                    locations<<room<<' '<<int(plant)<<' '<<point.x-center.x<<' '<<point.z-center.z<<' '
                             <<p.bounds.max.y-floor+(plant?.12f:0.f)<<' '<<p.yaw<<'\n';
            });
            if (index!=placements.size() || outcrops!=4)
                throw std::runtime_error("Unexpected plateau decoration count");
        }
    }
    // Only the Roughshod survey inputs cross the comparison boundary. The
    // reference computes its own rims, clearings, sampled field and mesh.
    static void survey(std::ostream &out,const Simulation &run) {
        const auto &arena=run.arena;
        FloorDimensions d;
        d.smallerRooms=true;
        d.roomSizeScale=run.roomSizeScale;
        d.minHalfTiles=run.roomMinHalfTiles;
        d.maxHalfTiles=run.roomMaxHalfTiles;
        const auto plan=canyonPlan::generate(arena.visualSeed,arena.roomCount(),d);
        out<<std::setprecision(17)<<",\"survey\":{\"north\":"<<plan.north<<",\"south\":"<<plan.south<<",\"sites\":[";
        for(int i=0;i<arena.roomCount();++i) {
            if(i) out<<",";
            const auto &r=arena.rooms[i];
            const auto &s=plan.sites[i];
            if(r.center.y>2.85f) out<<"null";
            else out<<"["<<r.center.x<<","<<r.center.z<<","<<s.width<<","<<s.height<<","<<s.angle
                    <<","<<s.x<<","<<s.z<<"]";
        }
        out<<"],\"links\":[";
        bool first=true;
        for(auto e:plan.links) {
            if(arena.rooms[e.from].secret || arena.rooms[e.to].secret) continue;
            if(!first) out<<",";
            first=false;
            out<<"["<<e.from<<","<<e.to<<","<<e.bend<<"]";
        }
        out<<"],\"rises\":[";
        for(const auto &r:plan.rises) {
            if(&r!=plan.rises.data()) out<<",";
            const auto &s=plan.sites[r.room];
            out<<"["<<r.room<<","<<r.parent<<","<<s.x<<","<<s.z<<"]";
        }
        out<<"]}"<<std::setprecision(10);
    }
    // Each accepted anchor has one native root at source density. Compare
    // real uploaded positions before removing landmarks for the matched view.
    static void exportScatter(WesternScene &scene,const Arena &arena,const std::filesystem::path &file) {
        const auto &mesh=*arena.canyon->basin();
        std::ofstream out(file);
        out<<std::setprecision(10);
        size_t used=0,roots=0;
        for(const auto &d:mesh.decorations) {
            if(d.vegetationTier) continue;
            out<<d.room<<" "<<int(d.kind)<<" "<<int(d.zone)<<" "<<d.position.x<<" "<<d.position.z
               <<" "<<d.span<<" "<<d.height<<" "<<d.yaw<<" "<<int(d.excluded)<<"\n";
            if(d.excluded!=CanyonDecoration::Exclusion::None) continue;
            const auto &p=scene.placements_.at(used++);
            const auto root=mul(add(p.bounds.min,p.bounds.max),.5f);
            if(p.decorationRoom!=d.room || isVegetation(p.asset)!=(d.kind!=CanyonDecorationKind::Rock) ||
               planarDistance(root,d.position)>.00005f || p.bounds.min.y>d.position.y+.00001f ||
               p.bounds.max.y<d.position.y-.00001f || p.naturalScale<=0)
                throw std::runtime_error("Mismatched or unsupported Synty root "+std::to_string(used));
            ++roots;
            const int tips=d.kind==CanyonDecorationKind::Tree ? 20 : d.kind==CanyonDecorationKind::Shrub ? 12 : 0;
            for(int i=0;i<tips;++i) {
                const auto &leaf=scene.placements_.at(used++);
                if(!isCrown(leaf.asset) || leaf.vegetationLevel!=p.vegetationLevel || leaf.decorationRoom!=d.room)
                    throw std::runtime_error("Crown lost its root");
            }
        }
        if(!out || used==0) throw std::runtime_error("No native dressing");
        scene.placements_.resize(used);
        std::cout<<"PASS "<<file.filename().string()<<" "<<roots<<" Synty roots\n";
    }
    static void habitats(std::ostream &out,const Arena &arena) {
        out<<std::setprecision(17)<<",\"habitats\":[";
        for(int i=0;i<arena.roomCount();++i) {
            const auto &r=arena.rooms[i];
            if(i) out<<",";
            out<<"["<<r.center.x<<","<<r.center.z<<","<<double(r.bounds.max.x)-r.center.x<<","
               <<double(r.bounds.max.z)-r.center.z<<","<<(r.center.y>2.85f)<<"]";
        }
        out<<"]"<<std::setprecision(10);
    }
    static void scatterMask(const WesternScene &scene,Material mask,int color) {
        const float black=0,white=1;
        SetShaderValue(mask.shader,color,&black,SHADER_UNIFORM_FLOAT);
        for(const auto &chunk:scene.terrain_) DrawMesh(chunk.mesh,mask,MatrixIdentity());
        for(bool plant:{false,true}) {
            if(plant) SetShaderValue(mask.shader,color,&white,SHADER_UNIFORM_FLOAT);
            for(const auto &p:scene.placements_) {
                if(isVegetation(p.asset)!=plant) continue;
                const auto &a=scene.assets_[size_t(p.asset)];
                const auto transform=WesternScene::placementTransform(a.bounds,p);
                for(int i=0;i<a.meshCount;++i)
                    DrawMesh(scene.modelFor(p.asset).meshes[a.firstMesh+i],mask,transform);
            }
        }
    }
    static void run(const std::filesystem::path &dir,const std::filesystem::path &out,bool scatter=false) {
        std::filesystem::create_directories(out);
        std::ofstream views(out/"views.json");
        views<<std::setprecision(10)<<"[\n";
        bool first=true;
        PostProcess post;
        Shader solid=LoadShaderFromMemory(nullptr,"#version 330\nuniform float value; out vec4 finalColor; void main(){finalColor=vec4(vec3(value),1.);}");
        const int color=GetShaderLocation(solid,"value");
        const float white=1;
        SetShaderValue(solid,color,&white,SHADER_UNIFORM_FLOAT);
        Material mask=LoadMaterialDefault();
        mask.shader=solid;
        struct Review { bool elevated; int seed; bool generated=false; };
        for(auto [elevated,seed,generated]:{Review{false,42}, {true,42}, {true,72}, {true,255}, {true,42,true}}) {
            const std::string suffix=generated?"-floor":seed==42?"":"-seed"+std::to_string(seed);
            Game game(dir/((elevated?"high":"low")+suffix+".save"));
            game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
            game.rememberBalancePreset();
            game.seedText=std::to_string(seed);
            game.enableExhibition(true,0,true,elevated,generated);
            WesternScene scene;
            if(!scene.load()) throw std::runtime_error("Western assets");
            for(int percent:{110,75,111,150}) {
                if((generated||seed!=42) && percent!=110) continue;
                auto profile=game.currentOverrides();
                profile.balance->roomSizeScale=percent*.01f;
                if(generated) profile.setValue("canyon.rooms",15);
                game.applyOverrides(profile,game.overrideEditRevision());
                const auto &arena=game.run->arena;
                scene.setVegetationDensity(250);
                scene.prepare(arena);
                if (elevated && !generated) {
                    std::ofstream locations;
                    if(percent==110 && seed==42) {
                        locations.open(out/"mesa-roughshod.txt");
                        locations<<std::setprecision(10);
                        if (!locations) throw std::runtime_error("Mesa output");
                    }
                    verifyDressing(scene,arena,locations);
                }
                const std::string id=(generated?"ridge-":elevated?"west-":"mouth-")+std::to_string(percent)+suffix;
                if(scatter) exportScatter(scene,arena,out/(id+"-native.txt"));
                else scene.placements_.clear();
                auto &chunks=scene.terrain_;
                std::erase_if(chunks,[](auto &part) {
                    if(!part.elevated || part.sandstone) return false;
                    UnloadMesh(part.mesh);
                    return true;
                });
                scene.lighting_.invalidate();
                // Export the uploaded vertex stream. Compare all positive
                // elevations, including off-camera shelves, against Three.
                if(!scatter) {
                std::ofstream points(out/(id+"-roughshod.xyz"),std::ios::binary);
                for(const auto &chunk:chunks) if(chunk.sandstone) {
                    const auto &m=chunk.mesh;
                    for(int i=0;i<m.vertexCount;++i)
                        if(m.vertices[3*i+1]>0)
                            points.write(reinterpret_cast<const char*>(m.vertices+3*i),3*sizeof(float));
                }
                if (!points) throw std::runtime_error("Cliff vertex export");
                }
                const auto &surface=scene.canyonAppearance()->surface;
                const auto &a=arena.rooms[0], &b=arena.rooms[1];
                auto view=[&](std::string name,Vector3 target,float yaw) {
                    name+="-"+std::to_string(percent)+suffix;
                    const float pitch=43*DEG2RAD;
                    const Vector3 eye=add(target,mul({std::sin(yaw)*std::cos(pitch),std::sin(pitch),
                                                      std::cos(yaw)*std::cos(pitch)},44.6f));
                    Camera3D camera{eye,target,{0,1,0},21.6f,CAMERA_ORTHOGRAPHIC};
                    scene.setPlayerOcclusion(camera,target,false);
                    scene.prepareLighting(camera);
                    const auto &sun=scene.lighting();
                    if(!sun.ready() || scene.terrainShader_.id==rlGetShaderIdDefault())
                        throw std::runtime_error("Missing native cliff lighting");
                    BeginDrawing();
                    ClearBackground(BLACK);
                    post.begin(BLACK,44.6f,false,VisualStyle::Original,true);
                    if(!post.ready()) throw std::runtime_error("Missing native lens");
                    BeginMode3D(camera);
                    post.sandstorm(0,0);
                    post.basinLight(sun.texture(),sun.shadowMatrix(),CanyonLight::at(target).sun);
                    if(scatter) scene.draw(target);
                    else scene.drawTerrain(target);
                    EndMode3D();
                    post.end();
                    frame(out/(name+"-roughshod.png"));
                    BeginDrawing();
                    ClearBackground(BLACK);
                    BeginMode3D(camera);
                    rlDisableBackfaceCulling();
                    if(scatter) scatterMask(scene,mask,color);
                    else for(const auto &chunk:chunks)
                        if(chunk.sandstone) DrawMesh(chunk.mesh,mask,MatrixIdentity());
                    rlEnableBackfaceCulling();
                    EndMode3D();
                    frame(out/(name+"-roughshod-mask.png"));
                    if(!first) views<<",\n";
                    first=false;
                    auto vec=[&](Vector3 v){views<<"["<<v.x<<","<<v.y<<","<<v.z<<"]";};
                    views<<"{\"name\":\""<<name<<"\",\"elevated\":"<<elevated<<",\"seed\":"<<arena.visualSeed
                         <<",\"grid\":["<<std::lround(surface.x/surface.step)<<","<<std::lround(surface.z/surface.step)
                         <<","<<surface.width-1<<","<<surface.depth-1<<"],\"rooms\":[";
                    vec(a.center);views<<",";vec(b.center);
                    // Recover the configured spans before translation. Subtracting
                    // two distant float bounds loses digits at 111% scale.
                    auto half=[&](int tiles) { return FloorTile*std::max(5.f,tiles*game.run->roomSizeScale); };
                    views<<"],\"widths\":["<<half(game.run->roomMinHalfTiles)<<","<<half(game.run->roomMaxHalfTiles)
                         <<"],\"target\":";vec(target);views<<",\"eye\":";vec(eye);
                    if(generated) survey(views,*game.run);
                    if(scatter) habitats(views,arena);
                    views<<"}";
                };
                if(scatter) {
                    const auto &r=arena.rooms[generated?1:0];
                    view(generated?"ridge":elevated?"west":"mouth",
                         {r.bounds.max.x-2,.85f,r.center.z-2},45*DEG2RAD);
                    if(elevated && seed==42 && percent!=111) {
                        const auto &camp=arena.canyon->basin()->camp;
                        if(!camp)throw std::runtime_error("Missing camp view");
                        view("edge-camp",add(camp->ring,{0,.89f,0}),45*DEG2RAD);
                        view("edge-pass",{0,.85f,6},45*DEG2RAD);
                    }
                    if(percent==110 && seed==42)
                        view("edge"+std::string(elevated?"-upper":"-lower"),
                             {r.center.x-2,.85f,r.bounds.min.z+3},215*DEG2RAD);
                } else if(generated) {
                    const auto &crossing=*arena.canyon->basin()->crossing;
                    if(crossing.rises.size()!=3) throw std::runtime_error("Need all three lookouts");
                    for(auto &r:crossing.rises)
                        view(r.kind==0?"ridge":r.kind==13?"perch":"temple",r.world(0,3,1),r.turn()?135*DEG2RAD:45*DEG2RAD);
                    view("bend",{-7,.85f,-9},235*DEG2RAD);
                } else if(!elevated) {
                    view("mouth",{a.bounds.max.x+3,.85f,-2},45*DEG2RAD);
                    if(percent==110) view("shelves",{b.center.x,.85f,b.bounds.min.z+3},215*DEG2RAD);
                } else {
                    view("west",{-12,3,2},45*DEG2RAD);
                    if(percent==110) view("east",{15,3,-2},-105*DEG2RAD);
                }
            }
        }
        views<<"\n]\n";
        if (!views) throw std::runtime_error("Cliff view manifest");
        mask.shader={};
        UnloadMaterial(mask);
        UnloadShader(solid);
    }
};
} // namespace dw
