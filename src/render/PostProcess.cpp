#include "render/PostProcess.hpp"
#include "render/ShaderPlatform.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#ifndef __EMSCRIPTEN__
#include "external/glad.h" // raylib's OpenGL 3.3 loader
#endif

namespace dw {
namespace {
// main.js uses additive Three.Points with the soft texture. All particles
// share one colour, so the unused scene alpha can hold their summed coverage.
// Resolve it with the scene, then add the linear radiance in basinLinear().
constexpr const char *DustVertex = R"GLSL(#version 330
uniform mat4 mvp;
layout(location=0) in vec4 vertexPosition;
uniform vec2 viewport;
flat out vec2 particleCenter;
flat out float opacity;
void main() {
    gl_Position=mvp*vec4(vertexPosition.xyz,1.);
    opacity=vertexPosition.w;
    // Conservative raster bounds only. Include pixels touched by one
    // corner sample and leave depth testing to the scene framebuffer.
    particleCenter=floor((gl_Position.xy/gl_Position.w*.5+.5)*viewport*16.+.5)/16.;
    gl_PointSize=4.25;
}
)GLSL";
constexpr const char *DustFragment = R"GLSL(#version 330
uniform sampler2D texture0;
flat in vec2 particleCenter;
flat in float opacity;
out vec4 finalColor;
void main() {
    // main.js uses 2.5 pixel points. The reference browser resolves
    // four samples with four bits of subpixel precision. Evaluate just
    // the square coverage here, independently of the world's MSAA count.
    const float size=2.5;
    const vec2 grid[4]=vec2[](vec2(-.125,-.375),vec2(.375,-.125),
                              vec2(-.375,.125),vec2(.125,.375));
    vec2 d=gl_FragCoord.xy-particleCenter;
    vec4 texel=texture(texture0,d*vec2(1.,-1.)/size+.5);
    float coverage=0.;
    for(int i=0;i<4;i++) {
        vec2 q=d+grid[i];
        if(all(greaterThanEqual(q,vec2(-size*.5))) && all(lessThan(q,vec2(size*.5))))
            coverage+=.25;
    }
    finalColor=vec4(0.,0.,0.,texel.r*texel.a*coverage*opacity);
}
)GLSL";
// The world stores display-space colour. Encode the source linear
// emission in the shared HDR target without clipping the highlights.
constexpr const char *CampFragment = R"GLSL(#version 330
in vec4 fragColor;
out vec4 finalColor;
void main() {
    vec3 c=fragColor.r>.5 ? vec3(3.,1.22,.13) : vec3(3.,.36,.025);
    finalColor=vec4(1.055*pow(c,vec3(1./2.4))-.055,1.);
}
)GLSL";
constexpr const char *SilhouetteVertex = R"GLSL(#version 330
in vec3 vertexPosition;
uniform mat4 mvp;
uniform mat4 matModel;
out float worldHeight;
void main() {
    worldHeight=(matModel*vec4(vertexPosition,1.)).y;
    gl_Position=mvp*vec4(vertexPosition,1.);
}
)GLSL";
constexpr const char *Silhouette = R"GLSL(#version 330
in float worldHeight;
uniform vec2 actorClipFloor;
out vec4 finalColor;
void main() {
    if (actorClipFloor.x > .5 && worldHeight < actorClipFloor.y) discard;
    finalColor = vec4(1.);
}
)GLSL";
constexpr const char *Outline = R"GLSL(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform sampler2D modelDepth;
uniform sampler2D sceneDepth;
uniform vec2 texel;
uniform vec2 nearFar;
uniform int orthographic;
out vec4 finalColor;
float eyeDistance(float depth) {
    if (orthographic != 0) return mix(nearFar.x,nearFar.y,depth);
    return nearFar.x*nearFar.y/(nearFar.y-depth*(nearFar.y-nearFar.x));
}
void main() {
    vec2 uv = fragTexCoord;
    // Keep the interior clear; only the external silhouette gets a two-pixel outline.
    if (texture(texture0,uv).r > .5) discard;
    float edge = 0.;
    for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) {
        if (x==0 && y==0) continue;
        vec2 p = uv+vec2(x,y)*texel*2.;
        if (any(lessThan(p,vec2(0.))) || any(greaterThan(p,vec2(1.)))) continue;
        if (texture(texture0,p).r <= .5) continue;
        float model = eyeDistance(texture(modelDepth,p).r);
        float scene = eyeDistance(texture(sceneDepth,p).r);
        // Comparing the nearest model surface avoids outlining its own hidden back faces.
        if (model > scene+.06+scene*.0001) edge = 1.;
    }
    if (edge == 0.) discard;
    finalColor = vec4(1.,.34,.20,.9);
}
)GLSL";
constexpr const char *Filter = R"GLSL(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform vec2 texel;
uniform vec2 direction;
uniform int extract;
out vec4 finalColor;
void main() {
    vec2 uv = fragTexCoord;
    vec3 c;
    if (extract != 0) {
        c = (texture(texture0,uv+texel*vec2(-1.,-1.)).rgb +
             texture(texture0,uv+texel*vec2( 1.,-1.)).rgb +
             texture(texture0,uv+texel*vec2(-1., 1.)).rgb +
             texture(texture0,uv+texel*vec2( 1., 1.)).rgb)*.25;
        float brightness = max(c.r,max(c.g,c.b));
        float knee = clamp(brightness-.65+.20,0.,.40);
        float contribution = max(knee*knee/.80,brightness-.65)/max(brightness,.001);
        c *= contribution;
    } else {
        vec2 stepUV = direction * texel;
        c = texture(texture0,uv).rgb*.227027;
        c += (texture(texture0,uv+stepUV*1.384615).rgb +
              texture(texture0,uv-stepUV*1.384615).rgb)*.316216;
        c += (texture(texture0,uv+stepUV*3.230769).rgb +
              texture(texture0,uv-stepUV*3.230769).rgb)*.070270;
    }
    finalColor = vec4(c,1.);
}
)GLSL";
#ifndef __EMSCRIPTEN__
// canyon.js lens() takes a linearly filtered, resolved half-float scene.
// The shared Roughshod shaders write display RGB. Decode each covered
// sample before resolve and filtering. Alpha holds linear dust coverage.
constexpr const char *LightResolve = R"GLSL(#version 330
uniform sampler2DMS texture0;
uniform int count;
out vec4 finalColor;
void main() {
    vec4 sum=vec4(0.);
    for(int i=0;i<count;++i) {
        vec4 s=texelFetch(texture0,ivec2(gl_FragCoord.xy),i);
        vec3 c=max(s.rgb,vec3(0.));
        sum+=vec4(mix(pow((c+.055)/1.055,vec3(2.4)),c/12.92,lessThanEqual(c,vec3(.04045))),s.a);
    }
    finalColor=sum/float(count);
}
)GLSL";
#endif
constexpr const char *Composite = R"GLSL(#version 330
in vec2 fragTexCoord;
uniform sampler2D texture0;
uniform sampler2D bloomMap;
uniform int hasContacts;
uniform int hasTrestle;
uniform sampler2D trestle;
uniform sampler2D depthMap;
uniform vec2 texel;
uniform vec2 nearFar;
uniform int basinView;
uniform int linearScene;
uniform sampler2D canyonShadow;
uniform mat4 canyonProjection;
uniform vec3 canyonSun;
uniform int hasDust;
uniform vec4 campSprite;
uniform sampler2D campGlow;
uniform int lanternCount;
uniform vec4 lanterns[36];
uniform vec3 lanternFog;
)GLSL"
R"GLSL(
// Only run the depth and texture checks at pixels whose lens taps can
// reach a light. The bloom taps extend .025 screen heights from the pixel.
int lanternMask(vec2 uv) {
    int mask=0;
    vec2 resolution=vec2(textureSize(texture0,0));
    for(int i=0;i<lanternCount;i++){
        vec4 lamp=lanterns[i];
        vec2 d=(uv-lamp.xy)*resolution;
        float radius=.51*lamp.w+.025*resolution.y;
        // Two consecutive visible sprites share a bit to fit all 36.
        if(dot(d,d)<radius*radius)mask|=1<<(i/2);
    }
    return mask;
}
vec3 basinLinear(vec2 v,int lamps) {
    vec4 raw=texture(texture0,v);
    vec3 c=max(raw.rgb,vec3(0.));
    vec3 base=linearScene!=0?c:mix(pow((c+.055)/1.055,vec3(2.4)),c/12.92,lessThanEqual(c,vec3(.04045)));
    // main.js shade (0x230f18) blends in linear light before the lens.
    // The canyon path computes its own bloom, leaving this sampler free.
    if(hasContacts!=0) {
        float coverage=texture(bloomMap,v).r;
        if(coverage>0.) {
            float fog=smoothstep(48.,65.,mix(nearFar.x,nearFar.y,textureLod(depthMap,v,0.).r));
            base=mix(base,mix(vec3(.016807376,.004776953,.009134059),lanternFog,fog),coverage);
        }
    }
    // main.js fadeTrestle at the crossing. Three draws the character
    // shadows first, then the translucent span, then the lantern sprites.
    if(hasTrestle!=0) {
        vec4 deck=texture(trestle,v);
        base=base*(1.-deck.a)+deck.rgb;
    }
    // Add the depth-tested billboard before the lens and bloom taps.
    if(campSprite.w>0.) {
        vec2 delta=(v-campSprite.xy)*vec2(textureSize(texture0,0))/campSprite.w;
        if(dot(delta,delta)<.26 && textureLod(depthMap,v,0.).r>=campSprite.z) {
            vec4 mask=textureLod(campGlow,.5+delta,max(0.,log2(128./campSprite.w)));
            base+=vec3(1.,.152926152,.002428216)*mask.r*mask.a;
        }
    }
    // main.js freezeLights() replaces both original sprite materials
    // with lanternMat. Its additive blend precedes the lens, in linear RGB.
    for(int pair=0;lamps!=0;++pair,lamps>>=1){
        if((lamps&1)==0)continue;
        for(int i=pair*2;i<min(lanternCount,pair*2+2);++i){
            vec4 lamp=lanterns[i];
            vec2 delta=(v-lamp.xy)*vec2(textureSize(texture0,0))/lamp.w;
            if(dot(delta,delta)>.26 || textureLod(depthMap,v,0.).r<lamp.z)continue;
            vec4 mask=textureLod(campGlow,.5+delta,max(0.,log2(128./lamp.w)));
            float fog=smoothstep(48.,65.,mix(nearFar.x,nearFar.y,lamp.z));
            base+=mix(vec3(1.,.242281122,.004776953),lanternFog,fog)*mask.r*mask.a;
        }
    }
    // THREE.Color(0xffdf8e) in the linear scene target.
    return base+(hasDust!=0 ? vec3(1.,.73791041,.27049779)*raw.a : vec3(0.));
}
float scatterVisibility(vec3 q) {
    vec2 size=vec2(textureSize(canyonShadow,0)), at=q.xy*size-.5;
    vec2 f=fract(at), p=floor(at)+.5;
    float a=step(q.z,texture(canyonShadow,p/size).r);
    float b=step(q.z,texture(canyonShadow,(p+vec2(1.,0.))/size).r);
    float c=step(q.z,texture(canyonShadow,(p+vec2(0.,1.))/size).r);
    float d=step(q.z,texture(canyonShadow,(p+vec2(1.))/size).r);
    return mix(mix(a,b,f.x),mix(c,d,f.x),f.y);
}
float eyeDepth(float depth) {
    if (basinView==1) return mix(nearFar.x,nearFar.y,depth);
    return nearFar.x*nearFar.y/(nearFar.y-depth*(nearFar.y-nearFar.x));
}
uniform float fogStart;
uniform float focusDistance;
uniform int fogEnabled;
uniform int artEnabled;
uniform int visualStyle;
uniform float sandstorm;
uniform float weatherTime;
uniform mat4 inverseViewProjection;
out vec4 finalColor;
float luminance(vec3 c) { return dot(c,vec3(.299,.587,.114)); }
float dustHash(vec2 p) {
    vec3 q=fract(vec3(p.xyx)*.1031);
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float dustNoise(vec2 p) {
    vec2 cell=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(dustHash(cell),dustHash(cell+vec2(1.,0.)),f.x),
               mix(dustHash(cell+vec2(0.,1.)),dustHash(cell+vec2(1.,1.)),f.x),f.y);
}
vec3 stormColor(vec3 c,vec2 uv) {
    if (sandstorm <= 0.) return c;
    float depth=texture(depthMap,uv).r;
    float eye=eyeDepth(depth);
    vec4 world=inverseViewProjection*vec4(uv*2.-1.,depth*2.-1.,1.);
    vec2 p=world.xz/world.w-vec2(7.5,2.4)*weatherTime;
    // Two scales of advected dust give broad gusts and broken, softer edges.
    float billow=dustNoise(p*.045)*.7+dustNoise(p*.12+17.)*.3;
    float gust=.88+.12*sin(weatherTime*.65);
    float opticalDepth=max(eye-fogStart*.45,0.)*.025*(.65+billow)*gust;
    float haze=min(.82,1.-exp(-opticalDepth))*sandstorm;
    vec3 dust=mix(vec3(.58,.47,.34),vec3(.76,.65,.48),billow);
    c=mix(c,dust,haze);
    // Fine suspended grit stays restrained and never touches UI rendered afterward.
    float grit=dustHash(gl_FragCoord.xy+floor(weatherTime*24.)*vec2(37.,11.))-.5;
    return c+grit*.014*sandstorm;
}
vec3 antialias(vec2 uv) {
    vec3 center = texture(texture0,uv).rgb;
    float nw = luminance(texture(texture0,uv+texel*vec2(-1.,-1.)).rgb);
    float ne = luminance(texture(texture0,uv+texel*vec2( 1.,-1.)).rgb);
    float sw = luminance(texture(texture0,uv+texel*vec2(-1., 1.)).rgb);
    float se = luminance(texture(texture0,uv+texel*vec2( 1., 1.)).rgb);
    float middle = luminance(center);
    float low = min(middle,min(min(nw,ne),min(sw,se)));
    float high = max(middle,max(max(nw,ne),max(sw,se)));
    if (high-low < max(.025,high*.10)) return center;
    vec2 direction = vec2(-(nw+ne-sw-se),nw+sw-ne-se);
    float reduce = max((nw+ne+sw+se)*.03125,.0078125);
    direction = clamp(direction/(min(abs(direction.x),abs(direction.y))+reduce),-6.,6.)*texel;
    vec3 a = (texture(texture0,uv-direction/6.).rgb + texture(texture0,uv+direction/6.).rgb)*.5;
    vec3 b = a*.5 + (texture(texture0,uv-direction*.5).rgb + texture(texture0,uv+direction*.5).rgb)*.25;
    float result = luminance(b);
    return result < low || result > high ? a : b;
}
float inkDepth(vec2 uv) {
    float d = texture(depthMap,uv).r;
    return eyeDepth(d);
}
float canyonOcclusion(float separation) {
    return smoothstep(.07,.38,separation)*(1.-smoothstep(.47,2.,separation));
}
float inkEdge(vec2 uv, float radius) {
    float center = inkDepth(uv);
    float left = inkDepth(uv-vec2(texel.x,0.)*radius);
    float right = inkDepth(uv+vec2(texel.x,0.)*radius);
    float up = inkDepth(uv+vec2(0.,texel.y)*radius);
    float down = inkDepth(uv-vec2(0.,texel.y)*radius);
    // Second differences ignore the steady depth gradient of sloping ground.
    // Texture swatches and transparent dust do not create spurious ink lines.
    float crease = max(abs(left+right-2.*center),abs(up+down-2.*center));
    return smoothstep(.002,.007,crease/max(center,1.));
}
float hatchLine(float phase) {
    // Derivative filtering keeps thin print lines stable at every window size.
    float line = abs(fract(phase)-.5);
    float aa = max(fwidth(phase),.02);
    return 1.-smoothstep(.07,.07+aa,line);
}
vec3 paintedSurface(vec2 uv) {
    vec3 center = antialias(uv);
    float depth = inkDepth(uv);
    vec3 sum = center*2.;
    float total = 2.;
    // A small edge-aware filter joins texture detail into color patches without
    // smearing a character, roof edge or foreground rock into the background.
    for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) {
        if (x==0 && y==0) continue;
        vec2 p = uv+vec2(x,y)*texel*1.8;
        vec3 sampleColor = texture(texture0,p).rgb;
        vec3 delta = sampleColor-center;
        float separation = abs(inkDepth(p)-depth)/max(depth,1.);
        float weight = exp(-dot(delta,delta)*24.) *
                       (1.-smoothstep(.001,.006,separation));
        sum += sampleColor*weight;
        total += weight;
    }
    return mix(center,sum/total,.68);
}
float orderedDither(vec2 pixel) {
    const float bayer[16] = float[16](0.,8.,2.,10.,12.,4.,14.,6.,3.,11.,1.,9.,15.,7.,13.,5.);
    ivec2 cell = ivec2(mod(pixel,4.));
    return (bayer[cell.y*4+cell.x]+.5)/16.-.5;
}
// Additional treatments share the same world render and depth; none changes
// scene assets or UI. IDs 7..16 are defined in core/VisualStyle.hpp.
vec3 paperColor(vec2 paper) {
    float tooth = dustNoise(paper*.42)-.5;
    float fibre = dustNoise(paper*vec2(.09,.7))-.5;
    return vec3(.96,.937,.87)*(1.+tooth*.023+fibre*.011);
}
float colorEdge(vec2 uv) {
    float center = luminance(texture(texture0,uv).rgb);
    float laplace = 0.;
    for (int i=0;i<4;++i) {
        float angle = float(i)*1.5707963;
        laplace += luminance(texture(texture0,uv+vec2(cos(angle),sin(angle))*texel*1.6).rgb)-center;
    }
    return smoothstep(.06,.28,abs(laplace));
}
vec3 distanceWash(vec3 c, vec2 uv, vec3 color, float amount) {
    if (fogEnabled == 0) return c;
    float fade = amount*(1.-exp(-max(inkDepth(uv)-fogStart,0.)/48.));
    return mix(c,color,fade);
}
vec3 matteFocus(vec2 uv, float depth) {
    vec3 center = antialias(uv);
    // Keep the camera's subject sharp. A restrained lens cue is strongest at
    // close inspection, never the broad screen-space blur of a tilt-shift mask.
    float defocus = fogEnabled == 0 ? 0. :
        smoothstep(.12,.65,abs(depth-focusDistance)/max(focusDistance,1.))*.65;
    vec3 sum = center*2.;
    float total = 2.;
    for (int i=0;i<8;++i) {
        float angle = float(i)*.78539816;
        vec2 p = uv+vec2(cos(angle),sin(angle))*texel*defocus*3.;
        float weight = 1.-smoothstep(.02,.10,abs(inkDepth(p)-depth)/max(depth,1.));
        sum += texture(texture0,p).rgb*weight;
        total += weight;
    }
    return sum/total;
}
float miniatureContact(vec2 uv, float depth) {
    // Symmetric depth pairs cancel a plane's slope. Avoid per-pixel depth
    // derivatives: depth quantization multiplied by the radius speckles distant
    // ground, even when its actual surface is perfectly flat.
    float occlusion = 0.;
    float radius = clamp(7./(texel.y*1000.),3.,15.);
    for (int i=0;i<4;++i) {
        float angle = float(i)*.78539816;
        vec2 offset = vec2(cos(angle),sin(angle))*radius*texel;
        float forwardDepth = inkDepth(uv+offset);
        float backDepth = inkDepth(uv-offset);
        float crease = depth-(forwardDepth+backDepth)*.5;
        float separation = max(abs(depth-forwardDepth),abs(depth-backDepth));
        occlusion += smoothstep(.10,.65,crease) *
                     (1.-smoothstep(1.,3.,separation));
    }
    return 1.-occlusion/4.*.48;
}
vec3 newStyle(vec2 uv) {
    vec2 paper = gl_FragCoord.xy;
    if (visualStyle == 16) {
        vec3 c = max(antialias(uv),vec3(0.));
        float light = luminance(c);
        // Keep the diffuse facets crisp. No ink, paper grain, bloom or lens blur.
        // Neutral umber shadows replace the original plum fill; highlights are
        // warm without putting a sepia wash over the whole scene.
        c *= mix(vec3(.965,.985,.96),vec3(1.045,1.015,.945),smoothstep(.22,.85,light));
        c = mix(vec3(luminance(c)),c,.94);
        c /= 1.+max(c-.73,vec3(0.))*.80;
        c *= miniatureContact(uv,inkDepth(uv));
        return distanceWash(c,uv,vec3(.48,.49,.43),.065);
    }
    if (visualStyle == 7) {
        vec3 surface = antialias(uv)*1.12;
        float tone = luminance(surface);
        float wobble = (dustNoise(paper*.035)-.5)*.6;
        float cut = hatchLine(dot(paper,vec2(.052,.088))+wobble);
        float gouge = cut*smoothstep(.11,.42,tone)*(1.-smoothstep(.50,.76,tone));
        vec3 stock = vec3(.94,.86,.67), black = vec3(.09,.115,.135), ochre = vec3(.66,.34,.18);
        // Three base printing inks with cream gouges through the darker blocks.
        vec3 c = mix(black,ochre,smoothstep(.27,.30,tone));
        c = mix(c,stock,smoothstep(.63,.66,tone));
        c = mix(c,stock,gouge*.87);
        c = mix(c,black,inkEdge(uv,1.4)*.90);
        float dryPrint = smoothstep(.82,.94,dustNoise(paper*.5));
        c = mix(c,stock,dryPrint*.22);
        return c*(1.+(dustHash(paper)-.5)*.02);
    }
    if (visualStyle == 8) {
        vec3 surface = paintedSurface(uv)*1.03;
        surface /= 1.+max(surface-.78,vec3(0.))*.6;
        vec3 stock = paperColor(paper);
        float wash = dustNoise(paper*.013)*.6+dustNoise(paper*.047)*.4;
        vec3 c = mix(stock,surface,.70+wash*.13);
        c = mix(c,c*vec3(.88,.97,1.07), (1.-smoothstep(.2,.7,luminance(surface)))*.22);
        // Pigment pools at visible geometry and color boundaries; paper remains
        // beneath translucent washes rather than a blur over the finished frame.
        float pooling = max(inkEdge(uv,1.2)*.65,colorEdge(uv)*.55);
        c *= 1.-pooling*(.10+wash*.12);
        c += (dustNoise(paper*.6)-.5)*.018;
        return distanceWash(c,uv,stock,.35);
    }
    if (visualStyle == 9) {
        vec3 surface = paintedSurface(uv)*1.07;
        surface /= 1.+max(surface-.78,vec3(0.))*.6;
        vec3 stock = paperColor(paper);
        vec3 pigment = clamp(vec3(1.)-surface,0.,1.);
        float wobble = (dustNoise(paper*.037)-.5)*.80;
        float shade = 1.-luminance(surface);
        // Stroke density follows shade; the pigment keeps the local surface hue.
        // Shared color strokes avoid RGB crosshatching that reads as moire.
        float stroke = hatchLine(dot(paper,vec2(.085,.12))+wobble);
        stroke += hatchLine(dot(paper,vec2(-.095,.07))-wobble)*smoothstep(.24,.70,shade)*.65;
        stroke *= .45+.55*dustNoise(paper*vec2(.14,.033));
        vec3 c = stock*(1.-pigment*(.76+stroke*.27));
        float graphite = max(inkEdge(uv,.9)*.65,colorEdge(uv)*.24);
        c = mix(c,c*.47,graphite);
        c *= 1.+(dustNoise(paper*.7)-.5)*.055;
        return distanceWash(c,uv,stock,.18);
    }
    if (visualStyle == 10) {
        float tone = luminance(paintedSurface(uv)*1.10);
        vec3 stock = paperColor(paper);
        float stain = dustNoise(paper*.019)*.65+dustNoise(paper*.083)*.35;
        float ink = pow(1.-smoothstep(.06,.99,tone),1.12);
        ink = clamp(ink*(.89+stain*.26),0.,1.);
        ink = max(ink,inkEdge(uv,1.15)*(.42+ink*.4));
        // Soft brush washes retain a wide range of grays, unlike the binary print.
        vec3 c = mix(stock,vec3(.07,.095,.105),ink);
        c *= 1.+(dustNoise(paper*.45)-.5)*.018;
        return distanceWash(c,uv,stock,.26);
    }
    if (visualStyle == 11) {
        float depth = inkDepth(uv);
        vec3 c = matteFocus(uv,depth)*1.04;
        c = mix(vec3(luminance(c)),c,.92);
        c /= 1.+max(c-.76,vec3(0.))*.65;
        c *= miniatureContact(uv,depth);
        // Matte clay/paint tooth stays tiny; depth and lighting sell the scale.
        c *= 1.+(dustNoise(paper*.42)-.5)*.009;
        return distanceWash(c,uv,vec3(.68,.72,.73),.12);
    }
    if (visualStyle == 12) {
        vec3 surface = max(antialias(uv)*1.18,vec3(0.));
        float tone = luminance(surface);
        vec3 c = mix(vec3(tone),surface,.78);
        c *= mix(vec3(.79,.92,1.07),vec3(1.08,1.025,.88),smoothstep(.12,.75,tone));
        c = max(c-vec3(.016),vec3(0.));
        c /= 1.+max(c-.76,vec3(0.))*.72;
        // Gentle photographic shoulder, sun-bleached color and fine stable grain.
        c += (dustHash(paper)-.5)*.012;
        c *= 1.-smoothstep(.32,.82,length(uv-.5))*.13;
)GLSL"
R"GLSL(        return distanceWash(c,uv,vec3(.68,.66,.58),.18);
    }
    if (visualStyle == 13) {
        float block = max(1.,floor(1./texel.y/360.));
        vec2 pixel = floor(uv/(texel*block));
        vec2 p = (pixel+.5)*texel*block;
        vec3 c = texture(texture0,p).rgb;
        vec3 bleed = (texture(texture0,p+vec2(texel.x*block,0.)).rgb+
                      texture(texture0,p-vec2(texel.x*block,0.)).rgb)*.5;
        c = mix(c,bleed,.14)*1.19;
        c = mix(vec3(luminance(c)),c,1.16);
        c = max(c,vec3(0.));
        c /= 1.+max(c-.82,vec3(0.))*.5;
        c = floor(clamp(c,0.,1.)*31.+.5+orderedDither(pixel)*.5)/31.;
        // Fixed scanlines and RGB phosphors: no time flicker, screen warp or
        // moving aim coordinates. At low resolution reduce the mask's strength.
        // Align the wave to pixel centers: an unshifted cosine sampled at
        // half-pixels vanishes for two-pixel scanlines.
        float scan = .93+.07*cos((paper.y-.5)/max(block,2.)*6.2831853);
        float stripe = mod(floor(paper.x),3.);
        vec3 mask = stripe < 1. ? vec3(1.,.91,.91) : stripe < 2. ? vec3(.91,1.,.91) : vec3(.91,.91,1.);
        c *= scan*mix(vec3(1.),mask,clamp(block*.4,0.,1.));
        c *= 1.-smoothstep(.25,.79,length(uv-.5))*.15;
        return distanceWash(c,uv,vec3(.46,.48,.62),.14);
    }
    if (visualStyle == 14) {
        // Spectral frontier: cold low-saturation scenery, luminous contour rims and
        // warm saturated accents. Color selection is not a per-object lantern mask.
        vec3 surface = antialias(uv)*1.04;
        float tone = luminance(surface);
        vec3 c = mix(vec3(tone),surface,.18)*vec3(.67,.91,1.06);
        c = c/(1.+max(c-.68,vec3(0.))*.65)+vec3(.015,.025,.038);
        float warmth = smoothstep(.10,.28,surface.r-max(surface.g,surface.b));
        float saturation = (max(surface.r,max(surface.g,surface.b))-min(surface.r,min(surface.g,surface.b)))/max(tone,.01);
        float accent = warmth*smoothstep(.65,1.05,saturation);
        c = mix(c,surface*vec3(1.07,.95,.80),accent*.74);
        float rim = inkEdge(uv,1.05);
        float halo = inkEdge(uv,2.4)*.035;
        c += vec3(.26,.72,.78)*(rim*.24+halo)*(1.-accent*.7);
        c = distanceWash(c,uv,vec3(.27,.41,.48),.24);
        c *= 1.-smoothstep(.32,.80,length(uv-.5))*.10;
        return c;
    }
    // Sumi-e adventure: painted color fields and irregular brush contours, with
    // vermilion/jade accents. An original rendering treatment, no borrowed art.
    vec3 surface = paintedSurface(uv)*1.11;
    float light = luminance(surface);
    vec3 c = mix(vec3(light),surface,1.28);
    float shadow = 1.-smoothstep(.16,.63,light);
    c = mix(c,c*vec3(.89,.85,1.06)+vec3(.045,.019,.042),shadow*.45);
    c *= mix(vec3(1.),vec3(1.08,1.025,.90),smoothstep(.38,.88,light));
    // Redistribute existing pigment, while keeping terrain and characters legible.
    float green = smoothstep(.015,.12,surface.g-max(surface.r,surface.b));
    float red = smoothstep(.12,.32,surface.r-max(surface.g,surface.b));
    c = mix(c,vec3(.18,.57,.40)*(.62+light*.7),green*.62);
    c = mix(c,vec3(.80,.19,.105)*(.65+light*.60),red*.40);
    c = max(c,vec3(0.));
    c /= 1.+max(c-.79,vec3(0.))*.61;
    vec3 stock = paperColor(paper);
    c = mix(c,stock,smoothstep(.66,1.05,light)*.13);
    float brush = dustNoise(paper*.035)*.65+dustNoise(paper*.12)*.35;
    float contour = inkEdge(uv,1.55+brush*.85);
    float bleed = inkEdge(uv,3.)*.12;
    vec3 ink = mix(vec3(.055,.035,.065),vec3(.18,.085,.065),smoothstep(.4,.86,light));
    // A little uneven coverage resembles a loaded brush; no uniform hatch grid.
    c = mix(c,ink,clamp(contour*(.84+brush*.16)+bleed,0.,1.));
    c *= 1.+(dustNoise(paper*.31)-.5)*.025;
    return distanceWash(c,uv,stock,.22);

}
void main() {
    vec2 uv = fragTexCoord;
    if (visualStyle >= 7 && visualStyle <= 16) {
        finalColor = vec4(clamp(stormColor(newStyle(uv),uv),0.,1.),1.);
        return;
    }
    if (visualStyle == 4) {
        vec3 surface = antialias(uv)*1.07;
        float grain = dustHash(gl_FragCoord.xy)-.5;
        float tone = pow(clamp(luminance(surface),0.,1.),.88)+grain*.018;
        // Six printing inks, rather than tinting the existing image sepia.
        vec3 c = tone < .17 ? vec3(.105,.095,.12) :
                 tone < .31 ? vec3(.28,.16,.14) :
                 tone < .46 ? vec3(.49,.29,.20) :
                 tone < .62 ? vec3(.69,.46,.26) :
                 tone < .80 ? vec3(.80,.65,.44) : vec3(.94,.86,.70);
        c = mix(c,vec3(.105,.095,.12),inkEdge(uv,1.)*.78);
        float fibre = dustNoise(gl_FragCoord.xy*vec2(.23,.075))-.5;
        c *= 1.+grain*.030+fibre*.025;
        finalColor = vec4(clamp(stormColor(c,uv),0.,1.),1.);
        return;
    }
    if (visualStyle == 5) {
        vec3 surface = max(antialias(uv)*1.10,vec3(0.));
        float light = luminance(surface);
        float mono = .018+.96*smoothstep(.065,.88,light);
        vec3 c = vec3(mono)*mix(vec3(.95,.98,1.035),vec3(1.025,1.01,.975),mono);
        float high = max(surface.r,max(surface.g,surface.b));
        float low = min(surface.r,min(surface.g,surface.b));
        float saturation = (high-low)/max(high,.001);
        // Selective saturated warm accents and turquoise navigation cues.
        float warm = smoothstep(.09,.23,surface.r-max(surface.g,surface.b));
        float turquoise = smoothstep(.12,.28,min(surface.g,surface.b)-surface.r);
        float accent = max(warm,turquoise)*smoothstep(.48,.72,saturation)*smoothstep(.10,.28,high);
        vec3 color = surface/(1.+max(surface-.80,vec3(0.))*.55);
        c = mix(c,color,accent*.70);
        if (fogEnabled != 0) {
            float fog = .16*(1.-exp(-max(inkDepth(uv)-fogStart,0.)/50.));
            c = mix(c,vec3(.49,.50,.52),fog);
        }
        c += (dustHash(gl_FragCoord.xy)-.5)*.009;
        c *= 1.-smoothstep(.30,.78,length(uv-.5))*.15;
        finalColor = vec4(clamp(stormColor(c,uv),0.,1.),1.);
        return;
    }
    if (visualStyle == 6) {
        // Integer-sized blocks keep the world pixels crisp at any window size.
        // UI is still drawn at full resolution after this world-only pass.
        float block = max(1.,floor(1./texel.y/300.));
        vec2 pixel = floor(uv/(texel*block));
        vec2 sampleUV = (pixel+.5)*texel*block;
        vec3 c = max(texture(texture0,sampleUV).rgb*1.08,vec3(0.));
        c /= 1.+max(c-.78,vec3(0.))*.55;
        if (fogEnabled != 0) {
            float fog = .18*(1.-exp(-max(inkDepth(sampleUV)-fogStart,0.)/45.));
            c = mix(c,vec3(.66,.62,.69),fog);
        }
        c = floor(clamp(c,0.,1.)*15.+.5+orderedDither(pixel))/15.;
        finalColor = vec4(clamp(stormColor(c,sampleUV),0.,1.),1.);
        return;
    }
    if (visualStyle == 2) {
        vec3 c = antialias(uv)*1.09;
        float light = luminance(c);
        c *= mix(vec3(.95,.94,1.04),vec3(1.035,1.005,.94),smoothstep(.25,.80,light));
        c = mix(vec3(luminance(c)),c,1.06);
        c = max(c,vec3(0.));
        c /= 1.+max(c-.80,vec3(0.))*.55;
        // Screen-anchored print texture is intentional: neither paper nor
        // hatching animates with frame time, including when the game is paused.
        vec2 paper = gl_FragCoord.xy;
        float wobble = dustNoise(paper*.022)*.22;
        float hatch = hatchLine(dot(paper,vec2(.083,.061))+wobble) *
                      (1.-smoothstep(.19,.43,light));
        hatch += hatchLine(dot(paper,vec2(-.074,.069))+wobble) *
                 (1.-smoothstep(.10,.24,light))*.7;
        c *= 1.-hatch*.24;
        c = mix(c,vec3(.065,.050,.067),inkEdge(uv,1.25)*.88);
        c *= 1.+(dustHash(paper)-.5)*.024+(dustNoise(paper*.18)-.5)*.015;
        if (fogEnabled != 0) {
            float fog = .14*(1.-exp(-max(inkDepth(uv)-fogStart,0.)/50.));
            c = mix(c,vec3(.73,.67,.64),fog);
        }
        c *= 1.-smoothstep(.35,.78,length(uv-.5))*.05;
        finalColor = vec4(clamp(stormColor(c,uv),0.,1.),1.);
        return;
    }
    if (visualStyle == 3) {
        vec3 c = paintedSurface(uv)*1.05;
        float light = luminance(c);
        float shadow = 1.-smoothstep(.12,.64,light);
        c = mix(c,c*vec3(.85,.96,1.12)+vec3(.022,.022,.038),shadow*.65);
        c *= mix(vec3(1.),vec3(1.045,1.015,.945),smoothstep(.40,.95,light));
        c = mix(vec3(luminance(c)),c,.88);
        c = max(c,vec3(0.));
        c /= 1.+max(c-.76,vec3(0.))*.65;
        // Gentle tonal clustering and a faint static pigment texture, without ink.
        vec3 tones = c*14.;
        c = mix(c,(floor(tones)+smoothstep(.20,.80,fract(tones)))/14.,.28);
        c += (dustNoise(gl_FragCoord.xy*.32)-.5)*.008;
        if (fogEnabled != 0) {
            float fog = .25*(1.-exp(-max(inkDepth(uv)-fogStart,0.)/55.));
            c = mix(c,vec3(.65,.69,.73),fog);
        }
        c *= 1.-smoothstep(.38,.80,length(uv-.5))*.035;
        finalColor = vec4(clamp(stormColor(c,uv),0.,1.),1.);
        return;
    }
    if (visualStyle == 1) {
        vec3 c = antialias(uv);
        // Preserve the Western palette while keeping the light bands crisp.
        c *= 1.08;
        c = mix(vec3(luminance(c)),c,1.10);
        c = max(c,vec3(0.));
        c /= 1.+max(c-.82,vec3(0.))*.45;
        c = mix(c,vec3(.10,.075,.12),inkEdge(uv,1.)*.72);
        if (fogEnabled != 0) {
            float fog = .13*(1.-exp(-max(inkDepth(uv)-fogStart,0.)/45.));
            c = mix(c,vec3(.68,.61,.67),fog);
        }
        c *= 1.-smoothstep(.35,.78,length(uv-.5))*.06;
        finalColor = vec4(clamp(stormColor(c,uv),0.,1.),1.);
        return;
    }
    if (artEnabled != 0) {
        vec3 c=antialias(uv)+texture(bloomMap,uv).rgb*.07;
        c*=1.04;
        c=max(c,vec3(0.));
        c/=1.+max(c-.80,vec3(0.))*.45;
        if (fogEnabled != 0) {
            float depth=texture(depthMap,uv).r;
            float eye=eyeDepth(depth);
            float haze=.28*(1.-exp(-max(eye-fogStart,0.)/65.));
            c=mix(c,vec3(.64,.66,.65),haze);
        }
        float grain=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5;
        c+=grain*.0025;
        c*=1.-smoothstep(.35,.75,length(uv-.5))*.06;
        finalColor=vec4(clamp(stormColor(c,uv),0.,1.),1.);
        return;
    }
    if (basinView!=0) {
        // The canyon lens serves both orthographic expeditions and perspective
        // hubs. Perspective rays diverge and need the homogeneous divide.
        float depth=texture(depthMap,uv).r;
        vec4 point=inverseViewProjection*vec4(uv*2.-1.,depth*2.-1.,1.);
        vec3 pos=point.xyz;
        vec3 ray=normalize(inverseViewProjection[2].xyz);
        if (basinView==2) {
            vec4 nearPoint=inverseViewProjection*vec4(uv*2.-1.,-1.,1.);
            pos/=point.w;
            ray=normalize(pos-nearPoint.xyz/nearPoint.w);
        }
        float noise=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005837))));
        vec2 ratio=vec2(texel.x/texel.y,1.);
        float coc=smoothstep(.29,.54,abs(uv.y-.51))*.17;
        float center=eyeDepth(depth),ao=0.;
        const float radius=.022, depthScale=150./149.9;
        // Keep the original shading of the local plane. A distant silhouette
        // cutting into that plane must not erase it and stamp a bright copy.
        vec2 slope=vec2(dFdx(center),dFdy(center))/texel*radius*depthScale;
        // In the orthographic view, one screen height spans two NDC units.
        // Keep contact shadows within their reach at the reference 21.6-unit
        // framing, even when the player zooms out to survey an entire floor.
        float reach=basinView==1 ? min(1.,21.6/(2.*length(inverseViewProjection[1].xyz))) : 1.;
        // Rotate only the contact probes per pixel. Fixed offsets repeat the
        // outline of the legs. A time-independent angle avoids flicker.
        float turn=6.2831853*noise;
        mat2 spin=mat2(cos(turn),sin(turn),-sin(turn),cos(turn));
        int lamps=lanternMask(uv);
        vec3 c=basinLinear(uv,lamps),glow=vec3(0.);
        for(int i=0;i<12;i++){
            float a=float(i)*2.39996;
            vec2 disk=vec2(cos(a),sin(a))*sqrt((float(i)+.5)/12.);
            vec2 tap=disk*ratio;
            if(coc>.03)c+=basinLinear(uv+tap*.012*coc,lamps);
            glow+=max(vec3(0.),basinLinear(uv+tap*.025,lamps)-.68);
            vec2 probe=(spin*disk)*ratio*reach;
            float diff=(center-inkDepth(uv+probe*radius))*depthScale;
            ao+=canyonOcclusion(-dot(slope,tap))
                +max(0.,canyonOcclusion(diff)-canyonOcclusion(-dot(slope,probe)));
        }
        c/=coc>.03?13.:1.;
        c*=1.-min(.47,ao*.09);
        float scatter=0.;
        for(int i=0;i<16;i++){
            vec3 sampleAt=pos-ray*(float(i)+noise)*.56;
            vec3 q=(canyonProjection*vec4(sampleAt,1.)).xyz*.5+.5;
            float haze=.61+.21*sin(sampleAt.x*1.3+sampleAt.z*.68-weatherTime*.39)
                       +.18*cos(.71*sampleAt.x+weatherTime*.61);
            scatter+=scatterVisibility(q)*haze*(1.-smoothstep(.2,7.,sampleAt.y));
        }
        c+=glow*.038;
        float dusk=dot(canyonSun,vec3(.37,.4,.23));
        float veil=pow(max(0.,1.-length((uv-vec2(.12,1.06))*.92)),3.);
        c+=canyonSun*vec3(1.,.79,.61)*(scatter*.003+veil*.07)*dusk;
        c+=vec3(.008,.015,.037)*(1.-smoothstep(.02,.4,c.r));
        c*=.78;
        c=(c*(2.51*c+.03))/(c*(2.43*c+.59)+.14);
        c=mix(vec3(dot(c,vec3(.299,.587,.114))),c,.94);
        c+=vec3(.007,.005,.009)+(noise-.5)*.009;
        c=mix(1.055*pow(max(c,vec3(0.)),vec3(1./2.4))-.055,12.92*c,lessThanEqual(c,vec3(.0031308)));
        finalColor=vec4(clamp(stormColor(c,uv),0.,1.),1.);
        return;
    }
    // A small cross filter softens fine detail without defocusing the character or cover edges.
    vec2 blurStep = texel*1.25;
    vec3 soft = texture(texture0,uv).rgb*.4;
    soft += (texture(texture0,uv+vec2(blurStep.x,0.)).rgb +
             texture(texture0,uv-vec2(blurStep.x,0.)).rgb +
             texture(texture0,uv+vec2(0.,blurStep.y)).rgb +
             texture(texture0,uv-vec2(0.,blurStep.y)).rgb)*.15;
    vec3 c = mix(antialias(uv),soft,.22) + texture(bloomMap,uv).rgb*.42;
    c *= 1.10;
    float luma = luminance(c);
    // Reference palette: lifted plum shadows, saturated amber mids, creamy gold highlights.
    float shade = 1.-smoothstep(.10,.65,luma);
    c += vec3(.10,.025,.16)*shade*.65;
    c *= mix(vec3(.98,.94,1.08),vec3(1.07,1.015,.94),smoothstep(.25,.80,luma));
    c = mix(vec3(luminance(c)),c,1.16);
    // A soft highlight shoulder retains the color of bright sand and pale roof tiles.
    c = max(c,vec3(0.));
    c /= 1.+max(c-.72,vec3(0.))*.60;
    if (fogEnabled != 0) {
        float depth = texture(depthMap,uv).r;
        float eyeDistance = nearFar.x*nearFar.y / (nearFar.y-depth*(nearFar.y-nearFar.x));
        float fog = .18*(1.-exp(-max(eyeDistance-fogStart,0.)/32.));
        c = mix(c,vec3(.68,.58,.64),fog);
    }
    float vignette = smoothstep(.24,.72,length(uv-.5))*.16;
    c = mix(c,c*vec3(.82,.76,.92)+vec3(.025,.008,.04),vignette);
    finalColor = vec4(clamp(stormColor(c,uv),0.,1.),1.);
}
)GLSL";
RenderTexture2D target(int width, int height, bool depth) {
    RenderTexture2D result{};
    result.id = rlLoadFramebuffer();
    if (!result.id)
        return result;
    const int format = worldColorFormat();
    result.texture = {rlLoadTexture(nullptr, width, height, format, 1), width, height, 1, format};
    if (depth) {
        result.depth = {loadDepthTexture(width, height), width, height, 1, 0};
        rlFramebufferAttach(result.id, result.depth.id, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_TEXTURE2D, 0);
    }
    rlFramebufferAttach(result.id, result.texture.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D,
                        0);
    if (!result.texture.id || (depth && !result.depth.id) || !rlFramebufferComplete(result.id)) {
        UnloadRenderTexture(result);
        return {};
    }
    SetTextureFilter(result.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(result.texture, TEXTURE_WRAP_CLAMP);
    return result;
}
// canyon.js requests two samples. Chrome on the desktop GPU grants two,
// while SwiftShader rounds up to four. Resolve the actual allocation.
// rlgl exposes the blit and attachment APIs but only single-sample allocation.
void releaseSamples(RenderTexture2D &target,bool sampled) {
    if (target.texture.id) {
        if(sampled) glDeleteTextures(1,&target.texture.id);
        else glDeleteRenderbuffers(1,&target.texture.id);
    }
    if (target.id) rlUnloadFramebuffer(target.id); // also releases the depth attachment
    target={};
}
RenderTexture2D basinSamples(RenderTexture2D scene,Shader &resolve,int &count) {
    auto width=scene.texture.width,height=scene.texture.height;
    int limit=0;
    glGetIntegerv(GL_MAX_SAMPLES,&limit);
    if(limit<2)return {};
    constexpr int samples=2;
    RenderTexture2D result{};
    result.id=rlLoadFramebuffer();
    if (!result.id) return {};
    auto attach=[&](unsigned format,int slot) {
        unsigned id=0;
        glGenRenderbuffers(1,&id);
        glBindRenderbuffer(GL_RENDERBUFFER,id);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER,samples,format,width,height);
        glBindRenderbuffer(GL_RENDERBUFFER,0);
        rlFramebufferAttach(result.id,id,slot,RL_ATTACHMENT_RENDERBUFFER,0);
        return Texture2D{id,width,height,1,0};
    };
    const bool hdr=scene.texture.format==PIXELFORMAT_UNCOMPRESSED_R16G16B16A16;
    result.depth=attach(GL_DEPTH_COMPONENT24,RL_ATTACHMENT_DEPTH);
#ifndef __EMSCRIPTEN__
    if(hdr && glTexImage2DMultisample) {
        // Drivers can round requested samples up. Match the
        // actual depth storage shared with the deck and contact layers.
        glBindRenderbuffer(GL_RENDERBUFFER,result.depth.id);
        glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_SAMPLES,&count);
        glBindRenderbuffer(GL_RENDERBUFFER,0);
        if(count>0) {
            unsigned id=0;
            glGenTextures(1,&id);
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,id);
            glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE,count,GL_RGBA16F,width,height,GL_TRUE);
            glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,0);
            glBindFramebuffer(GL_FRAMEBUFFER,result.id);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D_MULTISAMPLE,id,0);
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            if(id && rlFramebufferComplete(result.id))resolve=loadWorldShader(nullptr,LightResolve);
            if(resolve.id && resolve.id!=rlGetShaderIdDefault()) {
                result.texture={id,width,height,1,scene.texture.format};
                SetShaderValue(resolve,GetShaderLocation(resolve,"count"),&count,SHADER_UNIFORM_INT);
                return result;
            }
            glDeleteTextures(1,&id);
            resolve={};
            count=0;
            TraceLog(LOG_WARNING,"CANYON: per-sample light resolve unavailable, using framebuffer blit");
        }
    }
#endif
    result.texture=attach(hdr ? GL_RGBA16F : GL_RGBA8,RL_ATTACHMENT_COLOR_CHANNEL0);
    if (!rlFramebufferComplete(result.id)) {
        releaseSamples(result,false);
        TraceLog(LOG_WARNING,"CANYON: %d-sample target unavailable",samples);
    }
    return result;
}
void screenQuad(Texture2D texture, int width, int height) {
    // Each framebuffer pass flips its input once; all intermediate images stay upright.
    DrawTexturePro(texture, {0, 0, float(texture.width), -float(texture.height)},
                   {0, 0, float(width), float(height)}, {0, 0}, 0, WHITE);
}
} // namespace
PostProcess::~PostProcess() {
    unload();
}
void PostProcess::releaseBasinSamples() {
    contacts_.unload();
    trestle_.unload();
    releaseSamples(basinSamples_,colorSamples_>0);
    colorSamples_=0;
    triedBasinSamples_=false;
    if(lightResolve_.id && lightResolve_.id!=rlGetShaderIdDefault())UnloadShader(lightResolve_);
    lightResolve_={};
}
void PostProcess::unload() {
    releaseBasinSamples();
    for (auto texture : {scene_, bloom_[0], bloom_[1], silhouette_})
        if (texture.id)
            UnloadRenderTexture(texture);
    if(dustArray_)rlUnloadVertexArray(dustArray_);
    if(dustBuffer_)rlUnloadVertexBuffer(dustBuffer_);
    dustArray_=dustBuffer_=0;
    dustCapacity_=0;
    dustPoints_.clear();
    dustCount_=0;
    for (auto shader : {composite_, filter_, silhouetteShader_, outlineShader_, dustShader_, campShader_})
        if (shader.id && shader.id != rlGetShaderIdDefault())
            UnloadShader(shader);
    scene_ = bloom_[0] = bloom_[1] = {};
    composite_ = filter_ = dustShader_ = campShader_ = {};
    silhouette_ = {};
    silhouetteShader_ = outlineShader_ = {};
    width_ = height_ = 0;
    active_ = false;
    outlineAttempted_ = false;
}
void PostProcess::resize(int width, int height) {
    if (width == width_ && height == height_)
        return;
    unload();
    width_ = width;
    height_ = height;
    composite_ = loadWorldShader(nullptr, Composite);
    filter_ = loadWorldShader(nullptr, Filter);
    if (!composite_.id || !filter_.id || composite_.id == rlGetShaderIdDefault() ||
        filter_.id == rlGetShaderIdDefault()) {
        unload();
        width_ = width;
        height_ = height;
        TraceLog(LOG_WARNING, "POST: Shader unavailable; using direct world rendering");
        return;
    }
    scene_ = target(width, height, true);
    bloom_[0] = target(std::max(1, width / 4), std::max(1, height / 4), false);
    bloom_[1] = target(std::max(1, width / 4), std::max(1, height / 4), false);
    if (!ready()) {
        unload();
        width_ = width;
        height_ = height;
        TraceLog(LOG_WARNING, "POST: Framebuffer unavailable; using direct world rendering");
    }
}
void PostProcess::begin(Color background, float focusDistance, bool artPoc, VisualStyle visualStyle, bool basin) {
    basin_=basin;
    perspective_=false;
    contacts_.visible=trestle_.visible=false;
    dustCount_=0;
    campSprite_={};
    campGlow_={};
    basinDepth_={};
    resize(std::max(1, GetRenderWidth()), std::max(1, GetRenderHeight()));
    focusDistance_ = focusDistance;
    artPoc_ = artPoc;
    visualStyle_ = visualStyle;
    sandstorm_ = 0;
    active_ = ready();
    if(active_ && basin_) {
        const int none=0;
        SetShaderValue(composite_,GetShaderLocation(composite_,"lanternCount"),&none,SHADER_UNIFORM_INT);
    }
    if (active_ && basin_ && !triedBasinSamples_) {
        triedBasinSamples_=true;
        basinSamples_=basinSamples(scene_,lightResolve_,colorSamples_);
    }
    if (active_)
        BeginTextureMode(basin_ && basinSamples_.id ? basinSamples_ : scene_);
    ClearBackground(background);
}
void PostProcess::sandstorm(float strength, float time) {
    sandstorm_ = std::clamp(strength, 0.f, 1.f);
    if (sandstorm_ <= 0 && !basin_)
        return;
    weatherTime_ = time;
    perspective_ = rlGetMatrixProjection().m15 == 0;
    inverseViewProjection_ = MatrixInvert(MatrixMultiply(rlGetMatrixModelview(), rlGetMatrixProjection()));
}
void PostProcess::filter(Texture2D source, RenderTexture2D destination, int extract, Vector2 direction) {
    const Vector2 texel{1.0f / source.width, 1.0f / source.height};
    SetShaderValue(filter_, GetShaderLocation(filter_, "texel"), &texel, SHADER_UNIFORM_VEC2);
    SetShaderValue(filter_, GetShaderLocation(filter_, "direction"), &direction, SHADER_UNIFORM_VEC2);
    SetShaderValue(filter_, GetShaderLocation(filter_, "extract"), &extract, SHADER_UNIFORM_INT);
    BeginTextureMode(destination);
    BeginShaderMode(filter_);
    screenQuad(source, destination.texture.width, destination.texture.height);
    EndShaderMode();
    EndTextureMode();
}
bool PostProcess::drawLanterns(std::span<const CanyonLantern> lamps,Texture2D glow,Vector3 fog) {
    if(!active_ || !basin_ || visualStyle_!=VisualStyle::Original || !glow.id)return false;
    // Two sprites per lamp. Four on the deck, six on the stairs,
    // one each on the wagon and tower, and two on the temple.
    std::array<Vector4,36> sprites;
    const auto projection=rlGetMatrixProjection();
    const auto matrix=MatrixMultiply(rlGetMatrixModelview(),projection);
    int count=0;
    for(const auto &lamp:lamps)for(const auto p:lamp.sprites()) {
        const auto v=Vector3Transform({p.x,p.y,p.z},matrix);
        const float size=p.w*height_*.5f*projection.m5;
        if(std::abs(v.z)>1 || std::abs(v.x)>1+size/width_ || std::abs(v.y)>1+size/height_)
            continue;
        if(count==int(sprites.size()))return false;
        sprites[count++]={.5f+.5f*v.x,.5f+.5f*v.y,.5f+.5f*v.z,size};
    }
    if(count) {
        campGlow_=glow;
        SetShaderValue(composite_,GetShaderLocation(composite_,"lanternCount"),&count,SHADER_UNIFORM_INT);
        SetShaderValue(composite_,GetShaderLocation(composite_,"lanternFog"),&fog,SHADER_UNIFORM_VEC3);
        SetShaderValueV(composite_,GetShaderLocation(composite_,"lanterns[0]"),sprites.data(),SHADER_UNIFORM_VEC4,count);
    }
    return true;
}
void PostProcess::drawCamp(const CanyonCamp &camp,Texture2D glow) {
    if(!active_ || !basin_ || !glow.id)return;
    if(!campShader_.id)campShader_=loadWorldShader(nullptr,CampFragment);
    if(!campShader_.id || campShader_.id==rlGetShaderIdDefault())return;
    const auto p=camp.ring;
    const auto projection=rlGetMatrixProjection();
    const auto center=Vector3Transform(camp.glow,MatrixMultiply(rlGetMatrixModelview(),projection));
    campSprite_={.5f+.5f*center.x,.5f+.5f*center.y,.5f+.5f*center.z,camp.halo*height_*.5f*projection.m5};
    campGlow_=glow;
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    rlSetTexture(glow.id);
    rlBegin(RL_QUADS);
    rlColor4ub(0x23,0x0f,0x18,217);
    for(Vector2 uv:std::array<Vector2,4>{{{0,0},{0,1},{1,1},{1,0}}}) {
        rlTexCoord2f(uv.x,uv.y);
        rlVertex3f(p.x+3.5f*(uv.x-.5f),p.y+.012f,p.z+3.5f*(uv.y-.5f));
    }
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    // Batch the source OctahedronGeometry(1) meshes. Depth writes allow
    // the ring, actor, terrain and sparks to occlude each other.
    BeginShaderMode(campShader_);
    rlBegin(RL_TRIANGLES);
    for(size_t i=0;i<camp.sparks.size();++i) {
        const auto &s=camp.sparks[i];
        const float sn=std::sin(s.turn),cs=std::cos(s.turn);
        const auto c=Vector3Add(p,s.position);
        const Vector3 x{cs*s.scale.x,sn*s.scale.x,0},y{-sn*s.scale.y,cs*s.scale.y,0},z{0,0,s.scale.z};
        const Vector3 rim[]{x,y,Vector3Negate(x),Vector3Negate(y)};
        auto emit=[&](Vector3 a){rlVertex3f(c.x+a.x,c.y+a.y,c.z+a.z);};
        rlColor4ub(i%2?255:0,0,0,255);
        for(int j=0;j<4;++j) {
            emit(rim[j]);emit(rim[(j+1)%4]);emit(z);
            emit(rim[(j+1)%4]);emit(rim[j]);emit(Vector3Negate(z));
        }
    }
    rlEnd();
    EndShaderMode();
}
void PostProcess::Layer::unload() {
    // rlUnloadFramebuffer would also delete the depth attachment owned by the scene.
    if(target)glDeleteFramebuffers(1,&target);
    if(resolve)glDeleteFramebuffers(1,&resolve);
    if(samples)glDeleteRenderbuffers(1,&samples);
    if(texture.id)UnloadTexture(texture);
    *this={};
}
bool PostProcess::Layer::begin(const RenderTexture2D &world,bool multisampled,int format) {
    rlDrawRenderBatchActive();
    if(!target) {
        const int width=world.texture.width,height=world.texture.height;
        // Share the actual opaque depth including individual MSAA samples.
        // Coverage has its own channel so dust can still use the scene alpha.
        texture={rlLoadTexture(nullptr,width,height,format,1),width,height,1,format};
        SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(texture,TEXTURE_WRAP_CLAMP);
        glGenFramebuffers(1,&target);
        glBindFramebuffer(GL_FRAMEBUFFER,target);
        if(multisampled) {
            int count=0;
            glBindRenderbuffer(GL_RENDERBUFFER,world.depth.id);
            glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_SAMPLES,&count);
            glGenRenderbuffers(1,&samples);
            glBindRenderbuffer(GL_RENDERBUFFER,samples);
            const auto storage=format==PIXELFORMAT_UNCOMPRESSED_GRAYSCALE ? GL_R8 :
                format==PIXELFORMAT_UNCOMPRESSED_R16G16B16A16 ? GL_RGBA16F : GL_RGBA8;
            glRenderbufferStorageMultisample(GL_RENDERBUFFER,count,storage,width,height);
            glBindRenderbuffer(GL_RENDERBUFFER,0);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,samples);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,world.depth.id);
        } else {
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture.id,0);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,world.depth.id,0);
        }
        bool ready=texture.id && target && glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        if(multisampled) {
            glGenFramebuffers(1,&resolve);
            glBindFramebuffer(GL_FRAMEBUFFER,resolve);
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture.id,0);
            ready=ready && resolve && glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
        }
        glBindFramebuffer(GL_FRAMEBUFFER,world.id);
        if(!ready) {
            TraceLog(LOG_WARNING,"CANYON: transparent layer unavailable (format %d)",format);
            UnloadTexture(texture);
            texture={};
        }
    }
    if(!texture.id)return false;
    glBindFramebuffer(GL_FRAMEBUFFER,target);
    const float zero[4]={};
    glClearBufferfv(GL_COLOR,0,zero);
    return true;
}
void PostProcess::Layer::end(const RenderTexture2D &world) {
    rlDrawRenderBatchActive();
    const int width=world.texture.width,height=world.texture.height;
    if(resolve) {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER,resolve);
        rlBlitFramebuffer(0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT);
    }
    glBindFramebuffer(GL_FRAMEBUFFER,world.id);
    visible=true;
}
bool PostProcess::drawTrestle(const std::function<void()> &draw) {
    if(!active_ || !basin_ || visualStyle_!=VisualStyle::Original)return false;
    const auto &world=basinSamples_.id?basinSamples_:scene_;
    if(!trestle_.begin(world,basinSamples_.id!=0,scene_.texture.format))return false;
    // The occluder pass disables depth writes. Accumulate both premultiplied
    // radiance and total coverage as the planks overlap the supports.
    rlSetBlendMode(RL_BLEND_ALPHA_PREMULTIPLY);
    draw();
    trestle_.end(world);
    rlSetBlendMode(RL_BLEND_ALPHA);
    return true;
}
void PostProcess::drawContacts(std::span<const CanyonContact> contacts,Texture2D soft,Vector3 fog) {
    if(!active_ || !basin_ || visualStyle_!=VisualStyle::Original || !soft.id || contacts.empty())return;
    const auto &world=basinSamples_.id?basinSamples_:scene_;
    if(!contacts_.begin(world,basinSamples_.id!=0,PIXELFORMAT_UNCOMPRESSED_GRAYSCALE))return;
    rlDisableDepthMask();
    rlSetTexture(soft.id);
    rlBegin(RL_QUADS);
    for(const auto &[p,width,opacity]:contacts) {
        const float h=width*.5f,y=p.y;
        rlColor4ub(255,255,255,static_cast<unsigned char>(std::lround(255*.85f*opacity)));
        rlTexCoord2f(0,0);rlVertex3f(p.x-h,y,p.z-h);
        rlTexCoord2f(0,1);rlVertex3f(p.x-h,y,p.z+h);
        rlTexCoord2f(1,1);rlVertex3f(p.x+h,y,p.z+h);
        rlTexCoord2f(1,0);rlVertex3f(p.x+h,y,p.z-h);
    }
    rlEnd();
    rlSetTexture(0);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    contacts_.end(world);
    SetShaderValue(composite_,GetShaderLocation(composite_,"lanternFog"),&fog,SHADER_UNIFORM_VEC3);
}
float PostProcess::dustFloor(const CanyonAppearance &mesh, float x, float z) {
    // Sample the land under the trestle regardless of which layer the player
    // occupies. Ease the wind over a mesa edge instead of snapping up its face.
    auto ground = [&](float at) {
        const float h = mesh.surface.height(at,z);
        if (!mesh.crossing) return h;
        return std::max(h,mesh.crossing->floor({at,0,z},0).value_or(0.f));
    };
    constexpr float step=3.f;
    const float left=step*std::floor(x/step);
    const float t=(x-left)/step;
    return std::lerp(ground(left),ground(left+step),t*t*(3-2*t));
}
void PostProcess::drawDust(const Arena &arena, const Camera3D &camera, double time, Texture2D glow) {
    if(!active_ || !basin_ || !glow.id || !arena.isCanyonJunction())return;
    const auto &mesh=*arena.canyon->basin();
    CanyonDust::collect(CanyonDust::patch(arena.visualSeed),time,camera,float(width_)/height_,
                       [&](float x,float z){return dustFloor(mesh,x,z);},dustPoints_);
    drawDustPoints(dustPoints_,glow);
}
void PostProcess::drawDustPoints(std::span<const Vector4> points, Texture2D glow) {
    if(points.empty())return;
    if(!dustShader_.id) {
        dustShader_=loadWorldShader(DustVertex,DustFragment);
        dustArray_=rlLoadVertexArray();
    }
    if(!dustArray_ || !dustShader_.id || dustShader_.id==rlGetShaderIdDefault())return;
    static_assert(sizeof(Vector4)==4*sizeof(float));
    rlDrawRenderBatchActive();
    if(points.size()>dustCapacity_) {
        if(dustBuffer_)rlUnloadVertexBuffer(dustBuffer_);
        const size_t capacity=std::max(points.size(),2*dustCapacity_);
        dustBuffer_=rlLoadVertexBuffer(nullptr,int(capacity*sizeof(Vector4)),true);
        if(!dustBuffer_) {dustCapacity_=0;return;}
        dustCapacity_=capacity;
        rlEnableVertexArray(dustArray_);
        rlEnableVertexBuffer(dustBuffer_);
        rlSetVertexAttribute(0,4,RL_FLOAT,false,sizeof(Vector4),0);
        rlEnableVertexAttribute(0);
        rlDisableVertexArray();
        rlDisableVertexBuffer();
    }
    rlUpdateVertexBuffer(dustBuffer_,points.data(),int(points.size_bytes()),0);
    rlDisableVertexBuffer();
    rlColorMask(false,false,false,true);
    const float zero[4]={};
    glClearBufferfv(GL_COLOR,0,zero);
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADD_COLORS);
    rlEnableShader(dustShader_.id);
    rlSetUniformMatrix(dustShader_.locs[SHADER_LOC_MATRIX_MVP],
                       MatrixMultiply(rlGetMatrixModelview(),rlGetMatrixProjection()));
    const Vector2 viewport{float(width_),float(height_)};
    rlSetUniform(GetShaderLocation(dustShader_,"viewport"),&viewport,SHADER_UNIFORM_VEC2,1);
    rlActiveTextureSlot(0);
    rlEnableTexture(glow.id);
    rlEnableVertexArray(dustArray_);
#ifndef __EMSCRIPTEN__
    glEnable(GL_PROGRAM_POINT_SIZE);
#endif
    glDrawArrays(GL_POINTS,0,int(points.size()));
#ifndef __EMSCRIPTEN__
    glDisable(GL_PROGRAM_POINT_SIZE);
#endif
    rlDisableVertexArray();
    rlDisableTexture();
    rlDisableShader();
    EndBlendMode();
    rlEnableDepthMask();
    rlColorMask(true,true,true,true);
    dustCount_=int(points.size());
}
void PostProcess::resolveLight() {
#ifndef __EMSCRIPTEN__
    BeginTextureMode(scene_);
    rlDisableColorBlend();
    rlDisableDepthMask();
    rlActiveTextureSlot(0);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,basinSamples_.texture.id);
    BeginShaderMode(lightResolve_);
    DrawRectangle(0,0,width_,height_,WHITE);
    EndShaderMode();
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE,0);
    rlEnableDepthMask();
    rlEnableColorBlend();
    EndTextureMode();
#endif
}
void PostProcess::end() {
    if (!active_)
        return;
    const int linear=basin_ && colorSamples_>0 && visualStyle_==VisualStyle::Original && !artPoc_;
    if (basin_ && basinSamples_.id) {
        rlDrawRenderBatchActive();
        rlBindFramebuffer(RL_READ_FRAMEBUFFER,basinSamples_.id);
        rlBindFramebuffer(RL_DRAW_FRAMEBUFFER,scene_.id);
        rlBlitFramebuffer(0,0,width_,height_,0,0,width_,height_,linear?GL_DEPTH_BUFFER_BIT:GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    }
    EndTextureMode();
    if(linear)resolveLight();
    SetShaderValue(composite_,GetShaderLocation(composite_,"linearScene"),&linear,SHADER_UNIFORM_INT);
    if (visualStyle_ == VisualStyle::Original && !basin_) {
        filter(scene_.texture, bloom_[0], 1, {});
        filter(bloom_[0].texture, bloom_[1], 0, {2.0f, 0});
        filter(bloom_[1].texture, bloom_[0], 0, {0, 2.0f});
    }
    const Vector2 texel{1.0f / width_, 1.0f / height_};
    SetShaderValue(composite_, GetShaderLocation(composite_, "texel"), &texel, SHADER_UNIFORM_VEC2);
    const Vector2 nearFar{float(rlGetCullDistanceNear()), float(rlGetCullDistanceFar())};
    const float fogStart = std::max(12.0f, focusDistance_ * .85f);
    SetShaderValue(composite_, GetShaderLocation(composite_, "focusDistance"), &focusDistance_, SHADER_UNIFORM_FLOAT);
    const int fogEnabled = focusDistance_ > 0, artEnabled = artPoc_;
    const int style = int(visualStyle_);
    const int basin = basin_ ? (perspective_ ? 2 : 1) : 0;
    SetShaderValue(composite_, GetShaderLocation(composite_, "basinView"), &basin, SHADER_UNIFORM_INT);
    SetShaderValue(composite_, GetShaderLocation(composite_, "visualStyle"), &style, SHADER_UNIFORM_INT);
    SetShaderValue(composite_, GetShaderLocation(composite_, "artEnabled"), &artEnabled, SHADER_UNIFORM_INT);
    SetShaderValue(composite_, GetShaderLocation(composite_, "nearFar"), &nearFar, SHADER_UNIFORM_VEC2);
    SetShaderValue(composite_, GetShaderLocation(composite_, "fogStart"), &fogStart, SHADER_UNIFORM_FLOAT);
    SetShaderValue(composite_, GetShaderLocation(composite_, "fogEnabled"), &fogEnabled, SHADER_UNIFORM_INT);
    SetShaderValue(composite_, GetShaderLocation(composite_, "sandstorm"), &sandstorm_, SHADER_UNIFORM_FLOAT);
    if (sandstorm_ > 0 || basin_) {
        SetShaderValue(composite_, GetShaderLocation(composite_, "weatherTime"), &weatherTime_, SHADER_UNIFORM_FLOAT);
        SetShaderValueMatrix(composite_, GetShaderLocation(composite_, "inverseViewProjection"), inverseViewProjection_);
    }
    if (basin_) {
        SetShaderValue(composite_,GetShaderLocation(composite_,"campSprite"),&campSprite_,SHADER_UNIFORM_VEC4);
        const int hasDust=dustCount_>0;
        const int contact=contacts_.visible,deck=trestle_.visible;
        SetShaderValue(composite_, GetShaderLocation(composite_, "hasTrestle"), &deck, SHADER_UNIFORM_INT);
        SetShaderValue(composite_, GetShaderLocation(composite_, "hasContacts"), &contact, SHADER_UNIFORM_INT);
        SetShaderValue(composite_, GetShaderLocation(composite_, "hasDust"), &hasDust, SHADER_UNIFORM_INT);
        const Vector3 sun=basinDepth_.id ? basinSun_ : Vector3{};
        SetShaderValue(composite_, GetShaderLocation(composite_, "canyonSun"), &sun, SHADER_UNIFORM_VEC3);
        SetShaderValueMatrix(composite_, GetShaderLocation(composite_, "canyonProjection"), basinProjection_);
    }
    // The four rlgl batch slots can already contain the glow, shadow map,
    // contact mask and scene depth. Reserve the next unit for this draw only.
    constexpr int deckUnit=RL_DEFAULT_BATCH_MAX_TEXTURE_UNITS+1;
    if(trestle_.visible) {
        SetShaderValue(composite_,GetShaderLocation(composite_,"trestle"),&deckUnit,SHADER_UNIFORM_INT);
        rlActiveTextureSlot(deckUnit);
        rlEnableTexture(trestle_.texture.id);
        rlActiveTextureSlot(0);
    }
    BeginShaderMode(composite_);
    if(basin_ && campGlow_.id)
        SetShaderValueTexture(composite_,GetShaderLocation(composite_,"campGlow"),campGlow_);
    if (basin_ && basinDepth_.id)
        SetShaderValueTexture(composite_,GetShaderLocation(composite_,"canyonShadow"),basinDepth_);
    SetShaderValueTexture(composite_, GetShaderLocation(composite_, "bloomMap"), contacts_.visible?contacts_.texture:bloom_[0].texture);
    SetShaderValueTexture(composite_, GetShaderLocation(composite_, "depthMap"), scene_.depth);
    screenQuad(scene_.texture, GetScreenWidth(), GetScreenHeight());
    EndShaderMode();
    if(trestle_.visible) {
        rlActiveTextureSlot(deckUnit);
        rlDisableTexture();
        rlActiveTextureSlot(0);
    }
    active_ = false;
}
void PostProcess::outlineOccluded(const Camera3D &camera, const std::function<void()> &drawModels,
                                 const std::function<void(Shader)> &drawMeshes) {
    if (active_ || !ready())
        return;
    if (!outlineAttempted_) {
        outlineAttempted_ = true;
        silhouetteShader_ = loadWorldShader(SilhouetteVertex, Silhouette);
        outlineShader_ = loadWorldShader(nullptr, Outline);
        silhouette_ = target(width_, height_, true);
        if (silhouette_.id)
            SetTextureFilter(silhouette_.texture, TEXTURE_FILTER_POINT);
    }
    if (!silhouette_.id || !silhouetteShader_.id || !outlineShader_.id ||
        silhouetteShader_.id == rlGetShaderIdDefault() || outlineShader_.id == rlGetShaderIdDefault())
        return;
    // A separate nearest-surface mask preserves the actual animated body and appendages.
    BeginTextureMode(silhouette_);
    ClearBackground(BLACK);
    BeginMode3D(camera);
    BeginShaderMode(silhouetteShader_);
    drawModels();
    EndShaderMode();
    // DrawMesh binds its material shader; BeginShaderMode alone only covers primitives.
    if (drawMeshes) drawMeshes(silhouetteShader_);
    EndMode3D();
    EndTextureMode();

    const Vector2 texel{1.f / width_, 1.f / height_};
    const Vector2 nearFar{float(rlGetCullDistanceNear()), float(rlGetCullDistanceFar())};
    const int orthographic = camera.projection == CAMERA_ORTHOGRAPHIC;
    SetShaderValue(outlineShader_, GetShaderLocation(outlineShader_, "texel"), &texel, SHADER_UNIFORM_VEC2);
    SetShaderValue(outlineShader_, GetShaderLocation(outlineShader_, "nearFar"), &nearFar,
                   SHADER_UNIFORM_VEC2);
    SetShaderValue(outlineShader_, GetShaderLocation(outlineShader_, "orthographic"), &orthographic,
                   SHADER_UNIFORM_INT);
    BeginShaderMode(outlineShader_);
    SetShaderValueTexture(outlineShader_, GetShaderLocation(outlineShader_, "modelDepth"), silhouette_.depth);
    SetShaderValueTexture(outlineShader_, GetShaderLocation(outlineShader_, "sceneDepth"), scene_.depth);
    screenQuad(silhouette_.texture, GetScreenWidth(), GetScreenHeight());
    EndShaderMode();
}
} // namespace dw
