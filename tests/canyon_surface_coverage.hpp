#pragma once
// Diagnostic for the native survey. The regular actors, water and HUD are
// intentionally absent so they cannot conceal gaps in the ground.
#include "combat/Simulation.hpp"
#include "world/CanyonAppearance.hpp"
#include "rlgl.h"
#include "raymath.h"
#include <cstring>
#include <iostream>
#include <vector>
#include <stdexcept>

namespace canyonSurface {
using namespace dw;
inline int measure(const Simulation &run,int seed,CanyonRiverKind kind) {
    const auto &arena=run.arena;
    const auto survey=buildCanyonAppearance(arena);
    const auto &bridge=survey.ford.value();
    if(arena.canyon->riverKind!=kind)throw std::runtime_error("unexpected river layout");
    // The camera is orthographic. Allow for the deck approach, the tilt
    // and high shelves when culling distant triangles.
    std::vector<Vector3> corners;
    for(const auto &face:survey.triangles) {
        if(planarDistance(face.vertices[0],bridge.centre)>53)continue;
        for(auto p:face.vertices) corners.push_back(p);
    }
    static_assert(sizeof(Vector3)==3*sizeof(float));
    Mesh mesh{};
    mesh.vertexCount=int(corners.size());
    mesh.triangleCount=mesh.vertexCount/3;
    mesh.vertices=static_cast<float*>(MemAlloc(sizeof(Vector3)*corners.size()));
    std::memcpy(mesh.vertices,corners.data(),corners.size()*sizeof(Vector3));
    UploadMesh(&mesh,false);
    auto material=LoadMaterialDefault();
    auto target=LoadRenderTexture(1280,800);
    const float radius=44.6f,pitch=43*DEG2RAD;
    if(!IsRenderTextureValid(target))throw std::runtime_error("survey framebuffer");
    int total=0,frames=0;
    for(int view=0;view<4;++view) {
        const float yaw=(45+90*view)*DEG2RAD;
        const Vector3 offset{radius*std::cos(pitch)*std::cos(yaw),radius*std::sin(pitch),
                             radius*std::cos(pitch)*std::sin(yaw)};
        for(int i=0;i<32;++i) {
            Vector3 p=bridge.at(0,(2.f*i/31-1)*(bridge.halfSpan+.4f));
            p.y=.85f;
            Camera3D camera{add(p,offset),p,{0,1,0},21.6f,CAMERA_ORTHOGRAPHIC};
            BeginTextureMode(target);
            ClearBackground(BLACK);
            BeginMode3D(camera);
            rlDisableBackfaceCulling();
            DrawMesh(mesh,material,MatrixIdentity());
            rlEnableBackfaceCulling();
            EndMode3D();
            EndTextureMode();
            auto image=LoadImageFromTexture(target.texture);
            if(!image.data || image.width!=1280 || image.height!=800)throw std::runtime_error("readback");
            auto pixels=LoadImageColors(image);
            int leaks=0,first=-1;
            for(int j=0;j<image.width*image.height;++j) if(pixels[j].r<128) {
                if(first<0)first=j;
                ++leaks;
            }
            if(leaks) {
                ++frames;
                std::cout<<seed<<' '<<view<<' '<<i<<' '<<leaks<<' '<<first%1280<<' '<<799-first/1280<<'\n';
            }
            total+=leaks;
            UnloadImageColors(pixels);
            UnloadImage(image);
        }
    }
    std::cout<<"seed "<<seed<<" centre "<<bridge.centre.x<<' '<<bridge.centre.z<<" faces "
             <<mesh.triangleCount<<" frames 128 affected "<<frames<<" background pixels "<<total<<std::endl;
    UnloadRenderTexture(target);
    UnloadMaterial(material);
    UnloadMesh(mesh);
    return total;
}
}
