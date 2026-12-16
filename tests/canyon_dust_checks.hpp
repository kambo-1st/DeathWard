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
    using Cloud=CanyonDust::Cloud;
    static bool same(const Cloud &a,const Cloud &b) {return std::memcmp(a.data(),b.data(),sizeof(a))==0;}

    static void state(const Path &directory,const Path &out) {
        using junction::require;
        const auto save=directory/"wind.save", crossing=directory/"wind.crossing";
        auto game=std::make_unique<Game>(save);
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->seedText="42";
        game->enableCanyonExpedition(true,0);
        auto &s=*game->run;
        auto cloud=CanyonDust::initial(s.arena.visualSeed);
        const auto before=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
        game->perform(Action::Pause);
        game->update(.125f);
        CanyonDust::step(cloud,.05);
        require(game->paused && game->canyonDust.visible && same(*game->canyonDust.visible,cloud) &&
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
        require(game->canyonMap.open && same(*game->canyonDust.visible,cloud),"atlas pauses on opening frame");
        game->canyonMap={};
        game->update(.02f);
        CanyonDust::step(cloud,.02f);
        require(game->canyonDust.checkpoint && same(*game->canyonDust.checkpoint,cloud),"live frame after atlas");
        saveCrossing(crossing,s,game->balancePreset,game->canyonDust.checkpoint);
        CanyonDust again;
        auto reloaded=loadCrossing(crossing,s,game->balancePreset,&again);
        require(again.visible && same(*again.visible,cloud) && again.checkpoint && same(*again.checkpoint,cloud),
                "crossing restored presentation");
        game->perform(Action::Quit);
        const auto snapshot=game->campaign.data().liveExpedition;
        require(!snapshot.empty(),"save before fresh Game");
        auto invalid=cloud;
        invalid[0].y=std::numeric_limits<float>::infinity();
        auto bad=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub,invalid);
        bool rejected=false;
        try {decodeExpedition(bad,*game->campaign.data().pending);}
        catch(const std::runtime_error &e) {rejected=std::string(e.what())=="Invalid canyon dust sample";}
        require(rejected,"infinite particle height accepted");
        if(!out.empty())std::filesystem::copy_file(save,out/"wind.save",std::filesystem::copy_options::overwrite_existing);
        game.reset();
        game=std::make_unique<Game>(save);
        require(game->paused && game->canyonDust.visible && same(*game->canyonDust.visible,cloud),"restored cloud");
        game->update(.025f);
        require(!same(*game->canyonDust.visible,cloud) && same(*game->canyonDust.checkpoint,cloud),"moving pause");
        game->perform(Action::Quit);
        require(game->campaign.data().liveExpedition==snapshot,"closing pause rewrote snapshot");
        std::cout<<"PASS pause, atlas, crossing, saved expedition, finite checks, unchanged gameplay and RNG\n";
    }

    // Read the resolved dust contribution before tone mapping. All points
    // share one colour, with alpha carrying their additive brightness.
    static void mask(PostProcess &lens,const Camera3D &cam,Texture2D glow,const Cloud &cloud,
                     Vector3 origin,const Path &out,const std::string &name,bool block=false) {
        using junction::require;
        BeginDrawing();
        lens.begin(BLACK,0,false,VisualStyle::Original,true);
        BeginMode3D(cam);
        lens.sandstorm(0,0);
        if(block || name=="cover") DrawCube(cam.target,6,6,6,RED);
        int samples=0;
        glGetIntegerv(GL_SAMPLES,&samples);
        lens.drawDust(cloud,origin,glow);
        EndMode3D();
        lens.end();
        EndDrawing();
        require(lens.dustCount()==140,"draw all 140 points");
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
        require(block?touched==0:(touched>150&&touched<=140*4*4),"point coverage or occlusion "+name);
        if(name=="start")
            require(touched>1190 && touched<1240,"reference dust coverage at 1280 by 800");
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

    static void run(const Path &directory,const Path &out) {
        using junction::require;
        if(!out.empty())std::filesystem::create_directories(out);
        state(directory,out);
        const auto start=CanyonDust::initial(42);
        auto test=start;
        test[0]={18,1,1};
        CanyonDust::step(test,0);
        require(test[0].x==18,"strictly greater boundary");
        CanyonDust::step(test,.1);
        require(test[0].x==-18 && test[0].y==float(1+.05*std::sin(double(float(18+.05*1.1)))*.21),
                "vertical step before horizontal reset");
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
        Cloud hidden{};
        mask(lens,cam,glow,hidden,{},out,"behind",true);
        mask(lens,cam,glow,start,{},out,"cover");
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
                mask(lens,cam,glow,start,{},out,"width-"+std::to_string(width));
        }
#ifndef __EMSCRIPTEN__
        lightResolve(lens,cam);
#endif
        contacts(lens,glow);
        trestle(lens);
        constexpr float steps[]={1.f/60,1.f/30,1.f/144,1.f/24,0,.2f,1.f/90,.007f,.019f};
        std::ofstream trace;
        if(!out.empty())trace.open(out/"motion.f32",std::ios::binary);
        int wraps=0;
        const Vector3 offset{3,0,-4};
        for(int run=0;run<4;++run) {
            auto cloud=start;
            for(int i=0;i<=4096;++i) {
                const float dt=i==0?0:steps[run==3?size_t(i-1)%std::size(steps):size_t(run)];
                const auto old=cloud;
                CanyonDust::step(cloud,dt);
                if(!out.empty()) {
                    trace.write(reinterpret_cast<const char*>(&dt),sizeof(dt));
                    trace.write(reinterpret_cast<const char*>(cloud.data()),sizeof(cloud));
                }
                for(size_t j=0;j<cloud.size();++j) {
                    const auto &p=cloud[j];
                    if(p.x<old[j].x) {require(p.x==-18,"wrap discards overshoot");++wraps;}
                    require(std::abs(p.x)<=18 && p.z==start[j].z,"extents and stable depth");
                }
                if(run!=3)continue;
                if(i==0)mask(lens,cam,glow,cloud,{},out,"start");
                if(i==64)mask(lens,cam,glow,cloud,{},out,"breeze");
                if(i==2000)mask(lens,cam,glow,cloud,{},out,"wrap");
                if(i==4096) {
                    auto zoomed=cam;
                    zoomed.fovy=30;
                    mask(lens,zoomed,glow,cloud,offset,out,"shift");
                    game.canyonDust.visible=cloud;
                }
            }
        }
        require(wraps>1000&&(!trace.is_open()||bool(trace)),"coverage across wraps");
        std::cout<<"PASS 16388 samples of all 140 positions, "<<wraps<<" wraps\n";
        Renderer renderer;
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
            require(same(before,*game.canyonDust.visible),"rendering advanced positions");
        }
        std::cout<<"PASS gameplay views and repeated draw without advancing\n";
    }
};
} // namespace dw
