#pragma once
#include "canyon_junction_checks.hpp"
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "render/CanyonLight.hpp"
#include "render/CanyonFordMesh.hpp"
#include "world/CanyonMesaDressing.hpp"
#include "world/CanyonPlan.hpp"
#include "render/PostProcess.hpp"
#include "render/ParticleEffects.hpp"
#include "render/WesternScene.hpp"
#include "rlgl.h"
#ifndef __EMSCRIPTEN__
#include "external/glad.h"
#else
#include <GLES3/gl3.h>
#endif
#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace dw {
// Render the real terrain and lens, omitting only actors and prop geometry
// which cannot be matched between asset libraries. No debug path in the game.
struct CanyonCliffCapture {
    static auto fordRock(const WesternScene &scene) {
        const auto &rock=scene.assets_[size_t(WesternAsset::RockA)];
        return crossingArt::fordRock(scene.model_,rock.firstMesh,rock.meshCount,rock.bounds);
    }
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
            const auto yaw=dressMesa(*arena.canyon->basin()->crossing,arena.visualSeed,room,[&](MesaAnchor anchor) {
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
            // Scene pieces follow the random scatter and must have native
            // support even when there are no floor props on the low road.
            auto check=[&](WesternAsset asset,float x,float z,float width,float height) {
                const auto &p=placements.at(index++);
                const auto base=add(center,{x,-.85f,z});
                const auto half=Vector3{width*.5f,0,width*.5f};
                if(p.asset!=asset || distance(p.bounds.min,sub(base,half))>.0001f ||
                   distance(p.bounds.max,add(add(base,half),{0,height,0}))>.0001f ||
                   arena.canyon->basin()->crossing->distanceToRim(room,base)>-width*.71f)
                    throw std::runtime_error("Unsupported or displaced plateau cargo");
            };
            if(room==C::West) check(WesternAsset::Barrel,-5.3f,2.5f,1.16f,1.37f);
            else {
                check(WesternAsset::Crate,4.8f,-2.6f,1.62f,1.7f);
                check(WesternAsset::Barrel,4.9f,-1,1.16f,1.37f);
                const auto &p=placements.at(index++);
                if(p.asset!=WesternAsset::FlowerCactus || p.yaw!=yaw ||
                   planarDistance(mul(add(p.bounds.min,p.bounds.max),.5f),add(center,{4.7f,0,3.5f}))>.0001f ||
                   std::abs(p.bounds.min.y-floor+.12f)>.0001f || std::abs(p.bounds.max.y-floor-3.224f)>.0001f)
                    throw std::runtime_error("Unsupported or displaced plateau cactus");
            }
            if (index!=placements.size() || outcrops!=4)
                throw std::runtime_error("Unexpected plateau decoration count");
        }
    }
    // Only the Roughshod survey inputs cross the comparison boundary. The
    // reference computes its own rims, clearings, sampled field and mesh.
    static void survey(std::ostream &out,const Simulation &run) {
        const auto &arena=run.arena;
        auto d=run.expedition.dimensionsOnFloor(run.floor);
        d.roomSizeScale=run.roomSizeScale;
        if(run.roomMinHalfTiles) {
            d.smallerRooms=true;
            d.minHalfTiles=run.roomMinHalfTiles;
            d.maxHalfTiles=run.roomMaxHalfTiles;
        }
        const auto plan=canyonPlan::generate(arena.visualSeed,arena.roomCount(),d);
        out<<std::setprecision(17)<<",\"survey\":{\"north\":"<<plan.north<<",\"south\":"<<plan.south<<",\"sites\":[";
        for(int i=0;i<arena.roomCount();++i) {
            if(i) out<<",";
            const auto &r=arena.rooms[i];
            const auto &s=plan.sites[i];
            if(r.center.y>2.85f) out<<"null";
            else out<<"["<<r.center.x<<","<<r.center.z<<","<<s.width<<","<<s.height<<","<<s.angle
                    <<","<<s.x<<","<<s.z<<","<<s.col<<","<<s.row<<"]";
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
        // Test a live density change before isolating the source survey.
        // A missing root must leave neither a floating crown nor a dark disc.
        for(int density:{0,100,250,500,250}) {
            scene.setVegetationDensity(density);
            int plants=0;
            for(const auto &p:scene.placements()) {
                if(p.contact.width==0)continue;
                if(isCrown(p.asset) || p.vegetationLevel>density ||
                   p.contact.center.y<p.bounds.min.y-.00001f)
                    throw std::runtime_error("Detached scenery shadow");
                plants+=isVegetation(p.asset);
            }
            const auto expected=std::count_if(scene.allPlacements_.begin(),scene.allPlacements_.end(),
                [&](const auto &p){return isVegetation(p.asset) && p.vegetationLevel<=density && p.contact.width>0;});
            if(plants!=expected || (density==0 && plants) || (density>=250 && !plants))
                throw std::runtime_error("Shadow density mismatch");
        }
        std::ofstream out(file);
        std::ofstream shade(file.parent_path()/(file.stem().string()+"-shade.txt"));
        shade<<std::setprecision(10);
        out<<std::setprecision(10);
        size_t used=0,roots=0;
        for(const auto &d:mesh.decorations) {
            if(d.vegetationTier) continue;
            out<<d.room<<" "<<int(d.kind)<<" "<<int(d.zone)<<" "<<d.position.x<<" "<<d.position.z
               <<" "<<d.span<<" "<<d.height<<" "<<d.yaw<<" "<<int(d.excluded)<<"\n";
            if(d.contactWidth>0)
                shade<<d.room<<" "<<d.position.x<<" "<<d.position.z<<" "<<d.contactWidth<<" "<<int(d.excluded)<<"\n";
            if(d.excluded!=CanyonDecoration::Exclusion::None) continue;
            const auto &p=scene.placements_.at(used++);
            if(p.contact.width!=d.contactWidth || (p.contact.width>0 &&
               (p.contact.center.y!=.012f || planarDistance(p.contact.center,d.position)>.00001f)))
                throw std::runtime_error("Incorrect scenery shadow");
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
        if(!out || !shade || used==0) throw std::runtime_error("No native dressing");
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
        DrawMesh(scene.terrainBase_,mask,MatrixIdentity());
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
    // Control for the five dry basin views. Upload the complete original
    // fan, including the first shelf's buried vertices, without re-cutting.
    static Mesh sourceRock(const std::filesystem::path &file) {
        std::ifstream input(file,std::ios::binary|std::ios::ate);
        const auto size=std::streamoff(input.tellg());
        junction::require(size>0 && size%36==0 && size<64*1024*1024,"uncut triangle stream");
        Mesh mesh{};
        mesh.triangleCount=int(size/36);
        mesh.vertexCount=mesh.triangleCount*3;
        mesh.vertices=static_cast<float*>(MemAlloc(unsigned(size)));
        input.seekg(0);
        if(!input.read(reinterpret_cast<char*>(mesh.vertices),size)) {
            MemFree(mesh.vertices);
            throw std::runtime_error("Incomplete uncut basin");
        }
        UploadMesh(&mesh,false);
        return mesh;
    }
    // Compare the buried fan as triangles. Comparing only the set of
    // positive vertices misses both the sand cut and duplicated children.
    static void shelfFaces(const WesternScene &scene,const Mesh &source) {
        using Face=std::array<float,9>;
        std::vector<Face> expected,actual;
        auto collect=[](const Mesh &mesh,std::vector<Face> &faces) {
            junction::require(!mesh.indices && mesh.vertices,"unindexed cliff stream");
            for(int i=0;i<mesh.triangleCount;++i) {
                const auto *v=mesh.vertices+9*i;
                if(std::min({v[1],v[4],v[7]})>=0)continue;
                std::copy_n(v,9,faces.emplace_back().begin());
            }
        };
        collect(source,expected);
        for(const auto &part:scene.terrain_)
            if(part.sandstone && !part.elevated)collect(part.mesh,actual);
        std::sort(expected.begin(),expected.end());
        std::sort(actual.begin(),actual.end());
        junction::require(!expected.empty() && actual==expected,"original first shelf triangle stream");
        std::cout<<"PASS original first shelf faces="<<actual.size()<<'\n';
    }
    // Keep the actual sand depth and the original sun map. Remove only the
    // colour of the sand, first with lit stone, then with unit-white stone
    // read directly from the multisample world target before the lens.
    static void contours(WesternScene &scene,PostProcess &post,const Camera3D &camera,
                         Material mask,const std::filesystem::path &out,const std::string &name,bool first,
                         const std::filesystem::path &source,bool basinOnly) {
        const auto &sun=scene.lighting();
        const int w=GetScreenWidth(),h=GetScreenHeight();
        RenderTexture2D flat=LoadRenderTexture(w,h);
        enum Pass { Lit, Coverage, Uncut };
        for(auto pass:{Lit,Coverage,Uncut}) {
            if(pass==Uncut && !basinOnly) continue;
            BeginDrawing();
            ClearBackground(BLACK);
            post.begin(BLACK,44.6f,false,VisualStyle::Original,true);
            BeginMode3D(camera);
            post.sandstorm(0,0);
            post.basinLight(sun.texture(),sun.shadowMatrix(),CanyonLight::at(camera.target).sun);
            if(pass==Uncut) {
                Mesh basin=sourceRock(source/(name+"-uncut.xyz")), plane=GenMeshPlane(500,500,1,1);
                shelfFaces(scene,basin);
                rlDisableBackfaceCulling();
                DrawMesh(basin,mask,MatrixIdentity());
                const int value=GetShaderLocation(mask.shader,"value");
                const float black=0,white=1;
                SetShaderValue(mask.shader,value,&black,SHADER_UNIFORM_FLOAT);
                DrawMesh(plane,mask,MatrixIdentity());
                SetShaderValue(mask.shader,value,&white,SHADER_UNIFORM_FLOAT);
                UnloadMesh(plane);
                UnloadMesh(basin);
            } else {
                rlColorMask(false,false,false,false);
                DrawMesh(scene.terrainBase_,mask,MatrixIdentity());
                for(const auto &part:scene.terrain_)
                    if(!part.sandstone) DrawMesh(part.mesh,mask,MatrixIdentity());
                rlColorMask(true,true,true,true);
                if(pass==Lit) {
                    scene.lighting_.bind(scene.terrainShader_);
                    scene.ground_.bind(scene.terrainShader_);
                    scene.occlusion_.bind(scene.terrainShader_,false);
                }
                rlDisableBackfaceCulling();
                for(const auto &part:scene.terrain_) if(part.sandstone && !part.faded) {
                    if(pass==Coverage) DrawMesh(part.mesh,mask,MatrixIdentity());
                    else scene.lighting_.draw(part.mesh,scene.terrainMaterial_,MatrixIdentity());
                }
            }
            rlEnableBackfaceCulling();
            EndMode3D();
            if(pass!=Lit) {
                GLint samples=0;
                glGetIntegerv(GL_SAMPLES,&samples);
                junction::require((samples==2 || samples==4) && flat.id && rlGetActiveFramebuffer(),
                                  "expected two samples or driver rounding to four");
                if(first && pass==Coverage) {
                    std::cout<<"Rock coverage "<<samples<<" samples";
#ifndef __EMSCRIPTEN__
                    for(int i=0;i<samples;++i) {
                        GLfloat p[2]{};
                        glGetMultisamplefv(GL_SAMPLE_POSITION,i,p);
                        std::cout<<" ("<<p[0]<<","<<1-p[1]<<")";
                    }
#endif
                    std::cout<<" from upper left\n";
                }
                rlBindFramebuffer(RL_DRAW_FRAMEBUFFER,flat.id);
                rlBlitFramebuffer(0,0,w,h,0,0,w,h,GL_COLOR_BUFFER_BIT);
                post.end();
                Image image=LoadImageFromTexture(flat.texture);
                ImageFlipVertical(&image);
                const auto suffix=pass==Uncut ? "-roughshod-uncut.png" : "-roughshod-coverage.png";
                const bool ok=ExportImage(image,(out/(name+suffix)).string().c_str());
                UnloadImage(image);
                EndDrawing();
                junction::require(ok,"coverage export");
            } else {
                post.end();
                frame(out/(name+"-roughshod-stone.png"));
            }
        }
        UnloadRenderTexture(flat);
    }
    static void run(const std::filesystem::path &dir,const std::filesystem::path &out,
                    bool scatter=false,bool floors=false,const std::filesystem::path &reference={}) {
        const CanyonClipPlanes clipPlanes(true);
        std::filesystem::create_directories(out);
        std::ofstream views(out/"views.json");
        views<<std::setprecision(10)<<"[\n";
        bool first=true;
        PostProcess post;
        ParticleEffects effects;
        if(scatter && !effects.load()) throw std::runtime_error("Cannot load soft shadow texture");
        Shader solid=LoadShaderFromMemory(nullptr,"#version 330\nuniform float value; out vec4 finalColor; void main(){finalColor=vec4(vec3(value),1.);}");
        const int color=GetShaderLocation(solid,"value");
        const float white=1;
        SetShaderValue(solid,color,&white,SHADER_UNIFORM_FLOAT);
        Material mask=LoadMaterialDefault();
        mask.shader=solid;
        struct Review { bool elevated; int seed; int rooms=0, scale=0, halfTiles=-1; };
        std::vector<Review> cases={{false,42},{true,42},{true,72},{true,255},{true,42,15}};
        // Extend the fixed comparisons with real game rebuilds. Include the
        // opening floor, an automatic range, two hidden mines, partial lookout
        // sets and a difficult reservation at both dimension extremes.
        if(floors)cases.insert(cases.end(),{
            {true,42,9,110},{true,42,9,111},{true,72,10,110,0},
            {true,13,11,110},{true,255,12,150},{true,5,13,111},
            {true,42,14,75},{true,879,15,75,5},{true,879,15,150,10},
            // These three Perch edges lie on opposite sides of a multiple
            // of 1.45 when rounded to float before computing the column count.
            {true,424,14,110},{true,39216,14,111},{true,49314,14,75}});
        for(auto [elevated,seed,rooms,scale,halfTiles]:cases) {
            const bool generated=rooms>0;
            const std::string suffix=scale?"-rooms"+std::to_string(rooms)+"-seed"+std::to_string(seed):
                generated?"-floor":seed==42?"":"-seed"+std::to_string(seed);
            Game game(dir/((elevated?"high":"low")+suffix+std::to_string(scale)+".save"));
            game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
            game.rememberBalancePreset();
            game.seedText=std::to_string(seed);
            game.enableExhibition(true,0,true,elevated,generated);
            WesternScene scene;
            if(!scene.load()) throw std::runtime_error("Western assets");
            for(int percent:{110,75,111,150}) {
                if(scale?percent!=scale:((generated||seed!=42)&&percent!=110)) continue;
                auto profile=game.currentOverrides();
                profile.balance->roomSizeScale=percent*.01f;
                if(generated) {profile.setValue("canyon.rooms",rooms);profile.setValue("canyon.river",0);}
                if(halfTiles>=0)profile.balance->roomMinHalfTiles=profile.balance->roomMaxHalfTiles=halfTiles;
                game.applyOverrides(profile,game.overrideEditRevision());
                const auto &arena=game.run->arena;
                if(scale) {
                    if(arena.roomCount()!=rooms || std::abs(game.run->roomSizeScale-.01f*percent)>.00001f ||
                       (halfTiles>=0 && (game.run->roomMinHalfTiles!=halfTiles || game.run->roomMaxHalfTiles!=halfTiles)) ||
                       std::ranges::count_if(arena.canyon->basin()->crossing->rises,
                                             [](const auto &r){return r.west<0;})!=std::max(0,rooms-12))
                        throw std::runtime_error("Wrong generated floor dimensions");
                    if(seed==13 && (arena.secretRoom<0||arena.superSecretRoom<0))
                        throw std::runtime_error("Expected both detached mines");
                }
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
                const std::string id=(scale?"floor-":generated?"ridge-":elevated?"west-":"mouth-")+std::to_string(percent)+suffix;
                if(scatter) {
                    effects.prepareMission(*game.run,game.camera,{});
                    if(!effects.canyonGlow().id)throw std::runtime_error("Missing soft shadow texture");
                    exportScatter(scene,arena,out/(id+"-native.txt"));
                }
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
                if (elevated) {
                    junction::checkMesaJoins(arena);
                    // Export all wall vertices including the buried base.
                    // The xyz stream above contains the original top faces
                    // followed by the complete strip that closes the rim.
                    std::ofstream walls(out/(id+"-roughshod.walls"),std::ios::binary);
                    const auto &crossing=*arena.canyon->basin()->crossing;
                    auto write=[&](const CanyonCrossing::Section &section,float height) {
                        for(const auto &face:section.triangles) {
                            if(face[0].y==height && face[1].y==height && face[2].y==height)continue;
                            for(auto p:face) {
                                const float xyz[]={p.x,p.y,p.z};
                                walls.write(reinterpret_cast<const char*>(xyz),sizeof(xyz));
                            }
                        }
                    };
                    for(int i=0;i<2;++i)write(crossing.mesas[i].surface,crossing.sides[i].height);
                    for(const auto &rise:crossing.rises)write(rise.mesh.surface,rise.profile.height);
                    if(!walls)throw std::runtime_error("Plateau wall export");
                    // Draw just the plateaus. A lower cliff behind the wall
                    // can otherwise hide cracks. Vary only the count of
                    // uploaded vertices, never the projected positions.
                    if(floors && !generated && seed==42 && percent==110) {
                        for(int step=0;step<24;++step) {
                            const float angle=step*PI/12;
                            const Vector3 target{-CanyonCrossing::Offset,crossing.height(CanyonCrossing::West),0};
                            const Camera3D camera{add(target,{32*std::sin(angle),30,32*std::cos(angle)}),
                                                  target,{0,1,0},16,CAMERA_ORTHOGRAPHIC};
                            for(bool sealed:{false,true}) {
                                BeginDrawing();
                                ClearBackground(BLACK);
                                BeginMode3D(camera);
                                rlDisableBackfaceCulling();
                                for(const auto &chunk:chunks)if(chunk.elevated && chunk.sandstone) {
                                    Mesh mesh=chunk.mesh;
                                    junction::require(!mesh.indices,"unindexed plateau");
                                    const auto full=mesh.vertexCount;
                                    while(mesh.vertexCount && mesh.texcoords[(mesh.vertexCount-1)*2]==-3) {
                                        const int i=mesh.vertexCount-1;
                                        junction::require(mesh.normals[3*i+1]==1 && mesh.texcoords[2*i+1]>0,
                                                          "stitch normal and gain");
                                        --mesh.vertexCount;
                                    }
                                    junction::require(mesh.vertexCount>0 && mesh.vertexCount<full &&
                                                      mesh.vertexCount%3==0,"separate rim strip");
                                    if(sealed)mesh.vertexCount=full;
                                    mesh.triangleCount=mesh.vertexCount/3;
                                    DrawMesh(mesh,mask,MatrixIdentity());
                                }
                                rlEnableBackfaceCulling();
                                EndMode3D();
                                frame(out/("rim-"+std::to_string(step)+(sealed?"-sealed.png":"-bare.png")));
                            }
                        }
                    }
                }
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
                    if(scatter) {
                        scene.draw(target);
                        if(scene.contacts().empty())throw std::runtime_error("Empty scenery shadow pass");
                        post.drawContacts(scene.contacts(),effects.canyonGlow(),CanyonLight::at(target).fog);
                    }
                    else scene.drawTerrain(target,0);
                    EndMode3D();
                    post.end();
                    frame(out/(name+"-roughshod.png"));
                    BeginDrawing();
                    ClearBackground(BLACK);
                    BeginMode3D(camera);
                    rlDisableBackfaceCulling();
                    if(scatter) scatterMask(scene,mask,color);
                    else {
                        rlColorMask(false,false,false,false);
                        DrawMesh(scene.terrainBase_,mask,MatrixIdentity());
                        for(const auto &chunk:chunks)if(!chunk.sandstone)DrawMesh(chunk.mesh,mask,MatrixIdentity());
                        rlColorMask(true,true,true,true);
                        for(const auto &chunk:chunks)if(chunk.sandstone)DrawMesh(chunk.mesh,mask,MatrixIdentity());
                    }
                    rlEnableBackfaceCulling();
                    EndMode3D();
                    frame(out/(name+"-roughshod-mask.png"));
                    if(!reference.empty()) contours(scene,post,camera,mask,out,name,first,reference,!elevated);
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
                    if(scale)views<<",\"mines\":["<<arena.secretRoom<<","<<arena.superSecretRoom<<"]";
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
                } else if(scale) {
                    const auto &rises=arena.canyon->basin()->crossing->rises;
                    if(rises.empty())view("floor",{-12,3,2},45*DEG2RAD);
                    else {
                        const auto &r=rises.back();
                        view("floor",r.world(0,3,1),r.turn()?135*DEG2RAD:45*DEG2RAD);
                    }
                    view("entrance",{a.bounds.max.x-2,.85f,a.center.z-2},45*DEG2RAD);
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
