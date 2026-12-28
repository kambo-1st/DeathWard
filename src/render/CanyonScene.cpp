#include "raylib.h"
#include "render/BackgroundCliffs.hpp"
#include "render/CanyonHomestead.hpp"
#include "render/CanyonPassages.hpp"
#include "render/CanyonCreekBend.hpp"
#include "render/CanyonDryBasin.hpp"
#include "render/CanyonCollapse.hpp"
#include "render/CanyonSandstoneBasin.hpp"
#include "render/CanyonSettlement.hpp"
#include "render/CanyonRuins.hpp"
#include "render/CanyonWindPlateau.hpp"
#include "render/CanyonOasis.hpp"
#include "render/ActorVisibility.hpp"
#include "render/CanyonLight.hpp"
#include "render/CanyonSlope.hpp"
#include "render/CanyonFordMesh.hpp"
#include "world/PitGeometry.hpp"
#include "world/CanyonCliff.hpp"
#include "raymath.h"
#include "render/ShaderPlatform.hpp"
#include "render/WesternScene.hpp"
#include "render/PlateauTimber.hpp"
#include "rlgl.h"
#include <cstdlib>
#include <map>
#include <set>
#include <stdexcept>

namespace dw {
namespace {
constexpr float sandHeight=-.05f;
constexpr const char *TerrainVertex = R"GLSL(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp, matModel;
out vec3 world;
out vec3 normal;
out vec2 uv;
out vec3 tint;
out float shore;
void main() {
    world = (matModel*vec4(vertexPosition,1.)).xyz;
    normal = mat3(matModel)*vertexNormal;
    uv = vertexTexCoord;
    tint = vertexColor.rgb;
    // Keep vertex alpha above the shared shadow caster's cutout threshold.
    shore = (vertexColor.a*255.-128.)/127.;
    gl_Position = mvp*vec4(vertexPosition,1.);
}
)GLSL";
constexpr const char *VistaLight = R"GLSL(
uniform mat4 vistaVP, vistaVP2;
uniform sampler2D vistaDepth, vistaDepth2;
uniform int vistaShadowEnabled;
// The wash has no moving casters. Its fixed sun projection covers both
// banks, including the ground beyond the player shadow camera's far edge.
float vistaSample(sampler2D depthMap, mat4 vp, vec3 position, vec3 n) {
    vec3 q=(vp*vec4(position+n*.061,1.)).xyz*.5+.5;
    q.z-=.00057;
    vec2 stepUV=1./vec2(textureSize(depthMap,0));
    float lit=0.;
    for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
        lit+=canyonCompare(depthMap,q.xy+vec2(i,j)*stepUV,q.z);
    return lit/9.;
}
vec2 vistaLocal(vec3 position, int index) {
    vec4 frame=vistaFrame[index];
    vec2 d=position.xz-frame.xy;
    return vec2(dot(d,vec2(-frame.w,frame.z)),dot(d,frame.zw));
}
float vistaVisibility(vec3 position, vec3 n) {
    if(vistaCount>2) {
        // The middle of a shared valley can be outside either original
        // rectangle. Use the nearer bake and blend across the watershed.
        vec2 d0=vistaLocal(position,0)-vec2(0.,vistaLimits[0].z*.45);
        vec2 d1=vistaLocal(position,1)-vec2(0.,vistaLimits[1].z*.45);
        float w=smoothstep(-3.,3.,length(d0)-length(d1));
        float a=(vistaShadowEnabled & 1)!=0 ? vistaSample(vistaDepth,vistaVP,position,n) : 1.;
        float b=(vistaShadowEnabled & 2)!=0 ? vistaSample(vistaDepth2,vistaVP2,position,n) : 1.;
        return mix(a,b,w);
    }
    if(vistaCount>1) {
        vec2 p=vistaLocal(position,1);
        if(abs(p.x)<vistaLimits[1].x && p.y>0. && p.y<vistaLimits[1].z)
            return (vistaShadowEnabled & 2)!=0 ? vistaSample(vistaDepth2,vistaVP2,position,n) : 1.;
    }
    return (vistaShadowEnabled & 1)!=0 ? vistaSample(vistaDepth,vistaVP,position,n) : 1.;
}
)GLSL";
constexpr const char *TerrainFragment = R"GLSL(#version 330
in vec3 world;
in vec3 normal;
in vec2 uv;
in vec3 tint;
in float shore;
uniform sampler2D texture0;
uniform int terrainUnderlay;
uniform vec3 reliefCut;
uniform vec4 vistaFrame[3];
uniform int vistaCount;
uniform vec3 vistaLimits[3];
uniform vec2 canyonFloorUV;
uniform int terracedCliffs;
uniform int linearTrestle;
uniform int archPass;
uniform vec3 archPlayer;
uniform vec3 archEyeDir;
out vec4 finalColor;
void main() {
    vec3 n = normalize(normal);
    if (terracedCliffs == 2 && uv.x < 0.) {
        // main.js mesh() uses the same flat StandardMaterial as the stone.
        // Trestle timber and hardware use the Synty swatches at unit gain.
        // The narrow rim stitches have no stable winding after projection.
        // Use the same upward lighting as the adjacent plateau.
        bool slope = uv.x < -3.5 && uv.x > -4.5;
        vec3 face = (gl_FrontFacing || (uv.x < -2.5 && uv.x > -3.5)) ? n : -n;
        float gain = uv.x < -1.5 ? uv.y : 1.;
        bool vista = uv.x < -4.5 && basinSun==1;
        float depth = vista ? smoothstep(0.,1.4,-world.y) : 0.;
        float visibility = depth<1. ? canyonVisibility(world,n) : 1.;
        if (depth>0.) visibility=mix(visibility,vistaVisibility(world,face),depth);
        vec3 base=cliffLinear(tint)*gain;
#ifdef WIND_PLATEAU
        // The extra quarter marks only the raised mesa and its rim stitches.
        if(abs(fract(-uv.x)-.25)<.04)base=weatherPlateau(base,world,n.y>.999);
#endif
        // Only the flat bed uses the room's floor swatch and natural ground
        // detail. Do not project tracks or creek masks onto distant ground.
        bool channel = uv.x < -6.5 && uv.x > -7.5;
        bool spray = uv.x < -7.5;
        if (channel) {
            // The distant floor has no collision depth field. Give the
            // narrow shallows the ford's depth ramp at the bank.
            base=cliffLinear(canyonWaterPalette(.84*(1.-abs(uv.y))));
            // A damp strip of the same coarse sand along either bank.
            float wet=smoothstep(.96,1.05,abs(uv.y));
            if(wet>0.) {
                vec3 soil=texture(texture0,canyonFloorUV).rgb*canyonSandTint;
                vec3 earth=canyonSoil(worldSurfaceColor(groundNatural(soil,world)),1.);
                base=mix(base,earth*mix(.59,1.,smoothstep(1.02,1.23,abs(uv.y))),wet);
            }
        } else if (!spray && uv.x < -5.5) {
            vec3 soil=texture(texture0,canyonFloorUV).rgb*canyonSandTint;
            base=canyonSoil(worldSurfaceColor(groundNatural(soil,world)),1.);
        }
        vec3 incident=canyonLighting(face,world,base,visibility,vec3(0.));
        float haze=basinSun==2 ? 0. : canyonHaze(world);
        // Keep a little atmosphere down in the valley. The regular fog
        // would otherwise saturate at the first shelf below the rim.
        if(vista) {
            float mist=vistaMist(world);
            // Strong orange fog washes out the deep teal and mint. Keep a
            // clear view of the water and blend back into the bank's haze.
            if(channel) mist*=smoothstep(.97,1.22,abs(uv.y));
            if(spray) mist=0.;
            haze=mix(haze,mist,depth);
        }
        vec3 lit=canyonDisplay(mix(incident,cliffFog,haze));
#ifdef CANYON_FOOTPATHS
        if (slope) lit *= trailTint(world);
#endif
        // Blend the sandstone toe into the same textured soil as the
        // clearing. Keep paving and the lantern plinths on the rock shader.
        if (slope && world.y < 1.6) {
            float blend = smoothstep(.04,1.28,world.y*(1.+.31*(groundNoise(world.xz*1.7)-.5)));
            vec3 soil = texture(texture0,canyonFloorUV).rgb*canyonSandTint;
            vec3 base = worldSurfaceColor(groundSurface(soil,world));
            vec3 up = vec3(0,1,0);
            vec3 earth = canyonLitAlbedo(up,world,canyonSoil(base,1.),missionVisibility(world,up))
                       + base*missionFireLight(world,n);
            lit = mix(earth,lit,blend);
        }
        finalColor = playerOcclusionSurface(world,vec4(lit,1.));
        if(archPass!=0){
            // Write solid stone with normal terrain depth. Only blend the
            // small patch in front of the cowboy in the later actor pass.
            vec3 delta = world-archPlayer;
            float depth = dot(delta,archEyeDir);
            float radius = length(delta-depth*archEyeDir);
            float reveal = (1.-smoothstep(.95,2.95,radius))*smoothstep(.02,.85,depth);
            if((archPass==1) == (reveal>.001))discard;
            finalColor.a=1.-.94*reveal;
        }
        if(linearTrestle!=0)finalColor.rgb=cliffLinear(lit)*finalColor.a;
        return;
    }
    // Clip only the sand behind the rim. Splitting the original sand
    // triangles here would change interpolated shore colours in other rooms.
    if (terrainUnderlay < 0) {
        for(int i=0;i<vistaCount;++i) {
            vec2 p=vistaLocal(world,i);
            if(abs(p.x)<vistaLimits[i].x && p.y>vistaLimits[i].y && p.y<vistaLimits[i].z)discard;
        }
    }
    vec3 sun = missionSun;
    float shade = terrainUnderlay <= 0 ? missionVisibility(world,n) : 1.;
    // Retain the original two sand triangles away from the dry hollow.
    // The local patch has a flat border overlapping the cut on every side.
#ifdef ROUGHSHOD_UPPER_SAND
    bool upperSand=uv.x>3.9;
    vec2 soilUV=upperSand ? canyonFloorUV : uv;
#else
    vec2 soilUV=uv;
#endif
    if(terrainUnderlay==-2) {
        vec2 delta=abs(world.xz-reliefCut.xy);
        float edge=max(delta.x,delta.y)-reliefCut.z;
        if(uv.x>1.5) {
            if(edge>.001)discard;
            soilUV.x-=2.;
        } else if(edge<0.)discard;
    }
    vec3 surface = texture(texture0,soilUV).rgb;
    // Local sandstone art direction only; lighting and legacy materials stay intact.
    if (terracedCliffs == 1 && world.y > .15) {
        float cap = smoothstep(.65,.96,n.y);
        surface = mix(surface,mix(vec3(.73,.46,.32),vec3(.74,.45,.31),cap),.96);
    }
#ifdef ROUGHSHOD_UPPER_SAND
    if(terracedCliffs != 0 && (world.y < .15 || upperSand)) surface *= canyonSandTint;
#else
    if(terracedCliffs != 0 && world.y < .15) surface *= canyonSandTint;
#endif
    surface *= tint;
    float floorBlend = (1.-smoothstep(.03,.45,world.y))*smoothstep(.6,.95,n.y);
#ifdef ROUGHSHOD_UPPER_SAND
    if (upperSand) floorBlend=1.;
    if (floorBlend > 0.) surface=mix(surface,groundSurface(surface,upperSand?vec3(world.x,0.,world.z):world),floorBlend);
#else
    if (floorBlend > 0.) surface = mix(surface,groundSurface(surface,world),floorBlend);
#endif
    float gravel = groundNoise(world.xz*8.3);
    float bank = shore * (1.-smoothstep(.4,2.5,world.y));
    vec3 sediment = surface*vec3(.88,.91,.89);
    sediment *= .96 + .08*gravel;
    surface = mix(surface,sediment,bank);
    if(basinSun==1 && terracedCliffs==2) {
        vec3 base=worldSurfaceColor(surface);
        vec3 albedo=canyonSoil(base,floorBlend);
        vec3 lit=canyonLitAlbedo(n,world,albedo,shade)+base*missionFireLight(world,n);
#ifdef ROUGHSHOD_UPPER_SAND
        if(upperSand) {
            float stone=clamp(uv.x-4.,0.,1.);
            float mottling=(groundNoise(world.xz*.61)-.5)*.24+(groundNoise(world.xz*1.72)-.5)*.07;
            stone=clamp(stone+mottling*4.*stone*(1.-stone),0.,1.);
            vec2 marks=texture(groundSoil,(world.xz-groundRectangle.xy)/groundRectangle.zw).gb;
            if(roadEnabled!=0)stone*=1.-.91*max(marks.r,marks.g);
            vec3 sandstone=cliffLinear(vec3(252.,149.,68.)/255.)*uv.y;
            vec3 soil=albedo*(1.+smoothstep(.15,4.,world.y)*vec3(.18,.09,.015));
            lit=canyonLitAlbedo(n,world,mix(soil,sandstone,stone),shade)+base*missionFireLight(world,n);
        }
        if(upperSand && n.y<.82) {
            float h=world.y+.11*sin(.75*world.x+world.z*.5)+.07*sin(1.7*world.z);
            vec3 clay=(h<.48?vec3(207.,96.,53.):h<1.3?vec3(168.,64.,38.):h<1.84?vec3(229.,121.,64.):
                       h<2.31?vec3(255.,170.,88.):h<3.52?vec3(187.,78.,44.):h<3.95?vec3(227.,115.,60.):
                       vec3(255.,174.,92.))/255.;
            vec3 rockLight=canyonLighting(n,world,cliffLinear(clay),canyonVisibility(world,n),vec3(0.));
            lit=mix(lit,canyonDisplay(mix(rockLight,cliffFog,canyonHaze(world))),1.-smoothstep(.48,.82,n.y));
        }
#endif
        finalColor=playerOcclusionSurface(world,vec4(lit,1.));
        return;
    }
    vec3 color = worldSurfaceColor(surface)*(westernDaylight(n,sun,shade)+missionFireLight(world,n));
    if(terracedCliffs == 1 && world.y > .15 && n.y < .72)
        color += worldSurfaceColor(surface)*vec3(.14,.095,.045)*(1.-max(dot(n,sun),0.)*shade);
    color=campOnWestern(color,worldSurfaceColor(surface),world,n);
    finalColor=playerOcclusionSurface(world,vec4(color,1.));
}
)GLSL";
// Carry the same clumps of scrub across the connecting wash. Test each
// root against the carved surface and both wet banks before placing it.
void dressValley(const CanyonVista &site,const CanyonAppearance &view,
                 const std::vector<CanyonHomestead::Row> &rows,
                 CanyonHomestead &yard,CanyonCrossing::Section &bank,
                 const std::vector<PitTriangle> &rock) {
    using Yard=CanyonHomestead;
    const auto &valley=*site.valley;
    CliffRandom rng{uint32_t(view.seed)^0x56414c45u};
    auto draw=[&]{return float(rng());};
    for(float d=8;d<valley.length-7;d+=3.4f+draw()*1.7f) {
        const float side=draw()>.42f?1.f:-1.f;
        auto p=valley.position(d,side>0 ? 6+draw()*4 : -2-draw()*2);
        if(!rows.empty()) {
            const auto &r=*std::min_element(rows.begin(),rows.end(),[&](const auto &a,const auto &b) {
                return planarDistance(a.p,p)<planarDistance(b.p,p);
            });
            p=add(r.p,mul(valley.outside,side*(length(r.half)+1.4f+draw()*2)));
        }
        for(int i=0;i<13;++i) {
            const auto pt=add(p,{3.4f*draw()-1.7f,0,3.4f*draw()-1.7f});
            if(std::any_of(rows.begin(),rows.end(),[&](const auto &r) {
                return planarDistance(pt,r.p)<length(r.half)*1.23f+.45f;
            }))continue;
            const auto local=site.local(pt);
            auto hit=site.contact(view,local.x,local.z);
            if(!hit.hit || hit.normal.y<.83f || std::abs(hit.point.y-site.bed())>.04f)continue;
            if(i<6) {
                const auto kind=i==0 && side>0 ? (valley.river ? Yard::Sapling : Yard::Cactus)
                                              : i==1 ? Yard::Bush : i==2 ? Yard::Shrub : Yard::Grass;
                const float size=.57f+.38f*draw();
                yard.pieces.push_back({kind,{local.x,site.bed()-.055f*size,local.z},draw()*2*Pi,size});
            } else {
                const float yaw=draw()*2*Pi, size=i==6?.72f+.5f*draw():.14f+.3f*draw();
                const auto tint=cliffPalette(draw()<.5 ? 0xb9502e : 0xe78646);
                auto at=[&](Vector3 q) {return add(hit.point,rotateY(mul(q,size),yaw));};
                for(const auto &[a,b,c]:rock)bank.add(at(a),at(b),at(c),tint);
            }
        }
    }
}

Mesh allocateTerrainMesh(size_t count) {
    Mesh mesh{};
    mesh.triangleCount = int(count);
    mesh.vertexCount = mesh.triangleCount * 3;
    mesh.vertices = static_cast<float *>(MemAlloc(unsigned(mesh.vertexCount * 3 * sizeof(float))));
    mesh.normals = static_cast<float *>(MemAlloc(unsigned(mesh.vertexCount * 3 * sizeof(float))));
    mesh.texcoords = static_cast<float *>(MemAlloc(unsigned(mesh.vertexCount * 2 * sizeof(float))));
    mesh.colors = static_cast<unsigned char *>(MemAlloc(unsigned(mesh.vertexCount * 4)));
    return mesh;
}
void setTerrainVertex(Mesh &mesh,int vertex,Vector3 p,Vector3 normal,Vector2 coord) {
    mesh.vertices[3 * vertex] = p.x;
    mesh.vertices[3 * vertex + 1] = p.y;
    mesh.vertices[3 * vertex + 2] = p.z;
    mesh.normals[3 * vertex] = normal.x;
    mesh.normals[3 * vertex + 1] = normal.y;
    mesh.normals[3 * vertex + 2] = normal.z;
    mesh.texcoords[2 * vertex] = coord.x;
    mesh.texcoords[2 * vertex + 1] = coord.y;
}

} // namespace
void WesternScene::clearTerrain() {
    vistas_.clear();
    vistaLife_={};
    if(windRotor_.vertexCount)UnloadMesh(windRotor_);
    windRotor_={};
    for(auto shadow:vistaShadows_)if(shadow.id)UnloadRenderTexture(shadow);
    vistaShadows_={};
    vistaShadowAttempted_=false;
    crossingLanterns_.clear();
    water_.unload();
    if(riverDetails_.vertexCount)UnloadMesh(riverDetails_);
    riverDetails_={};
    riverMotion_={};
    riverTime_=-1;
    for(auto &creek:creeks_)if(creek.details.vertexCount)UnloadMesh(creek.details);
    creeks_={};
    for (auto &chunk : terrain_)
        UnloadMesh(chunk.mesh);
    terrain_.clear();
    terrainField_.reset();
    canyonAppearance_.reset();
    terrainSections_.clear();
    if (terrainBase_.vaoId)
        UnloadMesh(terrainBase_);
    terrainBase_ = {};
    if (terrainShader_.id)
        UnloadShader(terrainShader_);
    // The atlas belongs to model_; this material only owns its map array.
    if (terrainMaterial_.maps)
        MemFree(terrainMaterial_.maps);
    terrainShader_ = {};
    terrainMaterial_ = {};
}
// The same small Frontier shrub carries all three canyon.js leaf palettes.
// Keep it separate from the existing Western catalogue and frozen GDS pack.
void WesternScene::loadScrub() {
    if(scrub_.meshCount) return;
    std::ifstream in(assetDirectory()/"scrub.mesh");
    std::string label;
    int count=0;
    if(!(in>>label>>count) || label!="SM_Env_Shrub_01" || count!=64)
        throw std::runtime_error("Missing or invalid Frontier scrub");
    std::vector<Vector3> corners;
    for(int i=0;i<count;++i) {
        int r,g,b;
        in>>r>>g>>b;
        for(int j=0;j<3;++j) {
            Vector3 p;
            if(!(in>>p.x>>p.y>>p.z) || !std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
                throw std::runtime_error("Truncated Frontier scrub");
            corners.push_back(p);
        }
    }
    Mesh mesh{};
    mesh.triangleCount=count;
    mesh.vertexCount=count*3;
    mesh.vertices=static_cast<float*>(MemAlloc(sizeof(float)*corners.size()*3));
    mesh.normals=static_cast<float*>(MemAlloc(sizeof(float)*corners.size()*3));
    mesh.texcoords=static_cast<float*>(MemAlloc(sizeof(float)*corners.size()*2));
    for(size_t i=0;i<corners.size();i+=3) {
        const auto n=Vector3Normalize(Vector3CrossProduct(sub(corners[i+1],corners[i]),sub(corners[i+2],corners[i])));
        for(size_t j=i;j<i+3;++j) {
            const auto v=corners[j];
            mesh.vertices[j*3]=v.x;
            mesh.vertices[j*3+1]=v.y;
            mesh.vertices[j*3+2]=v.z;
            mesh.normals[j*3]=n.x;
            mesh.normals[j*3+1]=n.y;
            mesh.normals[j*3+2]=n.z;
            mesh.texcoords[j*2]=0;
            mesh.texcoords[j*2+1]=(v.y+.07f)/.61f;
        }
    }
    UploadMesh(&mesh,false);
    scrub_=LoadModelFromMesh(mesh);
    scrub_.materials[0].shader=shader_;
    const auto box=GetMeshBoundingBox(mesh);
    for(auto asset:{WesternAsset::Scrub,WesternAsset::ScrubGold,WesternAsset::ScrubRust})
        assets_[size_t(asset)]={0,1,{box.min,box.max}};
}

void WesternScene::generateCanyon(const Arena &arena, GroundPlan &plan) {
    if (!arena.canyon)
        return;
    terrainField_ = arena.canyon;
    const auto overridePath = std::getenv("DEATHWARD_CANYON_CONFIG");
    const auto config = overridePath ? std::filesystem::path(overridePath)
                                     : assetDirectory().parent_path() / "visual/canyon.cfg";
    if (overridePath && !std::filesystem::is_regular_file(config))
        throw std::runtime_error("Missing canyon visual override: " + config.string());
    auto visual = CanyonVisualParameters::load(config);
    visual.extendCliffs = extendCliffs_;
    const auto* heights=highRoutes::get(arena);
    auto timber=[&](Vector3 p,float r,float top){return heights&&heights->nearTimber(p,r,top);};
    canyonAppearance_ = buildCanyonAppearance(arena, visual);
    CanyonPassages passages(arena, *canyonAppearance_, passageScenery_, creekStyles_);
    passages.shape(*canyonAppearance_);

    plan.beforeBend = passages.detail.deposits.size();
    CanyonCreekBend::extend(arena, *canyonAppearance_, passages, creekStyles_);
    plan.trails = std::move(passages.detail);
    const auto &parameters = canyonAppearance_->parameters;
    const bool junction = arena.isCanyonJunction();
    const auto &field = canyonAppearance_->surface;
    auto openings=arena.secretPits;
    if(junction&&arena.rails)
        openings.insert(openings.end(),arena.rails->pits.begin(),arena.rails->pits.end());
    water_.prepare(field,arena.rails?&arena.rails->bounds:nullptr,junction?&*canyonAppearance_:nullptr);
    auto fragment = withPlayerOcclusion(
        MissionLighting::withShadows(GroundSurface::withDetail(TerrainFragment,junction,plan.trails.layers).c_str()).c_str());
    if(heights)fragment.insert(fragment.find('\n')+1,"#define ROUGHSHOD_UPPER_SAND 1\n");
    fragment.insert(fragment.find("void main()"),CanyonMaterial);
    fragment.insert(fragment.find("void main()"),VistaLight);
    if (creekStyles_.windExposedPlateau && arena.isCanyonFloor() && canyonAppearance_->crossing &&
        !canyonAppearance_->crossing->rises.empty())
        fragment.insert(fragment.find("void main()"),windPlateau::material);
    terrainShader_ = loadWorldShader(TerrainVertex, fragment.c_str());
    terrainMaterial_ = LoadMaterialDefault();
    terrainMaterial_.shader = terrainShader_;
    const int terraced = junction ? 2 : parameters.enabled ? 1 : 0;
    SetShaderValue(terrainShader_, GetShaderLocation(terrainShader_, "terracedCliffs"), &terraced,
                   SHADER_UNIFORM_INT);
    Vector2 sandUv{}, wallUv{}, capUv{};
    if (loaded()) {
        const int floorMesh = assets_[size_t(WesternAsset::Floor)].firstMesh;
        const auto &mesh = model_.meshes[floorMesh];
        sandUv = {mesh.texcoords[0], mesh.texcoords[1]};
        terrainMaterial_.maps[MATERIAL_MAP_ALBEDO].texture =
            model_.materials[model_.meshMaterial[floorMesh]].maps[MATERIAL_MAP_ALBEDO].texture;
        const auto &rock = model_.meshes[assets_[size_t(WesternAsset::CliffWall)].firstMesh];
        // Use the original cliff's two atlas swatches: brown faces and sandy caps.
        // Sampling the most vertical/upward normals avoids bevels between materials.
        float wallScore = 2, capScore = -2;
        for (int i = 0; i < rock.vertexCount; ++i) {
            const float up = rock.normals[i * 3 + 1];
            if (std::abs(up) < wallScore) {
                wallScore = std::abs(up);
                wallUv = {rock.texcoords[i * 2], rock.texcoords[i * 2 + 1]};
            }
            if (up > capScore) {
                capScore = up;
                capUv = {rock.texcoords[i * 2], rock.texcoords[i * 2 + 1]};
            }
        }
    }
    SetShaderValue(terrainShader_,GetShaderLocation(terrainShader_,"canyonFloorUV"),&sandUv,SHADER_UNIFORM_VEC2);
    terrainShader_.locs[SHADER_LOC_MAP_METALNESS] = GetShaderLocation(terrainShader_, "shadowMap");
    terrainShader_.locs[SHADER_LOC_MAP_OCCLUSION] = GetShaderLocation(terrainShader_, "groundSoil");
    terrainShader_.locs[SHADER_LOC_MAP_EMISSION] = GetShaderLocation(terrainShader_, "groundTrails");
    terrainShader_.locs[SHADER_LOC_MAP_HEIGHT] = GetShaderLocation(terrainShader_, "groundSlides");
    using Triangle = std::array<Vector3, 3>;
    const auto *relief=canyonAppearance_->crossing && canyonAppearance_->crossing->relief ?
        &*canyonAppearance_->crossing->relief : nullptr;
    auto reliefFacet=[&](const CanyonSurfaceTriangle &face) {
        return relief && !face.rock && !face.shelf && std::any_of(face.vertices.begin(),face.vertices.end(),
            [&](Vector3 p){return p.y!=0 && relief->contains(p);});
    };
    std::vector<Box> outcrops;
    for (const auto &room : arena.rooms)
        outcrops.insert(outcrops.end(), room.obstacles.begin(), room.obstacles.end());
    std::map<int, std::vector<Triangle>> sections;
    std::map<int, std::vector<Color>> sandstone;
    std::map<int, std::vector<float>> gains;
    terrainSections_.reserve(size_t((field.width - 1) * (field.depth - 1) * 2));
    auto sectionFor = [&](Vector3 center) {
        for (size_t i = 0; i < outcrops.size(); ++i) {
            const auto &box = outcrops[i];
            if (center.x >= box.min.x - field.step && center.x <= box.max.x + field.step &&
                center.z >= box.min.z - field.step && center.z <= box.max.z + field.step)
                return int(i);
        }
        size_t closest = 0;
        float best = 1e9f;
        for (size_t i = 0; i < arena.rooms.size(); ++i) {
            const auto delta = sub(center, arena.rooms[i].center);
            const float range = delta.x * delta.x + delta.z * delta.z;
            if (range < best) {
                closest = i;
                best = range;
            }
        }
        const auto delta = sub(center, arena.rooms[closest].center);
        const int side = std::clamp(int((std::atan2(delta.z, delta.x) + Pi) / (Pi / 4)), 0, 7);
        return int(outcrops.size()) + int(closest) * 8 + side;
    };
    if(creekStyles_.openVistas)
        vistas_=CanyonVista::plan(arena,*canyonAppearance_,creekStyles_.vistas);
    const CanyonValley *valley=hasVista() && vistas_.front().valley ? &*vistas_.front().valley : nullptr;
    auto vistaAt=[&](Vector3 p)->const CanyonVista* {
        for(const auto &site:vistas_)if(site.covers(p))return &site;
        if(valley && valley->covers(p))return &vistas_.front();
        return nullptr;
    };
    if(hasVista()) {
        terrainShader_.locs[SHADER_LOC_MAP_ROUGHNESS]=GetShaderLocation(terrainShader_,"vistaDepth");
        terrainShader_.locs[SHADER_LOC_MAP_NORMAL]=GetShaderLocation(terrainShader_,"vistaDepth2");
    }
    const BackgroundCliffs background(arena, *canyonAppearance_, backgroundCliffLift_);
    std::optional<CanyonAppearance> painted;
    if(heights)painted.emplace(heights->paint(arena,*canyonAppearance_));
    auto& reliefMesh=painted ? *painted : *canyonAppearance_;
    auto addTriangle = [&](const Triangle &triangle, bool rock, int x, int z) {
        const int key = rock ? sectionFor(mul(add(add(triangle[0], triangle[1]), triangle[2]), 1.f / 3))
                             : -1 - (z / 24) * ((field.width + 22) / 24) - x / 24;
        auto &uploaded = sections[key].emplace_back(triangle);
        if (rock)
            for (auto &p : uploaded) background.apply(p);
        return key;
    };
    if (parameters.enabled) {
        // main.js puts the top of a unit-thick ground box at -.55 + .5.
        // Only the visual sand uses that height. Keep the closed y=0 mesh
        // for movement, aiming, prop placement and the occlusion queries.
        auto &basin=reliefMesh;
        std::vector<int> shelfSection(basin.shelves.size(),-1);
        for(auto &shelf:basin.shelves) {
            const auto &[a,b,c]=shelf.vertices;
            if(basin.nearWater(a) || basin.nearWater(b) || basin.nearWater(c) ||
               std::any_of(openings.begin(),openings.end(),[&](const Box &pit) {
                   return std::max({a.x,b.x,c.x})>=pit.min.x && std::min({a.x,b.x,c.x})<=pit.max.x &&
                          std::max({a.z,b.z,c.z})>=pit.min.z && std::min({a.z,b.z,c.z})<=pit.max.z;
               }))shelf.carved=true;
        }
        // Pin both sides of the shared edges around carved banks and pit
        // walls. Their neighbouring flat triangles meet the sand plane.
        std::set<std::pair<float,float>> pinned;
        if(junction && (!field.river.empty() || !openings.empty())) {
            for(const auto &face:basin.triangles) {
                if(reliefFacet(face))continue;
                if(face.shelf && !basin.shelves[face.shelf-1].carved)continue;
                if(face.rock || std::any_of(face.vertices.begin(),face.vertices.end(),
                                            [](Vector3 v){return v.y!=0;}))
                    for(auto p:face.vertices)if(p.y==0)pinned.emplace(p.x,p.z);
            }
        }
        for (int z = 0; z + 1 < field.depth; ++z)
            for (int x = 0; x + 1 < field.width; ++x) {
                size_t cell = size_t(z * (field.width - 1) + x);
                for (size_t i = basin.cellOffsets[cell];
                     i < basin.cellOffsets[cell + 1]; ++i) {
                    const auto &face = basin.triangles[i];
                    if(face.shelf && !basin.shelves[face.shelf-1].carved) {
                        // Upload the source triangle once. All clipped rock
                        // children must fade together, sand never owns a hit.
                        const auto &shelf=basin.shelves[face.shelf-1];
                        auto &key=shelfSection[face.shelf-1];
                        if(key<0) {
                            key=addTriangle(shelf.vertices,true,x,z);
                            sandstone[key].push_back(shelf.tint);
                            gains[key].push_back(shelf.gain);
                        }
                        if(face.rock) {
                            terrainSections_.push_back(key);
                            continue;
                        }
                    }
                    if(reliefFacet(face)) {
                        terrainSections_.push_back(-1); // Draw once, in the continuous sand receiver below.
                        continue;
                    }
                    auto points=face.vertices;
                    if(junction && !face.rock) {
                        for(auto &p:points)
                            if(p.y==0 && !basin.nearWater(p) && !pinned.contains({p.x,p.z}))p.y=sandHeight;
                        if(std::all_of(points.begin(),points.end(),[&](Vector3 p){return p.y==sandHeight;})) {
                            terrainSections_.push_back(-1);
                            continue;
                        }
                    }
                    terrainSections_.push_back(addTriangle(points, face.rock, x, z));
                    if (junction && face.rock) {
                        sandstone[terrainSections_.back()].push_back(face.tint);
                        gains[terrainSections_.back()].push_back(face.gain);
                    }
                }
            }
    } else {
        for (int z = 0; z + 1 < field.depth; ++z)
            for (int x = 0; x + 1 < field.width; ++x) {
                auto a = field.vertex(x, z), b = field.vertex(x + 1, z), c = field.vertex(x, z + 1),
                     d = field.vertex(x + 1, z + 1);
                for (const auto &t : std::array<Triangle, 2>{Triangle{a, d, b}, Triangle{a, c, d}})
                    for(const auto &piece:cutPits(t,openings))
                        terrainSections_.push_back(addTriangle(piece, std::max({t[0].y, t[1].y, t[2].y}) > .001f, x, z));
            }
    }
    if(!parameters.enabled)for(const auto &pit:openings)for(const auto &t:pitInterior(pit))
        terrainSections_.push_back(addTriangle(t,false,0,0));
    std::vector<unsigned char> shores(size_t(field.width * field.depth), 0);
    if (!field.river.empty())
        for (int z = 0; z < field.depth; ++z)
            for (int x = 0; x < field.width; ++x) {
                if(junction && !canyonAppearance_->nearWater(field.vertex(x,z)))continue;
                const auto sample = field.riverSample(field.vertex(x, z));
                const float weight = std::clamp(1.f - (sample.distance - sample.width) / 4.f, 0.f, 1.f);
                shores[size_t(z * field.width + x)] = static_cast<unsigned char>(weight * 255);
            }
    auto makeMesh = [&](const std::vector<Triangle> &input,bool cutUnderlay=false,
                        const std::vector<Color> *palette=nullptr, const std::vector<float> *gain=nullptr,
                        size_t stitches=0,bool dynamic=false,size_t sandFaces=0,size_t streamFaces=0,
                        const CanyonVista *channel=nullptr,bool exposed=false) {
        std::vector<Triangle> clipped;
        size_t planeFaces=0;
        if(cutUnderlay)for(size_t i=0;i<input.size();++i) {
            auto pieces=cutPits(input[i],openings);
            clipped.insert(clipped.end(),pieces.begin(),pieces.end());
            if(i<2)planeFaces=clipped.size();
        }
        const auto &triangles=cutUnderlay?clipped:input;
        auto mesh = allocateTerrainMesh(triangles.size());
        int vertex = 0;
        for (const auto &triangle : triangles) {
            const auto a = triangle[0], b = triangle[1], c = triangle[2];
            const bool stitch=size_t(vertex/3)>=triangles.size()-stitches;
            const auto normal = stitch ? Vector3{0,1,0} : Vector3Normalize(Vector3CrossProduct(sub(b, a), sub(c, a)));
            const bool rock = std::max({a.y, b.y, c.y}) >
                (painted && !cutUnderlay && !palette ? 0.f : .15f);
            const bool cap = normal.y > .72f;
            const float material = size_t(vertex/3)<sandFaces ? -4.f : stitch ? -3.f : -2.f;
            const auto center=mul(add(add(a,b),c),1.f/3);
            const auto *gorge=gain && std::min({a.y,b.y,c.y})<-.22f ? vistaAt(center) : nullptr;
            const bool wash=gorge && a.y==gorge->bed() && b.y==a.y && c.y==a.y;
            const auto uv = gain ? Vector2{wash ? -6.f : gorge ? -5.f : material,gain->at(size_t(vertex/3))} :
                            palette ? Vector2{-1,0} : rock ? (cap ? capUv : wallUv) : sandUv;
            const bool pitFace=std::min({a.y,b.y,c.y}) < -1.f&&std::any_of(openings.begin(),openings.end(),[&](const auto &pit){return center.x>=pit.min.x-.001f&&center.x<=pit.max.x+.001f&&center.z>=pit.min.z-.001f&&center.z<=pit.max.z+.001f;});
            const Color tint = palette ? palette->at(size_t(vertex/3)) : pitFace ? Color{95,73,62,255} : WHITE;
            const float variation = (palette || (painted && !cutUnderlay && rock)) ? 1.f : !parameters.enabled ?
                (rock&&!cap?.96f+.04f*std::sin(dot(add(add(a,b),c),{1.17f,.73f,2.31f})):1.f):
                rock&&cap?.94f+.06f*std::sin(dot(normal,{9.1f,0,12.7f})):
                rock?.96f+.04f*std::sin(dot(normal,{1.17f,.73f,2.31f})):1.f;
            for (auto p : triangle) {
                auto coord=uv;
                if(painted && !cutUnderlay && !palette && rock)
                    coord={4.f+heights->weathered(*canyonAppearance_,p),
                           .975f+.052f*std::sin(dot(center,{4.2f,.19f,9.3f}))};
                if(exposed)coord.x-=.25f;
                if(!channel && size_t(vertex/3)<streamFaces) {
                    // Two triangles per strip, in left/right bank order.
                    constexpr float edges[]={-1.23f,-1.23f,1.23f,-1.23f,1.23f,1.23f};
                    coord={-7.f,edges[vertex%6]};
                } else if(channel && size_t(vertex/3)<streamFaces) {
                    const auto q=channel->local(p);
                    coord={-7.f,(q.z-channel->stream(q.x))/channel->streamWidth(q.x)};
                } else if(streamFaces || (dynamic && gain)) {
                    // Spring, glints and spray use the fixed valley sun.
                    coord={-8.f,1.f};
                }
                auto shading=normal;
                if(painted && coord.x>3.9f && normal.y>.805f) {
                    const auto h=[&](float x,float z){return painted->height(p.x+x,p.z+z);};
                    auto grade=unit(Vector3{h(-.74f,0)-h(.74f,0),1.48f,h(0,-.74f)-h(0,.74f)});
                    shading=p.y<=0 ? Vector3{0,1,0}:grade;
                }
                setTerrainVertex(mesh,vertex,p,shading,coord);
                mesh.colors[4 * vertex] = static_cast<unsigned char>(tint.r * variation);
                mesh.colors[4 * vertex + 1] = static_cast<unsigned char>(tint.g * variation);
                mesh.colors[4 * vertex + 2] = static_cast<unsigned char>(tint.b * variation);
                if(cutUnderlay && relief && size_t(vertex/3)>=planeFaces) {
                    // Sand UVs are in [0,1]. Tag the patch separately from
                    // the large receiver without changing the shadow alpha.
                    mesh.texcoords[2*vertex]+=2.f;
                    // Copper sediment gathers in the low channel. The high
                    // bank keeps the lighter dry sand and its real facet light.
                    float sediment=std::clamp((sandHeight-p.y)/.079f,0.f,1.f);
                    mesh.colors[4*vertex]=static_cast<unsigned char>(255-32*sediment);
                    mesh.colors[4*vertex+1]=static_cast<unsigned char>(255-58*sediment);
                    mesh.colors[4*vertex+2]=static_cast<unsigned char>(255-62*sediment);
                }
                const int ix = std::clamp(int(std::lround((p.x - field.x) / field.step)), 0, field.width - 1);
                const int iz = std::clamp(int(std::lround((p.z - field.z) / field.step)), 0, field.depth - 1);
                mesh.colors[4 * vertex + 3] = 128 + shores[size_t(iz * field.width + ix)] / 2;
                ++vertex;
            }
        }
        UploadMesh(&mesh, dynamic);
        return mesh;
    };
    std::map<int, int> sectionIndices;
    for (auto &[key, triangles] : sections) {
        TerrainChunk chunk;
        if (hasVista() && key>=0 && std::any_of(triangles.begin(),triangles.end(),[&](const auto &t) {
                return std::any_of(t.begin(),t.end(),[&](auto v){return vistaAt(v);});
            })) {
            CanyonCrossing::Section carved;
            chunk.pickVertices.reserve(9*triangles.size());
            chunk.pickBounds={{1e8f,1e8f,1e8f},{-1e8f,-1e8f,-1e8f}};
            for (size_t i=0;i<triangles.size();++i) {
                bool lowered=false;
                const CanyonVista *below=nullptr;
                for (auto &v:triangles[i]) {
                    chunk.pickVertices.insert(chunk.pickVertices.end(),{v.x,v.y,v.z});
                    chunk.pickBounds.min=Vector3Min(chunk.pickBounds.min,v);
                    chunk.pickBounds.max=Vector3Max(chunk.pickBounds.max,v);
                    const float old=v.y;
                    if(const auto *site=vistaAt(v)) {
                        v.y=site->height(v);
                        lowered |= old>v.y;
                        if(old>v.y && v.y<0)below=site;
                    }
                }
                auto [a,b,c]=triangles[i];
                const float gain=gains[key][i];
                if (below) {
                    CanyonVista::strata(triangles[i],[&](const Triangle &face,Color tint){
                        carved.add(face[0],face[1],face[2],tint,gain);
                    },below->bed());
                } else {
                    auto tint=sandstone[key][i];
                    if (lowered) {
                        const auto normal=unit(Vector3CrossProduct(sub(b,a),sub(c,a)));
                        tint=cliffPalette(canyonRock::shelves[normal.y>.72f ? 4 : 0].colour);
                    }
                    carved.add(a,b,c,tint,gain);
                }
            }
            triangles=std::move(carved.triangles);
            sandstone[key]=std::move(carved.colors);
            gains[key]=std::move(carved.gains);
        }
        chunk.mesh = makeMesh(triangles,false,junction && key>=0 ? &sandstone.at(key) : nullptr,
                              junction && key>=0 ? &gains.at(key) : nullptr);
        chunk.sandstone = junction && key>=0;
        const auto bounds = GetMeshBoundingBox(chunk.mesh);
        chunk.bounds = {bounds.min, bounds.max};
        chunk.rock = key >= 0;
        if (chunk.rock)
            for (const auto &triangle : triangles) {
                // Intersect the actual terrain with its walkable-height contour. This follows
                // irregular basin edges and outcrops without drawing mesh or section seams.
                std::array<Vector3, 2> edge{};
                int crossings = 0;
                for (int i = 0; i < 3; ++i) {
                    const auto a = triangle[size_t(i)], b = triangle[size_t((i + 1) % 3)];
                    constexpr float level = CanyonTerrain::WalkableHeight;
                    if ((a.y > level) != (b.y > level))
                        edge[size_t(crossings++)] =
                            add(add(a, mul(sub(b, a), (level - a.y) / (b.y - a.y))), {0, .025f, 0});
                }
                if (crossings == 2 && distance(edge[0], edge[1]) > .001f)
                    chunk.floorOutline.push_back(edge);
            }
        sectionIndices[key] = int(terrain_.size());
        terrain_.push_back(std::move(chunk));
    }
    for (auto &key : terrainSections_)
        key = key < 0 ? -1 : sectionIndices.at(key);
    // Sand remains visible through faded mesas; the original floor and physics stay intact.
    // main.js uses a 410 x 410 box. Extend the top only if a configured
    // floor needs more room than the original survey.
    const auto left=junction?std::min(-205.f,field.x):field.x;
    const auto back=junction?std::min(-205.f,field.z):field.z;
    const auto right=field.x+(field.width-1)*field.step,front=field.z+(field.depth-1)*field.step;
    const Vector3 a{left,sandHeight,back}, b{junction?std::max(205.f,right):right,sandHeight,back},
        c{left,sandHeight,junction?std::max(205.f,front):front}, d{b.x,sandHeight,c.z};
    if (hasVista()) {
        Vector3 limits[3]{};
        int count=int(vistas_.size());
        Vector4 frames[3]{};
        for(int i=0;i<count;++i) {
            const auto &v=vistas_[i];
            const auto cut=v.opening();
            limits[i]={cut.max.x,cut.min.z,cut.max.z};
            frames[i]={v.lip.x,v.lip.z,v.outward.x,v.outward.z};
        }
        if(valley) {
            const auto p=valley->position(0,(valley->farWidth-valley->nearWidth)*.5f);
            frames[count]={p.x,p.z,valley->axis.x,valley->axis.z};
            limits[count++]={(valley->farWidth+valley->nearWidth)*.5f,-CanyonValley::End,
                             valley->length+CanyonValley::End};
        }
        SetShaderValue(terrainShader_,GetShaderLocation(terrainShader_,"vistaCount"),&count,SHADER_UNIFORM_INT);
        SetShaderValueV(terrainShader_,GetShaderLocation(terrainShader_,"vistaFrame[0]"),frames,SHADER_UNIFORM_VEC4,count);
        SetShaderValueV(terrainShader_,GetShaderLocation(terrainShader_,"vistaLimits[0]"),limits,SHADER_UNIFORM_VEC3,count);
    }
    if(relief) {
        // A flat plane drawn over the dip would hide it. Cut the receiver
        // inside the flat outer row, keeping the same shared sand offset.
        const int n=relief->cells;
        const float half=n*relief->step*.5f;
        const Vector3 cut{relief->origin.x+half,relief->origin.z+half,half-.5f*relief->step};
        SetShaderValue(terrainShader_,GetShaderLocation(terrainShader_,"reliefCut"),&cut,SHADER_UNIFORM_VEC3);
        auto at=[&](int i,int j) {
            auto p=relief->at(i,j);
            p.y+=sandHeight;
            return p;
        };
        std::vector<Triangle> base{{a,d,b},{a,c,d}};
        for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
            base.push_back({at(i,j),at(i,j+1),at(i+1,j)});
            base.push_back({at(i+1,j),at(i,j+1),at(i+1,j+1)});
        }
        terrainBase_=makeMesh(base,true);
    } else if (field.river.empty() || junction) {
        terrainBase_ = makeMesh({Triangle{a, d, b}, Triangle{a, c, d}},true);
    } else {
        // The old flat underlay would cap the riverbed. Keep it flat beneath
        // mesas, but let it follow the channel below the visible terrain.
        std::vector<Triangle> base;
        for (int z = 0; z + 1 < field.depth; ++z) {
            int start = 0;
            auto flat = [&](int end) {
                if (end <= start)
                    return;
                const Vector3 v{field.x + start * field.step, -.2f, field.z + z * field.step},
                    w{field.x + end * field.step, -.2f, v.z}, u{v.x, -.2f, v.z + field.step},
                    t{w.x, -.2f, u.z};
                base.push_back({v, t, w});
                base.push_back({v, u, t});
            };
            for (int x = 0; x + 1 < field.width; ++x) {
                auto v = field.vertex(x, z), w = field.vertex(x + 1, z), u = field.vertex(x, z + 1),
                     t = field.vertex(x + 1, z + 1);
                if (std::min({v.y, w.y, u.y, t.y}) >= -.15f)
                    continue;
                flat(x);
                for (auto p : {&v, &w, &u, &t})
                    p->y = std::min(-.2f, p->y - .05f);
                base.push_back({v, t, w});
                base.push_back({v, u, t});
                start = x + 1;
            }
            flat(field.width - 1);
        }
        terrainBase_ = makeMesh(base,true);
    }
    if (!loaded())
        return;
    std::optional<Box> spillwayBounds;
    if (arena.isCanyonCrossing()) {
        using Approach=TerrainChunk::Approach;
        crossingArt::Guards stairs,chute;
        auto parts=crossingArt::load(assetDirectory()/"crossing.mesh",*canyonAppearance_->crossing,
                                     arena.visualSeed,&stairs,&chute);
        auto append=[&](const crossingArt::Section &part,bool mesa,bool deck=false,
                        Approach approach=Approach::None,size_t stitches=0,size_t sandFaces=0,bool exposed=false) {
            TerrainChunk chunk;
            chunk.sandstone=mesa;
            chunk.mesh=makeMesh(part.triangles,false,&part.colors,chunk.sandstone ? &part.gains : nullptr,stitches,false,sandFaces,0,nullptr,exposed);
            const auto bounds=GetMeshBoundingBox(chunk.mesh);
            chunk.bounds={bounds.min,bounds.max};
            chunk.rock=chunk.elevated=true;
            chunk.deck=deck;
            chunk.approach=approach;
            terrain_.push_back(chunk);
        };
        auto incline=[&](const crossingArt::Section &surface,const crossingArt::Guards &sides) {
            append(surface,false,false,Approach::Surface);
            for(const auto &side:sides)append(side,false,false,Approach::Guard);
        };
        const auto &crossing=*canyonAppearance_->crossing;
        std::vector<Triangle> rock;
        if(hasVista() || canyonAppearance_->ford || !crossing.rises.empty() || !plan.trails.patches.empty() || !passages.trailStones.empty()) {
            const auto &asset=assets_[size_t(WesternAsset::RockA)];
            rock=crossingArt::fordRock(model_,asset.firstMesh,asset.meshCount,asset.bounds);
        }
        if(canyonAppearance_->ford) {
            const auto &cliff=canyonAppearance_->spillwayCliff;
            if(!cliff.triangles.empty()) {
                append(cliff,true);
                spillwayBounds=terrain_.back().bounds;
            }
            append(crossingArt::fordMesh(parts,rock,*canyonAppearance_,arena.visualSeed,[&](Vector3 p,float size){
                crossingLanterns_.push_back({p,size});
            },&riverMotion_),false);
            crossingArt::Section moving;
            riverMotion_.pose(*canyonAppearance_,0,[&](Vector3 a,Vector3 b,Vector3 c,Color tint){
                moving.add(a,b,c,tint);
            });
            riverDetails_=makeMesh(moving.triangles,false,&moving.colors,nullptr,0,true);
            riverTime_=0;
        }
        auto plateau=[&](const CanyonCrossing::Mesa &mesa){
            append(mesa.surface,true,false,Approach::None,mesa.stitches);
        };
        for (const auto &mesa:crossing.mesas) plateau(mesa);
        for (const auto &rise:crossing.rises) {
            if(creekStyles_.windExposedPlateau && arena.isCanyonFloor() &&
               arena.rooms[rise.room].kind!=RoomKind::Boss) {
                append(rise.mesh.surface,true,false,Approach::None,rise.mesh.stitches,0,true);
                const auto sand=windPlateau::build(rise,arena.visualSeed,*this,plan.windDetails);
                if(!sand.triangles.empty()) {
                    append(sand,true);
                    terrain_.back().decorative=true;
                }
            } else plateau(rise.mesh);
            for(int stair=0;stair<rise.stairCount();++stair) {
                const auto path=canyonSlope::build(rise,stair,rock,passages.mountainPasses);
                append(path.mesh,true,false,Approach::Surface,0,path.sandFaces);
            }
            append(crossingArt::flag(parts,crossing,&rise),false);
        }
        for(int room:{CanyonCrossing::West,CanyonCrossing::East})
            if(!timber({(room==CanyonCrossing::West?-21.3f:21.3f),0,0},2.75f,9))
                append(crossingArt::rail(parts,crossing,room),false);
        if(!timber({-20.3f,0,-3.2f},1.7f,9))
            append(crossingArt::flag(parts,crossing),false);
        append(parts.deck,false,true);
        if(heights)for(const auto& route:heights->links)
            append(highRoutes::timbers(parts,reliefMesh,route),false,true);
        incline(parts.stairs,stairs);
        incline(parts.chute,chute);
        for(size_t i=0;i<vistas_.size();++i) {
            const auto *vista=&vistas_[i];
            auto &creek=creeks_[i];
            static const auto models=CanyonHomestead::load(assetDirectory()/"homestead.mesh");
            auto bank=vista->outcrops(*canyonAppearance_,rock);
            auto yard=CanyonHomestead::plan(*vista,*canyonAppearance_);
            yard.populate(*vista,*canyonAppearance_,creekStyles_.vistas,vistaLife_);
            const bool shared=valley && valley->river;
            std::vector<CanyonHomestead::Row> rows;
            if(valley && i==valley->source) {
                if(shared)rows=CanyonHomestead::riverRows(*vista,vistas_[1-i]);
                dressValley(*vista,*canyonAppearance_,rows,yard,bank,rock);
            }
            crossingArt::Section blades;
            yard.append(bank,*vista,models,vegetationDensity_,&blades);
            if(!blades.triangles.empty())
                windRotor_=makeMesh(blades.triangles,false,&blades.colors,&blades.gains);
            if(!vista->hasWater() || (shared && i!=valley->source)) {
                append(bank,true);
                continue;
            }
            // The ribbon runs under both banks. Terrain depth buries the
            // ends instead of leaving cut edges against the sloping rock.
            crossingArt::Section channel;
            auto strip=[&](Vector3 a,Vector3 b,Vector3 c,Vector3 d) {
                channel.add(a,b,c,WHITE);
                channel.add(a,c,d,WHITE);
            };
            if(shared) {
                const auto &other=vistas_[1-i];
                for(size_t j=1;j<rows.size();++j)
                    strip(rows[j-1].edge(-1.23f),rows[j].edge(-1.23f),
                          rows[j].edge(1.23f),rows[j-1].edge(1.23f));
                creek.course=CanyonHomestead::joinedCourse(rows,6.1f*vista->span(),1.9f*other.span());
            } else {
                auto edge=[&](float x,float side) {
                    return CanyonHomestead::bankPoint(*vista,x,side*1.23f);
                };
                constexpr float step=CanyonHomestead::BankStep;
                for(float x=-vista->waterEdge();x<vista->waterEdge();x+=step)
                    strip(edge(x,-1),edge(x+step,-1),edge(x+step,1),edge(x,1));
                creek.course=CanyonHomestead::course(*vista);
            }
            const auto strips=channel.triangles.size();
            creek.falls=CanyonHomestead::spring(*vista,parts,rock,arena.visualSeed,bank,channel,
                                                creek.motion,creek.course);
            crossingArt::Section moving;
            creek.pose(0,[&](Vector3 a,Vector3 b,Vector3 c,Color tint){moving.add(a,b,c,tint);});
            creek.details=makeMesh(moving.triangles,false,&moving.colors,&moving.gains,0,true);
            creek.time=0;
            append(bank,true);
            auto &stream=terrain_.emplace_back();
            stream.mesh=makeMesh(channel.triangles,false,&channel.colors,&channel.gains,0,false,0,strips,shared?nullptr:vista);
            auto bounds=GetMeshBoundingBox(stream.mesh);
            stream.bounds={bounds.min,bounds.max};
            stream.elevated=true;
        }
        if (creekStyles_.desertOasis) plan.springBlock=std::move(parts.upright);
        if (passages.windArch) append(passages.windArch->mesh(),true,false,Approach::WindArch);
        // One batch per dry passage, using the ford's Synty rock facets.
        // Set the centres just inside the sand so no pebble floats.
        auto scatter = [&](const auto &samples, bool flat, bool decorative = false) {
            if (samples.empty()) return;
            CanyonCrossing::Section stones;
            for (const auto &s : samples) {
                const float height = s.span*(flat ? .47f : .91f);
                const auto centre = add(s.position,{0,sandHeight+.08f*height+(heights ? heights->ground(s.position) : 0.f),0});
                auto point = [&](Vector3 v) {
                    return add(centre,rotateY({v.x*s.span,v.y*height,v.z*s.span*s.aspect},s.yaw));
                };
                for (const auto &f : rock)
                    stones.add(point(f[0]),point(f[1]),point(f[2]),cliffPalette(s.colour));
            }
            TerrainChunk chunk;
            chunk.sandstone=true;
            chunk.decorative=decorative;
            chunk.mesh=makeMesh(stones.triangles,false,&stones.colors,&stones.gains);
            const auto bounds=GetMeshBoundingBox(chunk.mesh);
            chunk.bounds={bounds.min,bounds.max};
            terrain_.push_back(std::move(chunk));
        };
        for (const auto &patch : plan.trails.patches) scatter(patch.stones,patch.creek);
        if (ground_.enabled && creekStyles_.dryRiverBasin) {
            if (auto basin = CanyonDryBasin::plan(arena, *canyonAppearance_, plan.trails, creekStyles_, vistas_)) {
                plan.basinRoom = basin->room;
                plan.basinSamples = basin->bed.size();
                auto &soil = plan.trails.deposits;
                soil.insert(soil.end(), basin->bed.begin(), basin->bed.end());
                scatter(basin->gravel, true, true);
            }
        }
        scatter(passages.trailStones,true);
    }
    if (parameters.enabled) {
        if(junction) loadScrub();
        for (const auto &d : canyonAppearance_->decorations) {
            const int limit=d.vegetationTier<2?parameters.baseDecorationLimit():parameters.maxDecorations;
            // The new basin sampler is bounded per clearing and already
            // separates its two density passes. A floor-wide cutoff drops
            // the last clearings and all plants above 250% on large maps.
            if (!junction && int(placements_.size()) >= limit)
                continue;
            if(junction) {
                if(d.excluded!=CanyonDecoration::Exclusion::None) continue;
                // Keep one Synty root per Dust Devils anchor. A pebble in
                // canyon.js is centred at ground level, so only part of its
                // diameter shows. Match that exposed height independently
                // from the footprint. A standing prefab keeps its proportions.
                using A=WesternAsset;
                using Kind=CanyonDecorationKind;
                const bool stone=d.kind==Kind::Rock;
                const auto asset=stone ? A::RockA :
                    d.kind==Kind::Tree ? A::DesertTree :
                    d.kind==Kind::Shrub ? A::Bush :
                    d.kind==Kind::Cactus ? A::CactusA : A::GrassB;
                const auto native=sub(assetBounds(asset).max,assetBounds(asset).min);
                const float yaw=d.yaw+(asset==A::CactusA?Pi*.5f:0);
                const float c=std::abs(std::cos(yaw)),s=std::abs(std::sin(yaw));
                const float spanScale=d.span/std::max(native.x,native.z);
                const float scale=stone ? spanScale : d.height/native.y*(d.kind==Kind::Grass?1.32f:1.f);
                const Vector3 size{scale*(native.x*c+native.z*s),scale*native.y,scale*(native.z*c+native.x*s)};
                auto anchor=d.position;
                const bool shelf=d.zone==CanyonZone::Terrace || d.zone==CanyonZone::Plateau;
                if(shelf && spillwayBounds && anchor.x>=spillwayBounds->min.x && anchor.x<=spillwayBounds->max.x &&
                   anchor.z>=spillwayBounds->min.z && anchor.z<=spillwayBounds->max.z) {
                    // The native bed is below the rock here. Move the plant
                    // and all its branch tips together on the same X/Z sample.
                    const Ray down{{anchor.x,spillwayBounds->max.y+1,anchor.z},{0,-1,0}};
                    for(const auto &face:canyonAppearance_->spillwayCliff.triangles) {
                        const auto hit=GetRayCollisionTriangle(down,face[0],face[1],face[2]);
                        if(hit.hit)anchor.y=std::max(anchor.y,hit.point.y);
                    }
                }
                const float root=shelf ? anchor.y : relief ? relief->height(anchor) : 0;
                const float base=root+(stone?d.height-size.y:-std::min(.06f,.08f*size.y));
                const Vector3 lo{d.position.x-size.x*.5f,base,d.position.z-size.z*.5f};
                placements_.push_back({asset,{lo,add(lo,size)},yaw,true,d.room,scale,stone?0:d.vegetationTier*100+1});
                // Keep the original density roll and every branch with its
                // parent. A high shelf may no longer support their roots.
                const bool hidden=(shelf && vistaAt(anchor)) ||
                       timber(anchor,std::max(size.x,size.z)*.5f,base+size.y);
                placements_.back().hiddenByTerrain=hidden;
                if (!stone) placements_.back().plantDensity = passages.plantDensity(anchor);
                // canyon.js attaches thicket and canyon shadows to the
                // flat clearing, never to the partly buried prefab.
                if(d.contactWidth>0)
                    placements_.back().contact=CanyonContact::scenery({anchor.x,0,anchor.z},d.contactWidth);
                if(d.kind==Kind::Tree || d.kind==Kind::Shrub) {
                    const auto crown=d.yaw<2*Pi/3 ? A::ScrubGold : d.yaw<4*Pi/3 ? A::Scrub : A::ScrubRust;
                    const auto box=assetBounds(crown);
                    const auto shape=sub(box.max,box.min);
                    const float s=d.span/3.46f;
                    CliffRandom random{d.crownSeed};
                    scrubProfile(random,double(d.position.x)-arena.rooms[d.room].center.x,d.kind==Kind::Tree,
                        [&](double u,double v,double w,double radius,double angle) {
                            const float sc=1.84f*s*float(radius)/std::max(shape.x,shape.z);
                            const auto p=add(anchor,mul({float(u),float(v),float(w)},s));
                            const auto pad=mul(shape,.5f*sc);
                            placements_.push_back({crown,{sub(p,pad),add(p,pad)},float(angle),true,d.room,sc});
                            placements_.back().hiddenByTerrain=hidden;
                        });
                }
                continue;
            }
            WesternAsset asset = d.kind == CanyonDecorationKind::Tree     ? WesternAsset::DesertTree
                                 : d.kind == CanyonDecorationKind::Rock   ? WesternAsset::RockA
                                 : d.kind == CanyonDecorationKind::Cactus ? WesternAsset::CactusA
                                 : d.kind == CanyonDecorationKind::Shrub  ? WesternAsset::GreenBush
                                                                          : WesternAsset::GrassB;
            if (d.kind == CanyonDecorationKind::Shrub && int(d.yaw * 100) % 4 != 0)
                asset = WesternAsset::DesertGrass;
            if (d.kind == CanyonDecorationKind::Cactus) {
                int variant = int(d.yaw * 100) % 3;
                asset = d.zone == CanyonZone::CliffBase || variant == 2 ? WesternAsset::FlowerCactus
                        : variant == 1                                  ? WesternAsset::CactusB
                                                                        : WesternAsset::CactusA;
            }
            if (d.kind == CanyonDecorationKind::Rock)
                asset = int(d.yaw * 100) % 7 == 0 ? WesternAsset::StickA
                        : int(d.yaw * 100) % 2    ? WesternAsset::RockA
                                                  : WesternAsset::RockB;
            const auto native = sub(assetBounds(asset).max, assetBounds(asset).min);
            const float scale = std::min(d.span / std::max(native.x, native.z), d.height / native.y);
            const float c = std::abs(std::cos(d.yaw)), s = std::abs(std::sin(d.yaw));
            Vector3 size{scale * (native.x * c + native.z * s), scale * native.y,
                         scale * (native.z * c + native.x * s)};
            const bool cactus = d.kind == CanyonDecorationKind::Cactus;
            const float supportRadius = d.kind == CanyonDecorationKind::Tree
                                            ? .45f
                                            : std::max(size.x, size.z) * .5f + (cactus ? .35f : .15f);
            if (!canyonAppearance_->supports(d.position, supportRadius, cactus ? .1f : .18f))
                continue;
            float base = d.position.y;
            if (cactus) {
                // The support query uses the original caps. Also check the final
                // visible surface: a detailed wall can project into a root pad.
                float low=10000,high=-10000;
                for(float x=d.position.x-size.x*.5f-.35f;x<=d.position.x+size.x*.5f+.35f;x+=.12f)
                    for(float z=d.position.z-size.z*.5f-.35f;z<=d.position.z+size.z*.5f+.35f;z+=.12f) {
                        const float height=canyonAppearance_->height(x,z);
                        low=std::min(low,height);high=std::max(high,height);
                    }
                if(high-low>.1f||low<-.015f)continue;
                base=low-.025f;
            }
            placements_.push_back({asset,
                                   {{d.position.x - size.x / 2, base, d.position.z - size.z / 2},
                                    {d.position.x + size.x / 2, base + size.y, d.position.z + size.z / 2}},
                                   d.yaw,
                                   true,
                                   d.room,
                                   scale,
                                   d.vegetationTier ? d.vegetationTier*100+1 : 0});
            if (d.kind == CanyonDecorationKind::Rock && asset != WesternAsset::StickA) {
                for (int j = 0; j < 2 && int(placements_.size()) < parameters.baseDecorationLimit(); ++j) {
                    float angle = d.yaw + float(j) * 2.7f;
                    auto at = add(d.position,
                                  {std::cos(angle) * d.span * .28f, 0, std::sin(angle) * d.span * .28f});
                    auto tiny = mul(size, .35f);
                    float radius = std::max(tiny.x, tiny.z) * .5f + .04f;
                    if (!canyonAppearance_->supports(at, radius, .15f))
                        continue;
                    float base = canyonAppearance_->height(at.x, at.z) - .02f;
                    placements_.push_back({asset,
                                           {{at.x - tiny.x / 2, base, at.z - tiny.z / 2},
                                            {at.x + tiny.x / 2, base + tiny.y, at.z + tiny.z / 2}},
                                           d.yaw,
                                           true,
                                           d.room,
                                           scale * .35f,
                                           0});
                }
            }
        }
        std::array<int, 4> zones{};
        std::array<int, 5> kinds{};
        for (const auto &d : canyonAppearance_->decorations) {
            if(d.excluded!=CanyonDecoration::Exclusion::None) continue;
            ++zones[size_t(d.zone)];
            ++kinds[size_t(d.kind)];
        }
        TraceLog(LOG_INFO,
                 "CANYON_VISUAL: grid=%dx%d triangles=%d chunks=%d candidates=%d props=%d floor=%d base=%d "
                 "terrace=%d plateau=%d rocks=%d grass=%d shrub=%d cactus=%d trees=%d enabled=1",
                 field.width, field.depth, int(canyonAppearance_->triangles.size()), int(terrain_.size()),
                 int(canyonAppearance_->decorations.size()), int(placements_.size()), zones[0], zones[1],
                 zones[2], zones[3], kinds[0], kinds[1], kinds[2], kinds[3], kinds[4]);
        return;
    }
    Random rng(arena.visualSeed ^ 0x43414e594f4e4152ULL);
    auto cactusBase = [&](Vector3 p, Vector3 size) -> std::optional<float> {
        const float halfX = std::max(.8f, size.x / 2 + .5f);
        const float halfZ = std::max(.8f, size.z / 2 + .5f);
        if (p.x - halfX < field.x || p.z - halfZ < field.z ||
            p.x + halfX > field.x + (field.width - 1) * field.step ||
            p.z + halfZ > field.z + (field.depth - 1) * field.step)
            return std::nullopt;
        float low = 100, high = -100;
        // Check the whole footprint plus a margin, not just the stem. This
        // rejects sloping shoulders and plants perched over a cliff edge.
        for (int x = 0; x <= 4; ++x)
            for (int z = 0; z <= 4; ++z) {
                const float h = field.height(p.x - halfX + halfX * x / 2, p.z - halfZ + halfZ * z / 2);
                low = std::min(low, h);
                high = std::max(high, h);
            }
        if (high - low > .1f)
            return std::nullopt;
        return low - .04f;
    };
    // Native proportions: small debris along the banks, sparse cacti on terraces.
    for (const auto &room : arena.rooms)
        for (int n = 0; n < 90; ++n) {
            const Vector3 p{rng.real(room.bounds.min.x - 5, room.bounds.max.x + 5), 0,
                            rng.real(room.bounds.min.z - 5, room.bounds.max.z + 5)};
            const float h = field.height(p.x, p.z);
            const bool cactus = n < 6 && h > 5;
            if (!cactus && (h < .15f || h > 1.0f))
                continue;
            const auto asset = cactus ? (rng.bounded(2) ? WesternAsset::CactusA : WesternAsset::CactusB)
                                      : WesternAsset::RockA;
            const float scale = cactus ? rng.real(.8f, 1.4f) : rng.real(.3f, .8f);
            auto size = mul(sub(assetBounds(asset).max, assetBounds(asset).min), scale);
            const float yaw = float(rng.bounded(4)) * Pi / 2;
            if (std::abs(std::sin(yaw)) > .5f)
                std::swap(size.x, size.z);
            float base = h - .07f;
            if (cactus) {
                const auto supported = cactusBase(p, size);
                if (!supported)
                    continue;
                base = *supported;
            }
            placements_.push_back({asset,
                                   {{p.x - size.x / 2, base, p.z - size.z / 2},
                                    {p.x + size.x / 2, base + size.y, p.z + size.z / 2}},
                                   yaw,
                                   true});
        }
    // More vegetation adds cacti around the same flat terraces. It never changes
    // bank rocks, the terrain or the baseline random stream.
    Random extra(arena.visualSeed ^ 0x6578747261636163ULL);
    const size_t baseline = placements_.size();
    for(int tier=1;tier<VisualSettings::MaxVegetation/100;++tier)
    for (size_t i = 0; i < baseline; ++i) {
        const auto original = placements_[i];
        if (!isVegetation(original.asset))
            continue;
        for (int attempt = 0; attempt < 20; ++attempt) {
            auto p = mul(add(original.bounds.min, original.bounds.max), .5f);
            p.x += extra.real(-4, 4);
            p.z += extra.real(-4, 4);
            const auto size = sub(original.bounds.max, original.bounds.min);
            const Box box{{p.x - size.x / 2, 0, p.z - size.z / 2}, {p.x + size.x / 2, 0, p.z + size.z / 2}};
            if (field.height(p.x, p.z) < 5)
                continue;
            const auto base = cactusBase(p, size);
            if (!base || std::any_of(placements_.begin(), placements_.end(), [&](const auto &other) {
                    return box.min.x < other.bounds.max.x + .5f && box.max.x > other.bounds.min.x - .5f &&
                           box.min.z < other.bounds.max.z + .5f && box.max.z > other.bounds.min.z - .5f;
                }))
                continue;
            auto placed = original;
            placed.bounds = {{box.min.x, *base, box.min.z}, {box.max.x, *base + size.y, box.max.z}};
            placed.vegetationLevel = tier*100+1;
            placements_.push_back(placed);
            break;
        }
    }
}
static Mesh roomMesh(const CanyonCrossing::Section &section,size_t poolFaces=0,bool dynamic=false) {
    auto mesh=allocateTerrainMesh(section.triangles.size());
    int index=0;
    for (size_t i=0;i<section.triangles.size();++i) {
        const auto &[a,b,c]=section.triangles[i];
        const auto normal=Vector3Normalize(Vector3CrossProduct(sub(b,a),sub(c,a)));
        const auto tint=section.colors[i];
        for (auto p : {a,b,c}) {
            Vector2 uv{-2.f,section.gains[i]};
            if (i<poolFaces) uv={-7.f,index%3 ? 1.23f : 0.f};
            else if (dynamic) uv={-8.f,1.f};
            setTerrainVertex(mesh,index,p,normal,uv);
            mesh.colors[index*4]=tint.r;
            mesh.colors[index*4+1]=tint.g;
            mesh.colors[index*4+2]=tint.b;
            mesh.colors[index*4+3]=128;
            ++index;
        }
    }
    UploadMesh(&mesh,dynamic);
    return mesh;
}

void WesternScene::addRoomScenery(const Arena &arena, const GroundPlan &plan, int cactusRoom) {
    const auto* heights=highRoutes::get(arena);
    auto timber=[&](Vector3 p,float r,float top){return heights&&heights->nearTimber(p,r,top);};
    // All planted tiers reserve their space, even at zero vegetation.
    // Existing stone chips can mix with the debris at the foot of the wall.
    std::vector<Box> occupied;
    for (const auto &p : allPlacements_) {
        if (isCrown(p.asset) || p.bounds.min.y > 3.1f || p.bounds.max.y < .245f) continue;
        if ((p.asset == WesternAsset::RockA || p.asset == WesternAsset::RockB) && p.bounds.max.y < .56f) continue;
        occupied.push_back(p.bounds);
    }
    const CanyonRoomEdge rim{arena,*canyonAppearance_,plan.trails.deposits,vistas_,canyonProps_};
    const auto collapse=creekStyles_.collapsedCanyon ?
        CanyonCollapse::plan(rim,occupied,cactusRoom,plan.basinRoom) : std::nullopt;
    auto append=[&](Mesh mesh,bool pool) {
        auto &chunk=terrain_.emplace_back();
        chunk.sandstone=chunk.decorative=true;
        chunk.rock=!pool;
        chunk.oasis=pool;
        chunk.mesh=mesh;
        const auto bounds=GetMeshBoundingBox(mesh);
        chunk.bounds={bounds.min,bounds.max};
    };
    // A spring can replace scattered dry ground cover. Keep solid props,
    // scenery and ledge vegetation reserved, including hidden density tiers.
    if (!plan.springBlock.triangles.empty()) {
        occupied.clear();
        for (const auto &p : allPlacements_)
            if (!isCrown(p.asset) && !CanyonOasis::replaceable(p) && p.bounds.min.y<2.1f)
                occupied.push_back(p.bounds);
    }
    const auto oasis=!plan.springBlock.triangles.empty() ?
        CanyonOasis::plan(rim,occupied,cactusRoom,plan.basinRoom,collapse ? collapse->room : -1) : std::nullopt;
    int sandstoneRoom=-1;
    if (creekStyles_.erodedSandstone) {
        // Small stones and grasses at the toe can mix with the lowest
        // bed. Reserve tall plants even when their density tier is off.
        std::vector<Box> standing;
        for (const auto &p : allPlacements_)
            if (!isCrown(p.asset) && p.bounds.min.y<1.9f && p.bounds.max.y>1.1f)
                standing.push_back(p.bounds);
        auto site=CanyonSandstoneBasin::plan(rim,standing,{cactusRoom,plan.basinRoom,
                                                         collapse ? collapse->room : -1,
                                                         oasis ? oasis->room : -1});
        if (site) {
            append(roomMesh(site->mesh(arena.visualSeed)),false);
            terrain_.back().eroded=true;
            sandstoneRoom=site->room;
        }
    }
    int settlementRoom=-1;
    if (creekStyles_.abandonedSettlement) {
        // D4 still needs its original exclusions when scattering scree.
        // On this higher shelf, allow low growth around the abandoned yard.
        std::vector<Box> standing;
        for (const auto &p : allPlacements_)
            if (p.bounds.max.y>1.6f && p.bounds.max.y-p.bounds.min.y>1.15f)
                standing.push_back(p.bounds);
        auto site=rim.find<CanyonSettlement>(standing,{cactusRoom,plan.basinRoom,
                collapse ? collapse->room : -1,oasis ? oasis->room : -1,sandstoneRoom},0x59415244ULL);
        if(site&&!timber(site->shop,3.3f*site->scale,site->shop.y+5*site->scale)&&
                 !timber(site->well,1.6f*site->scale,site->well.y+3*site->scale)) {
            static const auto models=CanyonSettlement::load(assetDirectory()/"settlement.mesh");
            append(roomMesh(site->mesh(models)),false);
            terrain_.back().settlement=true;
            settlementRoom=site->room;
        }
    }
    std::optional<CanyonRuins> ruins;
    if (creekStyles_.ancientRuins) {
        std::vector<Box> standing;
        for (const auto &p : allPlacements_)
            if (p.bounds.max.y>1.85f) standing.push_back(p.bounds);
        ruins=rim.find<CanyonRuins>(standing,{cactusRoom,plan.basinRoom,
                collapse ? collapse->room : -1,oasis ? oasis->room : -1,sandstoneRoom,settlementRoom},
                0x5255494e53ULL);
    }
    if (!collapse && !oasis && !ruins) return;
    const auto &asset=assets_[size_t(WesternAsset::RockA)];
    const auto rock=crossingArt::fordRock(model_,asset.firstMesh,asset.meshCount,asset.bounds);
    if (ruins) {
        const auto &stone=assets_[size_t(WesternAsset::Sandstone)];
        auto blocks=crossingArt::fordRock(model_,stone.firstMesh,stone.meshCount,stone.bounds);
        append(roomMesh(ruins->mesh(rim,blocks,rock)),false);
        terrain_.back().ruins=true;
    }
    if (collapse) append(roomMesh(collapse->mesh(rim,occupied,rock,sandHeight)),false);
    if (!oasis) return;

    auto &creek=creeks_.back();
    crossingArt::Section pool,moving;
    oasis->pool(pool,creek.course);
    const auto surface=pool.triangles.size();
    const float k=oasis->scale;
    creek.falls={creek.course.front().position,rotateY({0,0,1},oasis->yaw),.46f*k,.81f*k,.52f*k};
    crossingArt::springMesh(creek.falls,plan.springBlock,rock,arena.visualSeed,pool,pool,
                            creek.motion,creek.course,.34f*k);
    append(roomMesh(pool,surface),true);
    creek.pose(0,[&](Vector3 a,Vector3 b,Vector3 c,Color tint){moving.add(a,b,c,tint);});
    creek.details=roomMesh(moving,0,true);
    creek.time=0;
    oasis->clearPool(allPlacements_);
    oasis->grow(rim,*this,occupied,allPlacements_);
    applyVegetationDensity();
}

void WesternScene::updateTerrainOcclusion() {
    if (terrain_.empty())
        return;
    for (auto &section : terrain_)
        section.faded = false;
    if (occlusion_.enabled) {
        const auto p=occlusion_.player;
        // The extra slabs have no cells in the gameplay height field.
        for (auto &section:terrain_) if (section.decorative && section.rock)
            section.faded=occlusion_.intersects(section.bounds) && occlusion_.blocks(section.mesh,MatrixIdentity());
        const bool reference=crossingArt::referenceAngle(occlusion_.camera);
        for (auto &section:terrain_) if (section.elevated && p.y-.85f<section.bounds.max.y-.15f) {
            if (section.approach==TerrainChunk::Approach::WindArch) {
                // Include the feathered rim before any camera ray reaches
                // the roof. The shader handles the exact visible portion.
                constexpr Vector3 rim{2.1f,2.1f,2.1f};
                section.faded=occlusion_.intersects({sub(section.bounds.min,rim),add(section.bounds.max,rim)});
                continue;
            }
            // main.js at ffc1a9f gives only the span its fadeTrestle
            // materials. A handrail across a shoulder leaves the stair solid.
            if(reference) {
                section.faded=section.deck && crossingArt::underTrestle(sub(p,{0,.95f,0}));
                continue;
            }
            // Roughshod also allows turning the camera. Only fade an
            // obstructing side while the player stands on this flight.
            if(section.approach==TerrainChunk::Approach::Surface &&
               p.x>=section.bounds.min.x && p.x<=section.bounds.max.x &&
               p.z>=section.bounds.min.z && p.z<=section.bounds.max.z)continue;
            section.faded=occlusion_.intersects(section.bounds) &&
                          occlusion_.blocks(section.mesh,MatrixIdentity());
        }
        const auto &field = canyonAppearance_ ? canyonAppearance_->surface : *terrainField_;
        // Test only height-field cells between the camera and the body. This avoids raycasting
        // every triangle in large mesa meshes, while using the exact rendered triangles.
        for (auto target : occlusion_.targets()) {
            const auto ray = occlusion_.rayTo(target);
            const float reach = distance(ray.position, target) - .15f;
            const int left =
                std::clamp(int(std::floor((std::min(ray.position.x, target.x) - field.x) / field.step)), 0,
                           field.width - 2);
            const int right =
                std::clamp(int(std::floor((std::max(ray.position.x, target.x) - field.x) / field.step)), 0,
                           field.width - 2);
            const int top =
                std::clamp(int(std::floor((std::min(ray.position.z, target.z) - field.z) / field.step)), 0,
                           field.depth - 2);
            const int bottom =
                std::clamp(int(std::floor((std::max(ray.position.z, target.z) - field.z) / field.step)), 0,
                           field.depth - 2);
            for (int z = top; z <= bottom; ++z)
                for (int x = left; x <= right; ++x) {
                    const bool extruded = canyonAppearance_ && canyonAppearance_->parameters.enabled;
                    size_t cell = size_t(z * (field.width - 1) + x);
                    const auto* grade=extruded ? &*canyonAppearance_ : nullptr;
                    if(grade&&grade->crossing&&grade->crossing->highRoutes)grade=grade->crossing->highRoutes->bare.get();
                    size_t begin = extruded ? grade->queryBegin(cell) : cell * 2;
                    size_t end = extruded ? grade->queryEnd(cell) : begin + 2;
                    for (size_t i = begin; i < end; ++i) {
                        size_t triangle = extruded ? grade->queryTriangle(i) : i;
                        int index = terrainSections_[triangle];
                        if (index < 0 || terrain_[size_t(index)].faded)
                            continue;
                        std::array<Vector3, 3> t;
                        if (extruded)
                            t = grade->triangles[triangle].vertices;
                        else {
                            auto a = field.vertex(x, z), b = field.vertex(x + 1, z),
                                 c = field.vertex(x, z + 1), d = field.vertex(x + 1, z + 1);
                            t = i == begin ? std::array<Vector3, 3>{a, d, b}
                                           : std::array<Vector3, 3>{a, c, d};
                        }
                        const auto hit = GetRayCollisionTriangle(ray, t[0], t[1], t[2]);
                        if (hit.hit && hit.distance > .05f && hit.distance < reach &&
                            hit.point.y > occlusion_.player.y - .85f)
                            terrain_[size_t(index)].faded = true;
                    }
                }
        }
    }
    // Preserve the original pick/fade mask for interactions. Looking back
    // over the drop, a removed wall must not fade the visible valley floor.
    if (!hasVista()) return;
    for (auto &section:terrain_) if (!section.pickVertices.empty()) {
        section.pickFaded=section.faded;
        if (section.faded) section.faded=occlusion_.blocks(section.mesh,MatrixIdentity());
    }
}
void WesternScene::drawTerrain(Vector3 focus,double sceneTime) {
    if (terrain_.empty())
        return;
    lighting_.bind(terrainShader_);
    ground_.bind(terrainShader_);
    if(creekStyles_.windExposedPlateau) {
        const float time=float(sceneTime);
        SetShaderValue(terrainShader_,GetShaderLocation(terrainShader_,"plateauTime"),&time,SHADER_UNIFORM_FLOAT);
    }
    occlusion_.bind(terrainShader_, false);
    // The basin sand is the visible shadow receiver. Older scenes only
    // expose the buried base underneath their translucent rock.
    const auto *basin=terrainField_->basin();
    int underlay = basin && basin->crossing && basin->crossing->relief ? -2 :
                   hasVista() ? -1 : basin ? 0 : 1;
    SetShaderValue(terrainShader_, GetShaderLocation(terrainShader_, "terrainUnderlay"), &underlay,
                   SHADER_UNIFORM_INT);
    lighting_.draw(terrainBase_, terrainMaterial_, MatrixIdentity());
    underlay = 0;
    SetShaderValue(terrainShader_, GetShaderLocation(terrainShader_, "terrainUnderlay"), &underlay,
                   SHADER_UNIFORM_INT);
    for (auto &chunk : terrain_) {
        const Vector3 closest{std::clamp(focus.x, chunk.bounds.min.x, chunk.bounds.max.x), focus.y,
                              std::clamp(focus.z, chunk.bounds.min.z, chunk.bounds.max.z)};
        if (chunk.faded && chunk.approach==TerrainChunk::Approach::WindArch) {
            const auto eye=mul(occlusion_.rayTo(occlusion_.player).direction,-1);
            SetShaderValue(terrainShader_,GetShaderLocation(terrainShader_,"archPlayer"),&occlusion_.player,SHADER_UNIFORM_VEC3);
            SetShaderValue(terrainShader_,GetShaderLocation(terrainShader_,"archEyeDir"),&eye,SHADER_UNIFORM_VEC3);
            drawWindArch(chunk,1);
        } else if (!chunk.faded && (lighting_.survey() || distance(closest, focus) < 110)) {
            if (chunk.sandstone) rlDisableBackfaceCulling();
            lighting_.draw(chunk.mesh, terrainMaterial_, MatrixIdentity());
            if (chunk.sandstone) rlEnableBackfaceCulling();
        }
    }
    // The tower casts into the fixed landscape shadow. Keep the spinning
    // blades out of that bake and turn them with a single rigid transform.
    if(vistaLife_.axle && windRotor_.vertexCount) {
        const auto [p,axis]=*vistaLife_.axle;
        constexpr Vector3 margin{1.5f,1.5f,1.5f};
        if(!occlusion_.enabled || ActorVisibility(occlusion_.camera,GetRenderWidth(),GetRenderHeight())
                                      .camera({sub(p,margin),add(p,margin)})) {
            const auto angle=float(.51*sceneTime+.19*std::sin(.67*sceneTime));
            auto spin=MatrixMultiply(MatrixTranslate(-p.x,-p.y,-p.z),MatrixRotate(axis,angle));
            spin=MatrixMultiply(spin,MatrixTranslate(p.x,p.y,p.z));
            rlDisableBackfaceCulling();
            lighting_.draw(windRotor_,terrainMaterial_,spin);
            rlEnableBackfaceCulling();
        }
    }
    // Each watercourse has one persistent colour batch. Their visibility
    // and clocks are independent, including floors without a playable ford.
    auto drawCurrent=[&](crossingArt::RiverMotion &motion,Mesh &details,double &lastTime,
                         Vector3 fall,auto pose) {
        bool changed;
        if(occlusion_.enabled) {
            const ActorVisibility view(occlusion_.camera,GetRenderWidth(),GetRenderHeight());
            changed=motion.select([&](Box bounds){return view.camera(bounds);});
            if(!view.camera({sub(fall,{3,1,3}),add(fall,{3,4,3})}) &&
               std::none_of(motion.reaches.begin(),motion.reaches.end(),
                            [](const auto &reach){return reach.visible;}))return;
        } else changed=motion.select([](Box){return true;});
        if(changed || sceneTime!=lastTime) {
            int i=0;
            pose([&](Vector3 a,Vector3 b,Vector3 c,Color){
                const auto normal=Vector3Normalize(Vector3CrossProduct(sub(b,a),sub(c,a)));
                for(const auto p:{a,b,c}) {
                    details.vertices[i]=p.x;
                    details.vertices[i+1]=p.y;
                    details.vertices[i+2]=p.z;
                    details.normals[i]=normal.x;
                    details.normals[i+1]=normal.y;
                    details.normals[i+2]=normal.z;
                    i+=3;
                }
            });
            UpdateMeshBuffer(details,0,details.vertices,i*int(sizeof(float)),0);
            UpdateMeshBuffer(details,2,details.normals,i*int(sizeof(float)),0);
            lastTime=sceneTime;
        }
        lighting_.draw(details,terrainMaterial_,MatrixIdentity());
    };
    if(riverDetails_.vertexCount)
        drawCurrent(riverMotion_,riverDetails_,riverTime_,canyonAppearance_->ford->fall,
                    [&](auto emit){riverMotion_.pose(*canyonAppearance_,sceneTime,emit);});
    for(auto &creek:creeks_)if(creek.details.vertexCount)
        drawCurrent(creek.motion,creek.details,creek.time,creek.falls.origin,
                    [&](auto emit){creek.pose(sceneTime,emit);});
}
void WesternScene::drawTerrainOutlines() {
    if (terrain_.empty())
        return;
    // Draw after faded rock so the ground boundary remains legible through its surface.
    // Keep depth testing: opaque scenery and the character still cover the line normally.
    const float lineWidth = rlGetLineWidth();
    rlDrawRenderBatchActive();
    rlSetLineWidth(2);
    for (const auto &section : terrain_)
        if (section.faded)
            for (const auto &edge : section.floorOutline)
                DrawLine3D(edge[0], edge[1], {106, 112, 117, 220});
    rlDrawRenderBatchActive();
    rlSetLineWidth(lineWidth);
}
} // namespace dw
