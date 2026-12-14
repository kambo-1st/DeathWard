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
    static void run(const std::filesystem::path &out) {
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
        auto json3=[&](Vector3 v){manifest<<'['<<v.x<<','<<v.y<<','<<v.z<<']';};
        int index=0;
        for(float angle:{45.f,135.f}) {
            float yaw=angle*DEG2RAD, pitch=43*DEG2RAD;
            const Vector3 view=unit({std::cos(pitch)*std::cos(yaw),std::sin(pitch),
                                     std::cos(pitch)*std::sin(yaw)});
            const auto right=unit(Vector3CrossProduct({0,1,0},view));
            const auto up=Vector3CrossProduct(view,right);
            Camera3D cam{mul(view,46),{}, {0,1,0},20,CAMERA_ORTHOGRAPHIC};
            Mesh mesh{};
            mesh.vertexCount=count;
            mesh.triangleCount=count/3;
            mesh.vertices=static_cast<float*>(MemAlloc(count*3*sizeof(float)));
            mesh.colors=static_cast<unsigned char*>(MemAlloc(count*4));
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
                BeginDrawing();
                ClearBackground(MAGENTA);
                BeginMode3D(cam);
                Material paint=mat;
                paint.shader=shader;
                lights.draw(mesh,paint,MatrixIdentity());
                EndMode3D();
                CanyonCliffCapture::frame(out/(key+"-roughshod.png"));
                BeginDrawing();
                ClearBackground(BLACK);
                post.begin(BLACK,46.f,false,VisualStyle::Original,true);
                if(!post.ready())throw std::runtime_error("Missing native lens");
                BeginMode3D(cam);
                post.sandstorm(0,0);
                post.basinLight(lights.texture(),lights.shadowMatrix(),climate.sun);
                lights.draw(mesh,paint,MatrixIdentity());
                EndMode3D();
                post.end();
                CanyonCliffCapture::frame(out/(key+"-graded-roughshod.png"));
                if(index++)manifest<<",\n";
                manifest<<"{\"name\":\""<<key<<"\",\"geometry\":\""<<file<<"\",\"eye\":";
                json3(cam.position);
                manifest<<",\"radius\":"<<radius<<",\"sun\":";json3(climate.sun);
                manifest<<",\"sky\":";json3(climate.sky);
                manifest<<",\"fog\":";json3(climate.fog);
                manifest<<",\"intensity\":"<<climate.intensity<<",\"fill\":"<<climate.fill<<'}';
            }
            UnloadMesh(mesh);
        }
        UnloadMaterial(mat);
        manifest<<"\n]\n";
        manifest.close();
        if(!manifest||index!=14)throw std::runtime_error("Light comparison manifest");
        std::cout<<"PASS 14 light charts, 14000 facets\n";
    }
};
}
