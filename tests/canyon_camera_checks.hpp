#pragma once
#include "render/CanyonCrossingMesh.hpp"
#include "render/PlayerOcclusion.hpp"
#include "world/CanyonPlan.hpp"

namespace dw {
struct CanyonCameraChecks {
    using C=CanyonCrossing;
    using Path=std::filesystem::path;
    static void boards() {
        using junction::require;
        for(uint32_t seed:{42,72,255}) {
            const auto plan=canyonPlan::generate(seed,15,FloorDimensions{});
            C crossing;
            crossing.build(seed,&plan);
            const auto parts=crossingArt::load(sourceAssetDirectory()/"western/crossing.mesh",crossing);
            auto scan=[&](const C::Section &part,const char *label,int count,float tolerance,auto at) {
                int seams=0,missing=0;
                float low=0,high=0;
                for(int lane=-2;lane<=2;++lane) for(int i=0;i<=count;++i) {
                    const auto p=at(.45f*lane,float(i)/float(count));
                    auto support=[&](Vector3 q) {
                        const Ray ray{{q.x,8,q.z},{0,-1,0}};
                        float y=-100;
                        for(const auto &f:part.triangles) {
                            auto hit=GetRayCollisionTriangle(ray,f[0],f[1],f[2]);
                            if(hit.hit)y=std::max(y,hit.point.y);
                        }
                        return y;
                    };
                    float y=support(p);
                    // Thin seams between individual treads are intentional.
                    // A boot needs a board on at least one side within .02.
                    if(y< -5) {
                        ++seams;
                        for(int delta:{1,-1}) {
                            if(i+delta<0 || i+delta>count)continue;
                            y=support(at(.45f*lane,float(i+delta)/float(count)));
                            if(y> -5) break;
                        }
                    }
                    if(y< -5) { ++missing; continue; }
                    const auto floor=crossing.floor(add(p,{0,.85f,0}),0);
                    require(bool(floor),"walkable surface in "+std::string(label));
                    low=std::min(low,y-*floor);
                    high=std::max(high,y-*floor);
                }
                std::cout<<seed<<' '<<label<<" probes="<<5*(count+1)<<" seams="<<seams<<" gaps="<<missing
                         <<" min="<<low<<" max="<<high<<std::endl;
                require(missing==0 && seams<=60 && std::max(-low,high)<tolerance,std::string(label)+" board support");
            };
            scan(parts.deck,"bridge",600,.09f,[&](float lane,float t){return Vector3{12*t-6,3,lane};});
            scan(parts.stairs,"stairs",290,.23f,[&](float lane,float t){return Vector3{-C::Offset+lane,0,-C::Foot+C::Run*t};});
            scan(parts.chute,"chute",290,.15f,[&](float lane,float t){return Vector3{C::Offset+lane,0,C::Ledge+C::Run*t};});
            for(const auto &r:crossing.rises)
                scan(crossingArt::approach(parts,crossing,&r),r.name(),300,.3f,[&](float lane,float t){
                    return r.world(lane,0,C::Rise::Lip+C::Rise::Run*t);
                });
        }
    }
    static void checkOpacity() {
        using junction::require;
        const auto src=withPlayerOcclusion("#version 330\nout vec4 color; void main(){color=playerOcclusionSurface(vec3(0.),vec4(1.));}");
        auto shader=LoadShaderFromMemory(nullptr,src.c_str());
        PlayerOcclusion fade;
        fade.enabled=true;
        for(auto alpha:{1.f,.19f,.22f}) {
            BeginDrawing();
            ClearBackground(BLACK);
            fade.bind(shader,alpha!=1,alpha==.19f);
            BeginShaderMode(shader);
            DrawRectangle(0,0,64,64,WHITE);
            EndShaderMode();
            Image pixels=LoadImageFromScreen();
            const auto result=GetImageColor(pixels,32,32);
            UnloadImage(pixels);
            EndDrawing();
            require(std::abs(result.r-alpha*255)<=1,"GLSL compositing alpha "+std::to_string(result.r));
        }
        UnloadShader(shader);
    }
    static std::pair<float,float> bounds(const PlayerModel &actor) {
        float low=1e6f,high=-1e6f;
        for(int j=0;j<actor.model_.meshCount;++j) {
            const auto &m=actor.model_.meshes[j];
            const auto *v=m.animVertices?m.animVertices:m.vertices;
            for(int i=0;i<m.vertexCount;++i) {
                float y=v[3*i+1]*actor.scale_+actor.floorOffset_;
                low=std::min(y,low);
                high=std::max(y,high);
            }
        }
        return {high-low,low};
    }
    static void animations(Simulation &sim,PlayerModel &actor) {
        using junction::require;
        PlayerModel normal;
        for(int frame=0;frame<145;++frame) {
            auto &p=sim.player;
            sim.stats.duration=frame/60.f;
            p.velocity={frame<10?0.f:frame<40?2.f:5.f,0,0};
            p.shootPose=frame>=46 && frame<80?.3f:0;
            p.dodge=frame>=85 && frame<109?.3f:0;
            p.dodgeMoving=true;
            sim.dead=frame>=110;
            normal.update(p,sim.stats.duration,&sim,sim.dead,0.f);
            actor.update(sim);
            if(!frame) {
                auto [height,sole]=bounds(normal);
                require(std::abs(height-2.03382f)<.0001f && std::abs(sole-.028142f)<.0001f,"unchanged native player fit");
            }
            require(normal.animation()==actor.animation() && normal.firingBlend()==actor.firingBlend() &&
                    normal.pose().size()==actor.pose().size() && !actor.pose().empty(),"unchanged animation");
            for(size_t i=0;i<actor.pose().size();++i) {
                const auto &a=actor.pose()[i],&b=normal.pose()[i];
                require(distance(a.translation,b.translation)<.00001f && distance(a.scale,b.scale)<.00001f &&
                        QuaternionEquals(a.rotation,b.rotation),"bone poses match");
            }
            if(frame==60)require(actor.animation()==PlayerAnimation::Run && actor.firingBlend()>.5f,"moving shot");
            if(frame==98)require(actor.animation()==PlayerAnimation::DodgeSlide,"slide");
            if(frame==125)require(actor.animation()==PlayerAnimation::Death,"death");
        }
        actor.update(sim.player,0,nullptr);
        require(actor.scale_==normal.scale_ && actor.floorOffset_==normal.floorOffset_,"return to ordinary fit");
    }
    static void run(const Path &directory,const Path &out) {
        using junction::require;
        Game game(directory/"camera.save");
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText="42";
        game.enableExhibition(true,0,true,true);
        Renderer renderer;
        auto &sim=*game.run;
        auto &actor=renderer.playerModel_;
        const auto &crossing=*sim.arena.canyon->basin()->crossing;
        struct View { std::string name; float x,z; bool deck; };
        const View views[]={
            {"sun",0,6,false},
            {"road",-0.6,-2,false},
            {"stairs",-15,-9,false},
            {"deck",0,0,true},
            {"west",-15,-4,false},
            {"shade",2,-5,false},
            {"scrub",4,10,false},
            {"chute",15,9,false}
        };
        std::ofstream manifest;
        if(!out.empty()) {
            std::filesystem::create_directories(out);
            manifest.open(out/"camera.json");
            manifest<<std::setprecision(10)<<std::boolalpha<<"[\n";
        }
        const Shader solid=LoadShaderFromMemory(nullptr,"#version 330\nout vec4 color; void main(){color=vec4(1.);}");
        sim.player.facing={0,0,1};
        sim.player.velocity={};
        sim.stats.duration=0;
        for(const auto &v:views) {
            const float floor=crossing.floor({v.x,v.deck?4.f:.85f,v.z},0.f).value();
            sim.player.position={v.x,floor+.85f,v.z};
            game.updateCamera(10);
            const auto &cam=game.camera;
            const auto eye=sub(cam.position,cam.target);
            const auto feet=GetWorldToScreen({v.x,floor,v.z},cam);
            require(crossingArt::referenceAngle(cam)&&std::abs(cam.fovy-21.6f)<.00001f &&
                    std::abs(feet.y-423.0241f)<.003f && std::abs(feet.x-640)<.003f,"lens "+v.name);
            auto snapshot=[&]{
                const auto save=directory/"camera-state.save";
                saveCrossing(save,sim,game.balancePreset);
                std::ifstream bytes(save,std::ios::binary);
                return std::string(std::istreambuf_iterator<char>(bytes),{});
            };
            const auto before=snapshot();
            BeginDrawing();
            renderer.draw(game);
            if(!out.empty())CanyonCliffCapture::frame(out/(v.name+"-roughshod.png"));
            else EndDrawing();
            require(before==snapshot(),"rendering leaves simulation unchanged");
            const auto [height,sole]=bounds(actor);
            int decks=0;
            bool faded=false;
            for(const auto &chunk:renderer.westernScene_.terrainChunks())if(chunk.deck) {
                ++decks;
                faded=chunk.faded;
            }
            std::cout<<v.name<<" height="<<height<<" sole="<<sole<<" floor="<<floor<<" faded="<<faded<<std::endl;
            const auto &lights=renderer.westernScene_.crossingLanterns();
            require(lights.size()==4,"four lamps on bridge rails, found "+std::to_string(lights.size()));
            require(decks==1 && faded==(v.name=="road"||v.name=="shade"),"bridge visibility "+v.name);
            const auto boardLift=actor.floorOffset_-actor.canyonFit_.floorOffset;
            require(boardLift>=0 && boardLift<.35f && ((v.name=="stairs"||v.name=="chute") || boardLift==0),
                    "boot support only on the inclined boards");
            require(std::abs(height-2.399046f)<.00005f && std::abs(sole-boardLift-.000315f)<.00005f,"canyon player fit");
            if(out.empty())continue;
            BeginDrawing();
            ClearBackground(BLACK);
            BeginMode3D(cam);
            actor.draw(sim.player,true,solid);
            EndMode3D();
            CanyonCliffCapture::frame(out/(v.name+"-roughshod-mask.png"));
            if(&v!=views)manifest<<",\n";
            manifest<<"{\"name\":\""<<v.name<<"\",\"x\":"<<v.x<<",\"z\":"<<v.z<<",\"deck\":"<<v.deck
                    <<",\"height\":"<<height<<",\"sole\":"<<sole<<",\"boardLift\":"<<boardLift<<",\"floor\":"<<floor<<",\"span\":"<<cam.fovy
                    <<",\"width\":"<<cam.fovy*GetScreenWidth()/GetScreenHeight()<<",\"eye\":["<<eye.x<<','<<eye.y<<','<<eye.z
                    <<"],\"feet\":["<<feet.x<<','<<feet.y<<"],\"alpha\":"<<(faded?.19f:1.f)<<",\"depthWrite\":"<<!faded<<"}";
        }
        UnloadShader(solid);
        // The same foot projection should select the right surface at both
        // elevations, even when the camera is zoomed out and turned around.
        const Vector3 road{0,.85f,0},deck{0,.85f+crossing.deck(0),0};
        for(float angle:{0.f,Pi*.5f,Pi,Pi*1.5f})for(float span:{15.f,21.6f,30.f}) {
            auto cam=game.camera;
            cam.fovy=span;
            cam.position=add(cam.target,rotateY(sub(cam.position,cam.target),angle));
            auto ray=[&](Vector3 p){
                return GetScreenToWorldRay(GetWorldToScreen(sub(p,{0,.85f,0}),cam),cam);
            };
            const auto upper=crossing.pick(ray(deck),deck);
            require(upper && distance(*upper,deck)<.08f && !crossing.pick(ray(road),road),"rotated and zoomed deck/road picks");
        }
        // Return to the road after drawing an opaque deck and a full set of
        // other views. Ambient dust and the optional weather are distinct.
        sim.player.position={-.6f,.85f,-2};
        game.updateCamera(10);
        sim.stats.duration=6; // Allow native weather emitters to pass the initial zero-age tick.
        for(bool storm:{false,true,false}) {
            game.sandstorm=storm;
            renderer.sandstormStrength_=storm?1.f:0.f;
            BeginDrawing();
            renderer.draw(game);
            if(storm && !out.empty()) CanyonCliffCapture::frame(out/"storm.png");
            else EndDrawing();
            const auto &effects=renderer.missionEffects_;
            std::cout<<"storm="<<storm<<" motes="<<renderer.postProcess_.dustCount()<<" gusts="<<effects.count("sandstorm")<<std::endl;
            require(renderer.postProcess_.dustCount()==140 && (effects.count("sandstorm")>0)==storm,"ambient dust and storm independent");
            const auto &chunks=renderer.westernScene_.terrainChunks();
            require(std::any_of(chunks.begin(),chunks.end(),[](const auto &c){return c.deck&&c.faded;}),"bridge re-entry");
        }
        if(!out.empty())manifest<<"\n]\n";
        auto from=game.camera.target;
        sim.player.velocity={3,0,4};
        sim.player.position.y+=1;
        game.updateCamera(.05f);
        const auto target=add(sim.player.position,{.63f*.6f,0,.63f*.8f});
        require(distance(game.camera.target,add(from,mul(sub(target,from),1-std::exp(-.375f))))<.00001f,"height and movement follow");
        sim.player.velocity={};
        animations(sim,actor);
        checkOpacity();
        boards();
        std::cout<<"PASS paired lens, bridge opacity, native animation mixer and walkable surfaces\n";
    }
};
} // namespace dw
