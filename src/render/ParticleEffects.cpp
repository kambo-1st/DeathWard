#include "render/ParticleEffects.hpp"
#include "render/CampfirePlacement.hpp"
#include "render/CanyonVista.hpp"
#include "render/CanyonCamp.hpp"
#include "platform/Assets.hpp"
#include "combat/Simulation.hpp"
#include "combat/CanyonCampfire.hpp"
#include "world/CanyonAppearance.hpp"
#include <set>
#include "render/ShaderPlatform.hpp"
#include "raymath.h"
#include "rlgl.h"
#include <stdexcept>

namespace dw {
namespace {
constexpr const char *Vertex = R"GLSL(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
uniform mat4 mvp;
uniform mat4 matNormal;
out vec3 normal;
out vec2 uv;
void main() {
    uv = vertexTexCoord;
    normal = normalize((matNormal * vec4(vertexNormal,0.)).xyz);
    gl_Position = mvp * vec4(vertexPosition,1.);
}
)GLSL";
constexpr const char *Fragment = R"GLSL(#version 330
in vec3 normal;
in vec2 uv;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float emission;
out vec4 finalColor;
void main() {
    // Emissive, but retain the original low-poly flame's facets.
    float facet = .82 + .18 * abs(dot(normalize(normal),normalize(vec3(.4,.7,.3))));
    finalColor = texture(texture0, uv) * vec4(colDiffuse.rgb * emission * facet,colDiffuse.a);
}
)GLSL";
float scaleOf(Matrix m) {
    return std::max({Vector3Length({m.m0,m.m1,m.m2}), Vector3Length({m.m4,m.m5,m.m6}),
                     Vector3Length({m.m8,m.m9,m.m10})});
}
uint32_t seedFor(const std::string &id, size_t n) {
    uint32_t seed = 2166136261u;
    for (unsigned char c : id) seed = (seed ^ c) * 16777619u;
    return seed ^ (uint32_t(n) * 0x9e3779b9u);
}
unsigned char byte(float f) { return static_cast<unsigned char>(std::clamp(f, 0.f, 1.f) * 255); }
} // namespace
std::filesystem::path ParticleEffects::assetDirectory() {
    const auto source = sourceAssetDirectory() / "particles";
    if (std::filesystem::is_regular_file(source / "fire.particles")) return source;
    return std::filesystem::path(GetApplicationDirectory()) / "assets/particles";
}
bool ParticleEffects::load(const std::filesystem::path &directory) {
    unload();
    try {
        library_.load(directory);
        shader_ = loadWorldShader(Vertex, Fragment);
        if (!shader_.id || shader_.id == rlGetShaderIdDefault())
            throw std::runtime_error("Particle shader failed to compile");
        emissionLocation_ = GetShaderLocation(shader_, "emission");
        for (const auto &e : library_.emitters) {
            resources_.emplace_back();
            auto &r = resources_.back();
            const auto path = (directory / e.resource).string();
            if (e.kind == ParticleKind::Mesh) {
                r.model = LoadModel(path.c_str());
                if (!r.model.meshCount) throw std::runtime_error("Missing particle mesh: " + path);
            } else {
                r.texture = LoadTexture(path.c_str());
                if (!r.texture.id) throw std::runtime_error("Missing particle texture: " + path);
                GenTextureMipmaps(&r.texture);
                SetTextureFilter(r.texture, TEXTURE_FILTER_TRILINEAR);
                SetTextureWrap(r.texture, TEXTURE_WRAP_CLAMP);
            }
        }
        return true;
    } catch (const std::exception &e) {
        TraceLog(LOG_ERROR, "PARTICLES: %s", e.what());
        unload();
        return false;
    }
}
void ParticleEffects::unload() {
    for (auto &r : resources_) {
        if (r.model.meshCount) {
            std::set<unsigned int> textures;
            for (int m = 0; m < r.model.materialCount; ++m) {
                const auto texture = r.model.materials[m].maps[MATERIAL_MAP_ALBEDO].texture;
                if (texture.id && texture.id != rlGetTextureIdDefault() && textures.insert(texture.id).second)
                    UnloadTexture(texture);
            }
            UnloadModel(r.model);
        }
        if (r.texture.id) UnloadTexture(r.texture);
    }
    if(soft_.id)UnloadTexture(soft_);
    soft_={};
    if (shader_.id) UnloadShader(shader_);
    shader_ = {};
    resources_.clear(); bound_.clear(); particles_.clear(); lights_.clear();
    gunfire_ = {};
    library_ = {};
    dustAnchors_.clear();
    townDustAnchors_.clear();
    dustReady_ = false;
    artDust = false;
    time_ = 0;
}
void ParticleEffects::bind(const TownDocument &document) {
    townDustAnchors_.clear();
    bound_.clear(); particles_.clear(); lights_.clear();
    time_ = 0;
    for (size_t n = 0; n < document.instances.size(); ++n) {
        const auto &i = document.instances[n];
        if (i.id.starts_with("story-frontage-scrub-") || i.id.starts_with("story-rail-barricade-"))
            townDustAnchors_.push_back(Vector3Transform({0, .22f, 0}, i.transform));
        for (size_t a = 0; a < library_.attachments.size(); ++a)
            if (document.assets[i.asset].label == library_.attachments[a].label)
                bound_.push_back({n, a, i.transform, seedFor(i.id.empty() ? std::to_string(n) : i.id, a),
                    {{0, Vector3Transform(library_.attachments[a].offset, i.transform)}}});
    }
}
void ParticleEffects::animate(const ObjectAnimationSystem &animation) {
    const double nextTime = animation.time();
    for (auto &b : bound_) {
        if (b.instance < animation.poses().size()) b.transform = animation.poses()[b.instance].transform;
        const auto &a = library_.attachments[b.attachment];
        if (!a.trail) continue;
        const auto center = Vector3Transform(a.offset,b.transform);
        if (nextTime < time_ || (!b.trail.empty() && distance(center,b.trail.back().second) > 20))
            b.trail.clear(); // Editor reset or teleport starts a fresh plume.
        if (b.trail.empty() || nextTime > b.trail.back().first) b.trail.emplace_back(nextTime,center);
        while (b.trail.size() > 2 && (b.trail.size() > 512 ||
               nextTime - b.trail[1].first > library_.emitters[a.emitter].lifetime.y + .1))
            b.trail.pop_front();
    }
    time_ = nextTime;
}
void ParticleEffects::appendBound(const Bound &b,Matrix view,float heat) {
    const auto &a = library_.attachments[b.attachment];
    const auto center = Vector3Transform(a.offset, b.transform);
    const float worldScale = scaleOf(b.transform);
    if (a.lightRange > 0 && lights_.size() < 4) {
        const float phase = float(b.seed % 1024);
        const float flicker = 1.65f + .18f * std::sin(float(time_ * 7.1) + phase) +
                              .11f * std::sin(float(time_ * 13.7) + phase * .37f);
        lights_.push_back({add(center,{0,.32f*worldScale,0}), mul({1,.32f,.065f},flicker*heat),
                           a.lightRange * worldScale});
    }
    const auto &e = library_.emitters[a.emitter];
    for (const auto &p : ParticleLibrary::sample(e, time_, b.seed)) {
        if (particles_.size() >= 4096) break;
        if (a.trail && !b.trail.empty()) {
            // Place each puff where the stack was when it emitted it. World
            // gravity/wind then act independently of the train's current pose.
            const double birth = time_ - p.age;
            Vector3 origin = b.trail.front().second;
            for (size_t n = 1; n < b.trail.size(); ++n) {
                const auto &[ta, pa] = b.trail[n-1];
                const auto &[tb, pb] = b.trail[n];
                origin = Vector3Lerp(pa,pb,float(std::clamp((birth-ta)/(tb-ta),0.,1.)));
                if (birth <= tb) break;
            }
            append(a.emitter,p,add(origin,mul(p.position,a.scale*worldScale)),a.scale*worldScale,view);
            continue;
        }
        appendStationary(a,p,b.transform,worldScale,view);
    }
}
void ParticleEffects::appendStationary(const ParticleAttachment &a,const ParticleSample &p,
                                       const Matrix &base,float worldScale,Matrix view) {
    const auto local=add(a.offset,mul(p.position,a.scale));
    const auto position=Vector3Transform(local,base);
    const float size=p.size*a.scale;
    const auto transform=MatrixMultiply(MatrixMultiply(MatrixMultiply(MatrixScale(size,size,size),
        MatrixRotateY(p.rotation)),MatrixTranslate(local.x,local.y,local.z)),base);
    particles_.push_back({a.emitter,transform,position,
        {byte(p.color.x),byte(p.color.y),byte(p.color.z),byte(p.alpha)},
        size*worldScale,p.rotation*RAD2DEG,-Vector3Transform(position,view).z});
}
void ParticleEffects::prepare(const Camera3D &camera) {
    particles_.clear(); lights_.clear();
    std::vector<std::pair<float, size_t>> visible;
    const auto view = GetCameraMatrix(camera);
    for (size_t n = 0; n < bound_.size(); ++n) {
        const auto &b = bound_[n];
        const auto center = Vector3Transform(library_.attachments[b.attachment].offset, b.transform);
        const float d = distance(camera.target, center);
        if (d < 100) visible.emplace_back(d, n);
    }
    std::sort(visible.begin(), visible.end());
    for (const auto &[d, index] : visible) {
        (void)d;
        if (particles_.size() >= 4096) break;
        appendBound(bound_[index],view);
    }
    if (artDust) {
        const auto e = std::find_if(library_.emitters.begin(), library_.emitters.end(),
                                    [](const auto &emitter) { return emitter.name == "canyondust"; });
        if (e != library_.emitters.end())
            for (size_t n = 0; n < townDustAnchors_.size(); n += 3) {
                const auto anchor = townDustAnchors_[n];
                if (distance(anchor, camera.target) > 65)
                    continue;
                for (auto p : ParticleLibrary::sample(*e, time_, 0x1866u + uint32_t(n * 101))) {
                    const auto position = add(anchor, p.position);
                    p.color = {.69f, .65f, .55f};
                    p.alpha *= .65f * std::clamp((distance(position, camera.target) - 2) / 5, 0.f, 1.f);
                    if (p.alpha > .001f)
                        append(size_t(e - library_.emitters.begin()), p, position, 1, view);
                }
            }
    }
    sort();
}
void ParticleEffects::sort() {
    // Alpha particles share one back-to-front list, even across different sources.
    std::stable_sort(particles_.begin(), particles_.end(), [](const auto &a, const auto &b) {
        return a.depth > b.depth;
    });
}
void ParticleEffects::append(size_t emitter, const ParticleSample &p, Vector3 position, float scale,
                             Matrix view, Vector3 direction) {
    if (particles_.size() >= 4096) return;
    const float size = p.size * scale;
    // Debris tumbles around all axes; directional flashes follow the shot.
    Matrix rotation = MatrixMultiply(MatrixRotateXYZ({p.rotation*.7f,p.rotation,p.rotation*.4f}),
        QuaternionToMatrix(QuaternionFromVector3ToVector3({0,1,0},Vector3Normalize(direction))));
    const auto transform = MatrixMultiply(MatrixMultiply(MatrixScale(size,size,size),rotation),
                                           MatrixTranslate(position.x,position.y,position.z));
    particles_.push_back({emitter,transform,position,
        {byte(p.color.x),byte(p.color.y),byte(p.color.z),byte(p.alpha)}, size,p.rotation*RAD2DEG,
        -Vector3Transform(position,view).z});
}
size_t ParticleEffects::count(const std::string &emitter) const {
    return size_t(std::count_if(particles_.begin(),particles_.end(),[&](const auto &p) {
        return p.effect ? emitter == p.effect : library_.emitters[p.emitter].name == emitter;
    }));
}
std::optional<Box> ParticleEffects::bounds(const std::string &emitter) const {
    std::optional<Box> result;
    for (const auto &p : particles_) {
        if (p.effect ? emitter != p.effect : library_.emitters[p.emitter].name != emitter) continue;
        if (!result) result = Box{p.position,p.position};
        result->min = Vector3Min(result->min,p.position);
        result->max = Vector3Max(result->max,p.position);
    }
    return result;
}
void ParticleEffects::appendCoverImpact(const CombatBurst &burst, Matrix view) {
    // Use the enemy impact timing and gravity, but throw pieces of the
    // selected material. A finishing shot gets both the contact and collapse.
    struct Material {
        DrawParticle::Kind kind;
        const char *name;
        Color chips[3], dust, flash;
    };
    constexpr Material nest{DrawParticle::Splinter, "nest-splinter",
        {{255,211,129,255},{181,106,52,255},{107,56,31,255}}, {218,157,94,96}, {255,186,87,192}};
    constexpr Material brush{DrawParticle::Straw, "tumbleweed-straw",
        {{255,233,148,255},{239,173,63,255},{176,103,33,255}}, {235,186,104,93}, {255,216,103,188}};
    constexpr Material dung{DrawParticle::Crumb, "dung-crumb",
        {{198,139,84,255},{114,64,39,255},{67,38,28,255}}, {176,111,70,126}, {255,159,83,165}};
    const auto &material=coverStyle==BreakableCover::Tumbleweeds ? brush :
                         coverStyle==BreakableCover::BuffaloDung ? dung : nest;
    const auto layer=[&](bool broken) {
        const auto &style=broken ? combatSettings.death : combatSettings.hit;
        if(!style.intensity)return;
        const float t=burst.age*100.f/style.lifetime;
        if(t>=.48f)return;
        const auto emit=[&](DrawParticle::Kind kind,const char *name,Vector3 pos,float size,Color tint,float angle=0) {
            if(particles_.size()>=4096)return;
            tint.a=static_cast<unsigned char>((int(tint.a)*style.intensity+50)/100);
            particles_.push_back({0,{},pos,tint,size*style.size*.01f,angle,-Vector3Transform(pos,view).z,kind,name});
        };
        auto origin=broken ? burst.position : burst.impact;
        origin.y=std::max(origin.y,burst.position.y)+.1f;
        const float life=broken ? .34f : .18f;
        if(t<life)
            emit(DrawParticle::Glow,broken?"cover-break-glow":"cover-hit-glow",origin,
                 (broken?3.5f:2.35f)*(1-t/life),material.flash);
        const float fade=t/(broken?.48f:.3f);
        if(fade<1) {
            auto dust=material.dust;
            dust.a=static_cast<unsigned char>(dust.a*(1-fade));
            auto pos=add(origin,mul(burst.direction,t*.85f));
            pos.y+=t*.84f;
            emit(DrawParticle::Dust,"cover-dust",pos,(broken?2.45f:1.28f)*(.7f+fade),dust);
        }
        Random rng(burst.seed ^ (broken ? 0x914cd2b3u : 0u));
        const float phase=rng.real(0,2*Pi);
        for(int i=0;i<style.count && particles_.size()<4096;++i) {
            const float a=phase+i*2.399963f;
            // Lift chips clear of the standing pile. Debris from the
            // collapsing centre can scatter lower across the ground.
            const float speed=broken ? rng.real(2.1f,5.9f) : rng.real(3.9f,6.f);
            const float lift=broken ? rng.real(1.7f,5.3f) : rng.real(4.1f,6.6f);
            Vector3 velocity{std::cos(a)*speed,lift,std::sin(a)*speed};
            velocity=add(velocity,mul(burst.direction,broken ? 1.25f : 2.45f));
            const float duration=rng.real(.14f,.42f);
            const float size=rng.real(.105f,.165f)*(broken?1.18f:1.f);
            if(t>=duration)continue;
            auto p=add(origin,mul(velocity,t));
            p.y-=7*t*(t+Tick);
            emit(material.kind,material.name,p,size*std::min(1.f,(duration-t)/.065f),
                 material.chips[i%3],(a+(i%2 ? -13.f : 10.f)*t)*RAD2DEG);
        }
    };
    layer(false);
    if(burst.kind==CombatBurst::CoverBreak)layer(true);
}
void ParticleEffects::appendCombat(const CombatBurst &burst, Matrix view) {
    if (burst.kind==CombatBurst::CoverHit || burst.kind==CombatBurst::CoverBreak) {
        appendCoverImpact(burst,view);
        return;
    }
    const bool dodge = burst.kind == CombatBurst::Dodge, death = burst.kind == CombatBurst::Death;
    const bool hurt = burst.kind == CombatBurst::PlayerHurt;
    constexpr BurstStyle playerHurt{13};
    const auto &style = hurt ? playerHurt : dodge ? combatSettings.dodge : death ? combatSettings.death : combatSettings.hit;
    if (!style.intensity) return;
    const float t = burst.age * 100.f / style.lifetime;
    if (t >= .48f) return;
    const auto emit = [&](DrawParticle::Kind kind, const char *name, Vector3 pos, float size, Color tint) {
        if (particles_.size() >= 4096) return;
        tint.a = static_cast<unsigned char>((int(tint.a)*style.intensity + 50)/100);
        particles_.push_back({0, {}, pos, tint, size * style.size * .01f, 10.f*t*RAD2DEG,
                              -Vector3Transform(pos,view).z, kind, name});
    };
    // Sample Dust Devils' smoke, burst and effect trajectories from age.
    // A redraw (including while paused) cannot advance the cosmetic stream.
    Random rng(burst.seed);
    constexpr float body = .85f; // relative to the local walk surface, including raised decks
    if (dodge && burst.dust) {
        const Vector3 drift{rng.real(-1,1),.6f,rng.real(-1,1)};
        auto pos = add(burst.position,mul(drift,t));
        pos.y += .23f - body;
        emit(DrawParticle::Dust, "dodge-dust", pos, 1.6f*(1.f-t/.48f), {255,207,147,97});
    } else if (!dodge && !hurt) {
        const float life = death ? .34f : .18f;
        auto pos = burst.impact;
        pos.y += 1.25f - body;
        if (t < life)
            emit(DrawParticle::Glow, death ? "death-glow" : "hit-glow", pos,
                 (death ? 4.8f : 3.f)*(1.f-t/life), death ? Color{255,83,12,205} : Color{255,189,76,200});
    }
    constexpr Color sand[] = {{252,211,142,255},{209,145,78,255},{164,94,47,255}};
    constexpr Color sparks[] = {{255,245,196,255},{255,199,62,255},{255,140,38,255}};
    constexpr Color debris[] = {{166,65,21,255},{111,33,26,255},{73,42,30,255}};
    constexpr Color crimson[] = {{198,27,19,255},{231,45,24,255},{163,18,22,255}};
    for (int i=0; i<style.count && particles_.size()<4096; ++i) {
        const Vector3 velocity{rng.real(-4,4),rng.real(0,5),rng.real(-4,4)};
        if (t >= rng.real(.14f,CombatBurst::HurtLifetime)) continue;
        auto pos = add(burst.position,mul(velocity,t));
        // Closed form of the source's velocity-first gravity step at 60 Hz.
        pos.y += 1.f - body - 7.f*t*(t+Tick);
        emit(DrawParticle::Cube, hurt ? "player-hurt" : dodge ? "dodge-fleck" : death ? "death-debris" : "hit-spark",
             pos, .13f, (hurt ? crimson : dodge ? sand : death ? debris : sparks)[i%3]);
    }
}
void ParticleEffects::appendFireHit(const ParticleBurst &burst,Matrix view) {
    // Sample Dust Devils' campsite spray from saved simulation age. The
    // spray is independent of the flame, including the last volley.
    const bool out=burst.kind==ParticleEffect::FireOut;
    const float age=burst.age;
    if(age>=(out?2.4f:.6f))return;
    const auto origin=add(burst.position,{0,-.85f+.45f*burst.scale,0});
    auto emit=[&](DrawParticle::Kind kind,const char *label,Vector3 local,float size,Color color) {
        if(particles_.size()>=4096)return;
        const auto pos=add(origin,mul(local,burst.scale));
        particles_.push_back({0,{},pos,color,size*burst.scale,age*480,-Vector3Transform(pos,view).z,kind,label});
    };
    for(int i=0;i<16;++i) {
        const float a=i*2.4f,f=age/(.32f+(i%5)*.065f);
        if(f>=1)continue;
        const Vector3 p{(burst.direction.x+std::cos(a)*1.24f)*f,.15f+(3+i%4)*f*(1-f),
                        (burst.direction.z+std::sin(a)*1.24f)*f};
        emit(DrawParticle::Cube,"fire-spark",p,.095f*(1-f),i%3?Color{255,117,25,255}:Color{255,229,118,255});
    }
    for(int i=0;i<(out?10:3);++i) {
        const float f=out?(age-.1f*i)/1.5f:age/.6f;
        if(f<=0 || f>=1)continue;
        const Vector3 p{std::sin(i*4+f*3)*.32f+f*f,f*(out?2.6f:1.2f),std::cos(i*2.f)*.31f};
        emit(DrawParticle::Dust,"fire-wisp",p,(out?2.3f:1.2f)*std::sin(Pi*std::sqrt(f)),{132,127,126,108});
    }
}
void ParticleEffects::prepareMission(const Simulation &run, const Camera3D &camera, Vector3 muzzle,
                                     float sandstorm, const std::vector<AttachedFire> &burning) {
    particles_.clear(); lights_.clear();
    time_ = run.stats.duration;
    gunfire_.prepare(run, muzzle);
    const auto view = GetCameraMatrix(camera);
    // Reserve room for player feedback even on a frame full of explosions.
    for (const auto &burst : run.combatBursts)
        if (burst.kind==CombatBurst::PlayerHurt) appendCombat(burst,view);
    const auto find = [&](const std::string &name) {
        return std::find_if(library_.emitters.begin(),library_.emitters.end(),
                            [&](const auto &e) { return e.name == name; });
    };
    for (const auto &burst : run.particleBursts) {
        if (distance(burst.position,camera.target) > 80) continue;
        const auto origin = gunfire_.emission(burst);
        std::vector<std::string> layers;
        switch (burst.kind) {
        case ParticleEffect::FireHit: case ParticleEffect::FireOut: appendFireHit(burst,view);continue;
        case ParticleEffect::PlayerMuzzle: case ParticleEffect::Muzzle: layers={"muzzle","gunsmoke"}; break;
        case ParticleEffect::Stone: layers={"stonechip","stonedust"}; break;
        case ParticleEffect::Wood: layers={"woodchip","wooddust"}; break;
        case ParticleEffect::Metal: layers={"spark"}; break;
        case ParticleEffect::Dirt: layers={"grit","dirtdust"}; break;
        case ParticleEffect::Flesh: layers={"flesh"}; break;
        case ParticleEffect::Explosion: layers={"blastfire","blastrock","blastember","blastsmoke"}; break;
        }
        for (const auto &name : layers) {
            const auto e = find(name);
            if (e == library_.emitters.end()) continue;
            const auto index = size_t(e-library_.emitters.begin());
            const float scale = burst.scale * (burst.kind == ParticleEffect::PlayerMuzzle ? .7f : 1.f);
            for (const auto &p : ParticleLibrary::burst(*e,burst.age,burst.seed ^ uint32_t(index*97),burst.direction)) {
                const auto position = add(origin,mul(p.position,scale));
                if (position.y < .035f) continue;
                append(index,p,position,scale,view,burst.direction);
            }
        }
    }
    // Reuse the exact town attachment sampler, offsets, mesh effects and
    // flickering lights. Spent/dead fires have neither particles nor lights.
    std::vector<std::pair<float,const Enemy *>> fires;
    for(int room=0;room<int(run.rooms.size());++room)for(const auto &e:run.roomEnemies(room)) {
        if(!e.alive||e.id==EntranceFireId||e.railCarrier||e.monster!=monsterId(33)||!e.environment||e.environment->spent||e.state==EnemyState::Teleporting)continue;
        const float distanceToView=distance(e.position,camera.target);
        if(distanceToView<65)fires.emplace_back(distanceToView,&e);
    }
    std::stable_sort(fires.begin(),fires.end(),[](const auto &a,const auto &b){return a.first<b.first;});
    for(const auto &[d,enemy]:fires) {
        (void)d;
        const auto pose=CampfirePose::sample(run,*enemy);
        const float width=std::sqrt(pose.height);
        auto transform=campfireTransform(add(enemy->position,pose.recoil),enemy->radius);
        transform.m13+=.2f*transform.m5*(1-pose.height);
        transform=MatrixMultiply(MatrixScale(width,pose.height,width),transform);
        const auto identity="expedition-fire-"+std::to_string(enemy->id);
        for(size_t a=0;a<library_.attachments.size();++a)if(library_.attachments[a].label==TownCampfireLabel)
            appendBound({0,a,transform,seedFor(identity,a),{}},view,pose.heat);
    }
    // Reuse the town flame and embers on moving collars, fire carts and coals.
    // Ground fires retain priority for the four available point lights.
    for(const auto &fire:burning) {
        const auto at=fire.position;
        const float k=fire.scale;
        const auto transform=MatrixMultiply(MatrixScale(k,k,k),MatrixTranslate(at.x,at.y-.15f*k,at.z));
        const auto identity="canyon-pursuer-"+std::to_string(fire.id);
        for(size_t a=0;a<library_.attachments.size();++a) {
            const auto &part=library_.attachments[a];
            if(part.label!=TownCampfireLabel)continue;
            const auto &name=library_.emitters[part.emitter].name;
            if(name=="flame"||name=="ember")
                appendBound({0,a,transform,seedFor(identity,a),{}},view);
        }
    }
    if (!soft_.id && (run.arena.isCanyonJunction() || !run.combatBursts.empty() || !run.particleBursts.empty())) {
        // The shared radial alpha stops used by main.js paint(128).
        Image glow=GenImageColor(128,128,WHITE);
        auto *pixels=static_cast<Color *>(glow.data);
        for(int y=0;y<128;++y) for(int x=0;x<128;++x) {
            const float r=std::min(1.f,std::hypot(x-63.5f,y-63.5f)/64.f);
            const float a=r<.26f?std::lerp(1.f,.68f,r/.26f):
                r<.58f?std::lerp(.68f,.22f,(r-.26f)/.32f):std::lerp(.22f,0.f,(r-.58f)/.42f);
            // CanvasTexture returns transparent black outside the disc.
            // RGB and alpha are filtered independently in its mip chain.
            const auto opacity=static_cast<unsigned char>(std::lround(255*a));
            pixels[y*128+x]=opacity?Color{255,255,255,opacity}:BLANK;
        }
        soft_=LoadTextureFromImage(glow);
        UnloadImage(glow);
        SetTextureWrap(soft_,TEXTURE_WRAP_CLAMP);
        GenTextureMipmaps(&soft_);
        SetTextureFilter(soft_,TEXTURE_FILTER_TRILINEAR);
    }
    for (auto it=run.combatBursts.rbegin(); it!=run.combatBursts.rend() && particles_.size()<4096; ++it)
        if (it->kind!=CombatBurst::PlayerHurt && distance(it->position,camera.target) <= 80)
            appendCombat(*it,view);
    if (run.arena.isCanyonJunction()) {
        dustReady_=false;
    } else if (run.arena.theme == MissionTheme::Canyon && run.arena.canyon) {
        if (!dustReady_ || dustSeed_ != run.arena.visualSeed || dustRoomCount_ != run.arena.roomCount()) {
            dustRoomCount_ = run.arena.roomCount();
            dustSeed_ = run.arena.visualSeed; dustReady_ = true; dustAnchors_.clear();
            Random rng(dustSeed_ ^ 0xd057cafeULL);
            for (const auto &room : run.arena.rooms)
                for (int n = 0; n < 3; ++n)
                    for (int attempt = 0; attempt < 20; ++attempt) {
                        Vector3 p{rng.real(room.bounds.min.x,room.bounds.max.x),.22f,
                                  rng.real(room.bounds.min.z,room.bounds.max.z)};
                        if (run.arena.contains(p) && !run.arena.canyon->blocked(p,2.2f)) {
                            dustAnchors_.push_back(p); break;
                        }
                    }
        }
        const auto e = find("canyondust");
        if (e != library_.emitters.end())
            for (size_t n = 0; n < dustAnchors_.size(); ++n) {
                if (distance(dustAnchors_[n],camera.target) > 55) continue;
                for (auto p : ParticleLibrary::sample(*e,time_,uint32_t(dustSeed_) ^ uint32_t(n*101))) {
                    auto position = add(dustAnchors_[n],p.position);
                    // Do not render clouds inside rocks, through sealed passages,
                    // or across the player. Dust is atmosphere, never a vision penalty.
                    if (!run.arena.contains(position) || run.arena.blocked(position,p.size*.5f)) continue;
                    p.alpha *= run.arena.profile.dust;
                    if(run.arena.profile.active()&&run.arena.roomAt(position)==run.finalRoom())continue;
                    // Keep every threat and its telegraph clear, including stationary ranged roles.
                    for(const auto &enemy:run.enemies)if(enemy.alive&&distance(position,enemy.position)<4)p.alpha=0;
                    p.alpha *= std::clamp((distance(position,run.player.position)-1.5f)/4.f,0.f,1.f);
                    if (p.alpha > .001f) append(size_t(e-library_.emitters.begin()),p,position,1,view);
                }
            }
    } else { dustReady_ = false; dustAnchors_.clear(); }
    if (sandstorm > 0)
        addSandstorm(camera, sandstorm, run.arena.visualSeed, [&](Vector3 p) {
            if (run.arena.isCanyonCrossing()) {
                // Weather samples carry a particle offset, not a body's centre.
                // Project them onto the current road/deck layer before asking
                // the same terrain query used by actors on raised ground.
                p.y=run.player.position.y;
                const auto floor=run.arena.canyon->basin()->crossing->floor(p,0);
                if(floor) {
                    p.y=*floor+.85f;
                    if(run.arena.contains(p))return *floor;
                }
                return std::numeric_limits<float>::quiet_NaN();
            }
            if (!run.arena.contains(p))
                return std::numeric_limits<float>::quiet_NaN();
            return run.arena.canyon ? run.arena.canyon->height(p.x, p.z) : 0.f;
        });
    else
        sort();
}
// Sample the town effects at the valley clock, without reserving any of
// the four gameplay fire lights or adding an encounter attachment.
void ParticleEffects::addVistaSmokeAndFire(const Camera3D &camera,double time,std::optional<Vector3> stack,
                                             std::optional<Vector3> fire) {
    if(!loaded() || (!stack && !fire))return;
    const auto view=GetCameraMatrix(camera);
    for(size_t n=0;n<library_.attachments.size();++n) {
        const auto &a=library_.attachments[n];
        if(a.label!=TownCampfireLabel)continue;
        const auto &e=library_.emitters[a.emitter];
        if(stack && e.name=="smoke") {
            for(auto p:ParticleLibrary::sample(e,time*.8,0x53544143u)) {
                const auto wind=Vector3{.32f*p.age*p.age,0,-.12f*p.age};
                const auto pos=add(*stack,add(mul(p.position,2.25f),wind));
                p.color={.89f,.806f,.712f};
                p.alpha*=1.8f;
                append(a.emitter,p,pos,1.8f,view);
            }
        }
        if(!fire)continue;
        const auto base=campfireTransform(add(*fire,{0,.85f,0}),CanyonVistaLife::FireRadius);
        for(auto p:ParticleLibrary::sample(e,time,seedFor("vista-hearth",n))) {
            if(particles_.size()>=4096)break;
            appendStationary(a,p,base,base.m5,view);
        }
    }
    if(fire && soft_.id && particles_.size()<4096) {
        const auto p=add(*fire,{0,.44f,0});
        particles_.push_back({0,{},p,{255,137,47,100},1.95f+.15f*float(std::sin(12*time)),0,
                              -Vector3Transform(p,view).z,DrawParticle::Glow,"vista-fire"});
    }
    sort();
}
void ParticleEffects::addSandstorm(const Camera3D &camera, float strength, uint64_t worldSeed,
                                  const std::function<float(Vector3)> &ground) {
    if (strength <= 0)
        return;
    const auto storm = std::find_if(library_.emitters.begin(), library_.emitters.end(),
                                    [](const auto &e) { return e.name == "sandstorm"; });
    if (storm == library_.emitters.end()) {
        sort();
        return;
    }
    // Fixed world cells and a common wind keep clouds on course when walking or
    // orbiting. The upwind margin covers travel during the longest particle life.
    constexpr float cell = 12.f;
    const int cx = int(std::floor(camera.target.x / cell));
    const int cz = int(std::floor(camera.target.z / cell));
    const auto view = GetCameraMatrix(camera);
    const float gust = .78f + .22f * std::sin(float(time_) * .65f);
    for (int z = cz - 6; z <= cz + 5; ++z)
        for (int x = cx - 8; x <= cx + 5; ++x) {
            const uint32_t seed = uint32_t(worldSeed) ^ (uint32_t(x) * 73856093u) ^
                                  (uint32_t(z) * 19349663u) ^ 0x57a0d057u;
            const Vector3 anchor{(float(x) + .5f) * cell, 0, (float(z) + .5f) * cell};
            for (auto p : ParticleLibrary::sample(*storm, time_, seed)) {
                auto position = add(anchor, p.position);
                const float radius = std::hypot(position.x - camera.target.x, position.z - camera.target.z);
                if (radius > 54)
                    continue;
                const float height = ground(position);
                if (!std::isfinite(height))
                    continue;
                position.y = height + .7f + float(seed % 11) * .16f;
                const float edge = std::clamp((54 - radius) / 12, 0.f, 1.f);
                const float focusClear = .35f + .65f * std::clamp((radius - 1) / 5, 0.f, 1.f);
                p.alpha *= strength * gust * edge * focusClear;
                if (p.alpha > .003f)
                    append(size_t(storm - library_.emitters.begin()), p, position, 1, view);
            }
        }
    sort();
}
void ParticleEffects::drawLanterns(const Camera3D &camera,const std::vector<CanyonLantern> &lamps) {
    if(!soft_.id || lamps.empty())return;
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    for(const auto &lamp:lamps) {
        const auto [outer,inner]=lamp.sprites();
        DrawBillboard(camera,soft_,{outer.x,outer.y,outer.z},outer.w,{255,120,11,255});
        DrawBillboard(camera,soft_,{inner.x,inner.y,inner.z},inner.w,{255,173,57,255});
    }
    EndBlendMode();
    rlEnableDepthMask();
}
void ParticleEffects::draw(const Camera3D &camera) {
    if (particles_.empty()) return;
    const auto view = GetCameraMatrix(camera);
    const Vector3 screenUp{view.m1, view.m5, view.m9};
    rlDrawRenderBatchActive();
    rlDisableDepthMask(); // Keep depth testing: walls, logs and characters still cover the fire.
    rlDisableBackfaceCulling();
    for (bool additive : {false, true}) {
        BeginBlendMode(additive ? BLEND_ADDITIVE : BLEND_ALPHA);
        for (const auto &p : particles_) {
            if (p.kind != DrawParticle::Library) {
                if ((p.kind == DrawParticle::Glow) != additive) continue;
                if (p.kind != DrawParticle::Glow && p.kind != DrawParticle::Dust) {
                    rlPushMatrix();
                    rlTranslatef(p.position.x,p.position.y,p.position.z);
                    rlRotatef(p.rotation,1,0,0);
                    if (p.kind!=DrawParticle::Cube) {
                        rlRotatef(p.rotation*.72f,0,1,0);
                        if(p.kind==DrawParticle::Splinter)rlScalef(.62f,2.4f,.55f);
                        if(p.kind==DrawParticle::Straw)rlScalef(.38f,2.95f,.33f);
                        if(p.kind==DrawParticle::Crumb)rlScalef(1.3f,.84f,1.f);
                    }
                    DrawCube({},p.size,p.size,p.size,p.color);
                    rlPopMatrix();
                } else {
                    DrawBillboardPro(camera,soft_,{0,0,float(soft_.width),float(soft_.height)},
                        p.position,screenUp,{p.size,p.size},{p.size*.5f,p.size*.5f},0,p.color);
                }
                continue;
            }
            const auto &e = library_.emitters[p.emitter];
            if ((e.kind == ParticleKind::Additive) != additive) continue;
            const auto &r = resources_[p.emitter];
            if (e.kind == ParticleKind::Mesh) {
                rlDrawRenderBatchActive();
                SetShaderValue(shader_, emissionLocation_, &e.emission, SHADER_UNIFORM_FLOAT);
                for (int m = 0; m < r.model.meshCount; ++m) {
                    auto material = r.model.materials[r.model.meshMaterial[m]];
                    material.shader = shader_;
                    material.maps[MATERIAL_MAP_ALBEDO].color = p.color;
                    DrawMesh(r.model.meshes[m], material, p.transform);
                }
            } else {
                const auto texture=r.texture;
                DrawBillboardPro(camera, texture, {0,0,float(texture.width),float(texture.height)},
                    p.position, camera.up, {p.size,p.size}, {p.size*.5f,p.size*.5f}, p.rotation, p.color);
            }
        }
        EndBlendMode();
    }
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}
} // namespace dw
