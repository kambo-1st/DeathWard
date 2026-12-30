#pragma once
#include "core/Types.hpp"
#include "world/Expedition.hpp"
#include "rlgl.h"
#include <algorithm>
#include <cmath>

namespace dw {
// main.js uses these clip distances for play. The atlas and perspective
// cameras need their own larger ranges, including after a canyon frame.
class CanyonClipPlanes {
    double previousNear, previousFar;
    bool enabled;
public:
    explicit CanyonClipPlanes(bool active)
        : previousNear(rlGetCullDistanceNear()), previousFar(rlGetCullDistanceFar()), enabled(active) {
        if(enabled)rlSetClipPlanes(.1,150);
    }
    CanyonClipPlanes(const CanyonClipPlanes &)=delete;
    CanyonClipPlanes &operator=(const CanyonClipPlanes &)=delete;
    ~CanyonClipPlanes() {
        if(enabled)rlSetClipPlanes(previousNear,previousFar);
    }
};

// Dust Devils main.js, lighting(). Interpolate Three Color values in linear space.
struct CanyonLight {
    Vector3 sun, sky, fog;
    float intensity, fill;

    void bind(Shader shader, const Camera3D &camera) const {
        auto set = [&](const char *name, Vector3 v) {
            SetShaderValue(shader,GetShaderLocation(shader,name),&v,SHADER_UNIFORM_VEC3);
        };
        set("cliffEye",camera.position);
        set("cliffView",unit(sub(camera.position,camera.target)));
        set("cliffSun",sun);
        set("cliffSky",sky);
        set("cliffFog",fog);
        const Vector2 powers{intensity,fill};
        SetShaderValue(shader,GetShaderLocation(shader,"cliffIntensity"),&powers,SHADER_UNIFORM_VEC2);
    }

    static CanyonLight at(Vector3 player,WitnessAccount lead=WitnessAccount::None,float progress=0) {
        // These are linear light colours. Only a descent changes the hour.
        if(lead==WitnessAccount::Rourke)
            return {{1,.52f-.11f*progress,.18f},{.58f,.39f,.66f},
                    {1,.42f-.11f*progress,.19f},5.55f+1.5f*progress,1.04f};
        if(lead==WitnessAccount::Eleanor)
            return {{1,.38f,.54f},{.31f,.43f,1.f},{.19f,.22f,.39f},1.6f-.36f*progress,1.14f};
        if(lead==WitnessAccount::Mercer)
            return {{1,.83f,.59f},{.55f,.64f,.87f},{1,.67f,.38f},3.62f,.98f};
        return sample(std::min(1.f,std::hypot(player.x,player.z)/136.f)*2.8f);
    }

    // Town coordinates are unrelated to progress through the canyon. Hold
    // the opening stretch's midtone, or its warm end for Fort Mercy at sunset.
    static CanyonLight hub(bool sunset) { return sample(sunset ? 1.f : .5f); }

  private:
    static CanyonLight sample(float t) {
        struct Stop { unsigned sun, sky, fog; float intensity, fill; };
        static constexpr Stop stops[]{
            {0xffedcb,0xa2b4ee,0xf89f61,3.05f,1.20f}, {0xffcf9a,0xa1b1ef,0xfc9751,3.92f,1.22f},
            {0xffe6bc,0x99cafc,0xfdd293,4.35f,1.37f}, {0x93dafa,0x9ca5fc,0x7d8bcc,2.1f,1.01f}};
        const auto &a=stops[int(t)], &b=stops[int(t)+1];
        auto mix=[f=t-int(t)](float x,float y){return x+(y-x)*f;};
        auto channel=[](unsigned n) {
            float x=float(n&255)/255;
            return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);
        };
        auto rgb=[&](unsigned x,unsigned y) {
            auto c=[&](unsigned shift){return mix(channel(x>>shift),channel(y>>shift));};
            return Vector3{c(16),c(8),c(0)};
        };
        return {rgb(a.sun,b.sun),rgb(a.sky,b.sky),rgb(a.fog,b.fog),
                mix(a.intensity,b.intensity),mix(a.fill,b.fill)};
    }
};

// Three.js StandardMaterial with the sandstone's fixed metalness 0, roughness 1.
// Specializing GGX at alpha=1 removes the half-vector term in D. These are the
// last column of Three's 16x16 half-float DFG lookup. See licenses/three.txt.
inline constexpr const char *CanyonMaterial = R"GLSL(
uniform vec3 cliffEye, cliffView, cliffSun, cliffSky, cliffFog;
uniform vec2 cliffIntensity;
uniform int storyLead;
uniform float storyClock;
uniform int storyLampCount;
uniform vec3 storyLamps[8];
// Local light from the actual fixtures. Stop before lighting the road under a high deck.
vec3 lanternPool(vec3 p,vec3 n) {
    vec3 glow=vec3(0.);
    for(int i=0;i<storyLampCount;i++) {
        vec3 ray=storyLamps[i]-p;
        float d2=dot(ray,ray);
        float falloff=1.-smoothstep(2.,21.,d2);
        glow+=max(dot(n,ray),0.)*falloff*falloff/((.6+d2)*sqrt(.08+d2))*vec3(1.,.345,.055);
    }
    return glow*(storyLead==2?7.2:2.6);
}
// Low, wind-streaked mist belongs to the lower road, never to the HUD,
// characters or projectiles. Coordinates stay attached to the world on orbit.
vec3 storyAir(vec3 lit,vec3 p,vec3 n) {
    if(storyLead==2) {
        float low=1.-smoothstep(.15,2.7,p.y);
        vec2 q=p.xz+storyClock*vec2(.31,-.17);
        float drift=sin(.51*q.x+.89*q.y+.88*sin(.29*q.x-.2*q.y));
        float wisp=sin(1.81*q.y+.97*q.x+.34*drift+.4*sin(.61*q.x));
        float bank=low*(.085+.064*drift+.043*wisp)*smoothstep(-.4,.74,n.y);
        return mix(lit,vec3(.21,.29,.46),max(0.,bank));
    }
    return lit;
}
float vistaMist(vec3 world) {
    return .08*smoothstep(0.,12.,-world.y)+.11*smoothstep(12.,20.,-world.y)
          +.105*smoothstep(20.,27.,-world.y);
}
float canyonHaze(vec3 position) {
    float depth=dot(cliffEye-position,cliffView);
#ifdef TOWN_LIGHTS
    // Match the expedition's 44.6 eye distance and 21.6 vertical span.
    // Farther geometry occupies fewer pixels in the hub's perspective view.
    depth=44.6+(depth-hubLens.x)*min(1.,21.6/max(.001,depth*hubLens.y));
#endif
    if(storyLead==2)return .72*smoothstep(47.,66.,depth);
    if(storyLead==3)return .7*smoothstep(46.,65.,depth);
    return smoothstep(48.,65.,depth);
}
// Match Three's 5-sample Vogel disk PCF. The shared depth texture is
// also read as raw depth, so perform each bilinear comparison explicitly.
float canyonCompare(sampler2D field,vec2 uv, float z) {
    vec2 size=vec2(textureSize(field,0)), at=uv*size-.5;
    vec2 f=fract(at), p=floor(at)+.5;
    float a=step(z,texture(field,p/size).r);
    float b=step(z,texture(field,(p+vec2(1.,0.))/size).r);
    float c=step(z,texture(field,(p+vec2(0.,1.))/size).r);
    float d=step(z,texture(field,(p+vec2(1.))/size).r);
    return mix(mix(a,b,f.x),mix(c,d,f.x),f.y);
}
float canyonVisibility(vec3 position,vec3 n) {
    if (shadowEnabled==0) return 1.;
    vec3 q=(lightVP*vec4(position+n*.046,1.)).xyz*.5+.5;
    q.z-=.00045;
    if(any(lessThan(q.xy,vec2(0.))) || any(greaterThan(q,vec3(1.)))) return 1.;
    float phi=6.2831853*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))));
    float lit=0.;
    for(int i=0;i<5;i++){
        float theta=float(i)*2.39996323+phi;
        vec2 tap=vec2(cos(theta),sin(theta))*sqrt((float(i)+.5)/5.);
        lit+=canyonCompare(shadowMap,q.xy+tap*(3./2048.),q.z);
    }
    return lit*.2;
}
vec3 cliffLinear(vec3 c) {
    return mix(pow((c+.055)/1.055,vec3(2.4)),c/12.92,lessThanEqual(c,vec3(.04045)));
}
// Shared by the playable ford and the distant creek. Depth is in metres.
vec3 canyonWaterPalette(float depth) {
    float deep=smoothstep(.03,.16,depth);
    return mix(vec3(78.,173.,165.),vec3(8.,119.,126.),deep)/255.;
}
const vec3 canyonSandTint = vec3(.96,.88,.85);
vec3 canyonSoil(vec3 base,float floorBlend) {
    // Preserve the Western daylight colour of the sand, including wear
    // and tracks. Invert the flat earth response at the canyon origin
    // once in material space, then light this albedo at the live angle,
    // climate and visibility. See scripts/canyon-soil-reference.mjs.
    const vec3 soilBlack   = vec3(.012603522,.010123316,.006935102);
    const vec3 soilDiffuse = vec3(.905244886,.799007531,.754414039);
    vec3 daylight=base*westernDaylight(vec3(0.,1.,0.),westernSun,1.);
    vec3 soil=max((cliffLinear(daylight)-soilBlack)/soilDiffuse,vec3(0.));
    return mix(cliffLinear(base),soil,floorBlend);
}
vec3 cliffDirect(vec3 n,vec3 l,vec3 flux,vec3 base,float nv,float compensation) {
    float nl=max(dot(n,l),0.);
    float vh=clamp(dot(cliffView,normalize(l+cliffView)),0.,1.);
    float F=.04+.96*exp2((-5.55473*vh-6.98316)*vh);
    return flux*nl/3.14159265*(base*(1.-F)+vec3(F*.5/max(nl+nv,1e-6)*compensation));
}
vec3 canyonLighting(vec3 n,vec3 position,vec3 base,float visibility,vec3 emission) {
    const vec2 lut[16]=vec2[16](
        vec2(0.85986328125,0.039031982421875),
        vec2(0.7548828125,0.0269775390625),
        vec2(0.68359375,0.019439697265625),
        vec2(0.62841796875,0.01419830322265625),
        vec2(0.583984375,0.01041412353515625),
        vec2(0.54638671875,0.007633209228515625),
        vec2(0.51416015625,0.005565643310546875),
        vec2(0.486083984375,0.00402069091796875),
        vec2(0.46142578125,0.0028629302978515625),
        vec2(0.439453125,0.0020046234130859375),
        vec2(0.419677734375,0.00136566162109375),
        vec2(0.402099609375,0.0008993148803710938),
        vec2(0.385986328125,0.0005650520324707031),
        vec2(0.37109375,0.0003311634063720703),
        vec2(0.357666015625,0.00017201900482177734),
        vec2(0.34521484375,0.00007051229476928711));
    float nv=clamp(dot(n,cliffView),0.,1.);
    float y=clamp(nv*16.-.5,0.,15.);
    vec2 dfg=mix(lut[int(y)],lut[int(ceil(y))],fract(y));
    float ess=dfg.x+dfg.y;
    float single=.04*dfg.x+dfg.y, avg=.04+.96/21.;
    float multi=single*avg/(1.-(1.-ess)*avg)*(1.-ess);
    float comp=1.+.04*(1./ess-1.);
    vec3 sky=mix(cliffLinear(vec3(174.,86.,112.)/255.),cliffSky,n.y*.5+.5)*cliffIntensity.y;
    if(storyLead==2) {
        // The blue skylight catches sand and red rock differently at dusk.
        float value=dot(base,vec3(.34,.48,.18));
        base=mix(base,vec3(value),.54);
        sky*=vec3(.68,.77,1.13);
    }
    vec3 lit=base*sky/3.14159265*(1.-single-multi);
    vec3 fire=startCamp.xyz-position;
    if(startCamp.w>0. && dot(n,fire)>0. && dot(fire,fire)<36.)
        lit+=cliffDirect(n,normalize(fire),campFlux(fire),base,nv,comp);
    lit+=cliffDirect(n,missionSun,cliffSun*cliffIntensity.x*visibility,base,nv,comp);
    vec3 bounce=storyLead==2?vec3(.07,.09,.19):cliffLinear(vec3(255.,172.,101.)/255.)*.49;
    lit+=cliffDirect(n,normalize(vec3(6.,5.,-11.)),bounce,base,nv,comp);
    if(storyLead==2)lit*=mix(vec3(.48,.52,.79),vec3(.87,.75,.91),smoothstep(.3,4.,position.y));
    if(storyLead!=0)lit=storyAir(lit,position,n)+base*lanternPool(position,n);
    return lit+emission;
}
vec3 canyonRadiance(vec3 n,vec3 position,vec3 base,float visibility,vec3 emission) {
    vec3 lit=canyonLighting(n,position,base,visibility,emission);
    if(basinSun!=2) lit=mix(lit,cliffFog,canyonHaze(position));
    return lit;
}
vec3 canyonDisplay(vec3 lit) {
    // The shared HDR target also contains Roughshod surfaces in display space.
    return mix(1.055*pow(lit,vec3(1./2.4))-.055,lit*12.92,lessThanEqual(lit,vec3(.0031308)));
}
vec3 canyonLitAlbedo(vec3 n,vec3 position,vec3 base,float visibility) {
    return canyonDisplay(canyonRadiance(n,position,base,visibility,vec3(0.)));
}
vec3 cliffSurface(vec3 n,vec3 position,vec3 palette,float gain,float visibility) {
    return canyonLitAlbedo(n,position,cliffLinear(palette)*gain,visibility);
}
// main.js earth and mesh() use the same dielectric as the canyon walls.
// The Western swatches, ground treatment, shadow field and gameplay fire
// lights stay native. cliffSurface already accounts for the starting camp.
vec3 canyonScenery(vec3 surface,vec3 world,vec3 n,float shade) {
    vec3 base=worldSurfaceColor(surface);
    return cliffSurface(n,world,base,1.,shade)+base*missionFireLight(world,n);
}
)GLSL";

// frontier.js paint.onBeforeCompile applied to the native Synty albedo.
// Three's MeshStandardMaterial, fixed roughness .78, dielectric, flat facets.
// Interpolate DFGLUTData.js columns 11 and 12 at .78*16-.5 (licenses/three.txt).
inline constexpr const char *CanyonActorMaterial = R"GLSL(
uniform int canyonCharacter;
flat in float hatPanel;
uniform vec4 canyonDye;
uniform vec4 canyonHatDye;
uniform float canyonLightAdjustment;
vec3 actorDirect(vec3 n,vec3 l,vec3 flux,vec3 base,float nv,float compensation) {
    vec3 halfVector=normalize(l+cliffView);
    float nl=max(dot(n,l),0.), nh=max(dot(n,halfVector),0.);
    float vh=clamp(dot(cliffView,halfVector),0.,1.);
    float F=.04+.96*exp2((-5.55473*vh-6.98316)*vh);
    const float a2=.78*.78*.78*.78;
    float gv=nl*sqrt(a2+(1.-a2)*nv*nv);
    float gl=nv*sqrt(a2+(1.-a2)*nl*nl);
    float d=nh*nh*(a2-1.)+1.;
    float specular=.5*a2/(max(gv+gl,1e-6)*d*d);
    return flux*nl/3.14159265*(base*(1.-F)+vec3(F*specular*compensation));
}
vec3 frontierSurface(vec3 position,vec3 palette,vec3 n) {
    const vec2 lut[16]=vec2[16](
        vec2(0.8631445312,0.06467285156),
        vec2(0.7965332031,0.04867004395),
        vec2(0.7522363281,0.03718444824),
        vec2(0.7181933594,0.0284185791),
        vec2(0.6914746094,0.02160980225),
        vec2(0.6696289062,0.0162713623),
        vec2(0.6516992187,0.012081604),
        vec2(0.6371582031,0.008826751709),
        vec2(0.6250683594,0.006316070557),
        vec2(0.6149316406,0.004385147095),
        vec2(0.6067382813,0.0029454422),
        vec2(0.6000097656,0.001888980865),
        vec2(0.5947363281,0.001140708923),
        vec2(0.5899609375,0.0006288051605),
        vec2(0.587109375,0.0003004598618),
        vec2(0.5847558594,0.0001063978672));
    float nv=clamp(dot(n,cliffView),0.,1.);
    float y=clamp(nv*16.-.5,0.,15.);
    vec2 dfg=mix(lut[int(y)],lut[int(ceil(y))],fract(y));
    float ess=dfg.x+dfg.y;
    float single=.04*dfg.x+dfg.y, avg=.04+.96/21.;
    float multi=single*avg/(1.-(1.-ess)*avg)*(1.-ess);
    float comp=1.+.04*(1./ess-1.);
    vec3 dyed=mix(palette,canyonDye.rgb,canyonDye.a);
    // frontier.js model(0) at ffc1a9f, in tagCanyonHat panel order.
    bool heroHat=canyonCharacter==2 && hatPanel>=2. && hatPanel<=6.;
    if(heroHat) {
        const vec3 paint[5]=vec3[5](vec3(66.,33.,41.),vec3(194.,123.,55.),
            vec3(99.,52.,36.),vec3(33.,28.,40.),vec3(242.,171.,62.));
        dyed=paint[int(hatPanel)-2]/255.;
    }
    // The Synty jacket and sleeves share one Western atlas texel. Only the
    // healthy canyon player wears frontier.js model(0)'s fabric (0x147a7d).
    if(canyonCharacter==2 && distance(uv,vec2(.30955023,.65485513))<.5/2048.)
        dyed=vec3(20.,122.,125.)/255.;
    // EnemyModels sets the felt pigment only on normal canyon pursuers.
    // Use the full bone colour on the narrower hat. The broader brim
    // retains some of the original felt. The swatches belong to whole
    // triangles on the two Western rigs (scripts/canyon-outlaw-report.py).
    if(canyonHatDye.a>0.) {
        if(distance(uv,vec2(.07876754,.7243533))<.5/2048.)
            dyed=canyonHatDye.rgb;
        else if(distance(uv,vec2(.08031881,.7664458))<.5/2048.)
            dyed=mix(dyed,canyonHatDye.rgb,canyonHatDye.a);
        // frontier.js ink gloves and tan sleeve trim. The hands share a
        // swatch but each model has its own cuffs. Only thug_02 has the
        // long hair panel, which takes the source palette's warm russet.
        else if(distance(uv,vec2(.024981,.811093))<.5/2048.)
            dyed=vec3(33.,28.,40.)/255.;
        else if(distance(uv,vec2(.304507,.886781))<.5/2048. ||
                distance(uv,vec2(.202841,.528625))<.5/2048.)
            dyed=vec3(211.,152.,101.)/255.;
        else if(distance(uv,vec2(.050436,.802644))<.5/2048.)
            dyed=vec3(156.,74.,36.)/255.;
        // frontier.js model(1) fabric, trim and band. Twelve triangles
        // interpolate along the jacket's atlas column into the darker trim.
        else if(abs(uv.x-.3025658)<.5/2048. && uv.y>.861 && uv.y<.896)
            dyed=mix(vec3(179.,62.,28.),vec3(106.,32.,26.),smoothstep(.8613621,.8836428,uv.y))/255.;
        else if(uv.x>.086 && uv.x<.217 && uv.y>.8849 && uv.y<.88555)
            dyed=vec3(32.,156.,151.)/255.;
    }
    vec3 base=cliffLinear(dyed);
    vec3 sky=mix(cliffLinear(vec3(174.,86.,112.)/255.),cliffSky,n.y*.5+.5)*cliffIntensity.y;
    vec3 lit=base*sky/3.14159265*(1.-single-multi);
    vec3 fire=startCamp.xyz-position;
    if(startCamp.w>0. && dot(n,fire)>0. && dot(fire,fire)<36.)
        lit+=actorDirect(n,normalize(fire),campFlux(fire),base,nv,comp);
    lit+=actorDirect(n,missionSun,cliffSun*cliffIntensity.x*missionVisibility(position,n),base,nv,comp);
    lit+=actorDirect(n,normalize(vec3(6.,5.,-11.)),cliffLinear(vec3(255.,172.,101.)/255.)*.49,base,nv,comp);
    // frontier.js uses view-space normals even when the camera rotates.
    vec3 right=normalize(cross(vec3(0.,1.,0.),cliffView));
    vec3 up=cross(cliffView,right);
    float edge=pow(1.-clamp(dot(n,normalize(cliffEye-position)),0.,1.),3.);
    lit+=edge*vec3(.69,.31,.095)*smoothstep(-.45,.54,dot(n,up-right));
    lit+=base*(vec3(.19,.15,.13)+missionFireLight(position,n));
    if(storyLead==2)lit+=base*(vec3(.08,.105,.18)+lanternPool(position,n)*.65);
    // The hero now uses the source response throughout. Individual enemy
    // materials still have their own adjustment before fog.
    lit*=1.+canyonLightAdjustment;
    if(basinSun!=2)lit=mix(lit,cliffFog,canyonHaze(position));
    return mix(1.055*pow(lit,vec3(1./2.4))-.055,lit*12.92,lessThanEqual(lit,vec3(.0031308)));
}
)GLSL";
} // namespace dw
