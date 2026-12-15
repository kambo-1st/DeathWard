#pragma once
#include "canyon_cliff_checks.hpp"
#include "render/MissionLighting.hpp"
#include <array>
#include <cstring>
#include <raymath.h>

namespace dw {
// A controlled input to the real character shader. Vary surface angle, fog
// depth, palette and climate without conflating them with the two sets of art.
struct CanyonLightCheck {
    static void scenery(const std::filesystem::path &directory,const std::filesystem::path &out) {
        Game game(directory/"lighting.save");
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.seedText="42";
        game.enableExhibition(true,0,true,true);
        WesternScene scene;
        scene.prepare(game.run->arena);
        if(!scene.loaded() || !scene.terrainReady() || !scene.lighting().basinSun())
            throw std::runtime_error("Missing canyon materials");
        if(out.empty())soil(scene);
        else run(out,&scene);
    }
    // Compare the actual sand swatch, soil texture and wagon tracks using
    // both game light paths before haze, shadows or the lens can alter them.
    static void soil(WesternScene &scene) {
        const float pitch=43*DEG2RAD;
        const Vector3 view=unit({std::cos(pitch),std::sqrt(2.f)*std::sin(pitch),std::cos(pitch)});
        const auto shader=scene.terrainShader_;
        auto uniform=[&](const char *name,int value) {
            const int slot=GetShaderLocation(shader,name);
            if(slot<0)throw std::runtime_error(std::string("Missing terrain uniform ")+name);
            SetShaderValue(shader,slot,&value,SHADER_UNIFORM_INT);
        };
        // The crossing's flat sand underlay carries the native floor UVs.
        // The four-unit window remains entirely in front of the fog plane.
        const Vector3 center{0,-.05f,0};
        const Camera3D cam{add(center,mul(view,44.6f)),center,{0,1,0},4,CAMERA_ORTHOGRAPHIC};
        scene.setPlayerOcclusion(cam,{},false);
        scene.prepareLighting(cam);
        auto render=[&](bool canyon) {
            scene.lighting_.bind(shader);
            scene.ground_.bind(shader);
            uniform("shadowEnabled",0);
            uniform("basinSun",int(canyon));
            BeginDrawing();
            ClearBackground(MAGENTA);
            BeginMode3D(cam);
            scene.lighting_.draw(scene.terrainBase_,scene.terrainMaterial_,MatrixIdentity());
            EndMode3D();
            rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();
            EndDrawing();
            if(!image.data || image.width!=1280 || image.height!=800)
                throw std::runtime_error("Missing soil image");
            auto *pixels=LoadImageColors(image);
            UnloadImage(image);
            return pixels;
        };
        bool ok=true;
        for(int style=0;style<int(VisualStyle::Count);++style) {
            scene.setVisualStyle(VisualStyle(style));
            for(bool detail:{false,true}) {
                scene.setGroundDetail(detail);
                auto *base=render(false),*lit=render(true);
                constexpr int count=1280*800;
                int low=255,high=0,peak=0,total=0;
                for(int i=0;i<count;++i) {
                    low=std::min(low,int(base[i].g));
                    high=std::max(high,int(base[i].g));
                    const auto a=base[i],b=lit[i];
                    for(int delta:{a.r-b.r,a.g-b.g,a.b-b.b}) {
                        total+=std::abs(delta);
                        peak=std::max(peak,std::abs(delta));
                    }
                }
                UnloadImageColors(base);
                UnloadImageColors(lit);
                std::cout<<"SOIL style "<<style<<" detail "<<detail<<" green "<<low<<".."<<high
                         <<" peak "<<peak<<" mean "<<double(total)/(3*count)<<'\n';
                ok=ok && low>0 && high-low>=5 && peak<=1;
            }
        }
        if(!ok)throw std::runtime_error("Canyon soil differs from the original Roughshod ground");
        std::cout<<"PASS native daylight soil and tracks with both ground detail settings\n";
    }
    static void run(const std::filesystem::path &out,WesternScene *scene=nullptr) {
        if(out.empty() || GetScreenWidth()!=1280 || GetScreenHeight()!=800)
            throw std::runtime_error("Light comparison needs a folder and 1280 x 800");
        std::filesystem::create_directories(out);
        std::ofstream manifest(out/"targets.json");
        manifest<<std::setprecision(10)<<"[\n";
        // The first eight colours are the shared paint colours in frontier.js.
        constexpr unsigned palette[]={
            0x211c28,0x414256,0xf2ab3e,0xffdb81,0xf6d8a1,0x7d3925,0x422129,0xda2716,
            0x000000,0x0a0a0a,0x0b0b0b,0x191919,0x303030,0x505050,0x777777,0xa0a0a0,
            0xd0d0d0,0xffffff,0x951d41,0x194336,0x482458,0x347194,0x63292b,0x89812a,0x132850};
        constexpr Vector2 slopes[]={{0,0},{.5f,.5f},{-.5f,.5f},{0,-1},{1.6f,0},
                                   {-1.6f,0},{-3,3},{3,-3}};
        constexpr float depth[]={32,48,55,62,68};
        constexpr int count=std::size(palette)*std::size(slopes)*std::size(depth)*6;
        static_assert(count==6000);
        MissionLighting lights;
        lights.setBasinSun(true);
        PostProcess post;
        Material mat=LoadMaterialDefault();
        // Western instances sample an atlas. Feed them the very same sRGB
        // swatches the other two mesh paths receive as vertex colours.
        Texture2D atlas{};
        if(scene) {
            std::array<Color,std::size(palette)> pixels{};
            for(size_t i=0;i<pixels.size();++i)pixels[i]=GetColor((palette[i]<<8)|255);
            atlas=LoadTextureFromImage({pixels.data(),int(pixels.size()),1,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
        }
        auto json3=[&](Vector3 v){manifest<<'['<<v.x<<','<<v.y<<','<<v.z<<']';};
        int index=0;
        for(float angle:{45.f,135.f}) {
            float yaw=angle*DEG2RAD, pitch=43*DEG2RAD;
            const Vector3 view=unit({std::cos(pitch)*std::cos(yaw),std::sin(pitch),
                                     std::cos(pitch)*std::sin(yaw)});
            const auto right=unit(Vector3CrossProduct({0,1,0},view));
            const auto up=Vector3CrossProduct(view,right);
            // Raise the chart above the bank and track colour masks. Preserve
            // all five eye depths and the two camera orientations.
            const Vector3 center{0,scene?32.f:0.f,0};
            Camera3D cam{add(mul(view,46),center),center,{0,1,0},20,CAMERA_ORTHOGRAPHIC};
            Mesh mesh{};
            mesh.vertexCount=count;
            mesh.triangleCount=count/3;
            mesh.vertices=static_cast<float*>(MemAlloc(count*3*sizeof(float)));
            mesh.colors=static_cast<unsigned char*>(MemAlloc(count*4));
            if(scene) {
                mesh.normals=static_cast<float*>(MemAlloc(count*3*sizeof(float)));
                mesh.texcoords=static_cast<float*>(MemAlloc(count*2*sizeof(float)));
            }
            const auto file="facets-"+std::to_string(int(angle))+".bin";
            std::ofstream data(out/file,std::ios::binary);
            int i=0;
            for(int y=0;y<25;++y)for(int x=0;x<40;++x) {
                const auto slope=slopes[x%8];
                const auto col=GetColor((palette[y]<<8)|255);
                const auto origin=add(sub(cam.position,mul(view,depth[x/8])),
                                      add(mul(right,(32*x+16-640)/40.f),mul(up,(400-32*y-16)/40.f)));
                // Orthographic shear keeps the projected cell square. The
                // two independent renderers derive the normal from triangles.
                for(Vector2 a:{Vector2{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}}) {
                    const auto p=add(origin,mul(add(add(mul(right,a.x),mul(up,a.y)),
                                                    mul(view,slope.x*a.x+slope.y*a.y)),.4f));
                    const float xyz[]={p.x,p.y,p.z};
                    std::memcpy(&mesh.vertices[3*i],xyz,sizeof(xyz));
                    std::memcpy(&mesh.colors[4*i],&col,4);
                    if(scene) {
                        const auto normal=unit(sub(sub(view,mul(right,slope.x)),mul(up,slope.y)));
                        std::memcpy(&mesh.normals[3*i],&normal,3*sizeof(float));
                        mesh.texcoords[2*i]=(y+.5f)/float(std::size(palette));
                        mesh.texcoords[2*i+1]=.5f;
                    }
                    data.write(reinterpret_cast<const char*>(xyz),sizeof(xyz));
                    data.write(reinterpret_cast<const char*>(&col),4);
                    ++i;
                }
            }
            data.close();
            if(i!=count||!data)throw std::runtime_error("Light comparison geometry");
            UploadMesh(&mesh,false);
            for(float radius:{0.f,24.f,49.f,92.f,116.f,136.f,170.f}) {
                const Vector3 player={radius,0,0};
                const auto climate=CanyonLight::at(player);
                lights.setBasinFocus(player);
                lights.prepare(cam,[](Shader,Shader){});
                auto shader=lights.actorShader();
                if(!shader.id)throw std::runtime_error("Missing actor shader");
                auto set=[&](const char *name,const auto &v,int type=SHADER_UNIFORM_VEC3) {
                    const int loc=GetShaderLocation(shader,name);
                    if(loc<0)throw std::runtime_error(std::string("Missing uniform ")+name);
                    SetShaderValue(shader,loc,&v,type);
                };
                set("canyonCharacter",1,SHADER_UNIFORM_INT);
                set("cliffEye",cam.position);set("cliffView",view);
                set("cliffSun",climate.sun);set("cliffSky",climate.sky);set("cliffFog",climate.fog);
                set("cliffIntensity",Vector2{climate.intensity,climate.fill},SHADER_UNIFORM_VEC2);
                // No occluders, fires or colour overrides. Capture once before
                // the lens and once through the same world pass as the game.
                set("shadowEnabled",0,SHADER_UNIFORM_INT);
                const auto key=std::to_string(int(angle))+"-"+std::to_string(int(radius));
                const auto capture=[&](Shader program,std::string prefix,bool instance=false){
                    Material paint=mat;
                    paint.shader=program;
                    const auto previous=paint.maps[MATERIAL_MAP_ALBEDO].texture;
                    if(instance)paint.maps[MATERIAL_MAP_ALBEDO].texture=atlas;
                    // The scene owns the real climate uniforms. Only suppress
                    // casters for this isolated material comparison.
                    const int disabled=0;
                    SetShaderValue(program,GetShaderLocation(program,"shadowEnabled"),&disabled,SHADER_UNIFORM_INT);
                    for(bool graded:{false,true}) {
                        BeginDrawing();
                        ClearBackground(graded?BLACK:MAGENTA);
                        if(graded) {
                            post.begin(BLACK,46.f,false,VisualStyle::Original,true);
                            if(!post.ready())throw std::runtime_error("Missing native lens");
                        }
                        BeginMode3D(cam);
                        if(graded) {
                            // sandstorm captures the inverse world camera even
                            // at zero strength. The lens uses it for haze.
                            post.sandstorm(0,0);
                            post.basinLight(lights.texture(),lights.shadowMatrix(),climate.sun);
                        }
                        const auto identity=MatrixIdentity();
                        if(instance)lights.drawInstanced(mesh,paint,&identity,1);
                        else lights.draw(mesh,paint,identity);
                        EndMode3D();
                        if(graded)post.end();
                        CanyonCliffCapture::frame(out/(prefix+key+(graded?"-graded":"")+"-roughshod.png"));
                    }
                    paint.maps[MATERIAL_MAP_ALBEDO].texture=previous;
                };
                if(scene) {
                    scene->setPlayerOcclusion(cam,player,false);
                    scene->prepareLighting(cam);
                    capture(scene->terrainShader_,"ground-");
                    capture(scene->lighting().actorShader(),"props-");
                    capture(scene->shader_,"instances-",true);
                } else capture(shader,"");
                if(index++)manifest<<",\n";
                manifest<<"{\"name\":\""<<key<<"\",\"geometry\":\""<<file<<"\",\"eye\":";
                json3(cam.position);
                if(scene)manifest<<",\"centerY\":"<<center.y;
                manifest<<",\"radius\":"<<radius<<",\"sun\":";json3(climate.sun);
                manifest<<",\"sky\":";json3(climate.sky);
                manifest<<",\"fog\":";json3(climate.fog);
                manifest<<",\"intensity\":"<<climate.intensity<<",\"fill\":"<<climate.fill<<'}';
            }
            UnloadMesh(mesh);
        }
        if(atlas.id)UnloadTexture(atlas);
        UnloadMaterial(mat);
        manifest<<"\n]\n";
        manifest.close();
        if(!manifest||index!=14)throw std::runtime_error("Light comparison manifest");
        std::cout<<"PASS 14 light charts, 14000 facets"<<(scene?" each for ground, props and instances":"")<<"\n";
    }
};
}
