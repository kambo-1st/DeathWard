#pragma once
#include "core/CanyonDust.hpp"
#include <cstring>
#ifndef __EMSCRIPTEN__
#include "external/glad.h"
#else
#include <GLES3/gl3.h>
#endif

namespace dw {
struct CanyonDustChecks {
    using Path=std::filesystem::path;
    using Points=std::vector<Vector4>;

    static void state(const Path &directory,const Path &out) {
        using junction::require;
        const auto save=directory/"wind.save", crossing=directory/"wind.crossing";
        auto game=std::make_unique<Game>(save);
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->seedText="42";
        game->enableCanyonExpedition(true,0);
        auto &s=*game->run;
        double time=.05;
        const auto before=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
        game->perform(Action::Pause);
        game->update(.125f);
        require(game->paused && game->canyonDust.visible==time &&
                !game->canyonDust.checkpoint,"pause animation, 50 ms cap, no stored motion");
        require(before==encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub),
                "pause motion changed gameplay or RNG");
        game->perform(Action::Resume);
        game->exhibition->inputReady=true;
        PlayAutomationEvent({0,2,{KEY_M,0,0,0}});
        game->update(.03f);
        BeginDrawing();EndDrawing();
        PlayAutomationEvent({0,1,{KEY_M,0,0,0}});
        game->update(.03f);
        require(game->canyonMap.open && game->canyonDust.visible==time,"atlas pauses on opening frame");
        game->canyonMap={};
        game->update(.02f);
        time+=.02f;
        require(game->canyonDust.checkpoint==time,"live frame after atlas");
        saveCrossing(crossing,s,game->balancePreset,game->canyonDust.checkpoint);
        CanyonDust again;
        auto reloaded=loadCrossing(crossing,s,game->balancePreset,&again);
        require(again.visible==time && again.checkpoint==time,
                "crossing restored presentation");
        game->perform(Action::Quit);
        const auto snapshot=game->campaign.data().liveExpedition;
        require(!snapshot.empty(),"save before fresh Game");
        const auto invalid=std::numeric_limits<double>::infinity();
        auto bad=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub,invalid);
        bool rejected=false;
        try {decodeExpedition(bad,*game->campaign.data().pending);}
        catch(const std::runtime_error &e) {rejected=std::string(e.what())=="Invalid canyon dust time";}
        require(rejected,"infinite dust time accepted");
        if(!out.empty())std::filesystem::copy_file(save,out/"wind.save",std::filesystem::copy_options::overwrite_existing);
        game.reset();
        game=std::make_unique<Game>(save);
        require(game->paused && game->canyonDust.visible==time,"restored cloud");
        game->update(.025f);
        require(game->canyonDust.visible!=time && game->canyonDust.checkpoint==time,"moving pause");
        game->perform(Action::Quit);
        require(game->campaign.data().liveExpedition==snapshot,"closing pause rewrote snapshot");
        std::cout<<"PASS pause, atlas, crossing, saved expedition, finite checks, unchanged gameplay and RNG\n";
    }

    // Read the resolved dust contribution before tone mapping. All points
    // share one colour, with alpha carrying their additive brightness.
    static void mask(PostProcess &lens,const Camera3D &cam,Texture2D glow,const Points &points,
                     const Path &out,const std::string &name,bool block=false) {
        using junction::require;
        BeginDrawing();
        lens.begin(BLACK,0,false,VisualStyle::Original,true);
        BeginMode3D(cam);
        lens.sandstorm(0,0);
        if(block || name=="cover") DrawCube(cam.target,6,6,6,RED);
        int samples=0;
        glGetIntegerv(GL_SAMPLES,&samples);
        lens.drawDustPoints(points,glow);
        EndMode3D();
        lens.end();
        EndDrawing();
        require(lens.dustCount()==int(points.size()),"draw all selected copies");
        auto image=LoadImageFromTexture(lens.scene_.texture);
        require(image.data!=nullptr,"resolved target");
        ImageFlipVertical(&image);
        auto *pixels=LoadImageColors(image);
        int touched=0;
        for(int i=0;i<image.width*image.height;++i) {
            const auto v=pixels[i].a;
            touched+=v!=0;
            pixels[i]={v,v,v,255};
        }
        if(!out.empty()) {
            Image mono{pixels,image.width,image.height,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            require(ExportImage(mono,(out/(name+"-roughshod.png")).string().c_str()),"export coverage");
        }
        UnloadImageColors(pixels);
        UnloadImage(image);
        std::cout<<"MASK "<<name<<" pixels "<<touched<<" samples "<<samples<<std::endl;
        // A 2.5-pixel sprite can touch four columns and four rows with
        // coverage sampling. The actual count depends on the sample grid.
        require(block?touched==0:(touched>150&&touched<=int(points.size())*4*4),"point coverage or occlusion "+name);

    }

    // Sample the actual resolved shadow, independent of the character's
    // silhouette and the lens. One world unit covers 100 pixels.
    static void contacts(PostProcess &lens,Texture2D glow) {
        using junction::require;
        const Camera3D top{{0,12,0},{},{0,0,-1},GetRenderHeight()*.01f,CAMERA_ORTHOGRAPHIC};
        auto draw=[&](float scale,int count,bool cover=false) {
            BeginDrawing();
            lens.begin(WHITE,0,false,VisualStyle::Original,true);
            BeginMode3D(top);
            lens.sandstorm(0,0);
            require(!lens.contacts_.visible,"stale contact layer");
            if(cover)DrawCube({0,3,0},4,.2f,4,RED);
            const auto actor=CanyonContact::actor({},scale);
            const CanyonContact actors[]{actor,actor};
            lens.drawContacts({actors,size_t(count)},glow,{});
            EndMode3D();
            lens.end();
            EndDrawing();
            require(lens.contacts_.visible==(count>0),"contact target");
            std::vector<Color> row(170);
            if(count) {
                glBindFramebuffer(GL_READ_FRAMEBUFFER,lens.contacts_.resolve?lens.contacts_.resolve:lens.contacts_.target);
                glReadPixels(lens.width_/2,lens.height_/2,int(row.size()),1,GL_RGBA,GL_UNSIGNED_BYTE,row.data());
                glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
            }
            return row;
        };
        for(float scale:{CanyonContact::Player,CanyonContact::Enemy,CanyonContact::Boss}) {
            const auto one=draw(scale,1),two=draw(scale,2);
            for(int x=0;x<int(one.size());++x) {
                const float r=std::min(1.f,std::hypot(x+.5f,.5f)/(270*scale));
                const float alpha=.85f*(r<.26f?std::lerp(1.f,.68f,r/.26f):
                    r<.58f?std::lerp(.68f,.22f,(r-.26f)/.32f):.22f*(1-r)/.42f);
                require(std::abs(one[x].r-255*alpha)<3 &&
                        std::abs(two[x].r-255*alpha*(2-alpha))<4,"contact gradient at "+std::to_string(x));
            }
        }
        const auto covered=draw(CanyonContact::Boss,1,true);
        require(std::none_of(covered.begin(),covered.end(),[](auto p){return p.r!=0;}),"shadow through deck");
        draw(CanyonContact::Enemy,0);
        std::cout<<"PASS contact falloff, overlap, upper deck and reset at "<<GetRenderWidth()<<'\n';
    }

    // Through the complete lens, white boards over a black road should match
    // an opaque swatch encoding the same *linear* radiance. Check overlapping
    // planks, depth rejection and the first frame after leaving the span.
    static void trestle(PostProcess &lens) {
        using junction::require;
        const Camera3D top{{0,12,0},{},{0,0,-1},12,CAMERA_ORTHOGRAPHIC};
        const auto src=withPlayerOcclusion("#version 330\nout vec4 color; void main(){"
            "color=vec4(playerOcclusionSurface(vec3(0.),vec4(1.)).a);}");
        auto board=LoadShaderFromMemory(nullptr,src.c_str());
        PlayerOcclusion fade;
        fade.enabled=true;
        fade.bind(board,true,true);
        auto capture=[&](int count,Color base,bool cover=false) {
            BeginDrawing();
            lens.begin(base,0,false,VisualStyle::Original,true);
            BeginMode3D(top);
            lens.sandstorm(0,0);
            require(!lens.trestle_.visible,"stale trestle layer");
            if(cover)DrawPlane({0,2,0},{8,8},BLACK);
            if(count) {
                // Submit the opaque surface while it can still write depth,
                // just as WesternScene::drawOccluders does before the span.
                rlDrawRenderBatchActive();
                rlDisableDepthMask();
                require(lens.drawTrestle([&]{
                    BeginShaderMode(board);
                    for(int i=0;i<count;++i)DrawPlane({0,float(i),0},{8,8},WHITE);
                    EndShaderMode();
                }),"missing trestle buffer");
                rlEnableDepthMask();
            }
            EndMode3D();
            lens.end();
            auto image=LoadImageFromScreen();
            auto color=GetImageColor(image,image.width/2,image.height/2);
            UnloadImage(image);
            EndDrawing();
            return color;
        };
        for(int count:{1,2}) {
            const float light=1-std::pow(.81f,float(count));
            const auto v=static_cast<unsigned char>(std::lround(255*(1.055f*std::pow(light,1.f/2.4f)-.055f)));
            const auto actual=capture(count,BLACK),expected=capture(0,{v,v,v,255});
            require(std::abs(actual.r-expected.r)<=2 && std::abs(actual.g-expected.g)<=2 &&
                    std::abs(actual.b-expected.b)<=2,"linear trestle coverage "+std::to_string(count));
        }
        const auto covered=capture(2,BLACK,true);
        require(ColorIsEqual(covered,capture(0,BLACK,true)),"trestle through opaque cover");
        UnloadShader(board);
        std::cout<<"PASS trestle linear light, overlap, cover and reset at "<<GetRenderWidth()<<'\n';
    }

#ifndef __EMSCRIPTEN__
    static void lightResolve(PostProcess &lens,const Camera3D &cam) {
        using junction::require;
        // Make an edge with exactly one covered sample in every pixel.
        // Check the source request independently. Some drivers only expose
        // four samples for this format, even when the game requests two.
        const Color a{24,144,72,255},b{240,56,208,255};
        GLuint probe=0;
        GLint previous=0,expectedSamples=0;
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&previous);
        glGenRenderbuffers(1,&probe);
        glBindRenderbuffer(GL_RENDERBUFFER,probe);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER,2,GL_DEPTH_COMPONENT24,16,16);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_SAMPLES,&expectedSamples);
        glBindRenderbuffer(GL_RENDERBUFFER,previous);
        glDeleteRenderbuffers(1,&probe);
        require(expectedSamples>=2,"reference two-sample depth allocation");
        auto capture=[&](VisualStyle style,bool basin) {
            BeginDrawing();
            lens.begin(a,0,false,style,basin);
            int samples=0;
            glGetIntegerv(GL_SAMPLES,&samples);
            if(basin) {
                require(samples>=2 && samples==lens.colorSamples_,"sampled HDR target");
                require(samples==expectedSamples,"canyon lens must follow the source request");
                glEnable(GL_SAMPLE_MASK);
                glSampleMaski(0,1);
                DrawRectangle(0,0,GetRenderWidth(),GetRenderHeight(),b);
                rlDrawRenderBatchActive();
                glSampleMaski(0,~0u);
                glDisable(GL_SAMPLE_MASK);
            }
            BeginMode3D(cam);
            lens.sandstorm(0,0);
            EndMode3D();
            lens.end();
            EndDrawing();
            float rgb[4]{};
            glBindFramebuffer(GL_READ_FRAMEBUFFER,lens.scene_.id);
            glReadPixels(GetRenderWidth()/2,GetRenderHeight()/2,1,1,GL_RGBA,GL_FLOAT,rgb);
            glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
            const bool linear=style==VisualStyle::Original && basin;
            auto channel=[&](float v) {
                v/=255.f;
                return linear?std::pow((v+.055f)/1.055f,2.4f):v;
            };
            const float coverage=basin?1.f/samples:0.f;
            auto expected=[&](float x,float y) {return std::lerp(channel(x),channel(y),coverage);};
            require(std::abs(rgb[0]-expected(a.r,b.r))<.002f &&
                    std::abs(rgb[1]-expected(a.g,b.g))<.002f &&
                    std::abs(rgb[2]-expected(a.b,b.b))<.002f,"per-sample light and alternate style isolation");
        };
        capture(VisualStyle::Original,true);
        const int original=lens.colorSamples_;
        capture(VisualStyle::Cel,true);
        const int cel=lens.colorSamples_;
        capture(VisualStyle::Original,false);
        capture(VisualStyle::Original,true);
        require(original==lens.colorSamples_,"restore canyon samples");
        std::cout<<"PASS coverage Original "<<original<<" Cel "<<cel<<" Original "<<lens.colorSamples_<<'\n';
        std::cout<<"PASS linear resolve "<<lens.colorSamples_<<" samples, style and ordinary reset at "
                 <<GetRenderWidth()<<'\n';
    }
#endif

    static void worldCopies(Camera3D camera,const Path &out) {
        using junction::require;
        const auto patch=CanyonDust::patch(42);
        const auto eye=sub(camera.position,camera.target);
        auto sample=[&](double time, Vector3 target, float span) {
            camera.target=target;
            camera.position=add(target,eye);
            camera.fovy=span;
            Points p;
            CanyonDust::collect(patch,time,camera,1.6f,[](float,float){return 0.f;},p);
            for(auto v:p)
                require(v.y>0 && v.y<8 && v.w>=.7f && v.w<=1,"airborne height and opacity");
            return p;
        };
        auto tile=[](const Points &points) {
            Points result;
            for(auto p:points)if(p.x>=0 && p.x<36 && p.z>=0 && p.z<22)result.push_back(p);
            return result;
        };
        const auto start=tile(sample(0,{18,0,11},21.6f));
        require(start.size()==140,"one complete world patch");
        sample(0,{160,1,190},36);
        for(auto position:{Vector3{22,0,8},{22,5,8},{4,-5,2},{18,0,11}}) {
            auto points=tile(sample(0,position,42));
            require(points.size()==start.size() &&
                    !std::memcmp(points.data(),start.data(),points.size()*sizeof(Vector4)),
                    "camera motion translated the world patch");
        }
        std::ofstream trace;
        if(!out.empty())trace.open(out/"world-dust.f32",std::ios::binary);
        for(double time:{0.,.05,1.5,26.,36.,73.,600.,3600.}) {
            const auto next=tile(sample(time,{18,0,11},21.6f));
            require(next.size()==patch.size(),"wind lost a copy at a tile edge");
            for(size_t i=0;i<next.size();++i) {
                const auto &m=patch[i];
                const auto &p=next[i];
                require(std::abs(p.x-std::fmod(m.x+m.speed*time,36.))<.000003 && p.z==start[i].z &&
                        std::abs(p.y-m.height-.19*std::sin(m.phase+time*m.speed))<.000001 && p.w==start[i].w,
                        "independent wind, bob and opacity");
            }
            if(!out.empty())trace.write(reinterpret_cast<const char*>(next.data()),next.size()*sizeof(Vector4));
        }
        require(out.empty() || bool(trace),"write source comparison samples");
        std::cout<<"PASS 140 world copies through wind, tile changes, zoom, elevation and teleport\n";
    }

    static void movement(Game &game, Renderer &renderer) {
        using junction::require;
        auto &sim=*game.run;
        const auto &mesh=*sim.arena.canyon->basin();
        const auto patch=CanyonDust::patch(sim.arena.visualSeed);
        auto frame=[&](const char *name) {
            const double time=game.canyonDust.visible.value();
            BeginDrawing();
            renderer.draw(game);
            EndDrawing();
            const auto &points=renderer.postProcess_.dustPoints_;
            // Find the closest periodic copy of each individual mote by its
            // absolute wind phase, independent of the renderer's culling box.
            for(const auto &m:patch) {
                const double wind=m.x+time*m.speed;
                const float x=float(wind+36*std::round((game.camera.target.x-wind)/36));
                const float z=float(m.z+22*std::round((game.camera.target.z-m.z)/22));
                const float y=float(PostProcess::dustFloor(mesh,x,z)+m.height+.19*std::sin(m.phase+time*m.speed));
                require(std::any_of(points.begin(),points.end(),[&](Vector4 p) {
                    return std::abs(x-p.x)<.00001f && std::abs(y-p.y)<.00001f && z==p.z && p.w==float(m.opacity);
                }),std::string("mote moved with ")+name);
            }
            std::cout<<"PASS "<<name<<" 140 individual motes in "<<points.size()<<" copies\n";
        };
        auto advance=[&](Input input,int frames) {
            for(int i=0;i<frames;++i) {
                sim.step(input);
                input.dodge=false;
                game.canyonDust.advance(Tick,false);
                game.updateCamera(Tick);
            }
        };
        using C=CanyonCrossing;
        sim.jumpDebug(C::North);
        game.updateCamera(10);
        const auto start=sim.player.position;
        Input move;
        move.movement={1,0,0};
        move.aimDirection=move.movement;
        advance(move,12);
        require(distance(start,sim.player.position)>.05f,"walk witness");
        frame("walking");
        advance({},20);
        require(length(sim.player.velocity)<.01f,"stop witness");
        frame("stopping");
        move.dodge=true;
        advance(move,4);
        require(sim.player.dodge>0 && sim.player.dodgeMoving,"dodge witness");
        frame("dodging");
        advance({},48);
        sim.player.position={-C::Offset,.85f,-C::Foot-.2f};
        game.updateCamera(10);
        move.movement={0,0,1};
        move.dodge=false;
        for(int i=0;i<240 && sim.player.position.y<1.6f;++i)advance(move,1);
        require(sim.player.position.y>=1.6f,"stair climb witness");
        frame("climbing");
        const auto focus=game.camera.target;
        game.updateCamera(.05f);
        require(distance(focus,game.camera.target)>.001f,"camera smoothing witness");
        frame("camera smoothing");
        game.camera.fovy=42;
        frame("zooming out");
        game.camera.fovy=14;
        frame("zooming in");
        const auto here=sim.player.position;
        sim.player.position=add(here,{160,0,190});
        game.updateCamera(Tick);
        frame("teleport");
        sim.player.position=here;
        game.updateCamera(Tick);
        frame("return");
    }

    static void run(const Path &directory,const Path &out) {
        using junction::require;
        if(!out.empty())std::filesystem::create_directories(out);
        state(directory,out);
        Game game(directory/"wind-camera.save");
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText="42";
        game.enableExhibition(true,0,true,true);
        auto &sim=*game.run;
        const auto &crossing=*sim.arena.canyon->basin()->crossing;
        ParticleEffects effects;
        require(effects.load(),"load particles");
        effects.prepareMission(sim,game.camera,{});
        const auto glow=effects.canyonGlow();
        require(glow.id!=0,"soft canvas");
        PostProcess lens;
        auto cam=game.camera;
        cam.position=sub(cam.position,cam.target);
        cam.target={};
        cam.fovy=21.6f;
#ifndef __EMSCRIPTEN__
        lightResolve(lens,cam);
#endif
        contacts(lens,glow);
        trestle(lens);
        auto samples=[&](const Camera3D &view,double time) {
            Points points;
            CanyonDust::collect(CanyonDust::patch(42),time,view,float(GetRenderWidth())/GetRenderHeight(),
                                [](float,float){return 0.f;},points);
            return points;
        };
        mask(lens,cam,glow,{{0,0,0,1}},out,"behind",true);
        mask(lens,cam,glow,samples(cam,0),out,"cover");
        // A half-pixel origin, a wide display and a higher resolution.
        // Each resize recreates the actual world and depth targets.
        for(auto [width,height]:{std::pair{853,533},{1368,768},{1920,1080},{1280,800}}) {
            SetWindowSize(width,height);
            // The desktop can deliver a framebuffer resize after the first
            // frame. Keep pumping events and still require the exact size.
            const double deadline=GetTime()+2.;
            do {
                BeginDrawing();EndDrawing();
                if(GetRenderWidth()==width && GetRenderHeight()==height)break;
                WaitTime(.005);
            } while(GetTime()<deadline);
            require(GetRenderWidth()==width && GetRenderHeight()==height,"resize dust target");
            if(width!=1280)
                mask(lens,cam,glow,samples(cam,0),out,"width-"+std::to_string(width));
        }
#ifndef __EMSCRIPTEN__
        lightResolve(lens,cam);
#endif
        contacts(lens,glow);
        trestle(lens);
        mask(lens,cam,glow,samples(cam,0),out,"start");
        mask(lens,cam,glow,samples(cam,1.5),out,"breeze");
        mask(lens,cam,glow,samples(cam,73),out,"wrap");
        auto zoomed=cam;
        zoomed.fovy=42;
        zoomed.position=add(cam.position,{4,5,-3});
        zoomed.target={4,5,-3};
        mask(lens,zoomed,glow,samples(zoomed,73),out,"shift");
        worldCopies(cam,out);
        Renderer renderer;
        game.canyonDust.visible=73;
        sim.player.facing={0,0,1};
        sim.player.velocity={};
        for(bool bridge:{false,true}) {
            const float x=bridge?-.6f:0.f,z=bridge?-2.f:6.f;
            const auto floor=crossing.floor({x,.85f,z},0.f).value();
            sim.player.position={x,floor+.85f,z};
            game.updateCamera(10);
            const auto before=*game.canyonDust.visible;
            BeginDrawing();
            renderer.draw(game);
            if(!out.empty()) CanyonCliffCapture::frame(out/(bridge?"road-roughshod.png":"sun-roughshod.png"));
            else EndDrawing();
            require(before==game.canyonDust.visible,"rendering advanced positions");
        }
        movement(game,renderer);
        std::cout<<"PASS gameplay views and repeated draw without advancing\n";
    }
};
} // namespace dw
