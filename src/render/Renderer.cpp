#include "render/PlateauCollision.hpp"
#include "render/BendMarkers.hpp"
#include "core/ExhibitionText.hpp"
#include "combat/CanyonCampfire.hpp"
#include "render/CanyonLight.hpp"
#include "world/DungGeometry.hpp"
#include "world/SourceSecretRoom.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "world/MinePortalGeometry.hpp"
#include "render/Renderer.hpp"
#include "render/ActorVisibility.hpp"
#include "render/HudIcons.hpp"
#include "core/ExpeditionHud.hpp"
#include "core/BreakableModelReview.hpp"
#include "core/MedicineModelReview.hpp"
#include "items/Items.hpp"
#include "combat/PlayerShooting.hpp"
#include "render/MonsterVisuals.hpp"
#include "render/WorldPalette.hpp"
#include "world/PedestalGeometry.hpp"
#include "raymath.h"
#include "rlgl.h"
#include <iomanip>
#include <sstream>

namespace dw {
#ifdef ROURKE_REVIEW
void drawBendMarkers(const Simulation &run);
#endif
namespace {
constexpr Color Ink{17, 23, 26, 255}, Panel{26, 34, 36, 245}, Border{62, 72, 70, 255},
    Paper{236, 226, 201, 255}, Muted{148, 158, 146, 255}, Gold{224, 168, 86, 255}, Teal{112, 204, 180, 255},
    Rust{203, 86, 63, 255};
std::string number(uint64_t n) {
    return std::to_string(n);
}
void redHeart(float x,float y,float health,float sx,float sy,Color fill={222,65,62,255},Color empty={79,37,40,255}) {
    constexpr std::array<const char *,6> rows{{"01100110","11111111","11111111","01111110","00111100","00011000"}};
    const float filled=std::clamp(health,0.f,2.f)*4;
    for(size_t row=0;row<rows.size();++row)for(int col=0;col<8;++col)if(rows[row][col]=='1') {
        const Rectangle pixel{(x+float(col)*3)*sx,(y+float(row)*3)*sy,3*sx,3*sy};
        DrawRectangleRec(pixel,empty);
        const float width=std::clamp(filled-float(col),0.f,1.f);
        if(width>0)DrawRectangleRec({pixel.x,pixel.y,pixel.width*width,pixel.height},fill);
    }
}
void hudIcon(const hudIcons::Icon &icon,float x,float y,float sx,float sy,Color tint={}) {
    for(int row=0;row<6;++row)for(int col=0;col<8;++col) {
        const auto color=icon.pixel(col,row);
        if(color.a)DrawRectangleRec({x+col*3*sx,y+row*3*sy,3*sx,3*sy},tint.a?tint:color);
    }
}
void canyonIcon(const hudIcons::Icon &icon,float x,float centerY,float scale) {
    const float y=std::round(centerY-9*scale);
    hudIcon(icon,x+scale,y+2*scale,scale,scale,hudIcons::Shadow);
    hudIcon(icon,x,y,scale,scale);
}
std::string timeLabel(double seconds) {
    int s = int(seconds);
    return std::to_string(s / 60) + ":" + (s % 60 < 10 ? "0" : "") + std::to_string(s % 60);
}
void shadow(Vector3 p, float radius) {
    DrawCylinder({p.x, 0.025f, p.z}, radius, radius, 0.012f, 12, Color{24, 27, 26, 120});
}
void haloFlyModel(Vector3 at,float time,float scale=1) {
    const float wing=.16f+.06f*std::sin(time*42);
    DrawSphereEx(at,.23f*scale,6,8,Color{42,53,43,255});
    DrawSphereEx(add(at,{0,.04f*scale,.18f*scale}),.17f*scale,5,7,Color{89,101,62,255});
    for(float sign:{-1.f,1.f}) {
        const auto tip=add(at,{sign*.25f*scale,wing*scale,-.05f*scale});
        DrawSphereEx(tip,.17f*scale,4,6,Color{215,213,178,230});
        DrawSphereEx(add(at,{sign*.09f*scale,.08f*scale,.3f*scale}),.055f*scale,4,6,Color{225,172,65,255});
    }
}
void brotherBobbyModel(Vector3 at,Vector3 facing) {
    const Color blue{87,142,194,255},light{170,204,224,255};
    facing=unit(horizontal(facing));if(length(facing)<.1f)facing={0,0,1};
    const Vector3 side{-facing.z,0,facing.x};
    DrawSphereEx(at,.27f,6,8,blue);
    const auto head=add(at,{0,.32f,0});DrawSphereEx(head,.32f,7,9,light);
    for(float sign:{-1.f,1.f}) {
        DrawSphereEx(add(add(head,mul(facing,.28f)),mul(side,sign*.11f)),.052f,5,6,Ink);
        DrawSphereEx(add(at,mul(side,sign*.29f)),.105f,5,6,blue);
    }
    DrawCylinderEx(add(head,{0,.27f,0}),add(head,{0,.34f,0}),.36f,.29f,8,Color{91,69,50,255});
    DrawCylinderEx(add(head,{0,.33f,0}),add(head,{0,.53f,0}),.22f,.19f,8,Color{118,86,55,255});
}
bool propOccludes(const Breakable &prop,const Camera3D &camera,Vector3 player) {
    PlayerOcclusion occlusion;occlusion.set(camera,player);
    if(!prop.solid()||!occlusion.intersects(prop.bounds))return false;
    for(auto target:occlusion.targets()) {
        const auto ray=occlusion.rayTo(target);
        const auto hit=GetRayCollisionBox(ray,{prop.bounds.min,prop.bounds.max});
        if(hit.hit&&hit.distance<distance(ray.position,target)-.15f)return true;
    }
    return false;
}
void fracturedRock(Box box,Color color) {
    const auto center=mul(add(box.min,box.max),.5f),size=sub(box.max,box.min);
    const std::array<Vector2,8> rim{{{-1,-.55f},{-.55f,-1},{.6f,-1},{1,-.45f},
                                    {1,.6f},{.5f,1},{-.6f,1},{-1,.4f}}};
    const Vector3 crown{center.x-.07f*size.x,box.max.y,center.z+.05f*size.z};
    auto point=[&](int i,float y) {return Vector3{center.x+rim[size_t(i)].x*size.x*.5f,y,
                                                center.z+rim[size_t(i)].y*size.z*.5f};};
    auto face=[&](Vector3 a,Vector3 b,Vector3 c,float value) {
        auto n=unit(Vector3CrossProduct(sub(b,a),sub(c,a)));
        if(dot(n,sub(mul(add(add(a,b),c),1.f/3),center))<0){std::swap(b,c);n=mul(n,-1);}
        rlColor4ub(static_cast<unsigned char>(color.r*value),static_cast<unsigned char>(color.g*value),
                    static_cast<unsigned char>(color.b*value),color.a);
        rlNormal3f(n.x,n.y,n.z);
        for(auto p:{a,b,c})rlVertex3f(p.x,p.y,p.z);
    };
    rlBegin(RL_TRIANGLES);
    for(int i=0;i<8;++i) {
        const int j=(i+1)%8;
        auto a=point(i,box.min.y),b=point(j,box.min.y);
        auto c=point(j,box.min.y+size.y*.8f),d=point(i,box.min.y+size.y*.8f);
        const float shade=.92f+.02f*float(i%4);
        face(a,b,c,shade);face(a,c,d,shade);face(d,c,crown,1.f);
    }
    rlEnd();
}
void breakableModel(const Breakable &p,float time,Color stone,unsigned char alpha=255,bool depthOnly=false,bool drawBody=true) {
    auto tint=[&](Color c){c.a=alpha;return c;};
    const auto center=mul(add(p.bounds.min,p.bounds.max),.5f),size=sub(p.bounds.max,p.bounds.min);
    const auto base=Vector3{center.x,.035f,center.z};
    if(p.kind==BreakableKind::Dung) {
        if(!drawBody)return;
        const Color dirt=tint({88,65,39,255}),dry=tint({122,91,53,255});
        if(p.destroyed) {
            // Separate low crumbs leave visible floor between them, without a
            // polygonal foundation or a silhouette resembling intact cover.
            constexpr std::array<Vector3,5> offsets{{{-.24f,0,-.15f},{.17f,0,-.09f},
                {-.1f,0,.20f},{.30f,0,.18f},{.01f,0,.01f}}};
            constexpr std::array<float,5> sizes{.055f,.08f,.04f,.06f,.045f};
            const float angle=float(p.id%29)*2.399963f;
            const float remnantScale=DungRemnantFootprintScale/DungFootprintScale;
            for(size_t i=0;i<offsets.size();++i) {
                const auto at=add(base,rotateY({offsets[i].x*size.x*remnantScale,0,offsets[i].z*size.z*remnantScale},angle));
                const float radius=std::min(.18f,size.x*remnantScale*sizes[i]);
                rlPushMatrix();rlTranslatef(at.x,.02f+radius*.3f,at.z);
                rlScalef(radius,radius*.4f,radius*.75f);
                DrawSphereEx({},1,3,6,i%2?dry:dirt);rlPopMatrix();
            }
            return;
        }
        const float intact=float(p.health)/float(std::max(1,p.initialHealth));
        DrawCylinderEx(base,add(base,{0,.1f,0}),size.x*.48f,size.x*.42f,7,dirt);
        if(!p.destroyed) {
            const float height=.3f+(size.y-.3f)*intact;
            DrawCylinderEx(add(base,{0,.09f,0}),add(base,{.08f,height*.65f,0}),size.x*.42f,size.x*.25f,7,dirt);
            DrawCylinderEx(add(base,{.08f,height*.65f,0}),add(base,{-.06f,height,0}),size.x*.26f,.04f,6,dry);
        }
        return;
    }
    if(p.destroyed) {
        if(!drawBody)return;
        // Low, nonblocking remnants are visibly flat and cannot resemble intact cover.
        for(int i=0;i<4;++i) {
            auto at=add(base,{(float(i%2)-.5f)*size.x*.45f,.04f,(float(i/2)-.5f)*size.z*.45f});
            DrawCube(at,size.x*.22f,.08f,size.z*.2f,tint(stone));
        }
        return;
    }
    const Color seam=tint({57,44,37,255});
    if(p.kind==BreakableKind::BasementAltRock) {
        if(!drawBody)return;
        // Basement's alternate rocks are pottery. Same bounds feed navigation,
        // picking and the solid clay body; an open rim distinguishes them.
        const auto clay=tint({152,91,56,255});
        const float radius=std::min(size.x,size.z)*.48f;
        DrawCylinderEx(base,add(base,{0,size.y*.18f,0}),radius*.55f,radius*.75f,8,clay);
        DrawCylinderEx(add(base,{0,size.y*.18f,0}),add(base,{0,size.y*.70f,0}),radius*.75f,radius,8,clay);
        DrawCylinderEx(add(base,{0,size.y*.70f,0}),add(base,{0,size.y*.92f,0}),radius,radius*.55f,8,clay);
        DrawCylinderEx(add(base,{0,size.y*.92f,0}),add(base,{0,size.y,0}),radius*.6f,radius*.6f,8,tint({180,120,77,255}));
        DrawCylinderEx(add(base,{0,size.y+.002f,0}),add(base,{0,size.y+.004f,0}),radius*.43f,radius*.43f,8,seam);
        return;
    }
    if(p.kind==BreakableKind::SourceTnt) {
        const auto wood=tint({133,83,44,255}),red=tint({166,51,34,255});
        if(drawBody) {
            DrawCubeV(add(base,{0,size.y*.38f,0}),{size.x*.94f,size.y*.76f,size.z*.94f},wood);
            for(float side:{-1.f,1.f}) {
                DrawCubeV(add(base,{side*size.x*.39f,size.y*.4f,0}),{size.x*.12f,size.y*.8f,size.z},seam);
                DrawCubeV(add(base,{0,size.y*.4f,side*size.z*.39f}),{size.x,size.y*.8f,size.z*.12f},seam);
            }
            for(int i=-1;i<=1;++i)DrawCylinderEx(add(base,{float(i)*size.x*.24f,size.y*.78f,-size.z*.35f}),add(base,{float(i)*size.x*.24f,size.y*.78f,size.z*.35f}),size.y*.13f,size.y*.13f,7,red);
        }
        // Visible wear uses the four source damage states, independent of gun damage.
        for(int i=0;i<4-p.health;++i)DrawCylinderEx(add(base,{-size.x*.3f+i*size.x*.2f,size.y*.2f,size.z*(drawBody?.48f:.505f)}),add(base,{-size.x*.2f+i*size.x*.2f,size.y*.65f,size.z*(drawBody?.48f:.505f)}),.025f,.025f,4,seam);
        if(p.fuse>=0&&!depthOnly)DrawSphereEx(add(base,{0,size.y,0}),.16f,4,6,tint(Gold));
        return;
    }
    if(p.kind==BreakableKind::PowderBarrel) {
        if(drawBody) {
            DrawCylinderEx(base,add(base,{0,size.y-.035f,0}),size.x*.5f,size.x*.5f,8,tint({119,66,43,255}));
            for(float y:{.24f,1.08f})
                DrawCylinderEx({center.x,y,center.z},{center.x,y+.1f,center.z},size.x*.51f,size.x*.51f,8,seam);
            DrawCylinderEx({center.x,size.y,center.z},{center.x+.12f,size.y+.26f,center.z},.04f,.03f,5,tint(Paper));
            // An X identifies explosive powder without relying on red alone.
            for(float side:{-1.f,1.f}) {
                const float z=center.z+side*(size.z*.5f+.012f);
                DrawCylinderEx({center.x-.24f,.42f,z},{center.x+.24f,.87f,z},.035f,.035f,5,tint(Gold));
                DrawCylinderEx({center.x-.24f,.87f,z},{center.x+.24f,.42f,z},.035f,.035f,5,tint(Gold));
            }
        }
        if(!drawBody)DrawCylinderEx({center.x,size.y,center.z},{center.x+.12f,size.y+.26f,center.z},.04f,.03f,5,tint(Paper));
        if(p.fuse>=0&&!depthOnly) {
            DrawSphereEx({center.x+.12f,size.y+.29f,center.z},.1f,4,6,tint(Gold));
            // This runs under the lit primitive shader, which obtains face
            // normals from derivatives. GL_LINES have degenerate derivatives
            // and can produce NaNs that spread through HDR post-processing.
            const Color warning{235,115,52,static_cast<unsigned char>(150+70*std::sin(time*24))};
            for(int n=0;n<32;++n) {
                const auto a=add({center.x,.06f,center.z},rotateY({3.6f,0,0},float(n)*2*Pi/32));
                const auto b=add({center.x,.06f,center.z},rotateY({3.6f,0,0},float(n+1)*2*Pi/32));
                DrawCylinderEx(a,b,.018f,.018f,4,warning);
            }
        }
        return;
    }
    if(p.kind==BreakableKind::CacheGate) {
        const bool horizontal=size.x>size.z;
        DrawCubeV(center,size,tint({102,72,49,255}));
        for(int i=0;i<7;++i) {
            auto at=center;const float offset=(float(i)/6-.5f)*(horizontal?size.x:size.z)*.92f;
            if(horizontal)at.x+=offset;else at.z+=offset;
            DrawCube(at,horizontal?.035f:size.x+.025f,size.y,horizontal?size.z+.025f:.035f,seam);
        }
        for(int i=0;i<2;++i) {
            const float y=.5f+float(i)*.85f;
            DrawCube({center.x,y,center.z},size.x+.06f,.13f,size.z+.06f,tint(i>=p.health?Rust:Muted));
        }
        if(p.health==1) {
            for(float side:{-1.f,1.f}) {
                auto a=center,b=center;a.y=.2f;b.y=1.65f;
                if(horizontal){a.z=b.z=center.z+side*(size.z*.5f+.03f);a.x-=.24f;b.x+=.3f;}
                else {a.x=b.x=center.x+side*(size.x*.5f+.03f);a.z-=.24f;b.z+=.3f;}
                DrawCylinderEx(a,b,.065f,.035f,5,seam);
            }
        }
        return;
    }
    if(p.kind==BreakableKind::CacheSide) {
        // Old fitted-stone storage walls: broad courses and joints, not bright flat slabs.
        DrawCubeV(center,size,tint(stone));
        for(float y:{.57f,1.19f})DrawCube({center.x,y,center.z},size.x+.012f,.024f,size.z+.012f,seam);
        return;
    }
    if(!drawBody)return; // Loaded rock models carry fitted surface crack/ore cues.
    fracturedRock(p.bounds,tint(stone));
    for(float side:{-1.f,1.f}) {
        const float z=center.z+side*(size.z*.5f+.012f);
        const Color mark=p.kind==BreakableKind::OreSeam?tint(Gold):seam;
        const std::array<Vector3,4> points{{{center.x-.3f,.08f,z},{center.x+.14f,.51f,z},
                                         {center.x-.12f,.83f,z},{center.x+.32f,size.y*.8f,z}}};
        for(size_t i=1;i<points.size();++i)DrawCylinderEx(points[i-1],points[i],.045f,.035f,5,mark);
    }
    const Vector3 crown{center.x-.07f*size.x,size.y+.02f,center.z+.05f*size.z};
    for(float side:{-1.f,1.f})
        DrawCylinderEx({center.x,size.y*.8f+.02f,center.z+side*size.z*.5f},crown,.04f,.03f,5,
                      p.kind==BreakableKind::OreSeam?tint(Gold):seam);
}
void projectileMesh(Vector3 p, float radius, Color color,Vector3 axis={0,1,0},float stretch=1) {
    // Eight triangle faces remain a real 3D volume, with no per-vertex trigonometry.
    const auto right=std::abs(axis.y)>.9f?Vector3{1,0,0}:unit(Vector3{axis.z,0,-axis.x});
    const auto up=unit(Vector3CrossProduct(right,axis));
    const std::array<Vector3,6> points{{add(p,mul(right,radius)),add(p,mul(up,radius)),
                                      sub(p,mul(right,radius)),sub(p,mul(up,radius)),
                                      add(p,mul(axis,radius*stretch)),sub(p,mul(axis,radius*stretch))}};
    rlBegin(RL_TRIANGLES);
    rlColor4ub(color.r, color.g, color.b, color.a);
    for (int i = 0; i < 4; ++i) {
        for (int index : {4, (i + 1) % 4, i, i, (i + 1) % 4, 5}) {
            const auto &v = points[size_t(index)];
            rlVertex3f(v.x, v.y, v.z);
        }
    }
    rlEnd();
}
void effectRings(Vector3 center, float radius, Color color) {
    static const auto circle = [] {
        std::array<Vector2, 24> points{};
        for (size_t i = 0; i < points.size(); ++i) {
            float angle = 2 * Pi * float(i) / float(points.size());
            points[i] = {std::cos(angle), std::sin(angle)};
        }
        return points;
    }();
    rlBegin(RL_LINES);
    rlColor4ub(color.r, color.g, color.b, color.a);
    for (size_t i = 0; i < circle.size(); ++i) {
        for (size_t j : {i, (i + 1) % circle.size()}) {
            rlVertex3f(center.x + circle[j].x * radius, 0.08f, center.z + circle[j].y * radius);
        }
        for (size_t j : {i, (i + 1) % circle.size()}) {
            rlVertex3f(center.x + circle[j].x * radius, center.y + circle[j].y * radius, center.z);
        }
        for (size_t j : {i, (i + 1) % circle.size()}) {
            rlVertex3f(center.x, center.y + circle[j].x * radius, center.z + circle[j].y * radius);
        }
    }
    rlEnd();
}
void lanternPost(Vector3 p) {
    DrawCylinder({p.x, 0, p.z}, 0.10f, 0.15f, 2.4f, 6, Color{65, 54, 43, 255});
}
void lantern(Vector3 p, Color color, bool imported = false) {
    if (imported) {
        DrawSphereEx({p.x, 2.18f, p.z}, 0.14f, 4, 6, color);
        return;
    }
    DrawCube({p.x, 2.25f, p.z}, 0.42f, 0.5f, 0.42f, color);
    DrawCylinder({p.x, 2.55f, p.z}, 0, 0.42f, 0.24f, 4, Color{46, 43, 37, 255});
}
void cowboy(Vector3 p, Vector3 direction, Color coat, float scale, bool boss = false,
            bool drawShadow = true) {
    if (drawShadow)
        shadow(p, 0.7f * scale);
    DrawCube({p.x, 0.45f * scale, p.z}, 0.55f * scale, 0.9f * scale, 0.45f * scale, coat);
    DrawCube({p.x, 1.0f * scale, p.z}, 0.8f * scale, 0.6f * scale, 0.5f * scale, coat);
    DrawSphereEx({p.x, 1.5f * scale, p.z}, 0.27f * scale, 6, 8, boss ? Teal : Color{195, 159, 112, 255});
    DrawCylinder({p.x, 1.66f * scale, p.z}, 0.58f * scale, 0.58f * scale, 0.08f * scale, 12,
                 Color{40, 33, 29, 255});
    DrawCylinder({p.x, 1.7f * scale, p.z}, 0.31f * scale, 0.36f * scale, 0.3f * scale, 8,
                 Color{59, 47, 35, 255});
    Vector3 hand = add({p.x, 1.05f * scale, p.z}, mul(direction, 0.52f * scale));
    DrawCylinderEx(hand, add(hand, mul(direction, 0.55f * scale)), 0.09f * scale, 0.09f * scale, 6,
                   Color{158, 163, 153, 255});
    DrawCube(add({p.x, 1.15f * scale, p.z}, mul(direction, 0.29f * scale)), 0.16f * scale, 0.16f * scale,
             0.16f * scale, Gold);
}
void enemyModel(const Enemy &enemy, const MechanicsLibrary &content, bool drawShadow = true, bool drawBody = true) {
    if(enemy.monster==monsterId(227)||enemy.monster==monsterId(277)){
        if(drawBody)drawBonyModel(enemy,drawShadow);
        return;
    }
    if(const auto *rules=content.environmentActor(enemy.monster)) {
        if(drawBody)drawEnvironmentActorModel(enemy,*rules,drawShadow);
        return;
    }
    if(enemy.duke){if(drawBody)drawDukeModel(enemy,drawShadow);return;}
    if(enemy.monstro){if(drawBody)drawMonstroModel(enemy,drawShadow);return;}
    if(retiredCustomBoss(enemy.bossKind))return;
    if(!drawBody&&(enemy.segmentedEncounter||enemy.monster.type==906||
       enemy.monster.type==69||enemy.monster.type==68||enemy.monster==monsterId(809)))return;
    if(enemy.segmentedEncounter){drawSegmentedBossModel(enemy,drawShadow);return;}
    if(content.hornfel(enemy.monster)||content.hornfelDecoy(enemy.monster)){drawHornfelModel(enemy,drawShadow);return;}
    if(content.loki(enemy.monster)){drawLokiModel(enemy,drawShadow);return;}
    if(enemy.bossKind==BossKind::Isaac){drawPeepModel(enemy,drawShadow);return;}
    if(content.flyBomb(enemy.monster)){if(drawBody)drawFlyBombModel(enemy,drawShadow);return;}
    if(const auto *boom=content.boomFly(enemy.monster)){if(drawBody)drawBoomFlyModel(enemy,*boom,drawShadow);return;}
    if (enemy.kind == EnemyKind::Monster) {
        const float scale=enemy.statuses?enemy.statuses->visualScale:1;
        if(scale!=1) {
            const auto anchor=add(enemy.position,{0,-.85f,0});
            rlPushMatrix();rlTranslatef(anchor.x,anchor.y,anchor.z);
            rlScalef(scale,scale,scale);rlTranslatef(-anchor.x,-anchor.y,-anchor.z);
        }
        drawMonsterModel(enemy, *content.monster(enemy.monster), drawShadow, content.charge(enemy.monster), drawBody);
        if(scale!=1)rlPopMatrix();
        return;
    }
    rlPushMatrix();
    rlScalef(1, 1 + .018f * std::sin(enemy.animationTime() * 2.2f + float(enemy.id)), 1);
    static constexpr std::array<Color, size_t(EnemyKind::Count)> coats{{{159, 64, 48, 255},
                                                                        {118, 105, 84, 255},
                                                                        {159, 91, 38, 255},
                                                                        {146, 158, 169, 255},
                                                                        {180, 135, 43, 255},
                                                                        {80, 94, 102, 255},
                                                                        {107, 65, 40, 255},
                                                                        {116, 67, 153, 255},
                                                                        {154, 127, 63, 255},
                                                                        {80, 99, 71, 255},
                                                                        {130, 58, 28, 255},
                                                                        {85, 114, 143, 255},
                                                                        {153, 114, 197, 220},
                                                                        {155, 62, 40, 255},
                                                                        {83, 102, 111, 255},
                                                                        {40, 58, 52, 255}}};
    const Color coat = enemy.flash > 0 ? Paper : coats[size_t(enemy.kind)];
    const Vector3 p = enemy.position, facing = enemy.facing;
    const Vector3 side{-facing.z, 0, facing.x};
    const bool winding = enemy.state == EnemyState::Windup;
    const Vector3 hand = add({p.x, winding ? 1.65f : 1.05f, p.z}, mul(facing, 0.55f));
    const Color metal{153, 164, 169, 255};
    if (enemy.kind == EnemyKind::Spitter) {
        if (drawShadow)
            shadow(p, 0.8f);
        DrawSphereEx({p.x, 0.65f, p.z}, 0.78f, 8, 10, coat);
        DrawSphereEx(add(p, mul(facing, 0.65f)), 0.3f, 6, 8, winding ? Gold : Rust);
        for (float sign : {-1.0f, 1.0f})
            DrawSphereEx(add({p.x, 1.15f, p.z}, mul(side, sign * 0.48f)), 0.16f, 4, 6, Gold);
    } else if (enemy.kind == EnemyKind::PowderHusk) {
        if (drawShadow)
            shadow(p, 0.8f);
        DrawCylinder({p.x, 0.2f, p.z}, 0.6f, 0.55f, 1.25f, 10, coat);
        for (float height : {0.4f, 1.2f})
            DrawCylinder({p.x, height, p.z}, 0.62f, 0.62f, 0.12f, 10, Ink);
        DrawLine3D({p.x, 1.45f, p.z}, {p.x + 0.3f, 1.85f, p.z}, Gold);
        DrawSphereEx({p.x + 0.3f, 1.85f, p.z}, 0.12f, 4, 6, Rust);
    } else if (enemy.kind == EnemyKind::Preacher || enemy.kind == EnemyKind::BellRinger ||
               enemy.kind == EnemyKind::Wraith) {
        const bool wraith = enemy.kind == EnemyKind::Wraith;
        const float lift = wraith ? 0.25f + 0.12f * std::sin(enemy.animationTime() * 3) : 0;
        if (drawShadow)
            shadow(p, 0.7f);
        DrawCylinder({p.x, lift, p.z}, 0.3f, 0.65f, 1.5f, 8, coat);
        DrawSphereEx({p.x, 1.8f + lift, p.z}, 0.32f, 6, 8, coat);
        if (enemy.kind == EnemyKind::Preacher) {
            DrawCube(hand, 0.85f, 0.16f, 0.55f, Paper);
            DrawCube(add(hand, {0, 0.09f, 0}), 0.07f, 0.02f, 0.46f, Rust);
        } else if (enemy.kind == EnemyKind::BellRinger) {
            DrawCylinder(add(hand, {0, -0.55f, 0}), 0.22f, 0.65f, 0.8f, 10, Gold);
            DrawSphereEx(add(hand, {0, -0.58f, 0}), 0.13f, 4, 6, Ink);
        } else {
            const Vector3 light = add(hand, mul(side, 0.6f));
            DrawCube(light, 0.35f, 0.55f, 0.35f, coat);
            DrawSphereWires(light, 0.42f, 5, 8, Paper);
        }
    } else if (enemy.kind == EnemyKind::Rusher || enemy.kind == EnemyKind::Prospector ||
               enemy.kind == EnemyKind::Ironhide || enemy.kind == EnemyKind::Railbreaker) {
        const float scale =
            enemy.kind == EnemyKind::Ironhide || enemy.kind == EnemyKind::Railbreaker ? 1.35f : 1;
        if (drawShadow)
            shadow(p, 0.65f * scale);
        DrawCylinder({p.x, 0, p.z}, 0.38f * scale, 0.58f * scale, 1.25f * scale, 6, coat);
        DrawSphereEx({p.x, 1.5f * scale, p.z}, 0.3f * scale, 6, 8, Color{181, 131, 82, 255});
        if (enemy.kind == EnemyKind::Rusher) {
            DrawCylinderEx(hand, add(hand, {0, 0.75f, 0}), 0.07f, 0.07f, 5, Gold);
            DrawCylinderEx(add(add(hand, {0, 0.65f, 0}), mul(side, -0.48f)),
                           add(add(hand, {0, 0.65f, 0}), mul(side, 0.48f)), 0.09f, 0.04f, 5, metal);
        } else if (enemy.kind == EnemyKind::Prospector) {
            for (float offset : {-0.2f, 0.0f, 0.2f})
                DrawCylinderEx(add(hand, mul(side, offset)), add(add(hand, mul(side, offset)), {0, 0.55f, 0}),
                               0.085f, 0.085f, 6, Rust);
            DrawSphereEx({p.x, 1.72f, p.z}, 0.25f, 5, 6, Gold);
        } else if (enemy.kind == EnemyKind::Ironhide) {
            // Rotate the broad furnace plate with the armor's actual facing.
            rlPushMatrix();
            rlTranslatef(p.x + facing.x * 0.6f, 1.05f, p.z + facing.z * 0.6f);
            rlRotatef(std::atan2(facing.x, facing.z) * 180 / Pi, 0, 1, 0);
            DrawCube({}, 1.45f, 1.7f, 0.22f, metal);
            DrawCube({0, 0.2f, 0.13f}, 0.85f, 0.16f, 0.06f, Rust);
            rlPopMatrix();
        } else {
            for (float offset : {-0.7f, 0.7f}) {
                Vector3 rail = add({p.x, 1.8f, p.z}, mul(side, offset));
                DrawCylinderEx(sub(rail, mul(facing, 0.5f)), add(rail, mul(facing, 0.8f)), 0.18f, 0.18f, 4,
                               metal);
            }
        }
    } else {
        cowboy(p, facing, coat, 1, false,
               drawShadow);
        if (enemy.kind == EnemyKind::Shotgun || enemy.kind == EnemyKind::Sharpshooter) {
            Vector3 barrel = add({p.x, 1.05f, p.z}, mul(facing, 0.5f));
            const float reach = enemy.kind == EnemyKind::Sharpshooter ? 1.25f : 0.75f;
            for (float offset : {-0.08f, 0.08f})
                DrawCylinderEx(add(barrel, mul(side, offset)),
                               add(add(barrel, mul(side, offset)), mul(facing, reach)), 0.065f, 0.065f, 6,
                               metal);
            if (enemy.kind == EnemyKind::Sharpshooter)
                DrawSphereEx(add(barrel, {0, 0.2f, 0}), 0.12f, 4, 6, Rust);
        } else if (enemy.kind == EnemyKind::Hangman) {
            DrawCircle3D(add(hand, mul(side, 0.4f)), 0.45f, {0, 1, 0}, 0, Gold);
            DrawCylinderEx(hand, add(hand, {0.25f, 0.45f, 0}), 0.08f, 0.08f, 6, metal);
        } else if (enemy.kind == EnemyKind::Marshal)
            DrawSphereWires({p.x, 1.2f, p.z}, 0.45f, 4, 4, Paper);
        else if (enemy.kind == EnemyKind::Chainbound)
            for (float offset : {-0.6f, 0.6f})
                DrawSphereWires(add(hand, mul(side, offset)), 0.2f, 4, 6, metal);
    }
    rlPopMatrix();
}
void enemyWarning(const Enemy &enemy, const Simulation &run, bool visualHelpers) {
    if(enemy.mushroom)return; // Cap reveal telegraphs its fixed-axis cross; an aimed ray would misrepresent it.
    if(enemy.targetHop) {
        drawMonsterWarning(enemy,run,visualHelpers);
        return;
    }
    if(run.content->hornfel(enemy.monster)||run.content->hornfelDecoy(enemy.monster))return; // Rail motion and visible held bombs communicate its actions.
    if(run.content->loki(enemy.monster)) {
        if(enemy.state==EnemyState::Windup)DrawCircle3D({enemy.position.x,.08f,enemy.position.z},enemy.radius+.2f,{1,0,0},90,Gold);
        return;
    }
    if(enemy.bossKind==BossKind::Isaac) {
        if(enemy.state==EnemyState::Windup||enemy.hop.active) {
            const bool bloat=run.content->bloat(enemy.monster)!=nullptr;
            auto at=(enemy.bossAttack==2||(bloat&&enemy.bossAttack==1))?enemy.target:enemy.position;at.y=.09f;
            const auto *p=run.content->peep(enemy.monster);
            const auto *b=run.content->bloat(enemy.monster);
            const float radius=enemy.bossAttack==0?(p?p->creepRadius:b?b->creepRadius:enemy.radius+.5f):enemy.radius+.5f;
            DrawCircle3D(at,radius,{1,0,0},90,Gold);
            if(enemy.bossAttack==2)DrawCircle3D(at,.35f,{1,0,0},90,Paper);
        }
        return;
    }
    if (enemy.kind == EnemyKind::Monster) {
        drawMonsterWarning(enemy, run, visualHelpers);
        return;
    }
    auto circle = [](Vector3 at, float radius, Color color) {
        at.y = 0.09f;
        DrawCircle3D(at, radius, {1, 0, 0}, 90, color);
    };
    if (enemy.aura > 0)
        circle(enemy.position, 6, Color{183, 125, 216, 210});
    if (enemy.state == EnemyState::Stunned) {
        DrawSphereWires(add(enemy.position, {0, 1.6f, 0}), 0.35f, 4, 6, Gold);
        return;
    }
    if (enemy.state == EnemyState::Teleporting) {
        circle(enemy.target, 0.9f, Color{193, 148, 234, 255});
        circle(enemy.target, 0.3f + enemy.stateTime, Paper);
        DrawLine3D(enemy.position, enemy.target, Color{158, 119, 192, 120});
        return;
    }
    if (enemy.state != EnemyState::Windup)
        return;
    const float progress = 1 - std::clamp(enemy.stateTime / enemyDefinition(enemy.kind).windup, 0.0f, 1.0f);
    const Color warning{255, static_cast<unsigned char>(115 + progress * 80), 65, 255};
    Vector3 direction = unit(sub(enemy.target, enemy.position));
    auto line = [&](Vector3 aim, float range) {
        Vector3 end = add(enemy.position, mul(aim, range));
        float fraction = 1;
        for (const auto &wall : run.arena.walls) {
            const auto hit = segmentBox(enemy.position, end, wall);
            if (hit.hit)
                fraction = std::min(fraction, hit.t);
        }
        end = add(enemy.position, mul(sub(end, enemy.position), fraction));
        DrawLine3D({enemy.position.x, 0.09f, enemy.position.z}, {end.x, 0.09f, end.z}, warning);
    };
    switch (enemy.kind) {
    case EnemyKind::Prospector:
    case EnemyKind::Spitter:
        circle(enemy.target, enemy.kind == EnemyKind::Prospector ? 2.8f : 2.3f, warning);
        break;
    case EnemyKind::BellRinger:
        circle(enemy.position, 1 + progress * 2, warning);
        circle(enemy.position, 11, Color{203, 86, 63, 110});
        break;
    case EnemyKind::Rusher:
    case EnemyKind::PowderHusk:
    case EnemyKind::Ironhide:
        line(rotateY(direction, -0.7f), enemy.kind == EnemyKind::Ironhide ? 2.6f : 2.1f);
        line(rotateY(direction, 0.7f), enemy.kind == EnemyKind::Ironhide ? 2.6f : 2.1f);
        break;
    case EnemyKind::Shotgun:
        for (float angle : {-0.34f, 0.0f, 0.34f})
            line(rotateY(direction, angle), 9);
        break;
    case EnemyKind::Sharpshooter:
        line(direction, 32);
        break;
    case EnemyKind::Railbreaker:
        line(direction, 15.4f);
        break;
    case EnemyKind::Hangman:
        line(direction, 14);
        break;
    case EnemyKind::Preacher:
        circle(enemy.position, 6, warning);
        break;
    default:
        break;
    }
    DrawSphereEx(add(enemy.position, mul(direction, enemy.radius + 0.2f)), 0.1f + progress * 0.15f, 4, 6,
                 warning);
}
constexpr Vector3 DynamiteFuseTip{.63f,.12f,0};
void dynamiteStick(Vector3 p,float scale=1) {
    const auto end=add(p,Vector3{.45f*scale,0,0});
    DrawCylinderEx(sub(p,Vector3{.45f*scale,0,0}),end,.15f*scale,.15f*scale,8,Rust);
    for(float x:{-.25f,.25f})
        DrawCylinderEx(add(p,{(x-.04f)*scale,0,0}),add(p,{(x+.04f)*scale,0,0}),
                       .16f*scale,.16f*scale,8,Paper);
    DrawCylinderEx(end,add(p,mul(DynamiteFuseTip,scale)),.025f*scale,.025f*scale,5,Gold);
}
void dynamiteTransform(const Hazard &hazard) {
    rlTranslatef(hazard.position.x,hazard.position.y,hazard.position.z);
    if(hazard.secondary)rlScalef(.7f,.7f,.7f);
    rlRotatef(hazard.settled?25:hazard.age*210,0,1,0);
}
void drawHazard(const Hazard &hazard,const BombModels *bombModels=nullptr,bool visualHelpers=false) {
    if(hazard.kind==HazardKind::FireWave) {
        const float span=planarDistance(hazard.origin,hazard.position);
        const int count=std::clamp(int(std::ceil(span/.55f)),1,80);
        const auto direction=unit(sub(hazard.position,hazard.origin));
        const Vector3 side{-direction.z,0,direction.x};
        for(int n=0;n<=count;++n) {
            auto at=add(hazard.origin,mul(direction,span*float(n)/float(count)));at.y=.06f;
            const float height=.65f+.2f*std::sin(hazard.age*14+float(n)*1.7f);
            DrawCylinder(at,hazard.radius,hazard.radius,.035f,6,{138,56,29,140});
            DrawCylinder(at,.02f,hazard.radius*.6f,height,5,{225,92,30,255});
            const auto spark=add(at,mul(side,(n%2?1.f:-1.f)*hazard.radius*.45f));
            DrawCylinder(spark,0,hazard.radius*.27f,height*.8f,5,{255,197,84,255});
        }
        return;
    }
    if(hazard.kind==HazardKind::RockWave) {
        if(hazard.rockWave) {
            const auto &wave=*hazard.rockWave;
            for(size_t n=0;n<wave.trail.size();++n) {
                auto at=wave.trail[n];at.y=.025f;
                const float strength=float(n+1)/float(wave.trail.size());
                const float radius=wave.rules.visualRadius*(.5f+.5f*strength);
                DrawCylinder(at,0,radius,radius*1.8f,5,{154,130,97,255});
                DrawCylinder(add(at,{radius*.5f,0,radius*.35f}),0,radius*.6f,radius,5,{184,156,113,255});
            }
            return;
        }
        const auto direction=unit(horizontal(hazard.velocity));
        const float speed=length(hazard.velocity),trail=std::min(hazard.age,hazard.waveTrail)*speed;
        const Vector3 side{-direction.z,0,direction.x};
        for(int n=0;n<7;++n) {
            const float fraction=float(n)/7,offset=trail*fraction;
            auto at=sub(hazard.position,mul(direction,offset));at.y=.04f;
            const float height=(1-fraction)*hazard.radius*1.8f;
            DrawCylinder(add(at,mul(side,(n%2?.16f:-.16f))),0,hazard.radius*(1-.5f*fraction),height,5,
                n%2?Color{151,119,85,255}:Color{181,148,104,255});
        }
        DrawCircle3D({hazard.position.x,.09f,hazard.position.z},hazard.radius,{1,0,0},90,Gold);
        return;
    }
    if (hazard.kind == HazardKind::PlayerDynamite || hazard.kind == HazardKind::BossCharge) {
        const auto p = hazard.position;
        const float fuse = std::clamp(hazard.age / hazard.delay, 0.f, 1.f);
        if(visualHelpers) DrawCircle3D({p.x, .07f, p.z}, hazard.radius, {1, 0, 0}, 90, Rust);
        if(visualHelpers) DrawCircle3D({p.x, .08f, p.z}, hazard.radius * fuse, {1, 0, 0}, 90, hazard.kicked?Teal:Gold);
        if(hazard.kind==HazardKind::BossCharge) {
            if(visualHelpers) DrawCircle3D({p.x,.09f,p.z},hazard.radius+.12f,{1,0,0},90,Paper);
            if(visualHelpers&&hazard.age<.7f)DrawCircle3D({hazard.origin.x,.1f,hazard.origin.z},hazard.radius,{1,0,0},90,Gold);
        }
        shadow(p, .45f);
        rlPushMatrix();
        dynamiteTransform(hazard);
        const bool bundle=hazard.kind==HazardKind::BossCharge&&bombModels&&bombModels->ready(BombModels::Super);
        if(hazard.kind==HazardKind::BossCharge&&!bundle) {
            for (float z : {-.12f, .12f})
                DrawCylinderEx({-.4f, 0, z}, {.4f, 0, z}, .12f, .12f, 8, Rust);
            DrawCylinderEx({-.4f, .17f, 0}, {.4f, .17f, 0}, .12f, .12f, 8, Color{194, 63, 40, 255});
            DrawCube({0, .055f, 0}, .14f, .38f, .5f, Paper);
            DrawCylinderEx({.4f, .17f, 0}, {.58f, .3f, 0}, .025f, .02f, 4, Gold);
        } // Ordinary charge bodies use the shared pickup model in the scene color/shadow passes.
        // Selected body and spark share the same transformed fuse endpoint.
        if(bundle)rlPopMatrix();
        const auto tip=bundle?BombModels::fuse(BombModels::boss(hazard)):
            hazard.kind==HazardKind::BossCharge?Vector3{.58f,.3f,0}:DynamiteFuseTip;
        DrawSphereEx(tip, .09f + .04f * std::sin(hazard.age * 65), 4, 6, Gold);
        for (int i = 0; i < 4; ++i) {
            const float phase = std::fmod(hazard.age * 4 + float(i) * .25f, 1.f);
            DrawLine3D(tip, add(tip,{phase * .2f,phase * .55f,(float(i) - 1.5f) * .1f}),
                       Gold);
        }
        if(!bundle)rlPopMatrix();
        return;
    }
    if (hazard.kind == HazardKind::Beam) {
        const bool warning = hazard.age < hazard.delay;
        if (warning)
            DrawLine3D(hazard.origin, hazard.position, Gold);
        else {
            const float scale=hazard.ownedBeam&&hazard.fadeAge>=0?std::pow(hazard.fadeScale,hazard.fadeAge*30):1;
            const float alpha=hazard.ownedBeam&&hazard.fadeAge>=0?
                std::clamp(1-hazard.fadeAge/hazard.fadeDuration,0.f,1.f):1;
            const float radius=hazard.radius*scale;
            DrawCylinderEx(hazard.origin, hazard.position, radius, radius, 8, Fade(hazard.tint.a?hazard.tint:Rust,alpha));
            DrawCylinderEx(hazard.origin, hazard.position, radius * .35f, radius * .35f, 6,Fade(Paper,alpha));
        }
        return;
    }
    Vector3 ground{hazard.position.x, 0.09f, hazard.position.z};
    if(hazard.kind==HazardKind::Fire)ground.y=std::max(.09f,hazard.position.y-.85f+.09f);
    const bool warning = hazard.age < hazard.delay;
    const float opacity=hazard.fadeAge<0||hazard.fadeDuration<=0?1:
        std::clamp(1-hazard.fadeAge/hazard.fadeDuration,0.f,1.f);
    const Color color = Fade(hazard.kind == HazardKind::Ring ? Gold : Rust,opacity);
    float radius = hazard.radius;
    if(hazard.fadeAge>=0)radius*=std::pow(hazard.fadeScale,hazard.fadeAge*30);
    if (hazard.kind == HazardKind::Ring)
        radius *= std::clamp((hazard.age - hazard.delay) / hazard.duration, 0.0f, 1.0f);
    DrawCircle3D(ground, radius, {1, 0, 0}, 90, color);
    if (warning) {
        const float fraction = hazard.age / hazard.delay;
        DrawCircle3D(ground, hazard.radius * fraction, {1, 0, 0}, 90, Gold);
        Vector3 charge = add(hazard.origin, mul(sub(hazard.position, hazard.origin), fraction));
        charge.y += std::sin(fraction * Pi) * 3;
        if (hazard.kind == HazardKind::Powder) {
            charge = hazard.position;
            DrawCylinder({charge.x, 0, charge.z}, 0.4f, 0.4f, 0.7f, 8, Rust);
        }
        projectileMesh(charge, 0.18f, Gold);
    } else if (hazard.kind == HazardKind::Fire) {
        for (int i = 0; i < 7; ++i) {
            const float angle = float(i) * 2 * Pi / 7;
            Vector3 fire =
                add(ground, {std::cos(angle) * radius * 0.65f, 0.2f, std::sin(angle) * radius * 0.65f});
            DrawCylinder(fire, 0, 0.3f, 0.5f + 0.2f * std::sin(hazard.age * 9 + float(i)), 5, Gold);
        }
    } else if (hazard.kind == HazardKind::Tar || hazard.kind == HazardKind::Creep ||
               hazard.kind == HazardKind::Gas) {
        Color pool = hazard.tint.a>0?hazard.tint:hazard.kind == HazardKind::Tar   ? Color{42, 35, 46, 200}
                           : hazard.kind == HazardKind::Gas ? Color{117, 141, 62, 140}
                                                            : Color{137, 43, 43, 190};
        pool.a=static_cast<unsigned char>(float(pool.a)*opacity);
        DrawCylinder(ground, radius, radius, .04f, 12, pool);
        if (hazard.kind == HazardKind::Gas)
            DrawSphereEx(add(ground, {0, .35f, 0}), radius * .65f, 5, 8, pool);
    } else if (hazard.kind == HazardKind::HolyLight) {
        DrawCylinder(ground, radius * .6f, radius, 8, 10, Color{236, 213, 133, 180});
    } else if (hazard.kind == HazardKind::Ring)
        DrawCircle3D(add(ground, {0, 0.18f, 0}), radius, {1, 0, 0}, 90, Rust);
}
void playerHurtVignette(const Simulation &run) {
    const auto hit=std::find_if(run.combatBursts.rbegin(),run.combatBursts.rend(),
        [](const CombatBurst &b){return b.kind==CombatBurst::PlayerHurt;});
    if(hit==run.combatBursts.rend() || hit->age>=CombatBurst::HurtLifetime)return;
    const int w=GetScreenWidth(),h=GetScreenHeight();
    const float fade=1.f-hit->age/CombatBurst::HurtLifetime;
    // Dust Devils' CSS inset shadow animates both opacity and blur to zero.
    // Sample the Gaussian tail of each straight edge out to three sigma.
    const float sigma=50.f*std::min(w/1280.f,h/800.f)*fade;
    if(sigma<.25f)return;
    const auto red=[&](int inset) {
        const float alpha=.5f*fade*std::erfc(inset/(sigma*std::sqrt(2.f)));
        return Color{248,34,14,static_cast<unsigned char>(std::lround(255*alpha))};
    };
    int lo=0;
    auto outer=red(lo);
    for(int i=1;i<=16;++i) {
        const int hi=int(std::lround(3*sigma*i/16));
        if(hi==lo)continue;
        const auto inner=red(hi);
        DrawRectangleGradientH(lo,0,hi-lo,h,outer,inner);
        DrawRectangleGradientH(w-hi,0,hi-lo,h,inner,outer);
        DrawRectangleGradientV(0,lo,w,hi-lo,outer,inner);
        DrawRectangleGradientV(0,h-hi,w,hi-lo,inner,outer);
        lo=hi;
        outer=inner;
    }
}
} // namespace
std::string Renderer::displayText(const std::string &value) const {
    return exhibitionPresentation_?exhibitionText(value):value;
}
void Renderer::text(const std::string &source, float x, float y, int size, Color color, float maxWidth) const {
    const auto value=displayText(source);
    while(maxWidth>0&&size>10&&mainFont_.width(value.c_str(),size*std::min(sx_,sy_))>maxWidth*sx_)--size;
    mainFont_.draw(value.c_str(), {x * sx_, y * sy_}, float(size) * std::min(sx_, sy_), color);
}
void Renderer::wrap(const std::string &value, float x, float y, float width, int size, Color color) const {
    std::istringstream words(displayText(value));
    std::string word, line;
    const float font = float(size) * std::min(sx_, sy_);
    while (words >> word) {
        std::string next = line.empty() ? word : line + " " + word;
        if (!line.empty() && mainFont_.width(next.c_str(), font) > width * sx_) {
            text(line, x, y, size, color);
            y += float(size + 7);
            line = word;
        } else
            line = next;
    }
    if (!line.empty())
        text(line, x, y, size, color);
}
void Renderer::panel(float x, float y, float w, float h, Color color) const {
    Rectangle rect{x * sx_, y * sy_, w * sx_, h * sy_};
    DrawRectangleRec(rect, color);
    DrawRectangleLinesEx(rect, 1, Border);
}
bool Renderer::button(Action action, const std::string &source, float x, float y, float w, float h, bool primary) const {
    const auto title=displayText(source);
    Rectangle rect{x * sx_, y * sy_, w * sx_, h * sy_};
    bool hover = CheckCollisionPointRec(GetMousePosition(), rect);
    DrawRectangleRec(rect, primary ? (hover ? Paper : Gold) : (hover ? Color{49, 63, 63, 255} : Panel));
    DrawRectangleLinesEx(rect, 1, primary ? Gold : Border);
    int fontSize=18;
    while(fontSize>10&&mainFont_.width(title.c_str(),fontSize*std::min(sx_,sy_))>(w-36)*sx_)--fontSize;
    text(title, x + 18, y + (h - fontSize) / 2, fontSize, primary ? Ink : Paper);
    if(action!=Action::None&&action==keyboardFocus_) {
        DrawRectangleLinesEx({rect.x-4*sx_,rect.y-4*sy_,rect.width+8*sx_,rect.height+8*sy_},
                             2*std::min(sx_,sy_),Teal);
    }
    return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}
std::optional<RayCollision> Renderer::pickScenery(const Simulation &run, const Camera3D &camera, Ray ray) {
    westernScene_.prepare(run.arena);
    westernScene_.setPlayerOcclusion(camera, run.player.position);
    auto best=westernScene_.pick(ray, run.player.position);
    if(auto bend=BlindBend::read(run.arena)) {
        auto b=bend->shoulder();
        auto hit=GetRayCollisionBox(ray,{b.min,b.max});
        if(hit.hit&&(!best.hit||hit.distance<best.distance))best=hit;
    }
    for(const auto &room:run.arena.rooms)if(room.kind==RoomKind::Shop&&!room.keeper.destroyed) {
        const auto box=shopCartGeometry::bounds(room.center);
        const auto hit=GetRayCollisionBox(ray,{box.min,box.max});
        if(hit.hit&&(!best.hit||hit.distance<best.distance))best=hit;
    }
    for(const auto &portal:run.arena.passages)if(portal.secret&&portal.discovered&&portal.portalReady) {
        const int side=portal.rooms[0]==run.room?0:portal.rooms[1]==run.room?1:-1;if(side<0)continue;
        const auto b=minePortalGeometry::pickBounds(side==0?portal.from:portal.to,portal.mineFacing[size_t(side)]);
        const auto hit=GetRayCollisionBox(ray,{b.min,b.max});if(hit.hit&&(!best.hit||hit.distance<best.distance))best=hit;
    }
    for(const auto &p:run.arena.breakables) {
        if(!p.solid()||propOccludes(p,camera,run.player.position))continue;
        auto hit=GetRayCollisionBox(ray,{p.bounds.min,p.bounds.max});
        if(hit.hit&&(!best.hit||hit.distance<best.distance))best=hit;
    }
    return best;
}
void Renderer::drawWorld(const Simulation &run, const Camera3D &camera, bool collisions,
                         EntityId hoveredEnemy, float deathTime, float sandstorm, bool visualHelpers,
                         double dustTime,double sceneTime,bool mastFlash) {
    const auto *terrain=run.arena.isCanyonCrossing()?run.arena.canyon->basin():nullptr;
    enemyModels_.setCanyonPresentation(run.arena.isCanyonJunction(),
        terrain?&*terrain->crossing:nullptr,run.content.get(),terrain && terrain->ford?&*terrain->ford:nullptr);
    auto enemyPoseFrame=enemyModels_.beginPoseFrame();
    enemyVisibilityStats_={};
    collisions = collisions && visualHelpers;
    playerModel_.artPoc = false;
    playerModel_.update(run, deathTime);
    if (!particlesAttempted_) { particlesAttempted_ = true; missionEffects_.load(); }
    westernScene_.prepare(run.arena);
    westernScene_.setPlayerOcclusion(camera, run.player.position);
    barricades.prepare(run,westernScene_);
    westernScene_.setVisualStyle(visualStyle);
    const auto &theme = missionTheme(run.arena.theme);
    const bool canyon = run.arena.theme == MissionTheme::Canyon;
    const auto &lighting = westernScene_.lighting();
    const auto lead=lighting.storyLead();
    const bool rourke=lead==WitnessAccount::Rourke;
    const auto climate=CanyonLight::at(run.player.position,lead,lighting.storyProgress());
    const auto sunlight=lead!=WitnessAccount::None ? unit(lighting.canyonSunOffset()) : MissionLighting::sun(run.arena.isCanyonJunction());
    // Both banks share one route. Keep the canoe on the player's bank,
    // including the return trip after entering the far room.
    const auto drawCanoes=[&](Shader shader,Texture2D shadowMap) {
        if(!terrain || terrain->canoes.empty() ||
           !canoeModel_.prepare("props/actor-models/canoe.glb"))return;
        for(size_t i=0;i<terrain->canoes.size();++i) {
            const auto &route=terrain->canoes[i];
            const auto *ride=run.canoeTrip && run.canoeTrip->route==int(i)?&*run.canoeTrip:nullptr;
            int side=route.side(run.room);
            if(side<0)side=planarDistance(run.player.position,route.stops[1].shore) <
                           planarDistance(run.player.position,route.stops[0].shore);
            const auto pose=route.pose(side,ride?ride->elapsed:0);
            if(planarDistance(camera.target,pose.position)>65)continue;
            auto p=pose.position;
            const float phase=float(run.stats.duration)*2.1f+float(i);
            p.y+=-.22f+.026f*std::sin(phase);
            constexpr float k=CanoeRoute::Scale;
            auto model=MatrixMultiply(MatrixScale(k,k,k),MatrixRotateZ(.018f*std::sin(phase+.6f)));
            // The canoe travels in both directions without turning on the spot.
            const auto axis=side?mul(pose.forward,-1):pose.forward;
            model=MatrixMultiply(model,MatrixRotateY(std::atan2(axis.x,axis.z)));
            canoeModel_.draw(MatrixMultiply(model,MatrixTranslate(p.x,p.y,p.z)),shader,shadowMap);
        }
    };
    const auto bend=BlindBend::read(run.arena);
    if(run.surveyTutorial)storyPropModels_.prepareSurvey();
    for(const auto &site:run.arena.rooms)if(!bend&&site.story!=StoryRoom::None&&site.story<StoryRoom::DrainCamp&&distance(run.player.position,site.objective)<60)
        storyPropModels_.prepareEvidence(site.story);
    const auto evidenceBase=[](const RoomLayout &site){
        auto p=site.objective;
        p.y=site.story==StoryRoom::SplitRock||site.story>=StoryRoom::SignalCamp?p.y-.85f:0.f;
        return p;
    };
    const auto rescueWagon=[&](StoryRoom site) {
        if(site==StoryRoom::Homestead)
            return run.expedition.account==WitnessAccount::Eleanor && run.lastFloor() && run.bossKilled;
        return run.expedition.account==WitnessAccount::Mercer &&
               (site==StoryRoom::SpareWheel || site==StoryRoom::OilFreight);
    };
    const auto brokenWagon=[&](StoryRoom site) {
        return site==StoryRoom::Homestead || (site==StoryRoom::SpareWheel && !run.storySeen());
    };
    const auto drawStoryProps=[&](Shader shader,Texture2D shadowMap){
        const int index=run.storyRoomIndex();
        if(index>=0 && run.rooms[index].cleared) {
            const auto &site=run.arena.rooms[index];
            const auto p=evidenceBase(site);
            if(!bend && distance(p,run.player.position)<60)
                storyPropModels_.fieldDetails(p,site.story,shader,shadowMap);
            if(rescueWagon(site.story) && distance(p,run.player.position)<60) {
                shopCartModel_.drawAt(add(p,{0,0,-2.5f}),brokenWagon(site.story),shader,shadowMap);
                characterModels_.drawTom(add(p,{1.6f,0,-1}),shader,shadowMap);
            }
        }
        if(run.surveyTutorial&&storyPropModels_.surveyReady()&&distance(run.player.position,run.surveyPosition())<60){
            const auto p=run.surveyPosition();storyPropModels_.survey({p.x,0,p.z},shader,shadowMap);
        }
        for(const auto &site:run.arena.rooms)if(!bend&&site.story!=StoryRoom::None&&site.story<StoryRoom::DrainCamp&&storyPropModels_.evidenceReady(site.story)&&distance(run.player.position,site.objective)<60){
            storyPropModels_.evidence(evidenceBase(site),site.story,shader,shadowMap);
        }
    };
    auto visible = [&](Box box) {
        Vector3 nearest{std::clamp(run.player.position.x, box.min.x, box.max.x), run.player.position.y,
                        std::clamp(run.player.position.z, box.min.z, box.max.z)};
        return distance(nearest, run.player.position) < 65;
    };
    std::vector<const Enemy *> campfires;
    for(int room=0;room<run.arena.roomCount();++room) {
        if(room!=run.room&&!visible(run.arena.rooms[size_t(room)].bounds))continue;
        for(const auto &e:run.roomEnemies(room))if(e.alive&&e.id!=EntranceFireId&&CampfireModel::supports(e)&&e.state!=EnemyState::Teleporting)
            campfires.push_back(&e);
    }
    // Keep Black Creek's stone ring after the last hit, but turn off the
    // Dust Devils flame, halo and light together, even across room changes.
    const auto *basin=run.arena.isCanyonJunction()?westernScene_.canyonAppearance():nullptr;
    const auto *camp=basin && basin->camp && distance(basin->camp->ring,run.player.position)<65 ? &*basin->camp:nullptr;
    std::optional<CanyonCamp> fireScene;
    if(camp && !run.arena.rooms.front().flooded)
        if(const auto *fire=entranceFire(run);fire && !fire->environment->spent)
            fireScene=CanyonCamp::at(camp->ring,sceneTime,run.room==0,CampfirePose::sample(run,*fire));
    if(camp || !campfires.empty())campfireModel_.prepare();
    const auto drawCampfires=[&](Shader shader,Texture2D shadowMap) {
        if(camp) campfireModel_.draw(camp->contact(),camp->Radius,shader,shadowMap,!fireScene);
        for(const auto *e:campfires)campfireModel_.draw(e->position,e->radius,shader,shadowMap,e->environment->spent);
    };
    std::vector<const Enemy *> assetEnemies;
    std::vector<const Enemy *> skippedAssetEnemies;
    std::vector<CanyonContact> contacts;
    const bool canyonView=run.arena.isCanyonJunction() && camera.projection==CAMERA_ORTHOGRAPHIC;
    const CanyonClipPlanes clipPlanes(canyonView);
    const ActorVisibility actorVisibility(camera,GetRenderWidth(),GetRenderHeight());
    auto contact=[&](Vector3 p,float scale,float visibility) {
        if(terrain && terrain->ford && std::abs(p.y)<.01f)
            p.y+=CanyonFooting::BoardTop*CanyonFooting::boardWeight(*terrain->ford,p);
        const Vector3 extent{2.7f*scale,.012f*scale,2.7f*scale};
        if(actorVisibility.camera({sub(p,extent),add(p,extent)}))
            contacts.push_back(CanyonContact::actor(p,scale,visibility));
    };
    if(canyonView && playerModel_.loaded()) {
        auto feet=run.player.position;
        if(run.player.launch)feet.y=run.player.launch->baseY;
        feet.y-=.85f;
        contact(feet,CanyonContact::Player,1);
    }
    for (int room = 0; room < run.arena.roomCount(); ++room) {
        if (room != run.room && !visible(run.arena.rooms[size_t(room)].bounds)) continue;
        for (const auto &e : run.roomEnemies(room))
            if (e.alive && enemyModels_.prepare(e)) {
                ++enemyVisibilityStats_.considered;
                if(canyonView)if(const auto p=enemyModels_.contactFeet(e)) {
                    const float scale=e.kind==EnemyKind::Boss ? CanyonContact::Boss : CanyonContact::Enemy;
                    contact(*p,scale*e.championVisual*(e.statuses?e.statuses->visualScale:1),e.championVisibility());
                }
                const auto bound=enemyVisibilityEnabled_?enemyModels_.conservativeBounds(e):std::nullopt;
                const bool onCamera=!bound||actorVisibility.camera(*bound);
                const bool onShadow=!bound||actorVisibility.shadow(*bound,sunlight);
                if(onCamera||onShadow) {
                    assetEnemies.push_back(&e);++enemyVisibilityStats_.retained;
                    if(!onCamera)++enemyVisibilityStats_.shadowOnly;
                } else {skippedAssetEnemies.push_back(&e);++enemyVisibilityStats_.skipped;}
            }
    }
    const bool passengerModels=run.arena.rails&&enemyModels_.preparePassengerCarts();
    std::vector<ParticleEffects::AttachedFire> burning;
    if(run.arena.isCanyonJunction())for(const auto *e:assetEnemies) {
        if(const auto at=enemyModels_.flameAnchor(*e)) {
            const float size=e->championVisual*(e->statuses?e->statuses->visualScale:1.f);
            const float scale=CanyonEnemyProps::isCoal(*e)?.42f:e->railCarrier?.83f:.64f;
            burning.push_back({*at,scale*size,uint32_t(e->id)});
        }
    }
    missionEffects_.prepareMission(run,camera,playerModel_.muzzlePosition(run.player),sandstorm,burning);
    westernScene_.setFireLights(missionEffects_.lights(),fireScene?fireScene->light:Vector4{});
    const auto contributes=[&](const Enemy &e) {
        return std::find(skippedAssetEnemies.begin(),skippedAssetEnemies.end(),&e)==skippedAssetEnemies.end();
    };
    const auto drawAssetEnemies = [&](Shader shader, Texture2D shadowMap) {
        if(passengerModels)for(const auto &room:run.rooms)if(room.hornfel)
            for(const auto &passenger:room.hornfel->traffic.passengers)
                enemyModels_.drawPassengerCart(passenger.cart,shader,shadowMap);
        for (const auto *e : assetEnemies) enemyModels_.draw(*e, shader, shadowMap);
    };
    auto enemies = [&](bool depthOnly) {
        for (int room = 0; room < run.arena.roomCount(); ++room) {
            if (room != run.room && !visible(run.arena.rooms[size_t(room)].bounds))
                continue;
            for (const auto &enemy : run.roomEnemies(room)) {
                if (!enemy.alive)
                    continue;
                if (depthOnly &&
                    (enemy.state == EnemyState::Buried || enemy.state == EnemyState::Teleporting))
                    continue;
                if(CampfireModel::supports(enemy)&&campfireModel_.ready())continue;
                enemyModel(enemy, *run.content, !depthOnly && !lighting.ready(), !enemyModels_.ready(enemy));
                if(contributes(enemy))enemyModels_.drawEffects(enemy);
            }
        }
    };
    if(std::any_of(run.coinBeggars.begin(),run.coinBeggars.end(),[&](const auto &m){return m.room==run.room&&m.phase!=CoinBeggar::Phase::Gone;}))coinBeggarModel_.prepare();
    const auto drawCoinBeggars=[&](Shader shader,Texture2D shadowMap,bool outline=false){
        for(const auto &m:run.coinBeggars)if(m.room==run.room&&(!outline||m.phase!=CoinBeggar::Phase::Gone))coinBeggarModel_.draw(m,shader,shadowMap);
    };
    if(std::any_of(run.arena.rooms.begin(),run.arena.rooms.end(),[&](const auto &r){return r.sourceSecretTemplate==8&&visible(r.bounds);}))coffinKeeperModel_.prepare();
    if(std::any_of(run.bloodMachines.begin(),run.bloodMachines.end(),[&](const auto &m){return m.room==run.room;}))bloodPumpModel_.prepare();
    bool eaglePickup=false;
    for(int i=0;i<run.arena.roomCount();++i)if(run.hasSourceTreasure(i)&&run.rewardAvailable(i)&&run.treasureUpgradeItem(i)==8&&distance(run.player.position,run.rewardPosition(i))<60)eaglePickup=true;
    for(const auto &p:run.machineCollectibles)if(p.room==run.room&&p.item==8)eaglePickup=true;
    if(eaglePickup||!run.brotherBobbies.empty())eagleFamiliarModel_.prepare();
    const auto drawSupportModels=[&](Shader shader,Texture2D shadowMap,bool outline=false){
        if(coffinKeeperModel_.ready())for(int i=0;i<run.arena.roomCount();++i){const auto &r=run.arena.rooms[size_t(i)];
            if(r.sourceSecretTemplate==8&&visible(r.bounds)&&(!outline||(i==run.room&&!r.keeper.destroyed)))
                coffinKeeperModel_.draw(secretCell(r,6,1),r.keeper.destroyed,shader,shadowMap);
        }
        if(bloodPumpModel_.ready())for(const auto &m:run.bloodMachines)if(m.room==run.room&&(!outline||m.phase!=BloodMachine::Phase::Broken))bloodPumpModel_.draw(m,shader,shadowMap);
        if(eagleFamiliarModel_.ready())for(const auto &f:run.brotherBobbies)if(f.room==run.room)eagleFamiliarModel_.draw(f,sub(run.player.aim,run.player.position),run.stats.duration,shader,shadowMap);
        if(outline||!eagleFamiliarModel_.ready())return;
        for(int i=0;i<run.arena.roomCount();++i)if(run.hasSourceTreasure(i)&&run.rewardAvailable(i)&&run.treasureUpgradeItem(i)==8&&distance(run.player.position,run.rewardPosition(i))<60){
            auto p=run.rewardPosition(i);p.y=1.35f+.07f*std::sin(float(run.stats.duration)*2);eagleFamiliarModel_.pickup(p,run.stats.duration,shader,shadowMap);
        }
        for(const auto &item:run.machineCollectibles)if(item.room==run.room&&item.item==8){auto p=item.position;p.y=.7f+.06f*std::sin(float(run.stats.duration)*3);eagleFamiliarModel_.pickup(p,run.stats.duration,shader,shadowMap);}
    };
    // One model identity in every existing item producer; gameplay owns all
    // admission, prices, contact geometry and saved collection clocks.
    const auto haloItem=[](const ItemKey &key){return key==ItemKey{"isaac",ItemKind::Collectible,10};};
    const auto itemModelReady=[&](const ItemKey &key){return haloItem(key)?flyHelperModels_.ready(false):collectibleModels_.ready(key);};
    const auto visitCollectibleModels=[&](auto emit){
        const auto collectible=[&](int id,Vector3 at){emit(ItemKey{"isaac",ItemKind::Collectible,uint32_t(id)},at,1.f);};
        for(int i=0;i<run.arena.roomCount();++i)if(run.hasSourceTreasure(i)&&run.rewardAvailable(i)&&(!run.hasSourceBoss(i)||run.arena.bossRewardPedestal)&&distance(run.player.position,run.rewardPosition(i))<60){
            auto at=run.rewardPosition(i);at.y=1.35f+.07f*std::sin(float(run.stats.duration)*2);collectible(run.treasureUpgradeItem(i),at);
        }
        const auto stock=[&](int id,Vector3 at){at.y=1.1f+.08f*std::sin(float(run.stats.duration)*2);collectible(id,at);};
        if(run.hasSourceShop(run.room)&&run.shopVariationActive()&&!run.shopUpgradeSold)stock(run.shopUpgradeItem,run.shopUpgradePosition());
        if(run.hasSourceShop(run.room))for(const auto &offer:run.upgradedShop)if(offer.category==8&&!offer.sold)stock(offer.item,offer.position);
        for(const auto &p:run.machineCollectibles)if(p.room==run.room){auto at=p.position;at.y=.7f+.06f*std::sin(float(run.stats.duration)*3);collectible(p.item,at);}
        for(const auto &p:run.trinketPickups)if(p.room==run.room&&p.timing.phase!=TrinketTiming::Phase::Gone){
            auto at=p.position;at.y=.65f+.06f*std::sin(float(run.stats.duration)*3);float scale=1;
            if(p.timing.phase==TrinketTiming::Phase::Appear)at.y+=1.2f*(1-std::min(1.f,float(p.timing.frame)/TrinketTiming::DropFrame));
            if(p.timing.phase==TrinketTiming::Phase::Collect){scale=1-float(p.timing.frame)/TrinketTiming::CollectFrames;at.y+=1-scale;}
            emit(p.item,at,scale);
        }
    };
    visitCollectibleModels([&](const ItemKey &key,Vector3,float){if(haloItem(key))flyHelperModels_.prepare(false);else collectibleModels_.prepare(key);});
    if(!run.haloFlies.empty())flyHelperModels_.prepare(false);
    if(!run.blueFlies.empty())flyHelperModels_.prepare(true);
    const auto drawCollectibleModels=[&](Shader shader,Texture2D shadowMap){visitCollectibleModels([&](const ItemKey &key,Vector3 at,float scale){if(haloItem(key))flyHelperModels_.pickup(at,run.stats.duration,shader,shadowMap);else collectibleModels_.draw(key,at,scale,shader,shadowMap);});};
    const auto drawFlyHelpers=[&](Shader shader,Texture2D shadowMap){
        for(const auto &f:run.haloFlies)if(f.room==run.room)flyHelperModels_.draw(false,f.position,sub(f.position,f.previous),f.id,run.stats.duration,shader,shadowMap);
        for(const auto &f:run.blueFlies)if(f.alive&&f.room==run.room)flyHelperModels_.draw(true,f.position,f.nativeVelocity,f.id,run.stats.duration,shader,shadowMap);
    };
    PickupModels::visit(run,[&](const PickupModels::Instance &i){pickupModels_.prepare(i.slot);});
    const auto drawPickupModels=[&](Shader shader,Texture2D shadowMap){PickupModels::visit(run,[&](const PickupModels::Instance &i){pickupModels_.draw(i,shader,shadowMap);});};
    PillModels::visit(run,[&](const PillModels::Instance &i){pillModels_.prepare(i.color);});
    const auto drawPillModels=[&](Shader shader,Texture2D shadowMap){PillModels::visit(run,[&](const PillModels::Instance &i){pillModels_.draw(i,shader,shadowMap);});};
    FloorHazardModels::visit(run,[&](const auto &i){if(visible(run.arena.rooms[size_t(i.room)].bounds))floorHazardModels_.prepare(i.slot);});
    const auto drawFloorHazards=[&](Shader shader,Texture2D shadowMap){FloorHazardModels::visit(run,[&](const auto &i){if(visible(run.arena.rooms[size_t(i.room)].bounds))floorHazardModels_.draw(i,shader,shadowMap);});};
    PedestalModel::visit(run,[&](Vector3){pedestalModel_.prepare();});
    BombModels::visit(run,[&](const auto &i){bombModels_.prepare(i.slot);});
    const auto drawPedestalsAndBombs=[&](Shader shader,Texture2D shadowMap){
        PedestalModel::visit(run,[&](Vector3 p){pedestalModel_.draw(p,shader,shadowMap);});
        BombModels::visit(run,[&](const auto &i){bombModels_.draw(i,shader,shadowMap);});
    };
    // Replace only the two existing endpoint supports. The lantern meshes,
    // light cues and gameplay geometry retain their current placements.
    lanternPostModel_.prepare("props/scene-models/lantern-post.glb");
    const auto drawLanternPosts=[&](Shader shader,Texture2D shadowMap){
        if(run.arena.isCanyonJunction()) {
            if(run.arena.isCanyonFloor())
                lanternPostModel_.draw(MatrixTranslate(run.arena.exit.x,0,run.arena.exit.z),shader,shadowMap);
            return;
        }
        for(auto p:{run.arena.entrance,run.arena.exit})
            lanternPostModel_.draw(MatrixTranslate(p.x,0,p.z),shader,shadowMap);
    };
    auto solids = [&](bool depthOnly) {
        if(bend && visible(bend->shoulder()))drawBlindBend(*bend);
#ifdef ROURKE_REVIEW
        drawBendMarkers(run);
#endif
        barricades.drawSolids();
        for(const auto &m:run.coinBeggars)if(m.room==run.room)coinBeggarModel_.cupFallback(m);
        // Pickups and deployed dynamite share geometry and scene lighting.
        // Lit fuse effects and blast rings remain separate from these solid passes.
        for(const auto &hazard:run.hazards)if(hazard.kind==HazardKind::PlayerDynamite&&hazard.alive&&!pickupModels_.ready(PickupModels::Dynamite)) {
            rlPushMatrix();
            dynamiteTransform(hazard);
            dynamiteStick({});
            rlPopMatrix();
        }
        for(const auto &bomb:run.bombPickups)if(bomb.room==run.room&&!pickupModels_.ready(PickupModels::Dynamite)) {
            auto at=bomb.position;at.y=PickupModels::floorY(run,at)+.42f;float scale=1;
            if(bomb.timing.phase==BombTiming::Phase::Appear)
                at.y+=.6f*(1-std::clamp(bomb.timing.frame/BombTiming::DropFrame,0.f,1.f));
            else if(bomb.timing.phase==BombTiming::Phase::Collect) {
                scale=std::max(0.f,1-bomb.timing.frame/bomb.timing.collectFrames);at.y+=(1-scale)*.6f;
            } else if(bomb.timing.phase==BombTiming::Phase::Gone)continue;
            if(scale<=0)continue;
            for(int n=0;n<(bomb.sourceSubtype==2?2:1);++n) {
                auto p=add(at,Vector3{0,0,n*.35f*scale});
                dynamiteStick(p,scale);
            }
        }
        for(const auto &site:run.arena.rooms)if(site.sacrifice&&visible(site.bounds)) {
            if(site.yellowPlate.phase!=YellowPlateState::Phase::Absent) {
                const auto at=secretCell(site,0,0);const float side=secretCellSize(site)*.92f;
                const bool up=site.yellowPlate.phase==YellowPlateState::Phase::Idle;
                if(!floorHazardModels_.ready(up?FloorHazardModels::PlateRaised:FloorHazardModels::PlateSpent)) {
                const Color brass=up?Color{223,172,49,255}:Color{122,100,48,255};
                DrawCube({at.x,.065f,at.z},side,.13f,side,Color{63,53,40,255});
                DrawCube({at.x,up?.17f:.095f,at.z},side*.82f,up?.13f:.035f,side*.82f,brass);
                for(float x:{-.32f,.32f})for(float z:{-.32f,.32f})
                    DrawCube({at.x+x*side,up?.245f:.125f,at.z+z*side},side*.045f,.025f,side*.045f,Color{68,60,41,255});
                }
            }
            auto p=site.center;p.y=0;
            const bool active=run.sacrificeTuning.enabled&&run.sacrificeState.offerings<EnabledSacrificeOfferings;
            if(!floorHazardModels_.ready(active?FloorHazardModels::SpikesRaised:FloorHazardModels::SpikesSpent)) {
            // Editable frontier spike trap: heavy timber rim, iron bed, nine low-poly teeth.
            DrawCube(add(p,{0,.08f,0}),2.3f,.16f,2.3f,Color{77,53,37,255});
            DrawCube(add(p,{0,.18f,0}),2.08f,.08f,2.08f,Color{67,66,62,255});
            for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z) {
                const auto base=add(p,{x*.61f,.22f,z*.61f});
                DrawCylinderEx(base,add(base,{0,active?.58f:.06f,0}),.19f,.015f,4,active?Color{177,165,143,255}:Color{94,91,80,255});
            }
            for(int side:{-1,1})DrawCube(add(p,{side*1.11f,.23f,0}),.12f,.18f,2.3f,Color{108,75,48,255});
            }
            if(site.sacrificeSurroundings&&!site.sacrificeWebDestroyed&&!depthOnly) {
                auto center=secretCell(site,SacrificeWebSlot.x,SacrificeWebSlot.y);center.y=.035f;
                const float h=secretCellSize(site)*.48f;const Color thread{195,182,155,255};
                for(int spoke=0;spoke<8;++spoke) {
                    const auto direction=rotateY({h,0,0},spoke*Pi/4);DrawCylinderEx(center,add(center,direction),.018f,.012f,4,thread);
                    for(float ring:{.33f,.66f,1.f})DrawCylinderEx(add(center,mul(direction,ring)),add(center,mul(rotateY({h,0,0},(spoke+1)*Pi/4),ring)),.016f,.012f,4,thread);
                }
            }
        }
        for(const auto &site:run.arena.rooms)if(site.sourceSecretTemplate==8&&visible(site.bounds)) {
            const auto p=secretCell(site,6,1);
            if(coffinKeeperModel_.ready()) {
                // Owned coffin uses the mesh light/depth passes below.
            } else if(!site.keeper.destroyed) {
                // Reuse our editable bone actor geometry as a motionless desert
                // keeper, with a low hat silhouette; no imported source artwork.
                Enemy keeper;keeper.monster=monsterId(227);keeper.position=p;keeper.radius=.55f;keeper.facing={.7071f,0,.7071f};
                drawBonyModel(keeper,false);
                DrawCylinder(add(p,{0,.86f,0}),.39f,.39f,.08f,8,Color{83,56,36,255});
                DrawCylinder(add(p,{0,.95f,0}),.22f,.24f,.22f,7,Color{83,56,36,255});
            } else DrawCube({p.x,.045f,p.z},.55f,.09f,.35f,Color{115,95,66,255});
            if(!depthOnly)for(size_t i=0;i<SecretWebSlots.size();++i)if(!site.secretWebDestroyed[i]) {
                const auto &slot=SecretSlots[SecretWebSlots[i]];auto center=secretCell(site,slot.x,slot.y);center.y=.035f;
                const float h=secretCellSize(site)*.48f;const Color thread{195,182,155,255};
                for(int spoke=0;spoke<8;++spoke) {
                    const auto direction=rotateY({h,0,0},spoke*Pi/4);DrawCylinderEx(center,add(center,direction),.018f,.012f,4,thread);
                    for(float ring:{.33f,.66f,1.f})DrawCylinderEx(add(center,mul(direction,ring)),add(center,mul(rotateY({h,0,0},(spoke+1)*Pi/4),ring)),.016f,.012f,4,thread);
                }
            }
        }
        for(const auto &prop:run.arena.breakables)
            if(visible(prop.bounds)&&(depthOnly||!propOccludes(prop,camera,run.player.position)))
                breakableModel(prop,float(run.stats.duration),Color{130,115,92,255},255,depthOnly,!breakableModels_.ready(prop));
        for (const auto &passage : run.arena.passages) {
            if(passage.secret)continue;
            if (!visible(passage.floor))
                continue;
            const auto direction = unit(sub(passage.to, passage.from));
            const Vector3 side{-direction.z, 0, direction.x};
            const bool eastWest = std::abs(direction.x) > .5f;
            for (int end = 0; end < 2; ++end) {
                const auto &gate=passage.gates[size_t(end)];
                const auto at = run.arena.isCanyonFloor()?mul(add(gate.min,gate.max),.5f):(end==0?passage.from:passage.to);
                if(passage.concealed()) {
                    if(end==1)continue; // Both endpoints share the single outer rock closure.
                    Breakable cover;cover.kind=BreakableKind::CrackedRock;cover.bounds=passage.gates[size_t(end)];
                    cover.id=0x534543524554ULL+uint64_t(passage.rooms[0])*2+uint64_t(end);
                    breakableModel(cover,float(run.stats.duration),Color{153,112,77,255},255,depthOnly);
                    continue;
                }
                const Color color = passage.locked ? Gold : passage.closed(end) ? Rust : Teal;
                if (!canyon)
                    DrawCube({at.x, 3.1f, at.z}, eastWest ? .5f : 8, .4f, eastWest ? 8 : .5f, theme.gate);
                if (!passage.closed(end))
                    continue;
                if (!canyon)
                    for (float offset = -3.5f; offset <= 3.5f; offset += .7f) {
                        auto bar = add(at, mul(side, offset));
                        bar.y = 1.5f;
                        DrawCube(bar, .13f, 3, .13f, color);
                    }
                if (passage.locked) {
                    DrawCube({at.x, 1.6f, at.z}, .6f, .7f, .6f, Gold);
                    DrawSphere({at.x, 1.6f, at.z}, .17f, Ink);
                }
            }
        }
        if(!run.arena.isCanyonJunction()&&!lanternPostModel_.ready()) {
            lanternPost(run.arena.entrance);
            lanternPost(run.arena.exit);
        }
        if(run.surveyTutorial&&!storyPropModels_.surveyReady()&&distance(run.player.position,run.surveyPosition())<60) {
            const auto p=run.surveyPosition();
            // A low leather case with folded survey sheets, in both light and depth passes.
            DrawCube({p.x,.22f,p.z},1.4f,.44f,.9f,{91,55,32,255});
            DrawCube({p.x,.48f,p.z},.95f,.06f,.64f,Paper);
            DrawCube({p.x-.3f,.52f,p.z+.05f},.4f,.025f,.3f,Gold);
            DrawCube({p.x,.53f,p.z-.18f},.74f,.02f,.025f,Muted);
        }
        for(const auto &site:run.arena.rooms) {
            if(bend||site.story==StoryRoom::None||distance(run.player.position,site.objective)>60)continue;
            const auto p=evidenceBase(site);
            if(site.story>=StoryRoom::SpareWheel || rescueWagon(site.story)) {
                if(run.rooms[run.storyRoomIndex()].cleared)
                    StoryPropModels::wheelSite(p,site.story,run.storySeen(),brokenWagon(site.story),!spentOil(run.oilOrder));
                continue;
            }
            if(site.story>=StoryRoom::DrainCamp) {
                if(site.story!=StoryRoom::Homestead || run.rooms[run.finalRoom()].cleared)
                    StoryPropModels::drainSite(p,site.story);
                continue;
            }
            if(storyPropModels_.evidenceReady(site.story)){
                storyPropModels_.evidenceCues(p,site.story,mastFlash&&!depthOnly);continue;
            }
            // Low evidence displays stay walkable; substantial dressing uses the
            // same generated collision boxes as the imported scenery models.
            DrawCube(add(p,{0,.13f,0}),1.25f,.26f,.85f,{91,55,32,255});
            DrawCube(add(p,{0,.27f,0}),1.08f,.025f,.72f,Paper);
            if(site.story==StoryRoom::DryCreek) {
                DrawCube({p.x-.06f,.34f,p.z-.08f},.63f,.09f,.12f,Border);
                DrawCylinderEx({p.x+.04f,.34f,p.z-.08f},{p.x+.26f,.34f,p.z-.08f},.105f,.105f,8,Muted);
                DrawCube({p.x+.25f,.33f,p.z+.08f},.14f,.08f,.33f,{69,43,29,255});
            } else if(site.story==StoryRoom::RailwayCutting) {
                for(int i=0;i<4;++i)
                    DrawCylinderEx({p.x-.32f+i*.2f,.31f,p.z-.13f},{p.x-.3f+i*.2f,.31f,p.z+.03f},.035f,.035f,6,Gold);
            } else {
                DrawCube(add(p,{0,.3f,-.12f}),.8f,.02f,.018f,Muted);
                DrawCube(add(p,{.14f,.3f,.04f}),.018f,.02f,.39f,Muted);
            }
        }
        for(const auto &progress:run.rooms)for(const auto &plate:progress.plates) {
            const auto p=plate.position;const float height=plate.pressed?.035f:.12f;
            DrawCube({p.x,height*.5f,p.z},1.3f,height,1.3f,plate.pressed?Muted:Gold);
            DrawCube({p.x,height+.01f,p.z},.9f,.02f,.9f,plate.pressed?Teal:Border);
        }
        if(!westernScene_.loaded())for(const auto &prop:run.arena.floorProps)
            if(visible(prop.bounds))DrawCubeV(mul(add(prop.bounds.min,prop.bounds.max),.5f),sub(prop.bounds.max,prop.bounds.min),theme.stone);
        if(!bend&&!westernScene_.loaded())for(const auto &prop:run.arena.storyProps)
            if(visible(prop.bounds))DrawCubeV(mul(add(prop.bounds.min,prop.bounds.max),.5f),sub(prop.bounds.max,prop.bounds.min),theme.stone);
        for (int i = 0; i < run.arena.roomCount(); ++i) {
            const auto &room = run.arena.rooms[size_t(i)];
            if ((room.kind!=RoomKind::Power&&!run.rewardAvailable(i)&&!(run.hasSourceBoss(i)&&run.arena.bossRewardPedestal))||distance(run.player.position,run.rewardPosition(i))>60)
                continue;
            if(run.hasSourceBoss(i)&&!run.arena.bossRewardPedestal)continue;
            const auto p=run.rewardPosition(i);
            if(!pedestalModel_.ready())DrawCylinder({p.x, 0, p.z},pedestalGeometry::TopRadius,pedestalGeometry::BaseRadius,
                         pedestalGeometry::Height,pedestalGeometry::Sides,Border);
            if(run.hasSourceTreasure(i)&&run.rewardAvailable(i)) {
                const float y=1.35f+.07f*std::sin(float(run.stats.duration)*2);
                if(itemModelReady({"isaac",ItemKind::Collectible,uint32_t(run.treasureUpgradeItem(i))})) {
                    // Selected mesh uses the shared light/depth passes.
                } else if(run.treasureUpgradeItem(i)==255) {
                    const Color steel{167,182,187,255},shade{74,86,92,255};
                    DrawCylinder({p.x,y-.40f,p.z},.10f,.035f,.70f,8,steel);
                    for(int thread=0;thread<5;++thread)
                        DrawCylinder({p.x,y-.28f+thread*.105f,p.z},.16f,.10f,.045f,8,shade);
                    DrawCylinder({p.x,y+.25f,p.z},.31f,.28f,.16f,6,steel);
                    DrawCube({p.x,y+.415f,p.z},.43f,.012f,.075f,Border);
                } else if(run.treasureUpgradeItem(i)==25) {
                    // Small tin of provisions; original Western presentation.
                    DrawCylinder({p.x,y-.2f,p.z},.30f,.30f,.50f,12,Paper);
                    DrawCylinder({p.x,y-.03f,p.z},.305f,.305f,.18f,12,Color{169,61,48,255});
                    DrawCylinder({p.x,y+.3f,p.z},.32f,.32f,.04f,12,Gold);
                } else if(run.treasureUpgradeItem(i)==58) {
                    // Original leather-bound book with brass spine/corners.
                    const Color leather{49,37,60,255};
                    DrawCubeV({p.x,y,p.z},{.67f,.12f,.84f},Paper);
                    for(float side:{-1.f,1.f})DrawCubeV({p.x,y+side*.085f,p.z},{.75f,.055f,.91f},leather);
                    DrawCubeV({p.x-.36f,y,p.z},{.10f,.22f,.91f},Gold);
                    DrawCubeV({p.x+.08f,y+.12f,p.z},{.13f,.035f,.40f},Gold);
                    DrawCubeV({p.x+.08f,y+.12f,p.z},{.32f,.035f,.10f},Gold);
                } else if(run.treasureUpgradeItem(i)==45) {
                    const Color red{186,51,55,255};
                    DrawSphereEx({p.x-.18f,y+.12f,p.z},.27f,7,9,red);
                    DrawSphereEx({p.x+.18f,y+.12f,p.z},.27f,7,9,red);
                    DrawCylinderEx({p.x,y+.08f,p.z},{p.x,y-.42f,p.z},.34f,0,8,red);
                } else if(run.treasureUpgradeItem(i)==8) {
                    if(!eagleFamiliarModel_.ready())brotherBobbyModel({p.x,y,p.z},{0,0,1});
                } else if(run.treasureUpgradeItem(i)==10) {
                    haloFlyModel({p.x-.32f,y,p.z},float(run.stats.duration),.9f);
                    haloFlyModel({p.x+.32f,y+.15f,p.z},float(run.stats.duration)+1,.9f);
                } else if(run.treasureUpgradeItem(i)==4) {
                    const Color fur{130,82,51,255};
                    DrawSphereEx({p.x,y+.1f,p.z},.48f,7,9,fur);
                    for(float side:{-1.f,1.f}) {
                        DrawCylinderEx({p.x+side*.29f,y+.38f,p.z},{p.x+side*.36f,y+.78f,p.z},.23f,0,4,fur);
                        DrawSphereEx({p.x+side*.19f,y+.19f,p.z+.41f},.085f,5,6,Gold);
                    }
                    DrawSphereEx({p.x,y-.02f,p.z+.46f},.09f,5,6,Border);
                } else {
                    DrawSphereEx({p.x,y,p.z},.43f,8,10,Color{209,171,115,255});
                    DrawCylinderEx({p.x,y+.24f,p.z},{p.x+.05f,y+.65f,p.z},.20f,.06f,7,Color{224,193,143,255});
                    DrawCylinderEx({p.x+.05f,y+.62f,p.z},{p.x+.18f,y+.87f,p.z+.06f},.055f,.025f,5,Color{121,145,72,255});
                }
            }
        }
        const auto drawStockCollectible=[&](Vector3 p,int item) {
            if(itemModelReady({"isaac",ItemKind::Collectible,uint32_t(item)}))return;
            const float y=1.1f+.08f*std::sin(float(run.stats.duration)*2);
            if(item==195) {
                DrawSphereEx({p.x,y,p.z},.48f,6,8,Color{114,65,43,255});
                DrawCube({p.x,y+.33f,p.z},.68f,.16f,.26f,Gold);
                DrawSphereEx({p.x-.12f,y+.47f,p.z},.09f,5,6,Gold);
                DrawSphereEx({p.x+.12f,y+.47f,p.z},.09f,5,6,Gold);
            } else if(item==250) {
                // Paired sticks on a brass card distinguish the collectible
                // from loose supplies while retaining the shared geometry.
                DrawCube({p.x,y-.17f,p.z},1.2f,.13f,.9f,Gold);
                dynamiteStick({p.x,y,p.z-.22f});dynamiteStick({p.x,y,p.z+.22f});
            } else {
            // A small brass sale tag, built in the existing world primitive style.
            DrawCube({p.x,y,p.z},.82f,1.02f,.16f,Gold);
            for(float face:{-1.f,1.f}) {
                DrawCube({p.x,y,p.z+face*.095f},.66f,.82f,.04f,Color{167,112,43,255});
                DrawSphereEx({p.x-.17f,y+.23f,p.z+face*.14f},.09f,6,8,Paper);
                DrawSphereEx({p.x+.17f,y-.23f,p.z+face*.14f},.09f,6,8,Paper);
                DrawCylinderEx({p.x-.21f,y-.29f,p.z+face*.14f},{p.x+.21f,y+.29f,p.z+face*.14f},.035f,.035f,6,Paper);
            }
            }
                };
        if(run.hasSourceShop(run.room)&&run.shopVariationActive()&&!run.shopUpgradeSold)drawStockCollectible(run.shopUpgradePosition(),run.shopUpgradeItem);
        if(run.hasSourceShop(run.room))for(const auto &offer:run.upgradedShop)if(offer.category==8&&!offer.sold)drawStockCollectible(offer.position,offer.item);
    };
    if(run.arena.shopRoom>=0)shopCartModel_.prepare();
    if(std::any_of(run.arena.rooms.begin(),run.arena.rooms.end(),[&](const auto &site){return site.kind==RoomKind::Shop&&site.keeper.destroyed&&distance(run.player.position,site.center)<60;}))
        shopDebrisModel_.prepare("props/support-models/shop-debris.glb");
    const bool railGates=run.arena.isCanyonFloor()&&run.arena.rails&&minePortalModel_.prepare();
    const auto drawShopCarts=[&](Shader shader,Texture2D shadowMap) {
        if(railGates) {
            const auto &rail=*run.arena.rails;
            for(size_t i=0;i<rail.doors.size();++i)
                minePortalModel_.draw(rail.doors[i],mul(railDirection(rail.doorSides[i]),-1),shader,shadowMap,true);
        }
        for(const auto &portal:run.arena.passages)if(portal.secret&&portal.discovered&&portal.portalReady) {
            const int side=portal.rooms[0]==run.room?0:portal.rooms[1]==run.room?1:-1;
            if(side>=0)minePortalModel_.draw(side==0?portal.from:portal.to,portal.mineFacing[size_t(side)],shader,shadowMap);
        }
        for(const auto &site:run.arena.rooms)if(site.kind==RoomKind::Shop&&!site.keeper.destroyed&&distance(run.player.position,site.center)<60)
            shopCartModel_.draw(site.center,shader,shadowMap);
        for(const auto &site:run.arena.rooms)if(site.kind==RoomKind::Shop&&site.keeper.destroyed&&distance(run.player.position,site.center)<60)
            shopDebrisModel_.draw(MatrixTranslate(site.center.x,0,site.center.z+.35f),shader,shadowMap);
    };
    const auto drawBatteries=[&](Shader shader,Texture2D shadowMap){
        for(const auto &p:run.grabBags)if(p.room==run.room&&p.timing.phase!=TrinketTiming::Phase::Gone){
            auto at=p.position;at.y=.03f;float scale=1;
            if(p.opened)scale=std::max(0.f,1-float(p.timing.frame)/TrinketTiming::CollectFrames);
            grabBagModel_.draw(at,scale,false,shader,shadowMap);
        }
        for(const auto &p:run.batteryPickups)if(p.room==run.room&&p.timing.phase!=BatteryTiming::Phase::Gone){
            auto at=p.position;at.y=.25f;float scale=1;
            if(p.timing.phase==BatteryTiming::Phase::Collect){scale=std::max(0.f,1-float(p.timing.frame)/BatteryTiming::CollectFrames);at.y+=(1-scale)*.6f;}
            if(p.timing.phase==BatteryTiming::Phase::Appear)at.y+=1.2f*(1-std::min(1.f,float(p.timing.frame)/BatteryTiming::DropFrame));
            batteryModel_.draw(at,scale,false,shader,shadowMap);
        }
    };
    const auto drawDonations=[&](Shader shader,Texture2D shadowMap) {
        for(const auto &m:run.coinDonationMachines)if(m.room==run.room&&m.phase!=CoinDonationMachine::Phase::Destroyed) {
            auto at=m.position;at.y=0;donationModel_.draw(at,shader,shadowMap);
        }
    };
    if(!run.chests.empty())chestModel_.prepare();
    const auto drawChests=[&](Shader shader,Texture2D shadowMap) {
        for(const auto &chest:run.chests)if(chest.room==run.room) {
            const float t=chest.opened?std::clamp(chest.openAge/.4f,0.f,1.f):0;
            chestModel_.draw(chest.position,t*t*(3-2*t),shader,shadowMap,chest.golden);
        }
    };
    const auto drawKeys=[&](Shader shader,Texture2D shadowMap) {
        for(const auto &item:run.machineCollectibles)if(item.room==run.room&&item.item==343){
            auto at=item.position;at.y=.8f+.06f*std::sin(float(run.stats.duration)*3);
            keyModel_.draw(at,1.25f,false,shader,shadowMap);
        }
        for(const auto &key:run.keyPickups)if(key.room==run.room) {
            auto at=key.position;at.y=PickupModels::floorY(run,at)+.65f;
            float scale=1;
            if(key.timing.phase==KeyTiming::Phase::Appear) {
                const float t=std::clamp(key.timing.frame/KeyTiming::DropFrame,0.f,1.f);
                at.y+=(1-t)*.6f;
            } else if(key.timing.phase==KeyTiming::Phase::Collect) {
                scale=std::max(0.f,1-key.timing.frame/KeyTiming::CollectFrames);at.y+=(1-scale)*.6f;
            } else if(key.timing.phase==KeyTiming::Phase::Gone)continue;
            keyModel_.draw(at,scale,key.sourceSubtype==3,shader,shadowMap,key.sourceSubtype==2);
        }
        for(const auto &key:run.arena.keys)if(!key.collected&&run.rooms[size_t(key.room)].cleared&&distance(run.player.position,key.position)<=60) {
            auto at=key.position;at.y=.8f+.1f*std::sin(float(run.stats.duration)*3);
            keyModel_.draw(at,1,false,shader,shadowMap);
        }
        for(const auto &key:run.chestSupplies)if(!key.bomb&&key.room==run.room) {
            auto at=key.position;at.y=.65f;
            const float scale=key.timing.phase==CoinTiming::Phase::Collect?std::max(0.f,1-key.timing.frame/CoinTiming::CollectFrames):1;
            keyModel_.draw(at,scale,false,shader,shadowMap);
        }
    };
    for(const auto &prop:run.arena.breakables)if(visible(prop.bounds))breakableModels_.prepare(prop);
    const auto drawBreakableModels=[&](Shader shader,Texture2D shadowMap,bool depthOnly=false,bool occluders=false) {
        int coverLight=0;
        const auto setCoverLight=[&](int enabled) {
            if (enabled==coverLight || depthOnly || !shader.id) return;
            coverLight=enabled;
            SetShaderValue(shader,GetShaderLocation(shader,"breakableCover"),&coverLight,SHADER_UNIFORM_INT);
        };
        for(const auto &prop:run.arena.breakables)if(visible(prop.bounds)&&breakableModels_.ready(prop)&&
            (depthOnly||propOccludes(prop,camera,run.player.position)==occluders)) {
            setCoverLight(prop.kind==BreakableKind::Dung);
            breakableModels_.draw(prop,shader,shadowMap,occluders?56:255,&run.arena);
        }
        setCoverLight(0);
    };
    // Tie the cloth to the parked wagon. Both render passes use the same
    // expedition clock, so the folds and their shadows freeze together.
    const auto wagonDetails=[&] {
        const bool military=lead==WitnessAccount::Mercer;
        if(!military && lead!=WitnessAccount::Eleanor)return;
        for(const auto &prop:run.arena.floorProps) {
            if(prop.kind!=StoryPropKind::Cart || !visible(prop.bounds))continue;
            auto p=mul(add(prop.bounds.min,prop.bounds.max),.5f);
            p.y=0;
            const auto peak=add(p,{-1.14f,military?3.35f:2.55f,-.41f});
            DrawCylinderEx(add(p,{-1.14f,.5f,-.41f}),peak,.054f,.036f,7,{100,62,34,255});
            const Color cloth=military?Color{200,37,25,255}:Color{239,225,199,255};
            const float time=lighting.storyTime();
            auto edge=[&](int i,bool bottom) {
                const float t=i/8.f;
                const float wave=std::sin(7*t-3*time);
                const float width=military?.79f-.62f*t:.43f+.055f*std::sin(18*t);
                return add(peak,{t*(military?1.72f:1.04f),
                       -.08f-(bottom?width:0.f)+t*(.1f*wave-(military?.17f:.93f)),
                       t*(.28f+.24f*wave)});
            };
            for(int i=0;i<8;++i) {
                const auto a=edge(i,false),b=edge(i,true),c=edge(i+1,false),d=edge(i+1,true);
                DrawTriangle3D(a,b,c,cloth);DrawTriangle3D(c,b,d,cloth);
                DrawTriangle3D(c,b,a,cloth);DrawTriangle3D(d,b,c,cloth);
            }
            if(!military)continue;
            const auto head=add(p,{.64f,1.96f,.03f});
            for(auto foot:{Vector3{.31f,.55f,.34f},Vector3{.99f,.55f,.3f},Vector3{.7f,.55f,-.4f}})
                DrawCylinderEx(add(p,foot),head,.036f,.06f,6,{128,73,34,255});
            DrawCylinderEx(add(head,{-.43f,0,-.17f}),add(head,{.52f,.06f,.21f}),.084f,.13f,9,{205,148,61,255});
            DrawCylinderEx(add(head,{.5f,.06f,.2f}),add(head,{.57f,.06f,.23f}),.14f,.14f,9,{42,44,48,255});
        }
    };
    westernScene_.prepareLighting(camera, [&](Shader meshDepth, Shader primitiveDepth) {
        BeginShaderMode(primitiveDepth);
        wagonDetails();
        solids(true);
        enemies(true);
        drawRailEncounter(run,railGates,passengerModels);
        if (!westernScene_.loaded() && !westernScene_.terrainReady())
            for (size_t i = 0; i < run.arena.boundaryWalls.size() + run.arena.obstacles.size(); ++i) {
                const auto &wall = run.arena.walls[i];
                if (visible(wall))
                    DrawCubeV(mul(add(wall.min, wall.max), .5f), sub(wall.max, wall.min), WHITE);
            }
        // Flush the primitive batch before DrawMesh changes GPU state.
        rlDrawRenderBatchActive();
        if (playerModel_.loaded())
            playerModel_.draw(run.player, run.dead, meshDepth);
        else
            cowboy(run.player.position, run.player.facing, WHITE, 1, false, false);
        EndShaderMode();
        drawBreakableModels(meshDepth,{},true);
        drawFloorHazards(meshDepth,{});
        drawPedestalsAndBombs(meshDepth,{});
        drawLanternPosts(meshDepth,{});
        drawCanoes(meshDepth,{});
        drawStoryProps(meshDepth,{});
        drawPickupModels(meshDepth,{});
        drawPillModels(meshDepth,{});
        drawAssetEnemies(meshDepth, {});
        drawCoinBeggars(meshDepth, {});
        drawSupportModels(meshDepth,{});
        drawCollectibleModels(meshDepth,{});
        drawFlyHelpers(meshDepth,{});
        drawCampfires(meshDepth,{});
        barricades.drawWheels(meshDepth,{});
        drawShopCarts(meshDepth,{});
        drawChests(meshDepth,{});
        drawBatteries(meshDepth,{});drawKeys(meshDepth,{});drawDonations(meshDepth,{});
        // Cast the existing eagle's shadow across the lower road in quiet moments.
        if(rourke && run.roomClear && run.player.position.y<2 && length(run.player.position)<20) {
            const float t=float(std::fmod(sceneTime,19.));
            if(t<4.f) {
                Animal bird;
                bird.kind=AnimalKind::Eagle;
                bird.activity={true,.72f,{"Fly"}};
                bird.phase=sceneTime;
                bird.scale=1.15f;
                bird.facing=unit({1,0,-.32f});
                const Vector3 road{-10+5*t,0,9-1.6f*t};
                bird.position=add(road,mul(sunlight,7.f/sunlight.y));
                animalModels_.draw(bird,meshDepth,{});
            }
        }
    });
    postProcess_.begin(WorldSky, distance(camera.position, camera.target), false, visualStyle,canyonView);
    BeginMode3D(camera);
    postProcess_.sandstorm(lead!=WitnessAccount::None?0:sandstorm, float(run.stats.duration));
    if (run.arena.isCanyonJunction())
        postProcess_.basinLight(lighting.texture(), lighting.shadowMatrix(), climate.sun);
    lighting.beginPrimitives();
    // Keep the backdrop under the deepest shelf of the open canyon.
    const float backdrop=westernScene_.hasVista() ? westernScene_.vistaBackdrop() : (canyon ? -3.f : -.5f);
    DrawPlane({camera.target.x, backdrop, camera.target.z}, {220, 220}, theme.backdrop);
    lighting.endPrimitives();
    if (westernScene_.loaded() || westernScene_.terrainReady()) {
        westernScene_.draw(run.player.position,sceneTime);
        const auto &life=westernScene_.vistaLife();
        const auto shader=lighting.actorShader();
        const int valley=westernScene_.hasVista() && shader.id ? GetShaderLocation(shader,"vistaActor") : -1;
        const int on=1,off=0;
        if(valley>=0)SetShaderValue(shader,valley,&on,SHADER_UNIFORM_INT);
        for(size_t i=0;i<life.horses.size();++i) {
            const auto &[p,dir,scale]=life.horses[i];
            if(!actorVisibility.camera({sub(p,{1.7f,.1f,1.7f}),add(p,{1.7f,2,1.7f})}))continue;
            Animal horse;
            horse.kind=i ? AnimalKind::HorseGrey : AnimalKind::Horse;
            horse.position=p;
            horse.facing=dir;
            horse.scale=scale;
            horse.activity={true,i?.79f:.92f,{"Eat","Eat","Idle"}};
            horse.phase=sceneTime+(i?4.7:1.5);
            animalModels_.draw(horse,lighting.actorShader(),lighting.texture());
            if(canyonView)contacts.push_back(CanyonContact::scenery(p,2.15f));
        }
        auto fire=life.fire, chimney=life.chimney;
        if(fire && !actorVisibility.camera({sub(*fire,{1,0,1}),add(*fire,{1,3,1})}))fire.reset();
        if(chimney && !actorVisibility.camera({sub(*chimney,{1,1,2}),add(*chimney,{5,6,2})}))chimney.reset();
        if(fire) {
            campfireModel_.draw(add(*fire,{0,.85f,0}),CanyonVistaLife::FireRadius,
                                lighting.actorShader(),lighting.texture());
            if(canyonView)contacts.push_back(CanyonContact::scenery(*fire,1.7f));
        }
        missionEffects_.addVistaSmokeAndFire(camera,sceneTime,chimney,fire);
        if(const auto *site=westernScene_.eagleSite()) {
            const float angle=float(sceneTime*.31)+site->phase;
            const auto p=site->world({site->span()*6.8f*std::cos(angle),-3.1f+.36f*std::sin(angle*2),
                                      site->along(14.f+3.4f*std::sin(angle))});
            const Vector3 extent{2,2,2};
            if(actorVisibility.camera({sub(p,extent),add(p,extent)})) {
                Animal eagle;
                eagle.kind=AnimalKind::Eagle;
                eagle.activity={true,.85f,{"Fly"}};
                eagle.phase=sceneTime;
                eagle.position=p;
                eagle.facing=unit(add(mul(site->across(),-2*std::sin(angle)),mul(site->outward,std::cos(angle))));
                eagle.scale=.84f;
                animalModels_.draw(eagle,lighting.actorShader(),lighting.texture());
            }
        }
        if(valley>=0)SetShaderValue(shader,valley,&off,SHADER_UNIFORM_INT);
        if(canyonView)for(const auto &spot:westernScene_.contacts()) {
            const Vector3 extent{spot.width*.5f,0,spot.width*.5f};
            if(actorVisibility.camera({sub(spot.center,extent),add(spot.center,extent)}))
                contacts.push_back(spot);
        }
    }
    if(fireScene)postProcess_.drawCamp(*fireScene,missionEffects_.canyonGlow());
    lighting.beginPrimitives();
    auto floor = [&](Box box, Color color) {
        if (!visible(box))
            return;
        DrawCubeV(mul(add(box.min, box.max), 0.5f), sub(box.max, box.min), color);
        DrawLine3D({box.min.x, 0.012f, box.min.z}, {box.max.x, 0.012f, box.min.z}, Color{108, 91, 69, 255});
    };
    if (!westernScene_.loaded() && !westernScene_.terrainReady())
        for (const auto &box : run.arena.floors)
            floor(box, theme.floor);
    // Local ash or damp sediment identifies the context without changing geometry.
    auto deposits=[&](const auto &patches,Color color) {
        for(const auto &patch:patches)if(planarDistance(patch.position,run.player.position)<60) {
            for(int layer=2;layer>=1;--layer)for(int i=0;i<12;++i) {
                auto edge=[&](int n) {
                    const float a=patch.angle+float(n)*Pi/6;
                    const float r=patch.radius*float(layer)*.5f*(.8f+.15f*std::sin(a*3));
                    return add(patch.position,{std::cos(a)*r,float(2-layer)*.002f,std::sin(a)*r});
                };
                auto center=patch.position;center.y+=float(2-layer)*.002f;
                auto tint=color;tint.a=static_cast<unsigned char>(layer==2?35:65);
                DrawTriangle3D(center,edge(i+1),edge(i),tint);
            }
        }
    };
    wagonDetails();
    deposits(run.arena.scorchPatches,{63,49,43,255});
    deposits(run.arena.dampPatches,{62,88,89,255});
    drawRailEncounter(run,railGates,passengerModels);
    for (size_t i = 0; i < run.arena.walls.size(); ++i) {
        const auto &wall = run.arena.walls[i];
        if (i >= run.arena.boundaryWalls.size() + run.arena.obstacles.size() || !visible(wall))
            continue;
        if (westernScene_.loaded() || westernScene_.terrainReady()) {
            if (collisions)
                DrawBoundingBox({wall.min, wall.max}, Teal);
            continue;
        }
        Vector3 size = sub(wall.max, wall.min), center = mul(add(wall.min, wall.max), 0.5f);
        const bool boundary = i < run.arena.boundaryWalls.size();
        DrawCubeV(center, size, boundary && !canyon ? Color{66, 61, 52, 255} : theme.stone);
        DrawCube({center.x, wall.max.y + 0.025f, center.z}, size.x, 0.05f, size.z, theme.edge);
        if (!boundary) {
            DrawCubeWiresV(center, size, Color{47, 43, 37, 255});
            DrawCube({center.x, center.y, wall.min.z - 0.03f}, size.x, 0.2f, 0.08f, Color{47, 43, 37, 255});
        }
        if (collisions)
            DrawBoundingBox({wall.min, wall.max}, Teal);
    }
    solids(false);
    enemies(false);
    lighting.endPrimitives();
    drawBreakableModels(lighting.actorShader(),lighting.texture());
    drawFloorHazards(lighting.actorShader(),lighting.texture());
    drawPedestalsAndBombs(lighting.actorShader(),lighting.texture());
    drawLanternPosts(lighting.actorShader(),lighting.texture());
    drawCanoes(lighting.actorShader(),lighting.texture());
    if(run.canoeTrip) {
        const auto &ride=*run.canoeTrip;
        const auto &route=terrain->canoes[ride.route];
        const float travel=(ride.elapsed-CanoeRoute::BoardTime)*CanoeRoute::Speed;
        // Small breaking crests follow the travelled bend and fade at the shore.
        const float fade=std::clamp((route.length()-travel)/3.f,0.f,1.f);
        for(int i=0;i<20 && fade>0;++i) {
            const float behind=.4f+std::fmod(travel+i*.31f,6.2f);
            if(behind>travel)continue;
            const auto pose=route.pose(ride.from,ride.elapsed-behind/CanoeRoute::Speed);
            const Vector3 right{pose.forward.z,0,-pose.forward.x};
            const float strength=(1.f-behind/7)*fade;
            for(float side:{-1.f,1.f}) {
                auto p=add(pose.position,mul(right,side*(.56f+.12f*behind+.07f*std::sin(i*7.f+side))));
                if(run.arena.canyon->height(p.x,p.z)>=p.y)continue;
                p.y+=.022f;
                const auto radius=mul(pose.forward,.16f*strength);
                const auto width=mul(right,.065f*strength);
                DrawTriangle3D(sub(p,radius),add(p,radius),add(p,width),{198,245,219,185});
                DrawTriangle3D(add(p,radius),sub(p,radius),sub(p,width),{175,235,216,185});
            }
        }
    }
    drawStoryProps(lighting.actorShader(),lighting.texture());
    drawPickupModels(lighting.actorShader(),lighting.texture());
    drawPillModels(lighting.actorShader(),lighting.texture());
    const auto characterLighting=[&](int enabled){
        if(!lighting.basinSun() || !lighting.ready())return;
        const auto shader=lighting.actorShader();
        const float adjustment=0.f;
        SetShaderValue(shader,GetShaderLocation(shader,"canyonCharacter"),&enabled,SHADER_UNIFORM_INT);
        SetShaderValue(shader,GetShaderLocation(shader,"canyonLightAdjustment"),&adjustment,SHADER_UNIFORM_FLOAT);
    };
    characterLighting(1);
    drawAssetEnemies(lighting.actorShader(), lighting.texture());
    characterLighting(0);
    drawCoinBeggars(lighting.actorShader(), lighting.texture());
    drawSupportModels(lighting.actorShader(),lighting.texture());
    drawCollectibleModels(lighting.actorShader(),lighting.texture());
    drawFlyHelpers(lighting.actorShader(),lighting.texture());
    for (const auto &passage : run.arena.passages) {
        if(passage.secret)continue;
        if (!visible(passage.floor))
            continue;
        Vector3 direction = unit(sub(passage.to, passage.from));
        Vector3 side{-direction.z, 0, direction.x};
        const bool eastWest = std::abs(direction.x) > 0.5f;
        const float span = distance(passage.from, passage.to);
        Vector3 midpoint = mul(add(passage.from, passage.to), 0.5f);
        if (!westernScene_.loaded() && !canyon) {
            for (float offset : {-1.3f, 1.3f}) {
                Vector3 rail = add(midpoint, mul(side, offset));
                rail.y = 0.07f;
                DrawCube(rail, eastWest ? span : 0.12f, 0.12f, eastWest ? 0.12f : span, Muted);
            }
            for (float t = 0; t <= span; t += 2) {
                Vector3 tie = add(passage.from, mul(direction, t));
                tie.y = 0.025f;
                DrawCube(tie, eastWest ? 0.25f : 3.4f, 0.06f, eastWest ? 3.4f : 0.25f,
                         Color{51, 45, 38, 255});
            }
        }
        for (int end = 0; end < 2; ++end) {
            const auto &gate=passage.gates[size_t(end)];
            const auto at = run.arena.isCanyonFloor()?mul(add(gate.min,gate.max),.5f):(end==0?passage.from:passage.to);
            const Color color = passage.locked ? Gold : passage.closed(end) ? Rust : Teal;
            if (passage.closed(end)&&!passage.concealed()) {
                if (canyon && !(run.arena.isCanyonJunction() && westernScene_.loaded() && passage.sealed[end])) {
                    auto veil = color;
                    veil.a = 65;
                    DrawCubeV(mul(add(passage.gates[size_t(end)].min, passage.gates[size_t(end)].max), .5f),
                              sub(passage.gates[size_t(end)].max, passage.gates[size_t(end)].min), veil);
                }
                for (float offset = -3.5f; offset <= 3.5f; offset += 0.7f) {
                    Vector3 bar = add(at, mul(side, offset));
                    bar.y = 1.5f;
                    if (visualHelpers && canyon)
                        DrawSphere({bar.x, .12f, bar.z}, .09f, color);
                }
                if (collisions)
                    DrawBoundingBox({passage.gates[size_t(end)].min, passage.gates[size_t(end)].max}, color);
            }
        }
    }
    if(!lighting.ready())for(const auto &chest:run.chests)if(chest.room==run.room)
        shadow(chest.position,chestGeometry::ShadowRadius);
    drawShopCarts(lighting.actorShader(),lighting.texture());
    drawCampfires(lighting.actorShader(),lighting.texture());
    barricades.drawWheels(lighting.actorShader(),lighting.texture());
    drawChests(lighting.actorShader(),lighting.texture());
    drawBatteries(lighting.actorShader(),lighting.texture());drawKeys(lighting.actorShader(),lighting.texture());drawDonations(lighting.actorShader(),lighting.texture());
    for(const auto &supply:run.chestSupplies)if(supply.bomb&&supply.room==run.room&&!pickupModels_.ready(PickupModels::Dynamite)) {
        auto p=supply.position;p.y=.5f;
        const bool collecting=supply.timing.phase==CoinTiming::Phase::Collect;
        const float scale=collecting?std::max(0.f,1-supply.timing.frame/CoinTiming::CollectFrames):1;
        if(collecting)p.y+=(1-scale)*.6f;
        shadow(p,.35f*scale);
        if(supply.bomb) {
            DrawCylinderEx(add(p,{0,-.25f*scale,0}),add(p,{0,.25f*scale,0}),.14f*scale,.14f*scale,8,ColorAlpha(Rust,scale));
            DrawLine3D(add(p,{0,.25f*scale,0}),add(p,{.16f*scale,.42f*scale,0}),Gold);
        }
    }
    for(const auto &m:run.coinBeggars)if(m.room==run.room&&m.blastDestroyed) {
        if(coinBeggarModel_.remnantReady())continue;
        auto p=m.position;p.y=0;shadow(p,.38f);
        DrawCylinderEx(add(p,{0,.04f,0}),add(p,{0,.10f,0}),.38f,.38f,8,Color{74,49,33,255});
        DrawCylinderEx(add(p,{0,.10f,0}),add(p,{0,.25f,0}),.22f,.19f,7,Color{74,49,33,255});
    }
    for(const auto &m:run.coinBeggars)if(m.room==run.room&&m.phase!=CoinBeggar::Phase::Gone) {
        if(coinBeggarModel_.ready())continue;
        // Load-failure fallback for the selected owned miner.
        const float fade=m.phase==CoinBeggar::Phase::Leaving?std::clamp(float(22-m.frame)/9,0.f,1.f):1.f;
        auto p=m.position;p.y=0;shadow(p,.65f*fade);
        const Vector3 right{.7071068f,0,-.7071068f},front{.7071068f,0,.7071068f};
        const auto at=[&](float x,float y,float z){return add(p,add(mul(right,x),add({0,y,0},mul(front,z))));};
        const Color coat=ColorAlpha(Color{100,112,82,255},fade),skin=ColorAlpha(Color{190,133,88,255},fade),hat=ColorAlpha(Color{85,57,37,255},fade),boots=ColorAlpha(Color{47,38,31,255},fade);
        const float nod=m.phase==CoinBeggar::Phase::Idle?0:.04f*std::sin(float(m.frame)*.3f);
        for(int side:{-1,1}) {
            DrawCylinderEx(at(side*.28f,.22f,.04f),at(side*.32f,.19f,.52f),.19f,.17f,6,boots);
            DrawCylinderEx(at(side*.22f,.85f,0),at(side*.28f,.60f,.43f),.13f,.11f,6,coat);
            DrawSphereEx(at(side*.27f,.61f,.47f),.12f,5,6,skin);
        }
        DrawCylinderEx(at(0,.27f,0),at(0,.98f,0),.35f,.26f,7,coat);
        DrawSphereEx(at(0,1.19f+nod,.04f),.25f,5,7,skin);
        DrawCylinderEx(at(0,1.36f+nod,0),at(0,1.42f+nod,0),.43f,.43f,8,hat);
        DrawCylinderEx(at(0,1.42f+nod,0),at(0,1.67f+nod,0),.25f,.21f,7,hat);
        DrawCylinderEx(at(0,.61f,.52f),at(0,.81f,.52f),.16f,.19f,8,ColorAlpha(Muted,fade));
        DrawCylinderEx(at(0,.812f,.52f),at(0,.82f,.52f),.14f,.14f,8,ColorAlpha(Ink,fade));
        if(m.phase==CoinBeggar::Phase::PayPrize||m.phase==CoinBeggar::Phase::Nothing)
            DrawSphereEx(at(0,.95f,.52f),.075f,5,6,ColorAlpha(Gold,fade));
    }
    for(const auto &m:run.bloodMachines)if(m.room==run.room) {
        if(bloodPumpModel_.ready())continue;
        auto p=m.position;p.y=0;shadow(p,.8f);
        const bool broken=m.phase==BloodMachine::Phase::Broken;
        DrawCube(add(p,{0,.12f,0}),1.1f,.24f,1.1f,Color{74,48,35,255});
        if(broken){DrawCube(add(p,{.1f,.3f,0}),.7f,.35f,.7f,m.blastDestroyed?Color{50,35,30,255}:Rust);continue;}
        DrawCube(add(p,{0,.7f,0}),.85f,1.2f,.85f,Color{98,64,42,255});
        DrawCylinderEx(add(p,{0,1.25f,0}),add(p,{0,1.9f,0}),.28f,.28f,8,Color{156,39,38,255});
        DrawCylinderEx(add(p,{0,1.9f,0}),add(p,{0,2.02f,0}),.34f,.34f,8,Gold);
        DrawCube(add(p,{0,.9f,-.45f}),.45f,.35f,.08f,Paper);
        DrawCube(add(p,{0,.9f,-.5f}),.1f,.25f,.04f,Rust);DrawCube(add(p,{0,.9f,-.5f}),.28f,.08f,.04f,Rust);
        DrawCube(add(p,{0,.9f,.45f}),.45f,.35f,.08f,Paper);
        DrawCube(add(p,{0,.9f,.5f}),.1f,.25f,.04f,Rust);DrawCube(add(p,{0,.9f,.5f}),.28f,.08f,.04f,Rust);
        const float lever=m.phase==BloodMachine::Phase::Idle?0:.18f*std::sin(float(m.elapsed));
        DrawCylinderEx(add(p,{.43f,1.1f,0}),add(p,{.53f,1.5f+lever,.15f}),.045f,.045f,6,Gold);
        DrawSphereEx(add(p,{.53f,1.5f+lever,.15f}),.1f,5,8,Rust);
    }
    for(const auto &site:run.arena.rooms)if(site.kind==RoomKind::Shop&&site.keeper.destroyed&&distance(run.player.position,site.center)<60) {
        if(shopDebrisModel_.ready())continue;
        for(int i=0;i<3;++i)DrawCube(add(site.center,{float(i-1)*.6f,.06f,float(i%2)*.7f}),1.8f,.12f,.2f,Color{69,44,33,255});
    }
    for(const auto &item:run.machineCollectibles)if(item.room==run.room) {
        if(itemModelReady({"isaac",ItemKind::Collectible,uint32_t(item.item)}))continue;
        if(item.item==8&&eagleFamiliarModel_.ready())continue;
        auto p=item.position;p.y=.7f+.06f*std::sin(float(run.stats.duration)*3);shadow(p,.5f);
        if(item.item==343)continue; // Owned key mesh is in the lit/shadowed key pass.
        if(item.item==196){
            // Original editable desert stress-toy silhouette; no source bitmap artwork.
            const Vector3 right{.7071068f,0,-.7071068f},front{.7071068f,0,.7071068f};
            DrawSphereEx(p,.38f,6,8,Color{195,128,87,255});
            for(int side:{-1,1}){const auto eye=add(p,add(mul(right,side*.16f),add(mul(front,.30f),{0,.09f,0})));
                DrawSphereEx(eye,.13f,5,8,Paper);DrawSphereEx(add(eye,mul(front,.10f)),.055f,5,8,Ink);}
            DrawCylinderEx(add(p,add(mul(right,-.13f),add(mul(front,.33f),{0,-.16f,0}))),add(p,add(mul(right,.13f),add(mul(front,.33f),{0,-.16f,0}))),.025f,.025f,5,Ink);continue;
        }
        if(item.item==32){
            // Editable low-poly wire silhouette, oriented across the isometric view.
            const Vector3 right{.7071068f,0,-.7071068f};
            const auto point=[&](float x,float y){return add(p,add(mul(right,x),{0,y,0}));};
            const auto wire=[&](float x,float y,float xx,float yy){DrawCylinderEx(point(x,y),point(xx,yy),.035f,.035f,6,Paper);};
            wire(-.5f,-.2f,.5f,-.2f);wire(-.5f,-.2f,0,.18f);wire(.5f,-.2f,0,.18f);
            wire(0,.18f,0,.30f);wire(0,.30f,-.10f,.39f);wire(-.10f,.39f,-.10f,.48f);
            wire(-.10f,.48f,0,.55f);wire(0,.55f,.12f,.52f);wire(.12f,.52f,.14f,.42f);continue;
        }
        if(item.item==255){
            DrawCylinderEx(add(p,{0,-.35f,0}),add(p,{0,.25f,0}),.07f,.07f,8,Paper);
            DrawCylinderEx(add(p,{0,.25f,0}),add(p,{0,.38f,0}),.22f,.22f,8,Paper);
            for(int i=0;i<5;++i)DrawCylinderEx(add(p,{0,-.33f+i*.11f,0}),add(p,{0,-.3f+i*.11f,0}),.11f,.11f,8,Muted);
            DrawCube(add(p,{0,.395f,0}),.32f,.015f,.045f,Ink);continue;
        }
        if(item.item==64){DrawCube(p,.82f,1.02f,.16f,Gold);DrawSphereEx(add(p,{-.17f,.23f,-.1f}),.09f,6,8,Paper);DrawSphereEx(add(p,{.17f,-.23f,-.1f}),.09f,6,8,Paper);DrawCylinderEx(add(p,{-.21f,-.29f,-.1f}),add(p,{.21f,.29f,-.1f}),.035f,.035f,6,Paper);continue;}
        if(item.item>=22&&item.item<=26) {
            DrawCylinderEx(add(p,{0,-.3f,0}),add(p,{0,.3f,0}),.26f,.26f,8,Paper);
            DrawCylinderEx(add(p,{0,.3f,0}),add(p,{0,.34f,0}),.28f,.28f,8,Muted);
            DrawCube(add(p,{0,0,.255f}),.28f,.32f,.04f,Rust);continue;
        }
        const Color color=item.item==58?Color{66,52,103,255}:Rust;
        DrawCube(p,.55f,.65f,.25f,color);DrawCubeWires(p,.55f,.65f,.25f,Gold);
        if(item.item==135){DrawCylinderEx(add(p,{.4f,-.6f,0}),add(p,{.4f,.5f,0}),.035f,.035f,6,Gold);DrawLine3D(add(p,{.4f,.5f,0}),add(p,{0,.4f,0}),Gold);}
    }
    for(const auto &pickup:run.pillPickups)if(pickup.room==run.room&&pickup.timing.phase!=PillTiming::Phase::Gone) {
        static constexpr Color colors[13][2]={{{68,116,182,255},{68,116,182,255}},{{228,226,211,255},{68,116,182,255}},{{216,124,43,255},{216,124,43,255}},{{228,226,211,255},{228,226,211,255}},{{177,49,44,255},{177,49,44,255}},{{220,126,163,255},{177,49,44,255}},{{68,116,182,255},{210,176,55,255}},{{210,176,55,255},{216,124,43,255}},{{228,226,211,255},{210,176,55,255}},{{228,226,211,255},{228,226,211,255}},{{166,166,162,255},{166,166,162,255}},{{67,139,83,255},{67,139,83,255}},{{210,176,55,255},{210,176,55,255}}};
        auto p=pickup.position;p.y=.35f;float scale=1;
        if(pickup.timing.phase==PillTiming::Phase::Appear)p.y+=1.2f*(1-std::min(1.f,float(pickup.timing.frame)/PillTiming::DropFrame));
        if(pickup.timing.phase==PillTiming::Phase::Collect){scale=std::max(0.f,1-float(pickup.timing.frame)/(pickup.timing.card?16:PillTiming::CollectFrames));p.y+=1-scale;}
        shadow(p,.45f*scale);
        if(pillModels_.ready(pickup.color))continue;
        if(pickup.color==TemperanceCard){
            p.y+=.32f*scale;DrawCube(p,.52f*scale,.75f*scale,.08f*scale,ColorAlpha(Paper,scale));
            DrawCubeWires(p,.52f*scale,.75f*scale,.08f*scale,ColorAlpha(Gold,scale));
            DrawSphereEx(add(p,{0,0,-.06f*scale}),.13f*scale,6,8,ColorAlpha(Rust,scale));
            DrawSphereEx(add(p,{0,0,.06f*scale}),.13f*scale,6,8,ColorAlpha(Rust,scale));continue;
        }
        for(int half=0;half<2;++half){const float side=half?1.f:-1.f;const auto end=add(p,{side*.22f*scale,0,0});const auto c=ColorAlpha(colors[pickup.color-1][half],scale);
            DrawCylinderEx(p,end,.17f*scale,.17f*scale,8,c);DrawSphereEx(end,.17f*scale,6,8,c);}
        if(pickup.color==5||pickup.color==10)for(float x:{-.22f,.05f,.22f})DrawSphereEx(add(p,{x*scale,.16f*scale,0}),.045f*scale,4,5,ColorAlpha(pickup.color==5?Paper:Color{85,126,176,255},scale));
    }
    for(const auto &pickup:run.trinketPickups)if(pickup.room==run.room) {
        if(itemModelReady(pickup.item))continue;
        auto at=pickup.position;at.y=.65f+.06f*std::sin(float(run.stats.duration)*3);
        float scale=1;
        if(pickup.timing.phase==TrinketTiming::Phase::Appear)at.y+=1.2f*(1-std::min(1.f,float(pickup.timing.frame)/TrinketTiming::DropFrame));
        if(pickup.timing.phase==TrinketTiming::Phase::Collect){scale=1-float(pickup.timing.frame)/TrinketTiming::CollectFrames;at.y+=1-scale;}
        shadow(at,.5f*scale);
        if(pickup.item==WhipWormKey) {
            // A leather coil with a brass handle, distinct from Cancer's two scrolls.
            const Color leather=ColorAlpha(Color{93,49,31,255},scale);
            Vector3 previous=add(at,{.38f*scale,0,0});
            for(int j=1;j<=24;++j) {
                const float a=j*2.8f*Pi/24,r=(.38f-.24f*j/24)*scale;
                const auto next=add(at,{std::cos(a)*r,.01f*scale,std::sin(a)*r});
                DrawCylinderEx(previous,next,.06f*scale,.045f*scale,6,leather);previous=next;
            }
            DrawCylinderEx(add(at,{.38f*scale,0,0}),add(at,{.7f*scale,0,-.18f*scale}),.07f*scale,.07f*scale,6,ColorAlpha(Gold,scale));
            continue;
        }
        // Brass double-scroll charm: original canyon artwork, identifiable as a trinket.
        const Color brass=ColorAlpha(Gold,scale);
        for(int side:{-1,1}) {
            const auto center=add(at,{side*.18f*scale,0,side*.15f*scale});
            for(int j=0;j<9;++j) {
                const float a=j*2*Pi/9,b=(j+1)*2*Pi/9;
                DrawCylinderEx(add(center,{std::cos(a)*.16f*scale,0,std::sin(a)*.16f*scale}),add(center,{std::cos(b)*.16f*scale,0,std::sin(b)*.16f*scale}),.055f*scale,.055f*scale,5,brass);
            }
            DrawCylinderEx(add(center,{0,0,side*.16f*scale}),add(center,{-side*.4f*scale,0,side*.16f*scale}),.055f*scale,.045f*scale,5,brass);
        }
    }
    for(const auto &pickup:run.heartPickups)if(pickup.room==run.room) {
        Color color=Rust;
        switch(pickup.kind) {
        case HeartKind::Soul:color={112,164,220,255};break;
        case HeartKind::Black:color={73,52,87,255};break;
        case HeartKind::Eternal:color=Paper;break;
        case HeartKind::Golden:color=Gold;break;
        case HeartKind::Bone:color={215,197,163,255};break;
        case HeartKind::Rotten:color={116,153,66,255};break;
        default:break;
        }
        auto point=pickup.position;point.y=PickupModels::floorY(run,point)+.55f+.08f*std::sin(float(run.stats.duration)*3);
        float scale=1;
        if(pickup.timing.phase==RedHeartTiming::Phase::Appear) {
            const float descent=1-std::min(1.f,pickup.timing.frame/RedHeartTiming::DropFrame);
            point.y+=1.2f*descent; // Canyon presentation; native sprite art is not imported.
        } else if(pickup.timing.phase==RedHeartTiming::Phase::Collect) {
            const float progress=pickup.timing.frame/RedHeartTiming::CollectFrames;
            point.y+=progress*.6f;scale=1-progress;color=ColorAlpha(color,scale);
        }
        shadow(point,.4f*scale);
        const auto heart=[&](Vector3 at,bool half) {
            if(pickupModels_.ready(half?PickupModels::HalfHeart:PickupModels::Heart))return;
            DrawSphere(add(at,{-.14f*scale,.08f*scale,0}),.22f*scale,color);
            if(!half)DrawSphere(add(at,{.14f*scale,.08f*scale,0}),.22f*scale,color);
            DrawCubeV(add(at,{half?-.09f*scale:0.f,-.1f*scale,0}),{(half?.18f:.36f)*scale,.35f*scale,.25f*scale},color);
        };
        if(pickup.kind==HeartKind::Red&&pickup.amount==4) {
            heart(add(point,{-.28f,0,0}),false);heart(add(point,{.28f,0,.22f}),false);
        } else heart(point,pickup.kind==HeartKind::Red&&pickup.amount==1);
    }
    if(run.bookProtectionRemaining>1e-7&&!run.dead) {
        const auto at=run.player.position;
        const float pulse=.85f+.08f*std::sin(float(run.stats.duration)*7);
        const Color shield=ColorAlpha(Gold,run.bookProtectionRemaining<2?.55f+.4f*std::sin(float(run.stats.duration)*15):.85f);
        DrawCircle3D({at.x,.14f,at.z},pulse,{1,0,0},90,shield);
        DrawCircle3D({at.x,at.y+.25f,at.z},pulse,{0,1,0},0,shield);
        DrawCircle3D({at.x,at.y+.25f,at.z},pulse,{0,1,0},90,shield);
    }
    for(const auto &fly:run.haloFlies) {
        if(fly.room!=run.room||flyHelperModels_.ready(false))continue;
        shadow(fly.position,.24f);haloFlyModel(fly.position,float(run.stats.duration));
    }
    for(const auto &f:run.brotherBobbies)if(f.room==run.room) {
        if(eagleFamiliarModel_.ready())continue;
        shadow(f.position,.3f);
        brotherBobbyModel(add(f.position,{0,.18f+.04f*std::sin(float(run.stats.duration)*3),0}),sub(run.player.aim,run.player.position));
    }
    for(const auto &fly:run.blueFlies) {
        if(!fly.alive||fly.room!=run.room||flyHelperModels_.ready(true))continue;
        DrawSphere(fly.position,.14f,{78,141,205,255});
        DrawSphere(add(fly.position,{-.14f,.1f,0}),.1f,ColorAlpha(Paper,.6f));
        DrawSphere(add(fly.position,{.14f,.1f,0}),.1f,ColorAlpha(Paper,.6f));
    }
    for (const auto &coin : run.moneyPickups) {
        if ((coin.sourceSubtype&&coin.room!=run.room)||distance(run.player.position, coin.position) > 60)
            continue;
        const float phase = float(run.stats.duration) * 2 + coin.position.x + coin.position.z;
        const float bounce = coin.dropped && coin.age < .45f
                                 ? std::abs(std::sin(coin.age / .45f * 2 * Pi)) * (1 - coin.age / .45f) * 1.1f
                                 : 0;
        if (visualHelpers) DrawCircle3D({coin.position.x, .07f, coin.position.z}, .45f, {1, 0, 0}, 90, Color{234, 187, 75, 150});
        if(pickupModels_.ready(coin.sourceSubtype==2?PickupModels::Nickel:coin.sourceSubtype==3?PickupModels::Dime:PickupModels::Penny))continue;
        const bool collecting=coin.sourceSubtype&&coin.timing.phase==CoinTiming::Phase::Collect;
        const float alpha=collecting?std::max(0.f,1-coin.timing.frame/CoinTiming::CollectFrames):1;
        const Color color=coin.sourceSubtype==2?Color{188,196,205,255}:coin.sourceSubtype==3?Color{215,229,240,255}:Gold;
        for (int i = 0; i < (coin.sourceSubtype?1:std::min(coin.value, 3)); ++i) {
            Vector3 center = add(coin.position, {float(i - 1) * .18f, 0, float(i % 2) * .12f});
            center.y = PickupModels::floorY(run,center) + .4f + bounce + .05f * std::sin(phase + float(i))+(collecting?coin.timing.frame*.06f:0);
            const Vector3 axis{std::cos(phase), 0, std::sin(phase)};
            const auto front = add(center, mul(axis, .07f));
            DrawCylinderEx(sub(center, mul(axis, .07f)), front, .25f, .25f, 12, ColorAlpha(color,alpha));
            DrawCylinderEx(front, add(front, mul(axis, .015f)), .16f, .16f, 12, ColorAlpha(Color{255,225,132,255},alpha));
        }
    }
    for (int i = 0; i < run.arena.roomCount(); ++i) {
        if (visualHelpers&&!run.hasSourceTreasure(i)&&run.rewardAvailable(i)&&distance(run.player.position,run.rewardPosition(i))<60) {
            const auto p=run.rewardPosition(i);
            DrawSphere({p.x, 1.3f, p.z}, .45f, Teal);
            DrawSphereWires({p.x, 1.3f, p.z}, .7f, 6, 8, Gold);
        }
    }
    if(!run.arena.isCanyonJunction())lantern(run.arena.entrance, Gold, westernScene_.loaded());
    if(rourke && bend && run.roomClear && run.room==run.storyRoomIndex())
        drawBendSight(*bend,run.arena,run.player.position);
    if(visualHelpers&&run.surveyTutorial&&distance(run.player.position,run.surveyPosition())<60) {
        const auto p=run.surveyPosition();
        DrawCircle3D({p.x,.07f,p.z},1.5f,{1,0,0},90,run.surveyRecovered?Teal:Gold);
    }
    for(size_t i=0;i<run.arena.rooms.size();++i) {
        const auto &site=run.arena.rooms[i];
        if((visualHelpers||(site.story>=StoryRoom::SignalCamp&&!run.storySeen()))&&site.story!=StoryRoom::None&&run.rooms[i].cleared&&distance(run.player.position,site.objective)<60) {
            DrawCircle3D(add(evidenceBase(site),{0,.07f,0}),1.4f,{1,0,0},90,run.storySeen()?Teal:Gold);
        }
    }
    if(!run.arena.isCanyonJunction()||run.arena.isCanyonFloor())
        lantern(run.arena.exit, run.canUseFloorExit() ? Teal : Gold, westernScene_.loaded());
    if (visualHelpers && run.canUseFloorExit()) {
        const auto p=run.arena.exit;
        const float pulse=.5f+.5f*std::sin(float(run.stats.duration)*2.5f);
        for(float radius:{1.8f,2.1f,2.5f+.3f*pulse})
            DrawCircle3D({p.x,.12f,p.z},radius,{1,0,0},90,Teal);
        DrawCylinderEx(add(p,{0,.15f,0}),add(p,{0,5.2f,0}),.18f,.08f,8,{112,204,180,100});
        DrawSphereEx(add(p,{0,5.2f+.15f*pulse,0}),.3f,6,8,Paper);
    }
    std::vector<const Enemy *> drawnEnemies;
    for (int room = 0; room < run.arena.roomCount(); ++room) {
        if (room != run.room && !visible(run.arena.rooms[size_t(room)].bounds))
            continue;
        const auto &group = run.roomEnemies(room);
        const auto partnerOf = [&](const Enemy &enemy) -> const Enemy * {
            const auto found = std::find_if(group.begin(), group.end(), [&](const Enemy &other) {
                return other.id == enemy.partner && other.alive;
            });
            return found == group.end() ? nullptr : &*found;
        };
        for (const auto &e : group) {
            if (!e.alive)
                continue;
            drawnEnemies.push_back(&e);
            if(visualHelpers&&e.friendly)DrawCircle3D({e.position.x,.07f,e.position.z},e.radius+.1f,{1,0,0},90,Teal);
            if (visualHelpers && e.id == hoveredEnemy && !(e.adultLeech&&e.adultLeech->intangible))
                DrawCircle3D({e.position.x, 0.08f, e.position.z}, e.radius + 0.25f, {1, 0, 0}, 90, Rust);
            // The boar dips its head before the volley. The generic Windup
            // circle would persist for 45 more frames after release.
            if (room == run.room && !e.friendly && (visualHelpers || !enemyModels_.playsBoarVolley(e)))
                enemyWarning(e, run, visualHelpers);
            const auto *partner = partnerOf(e);
            if (e.monster == monsterId(89) && e.partner) {
                if (partner && distance(e.position, partner->position) < 2.5f &&
                    run.arena.sight(e.position, partner->position))
                    DrawCylinderEx({e.position.x, .35f, e.position.z},
                                   {partner->position.x, .35f, partner->position.z}, .19f, .19f, 6,
                                   Color{133, 86, 81, 255});
            }
            if (e.kind == EnemyKind::Chainbound && e.id < e.partner && partner && partner->partner == e.id &&
                distance(e.position, partner->position) <= 8 &&
                run.arena.sight(e.position, partner->position)) {
                DrawCylinderEx(e.position, partner->position, 0.05f, 0.05f, 5, Rust);
                DrawLine3D(e.position, partner->position, Gold);
            }
            if (collisions)
                DrawSphereWires(e.position, e.radius, 6, 8, Rust);
        }
    }
    const auto groundPool=[](const Hazard &h) {
        return h.kind==HazardKind::Creep||h.kind==HazardKind::Tar||h.kind==HazardKind::Gas;
    };
    for (const auto &hazard : run.hazards)
        if(!groundPool(hazard))drawHazard(hazard,&bombModels_,visualHelpers);
    if(std::any_of(run.hazards.begin(),run.hazards.end(),groundPool)) {
        // Coplanar translucent trails must blend without writing over each
        // other's depth. Keep terrain depth testing, and flush once per pass.
        rlDrawRenderBatchActive();
        rlDisableDepthMask();
        for(const auto &hazard:run.hazards)if(groundPool(hazard))drawHazard(hazard);
        rlDrawRenderBatchActive();
        rlEnableDepthMask();
    }
    for(const auto &burst:run.fireWaves)if(burst.room==run.room) {
        if(burst.rules.jetStepFrames) {
            for(const auto &jet:burst.jets) {
                const float age=burst.age-jet.born,life=float(burst.rules.jetLifeFrames)/30;
                const float fade=std::clamp(1-age/life,0.f,1.f);
                auto at=jet.position;at.y=.04f;
                const bool active=age<=float(burst.rules.jetPulseB)/30;
                const auto alpha=static_cast<unsigned char>(fade*255);
                DrawCylinder(at,0,burst.rules.radius*.55f*jet.scale,2.2f*jet.scale*fade,6,
                    active?Color{248,121,32,alpha}:Color{105,76,61,static_cast<unsigned char>(fade*140)});
                if(active) {
                    DrawCylinder(at,0,burst.rules.radius*.24f*jet.scale,1.4f*jet.scale,5,{255,220,127,alpha});
                    DrawCircle3D(at,burst.rules.radius,{1,0,0},90,{232,120,37,140});
                }
            }
        } else for(int n=0;n<4;++n) {
            Hazard flame;flame.kind=HazardKind::FireWave;flame.radius=burst.rules.radius;flame.age=burst.age;
            if(burst.segment(n,flame.origin,flame.position))drawHazard(flame);
        }
    }
    for(const auto &bomb:run.suppliedBombs) {
        if(bomb.room!=run.room||!bomb.charge.alive)continue;
        // Lift the carried prop clear of the protagonist's hat. Collision and
        // explosion origin remain at the gameplay charge position.
        const auto p=add(bomb.charge.position,{0,bomb.state==SuppliedBombState::Carried?.92f:.12f,0});
        const bool lit=bomb.state!=SuppliedBombState::Pickup;
        const auto model=BombModels::supplied(bomb);const bool mapped=bombModels_.ready(model.slot);
        if(!mapped) {
        DrawSphereEx(p,.3f,6,8,{55,50,43,255});
        DrawCylinderEx(add(p,{0,-.2f,0}),add(p,{0,.2f,0}),.315f,.315f,8,{102,87,65,255});
        DrawCylinderEx(add(p,{0,.25f,0}),add(p,{.12f,.44f,0}),.035f,.025f,5,Paper);
        }
        if(lit) {
            DrawSphereEx(mapped?BombModels::fuse(model):add(p,{.12f,.44f,0}),.07f+.025f*std::sin(bomb.charge.age*50),4,6,Gold);
            const float remaining=std::clamp(1-bomb.charge.age/bomb.charge.delay,0.f,1.f);
            if(visualHelpers) DrawCircle3D({p.x,.09f,p.z},bomb.charge.radius,{1,0,0},90,Rust);
            if(visualHelpers) DrawCircle3D({p.x,.1f,p.z},.3f+.45f*remaining,{1,0,0},90,Gold);
        } else if(visualHelpers) DrawCircle3D({p.x,.06f,p.z},.55f,{1,0,0},90,Teal);
    }
    for(const auto &bomb:run.enemyBombs) {
        if(bomb.room!=run.room)continue;
        const auto p=bomb.charge.position;
        if(bomb.detonated) {
            Hazard effect;effect.delay=0;effect.age=bomb.effectAge;
            effect.origin=effect.position=add(p,{0,.67f,0});
            if(bomb.rules.payload==EnemyBombPayload::Hot) {
                effect.kind=HazardKind::Fire;effect.radius=bomb.rules.fieldRadius;effect.duration=bomb.rules.fieldDuration;
                drawHazard(effect);
            } else if(bomb.rules.payload==EnemyBombPayload::Brimstone) {
                effect.kind=HazardKind::Beam;effect.radius=bomb.rules.beamRadius;effect.duration=bomb.rules.beamDuration;
                effect.tint={176,35,58,255};
                for(auto end:bomb.beamEnds){effect.position=end;drawHazard(effect);}
            }
            continue;
        }
        if(bomb.blastMarker) {
            const float ground=run.arena.canyon?run.arena.canyon->height(p.x,p.z):0;
            const Vector3 at{p.x,ground+.08f,p.z};
            const float pulse=.65f+.35f*std::sin(bomb.charge.age*30);
            for(const auto axis:{Vector3{1,0,0},Vector3{0,0,1}})
                DrawCylinderEx(sub(at,mul(axis,.55f)),add(at,mul(axis,.55f)),.055f,.055f,5,Fade(Gold,pulse));
            continue;
        }
        const auto payload=bomb.rules.payload;
        const auto model=BombModels::enemy(bomb);const bool mapped=bombModels_.ready(model.slot);
        if(!mapped&&bomb.configured&&payload==EnemyBombPayload::Brimstone) {
            DrawCylinderEx(sub(p,{0,.12f,0}),add(p,{0,.08f,0}),.35f,.35f,8,{70,38,45,255});
            for(const auto axis:{Vector3{1,0,0},Vector3{0,0,1}})
                DrawCylinderEx(sub(add(p,{0,.1f,0}),mul(axis,.27f)),add(add(p,{0,.1f,0}),mul(axis,.27f)),.035f,.035f,5,Rust);
        } else if(!mapped) {
            const Color tint=bomb.configured&&payload==EnemyBombPayload::Hot?Color{184,75,34,255}:
                bomb.configured&&payload==EnemyBombPayload::Sad?Color{79,116,142,255}:Color{48,43,49,255};
            DrawSphereEx(p,bomb.bagBomb?.38f:.25f,6,8,bomb.bagBomb&&bomb.bagBomb->motion.variant==4?Rust:tint);
            if(bomb.configured&&payload==EnemyBombPayload::Hot)
                DrawCylinderEx(add(p,{0,.1f,0}),add(p,{0,.65f,0}),.18f,0,5,Gold);
            if(bomb.configured&&payload==EnemyBombPayload::Sad)
                for(float x:{-.1f,.1f})DrawSphereEx(add(p,{x,.08f,-.23f}),.055f,4,6,Ink);
        }
        if(mapped&&bomb.configured&&payload==EnemyBombPayload::Hot) {
            const auto flame=Vector3Transform({0,.37f,0},model.transform);
            DrawCylinderEx(flame,add(flame,{0,.55f,0}),.18f,0,5,Gold);
        }
        if(!mapped)DrawCylinderEx(add(p,{0,.18f,0}),add(p,{.09f,.37f,0}),.025f,.02f,5,Paper);
        DrawSphereEx(mapped?BombModels::fuse(model):add(p,{.09f,.37f,0}),.06f+.015f*std::sin(bomb.charge.age*55),4,6,Gold);
        const float ground=run.arena.canyon?run.arena.canyon->height(p.x,p.z):0;
        if(visualHelpers) DrawCircle3D({p.x,ground+.055f,p.z},bomb.charge.radius,{1,0,0},90,Rust);
        const float remaining=std::clamp(1-bomb.charge.age/bomb.charge.delay,0.f,1.f);
        if(visualHelpers) DrawCircle3D({p.x,ground+.065f,p.z},.25f+.35f*remaining,{1,0,0},90,Gold);
    }
    for(const auto &f:run.familiars) {
        auto at=f.position;at.y=.045f;
        const auto side=Vector3{-f.facing.z,0,f.facing.x};
        DrawCylinderEx(at,add(at,{0,.018f,0}),f.radius*.7f,f.radius*.7f,16,{34,31,43,190});
        const auto head=add(at,mul(f.facing,f.radius*.65f));
        DrawCylinderEx(head,add(head,{0,.02f,0}),f.radius*.4f,f.radius*.4f,12,{34,31,43,190});
        for(int n:{-1,1}) {
            const auto arm=add(at,mul(side,float(n)*f.radius*.65f));
            DrawCylinderEx(arm,add(arm,{0,.016f,0}),f.radius*.25f,f.radius*.25f,8,{34,31,43,190});
        }
        if(collisions)DrawSphereWires(f.position,f.radius,5,8,Teal);
    }
    if (playerModel_.loaded()) {
        if (!lighting.ready())
            shadow(run.player.position, 0.65f);
        if (visualHelpers && !run.dead)
            DrawCircle3D({run.player.position.x, 0.06f, run.player.position.z}, 0.65f, {1, 0, 0}, 90, Teal);
        // Keep the original damage flash and death colours on the Western atlas.
        const bool ordinary=run.player.hurt<=0 && !run.dead;
        characterLighting(ordinary ? 2 : 1);
        playerModel_.draw(run.player, run.dead, lighting.actorShader(), lighting.texture());
        characterLighting(0);
    } else {
        lighting.beginPrimitives();
        cowboy(run.player.position, run.player.facing, run.player.hurt > 0 ? Rust : Color{90, 145, 137, 255},
               1, false, !lighting.ready());
        lighting.endPrimitives();
    }
    if (visualHelpers && run.player.dodge > 0)
        DrawSphereWires(run.player.position, 0.9f, 5, 8, Teal);
    for (const auto &projectile : run.projectiles) {
        const auto &p=projectile;
        const bool bullet = !p.hostile && p.kind == ProjectileKind::Bullet;
        const auto tracer = bullet ? missionEffects_.gunfire().tracer(p, shotSize) : PlayerGunfire::Tracer{};
        if (!tracer.visible) continue;
        auto drawPosition = bullet ? tracer.position : p.position;
        if(!bullet && p.playerFlight)drawPosition.y=reviewTearVisualY(*p.playerFlight,p.position.y);
        if(p.pooterFlight)drawPosition.y=std::max(p.radius,p.position.y+(-p.pooterFlight->height-23)*.03f);
        const float visualRadius=p.playerFlight?p.radius*2:p.radius;
        if(p.flightRetention>0||p.pooterFlight)shadow(p.position,p.radius*1.4f);
        Color color = p.hostile     ? (p.bounces > 0 ? Color{204, 132, 232, 255} : Rust)
                      : p.ghost     ? Teal
                      : p.lastRound ? Paper
                                    : Gold;
        if (p.kind == ProjectileKind::Rock || p.kind == ProjectileKind::ReturningHead)
            color = Color{182, 171, 141, 255};
        if (p.kind == ProjectileKind::Homing && p.sourceHoming) color={174,99,218,255};
        if (p.kind == ProjectileKind::Tar) color={58,48,55,255};
        if (p.kind == ProjectileKind::Ember) color={240,150,65,255};
        if (p.kind == ProjectileKind::Brown) color={88,49,25,255};
        if (p.kind == ProjectileKind::Yellow) color={221,185,46,255};
        if (p.kind == ProjectileKind::Ipecac || p.kind == ProjectileKind::Green) color={124,208,53,255};
        if (p.kind == ProjectileKind::Bone) color={229,214,176,255};
        if (p.kind == ProjectileKind::DarkBone) color={92,86,70,255};
        if(p.tint.a)color=p.tint;
        if(!p.hostile&&p.attack.capDamage>0&&!p.capSpent)color={248,166,75,255};
        if (bullet) {
            const auto axis = tracer.axis;
            const float radius = tracer.radius, stretch = tracer.stretch;
            projectileMesh(drawPosition,radius,color,axis,stretch);
            const Color tip{static_cast<unsigned char>((int(color.r)+255)/2),
                            static_cast<unsigned char>((int(color.g)+249)/2),
                            static_cast<unsigned char>((int(color.b)+224)/2),color.a};
            projectileMesh(add(drawPosition,mul(axis,radius*stretch*.45f)),radius*.5f,tip,axis,1.7f);
        }
        else if(!p.hostile&&p.attack.rail)projectileMesh(drawPosition,p.radius,color,unit(p.velocity),3.5f);
        else if(p.kind==ProjectileKind::Bone||p.kind==ProjectileKind::DarkBone)projectileMesh(drawPosition,p.radius,color,unit(p.velocity),2.8f);
        else projectileMesh(drawPosition, visualRadius, color);
    }
    // Keep triangles and lines in separate batches. Alternating for each projectile
    // creates thousands of tiny draw calls during a chain explosion.
    for (const auto &p : run.projectiles) {
        Color color = p.hostile     ? (p.bounces > 0 ? Color{204, 132, 232, 255} : Rust)
                      : p.ghost     ? Teal
                      : p.lastRound ? Paper
                                    : Gold;
        if(!p.hostile&&(p.returning||p.attack.homingTurn>0))color=p.returning?Teal:Color{121,183,199,255};
        if (p.kind == ProjectileKind::Homing && p.sourceHoming) color={174,99,218,255};
        if (p.kind == ProjectileKind::Tar) color={58,48,55,255};
        if (p.kind == ProjectileKind::Ember) color={240,150,65,255};
        if (p.kind == ProjectileKind::Brown) color={88,49,25,255};
        if (p.kind == ProjectileKind::Yellow) color={221,185,46,255};
        if (p.kind == ProjectileKind::Ipecac || p.kind == ProjectileKind::Green) color={124,208,53,255};
        if (p.kind == ProjectileKind::Bone) color={229,214,176,255};
        if (p.kind == ProjectileKind::DarkBone) color={92,86,70,255};
        if(p.tint.a)color=p.tint;
        if (!p.hostile && p.kind == ProjectileKind::Bullet) {
            const auto tracer = missionEffects_.gunfire().tracer(p, shotSize);
            if (tracer.visible) DrawLine3D(tracer.tail, tracer.position, color);
        } else {
            auto drawPosition=p.position;
            if(p.playerFlight)drawPosition.y=reviewTearVisualY(*p.playerFlight,p.position.y);
            if(p.pooterFlight)drawPosition.y=std::max(p.radius,p.position.y+(-p.pooterFlight->height-23)*.03f);
            const auto tail = sub(drawPosition, mul(unit(p.velocity), p.hostile ? .35f : p.attack.rail ? 1.f : .6f));
            DrawLine3D(tail, drawPosition, color);
        }
        if (p.kind == ProjectileKind::Hook) {
            DrawLine3D(p.origin, p.position, Gold);
            DrawSphereWires(p.position, 0.3f, 4, 6, Paper);
        }
        if (collisions) {
            DrawLine3D(p.previous, p.position, Paper);
            DrawSphereWires(p.position, p.radius, 4, 6, Teal);
        }
    }
    for (const auto &effect : run.visuals) {
        if (missionEffects_.loaded() && (effect.kind == 5 || effect.kind == 6)) continue;
        float t = 1 - effect.life / effect.maxLife;
        Color color = effect.kind == 0 ? Gold : effect.kind == 2 ? Teal : effect.kind == 4 ? Rust : Paper;
        color.a = static_cast<unsigned char>(180 * (1 - t));
        if (effect.kind == 7) {
            // Cosmetic blood splat: flat, bounded lifetime, no damage/collision.
            DrawCylinder(effect.position,effect.radius,effect.radius,.012f,7,
                         {111,35,31,static_cast<unsigned char>(140*(1-t))});
        } else if (effect.kind == 5) {
            for (int i = 0; i < 8; ++i) {
                const float angle = float(i) * 2 * Pi / 8;
                auto p = add(effect.position, {std::cos(angle) * t * effect.radius * .6f, .3f + t * 1.8f,
                                               std::sin(angle) * t * effect.radius * .6f});
                const Color smoke = t < .3f ? Color{246, 163, 59, color.a} : Color{88, 77, 72, color.a};
                DrawSphereEx(p, (.3f + t * .65f) * (1 - t), 4, 6, smoke);
            }
        } else if (effect.kind == 0 || effect.kind == 4) {
            effectRings(effect.position, effect.radius * (0.3f + 0.7f * t), color);
        } else
            projectileMesh(effect.position, effect.radius * (1 - t), color);
    }
    if (visualHelpers) DrawCircle3D({run.player.aim.x, 0.06f, run.player.aim.z}, 0.32f, {1, 0, 0}, 90, Gold);
    if (const auto goal = run.moveDestination(); visualHelpers && goal) {
        DrawCircle3D({goal->x, 0.08f, goal->z}, 0.48f, {1, 0, 0}, 90, Teal);
        DrawLine3D({goal->x - 0.22f, 0.08f, goal->z}, {goal->x + 0.22f, 0.08f, goal->z}, Teal);
        DrawLine3D({goal->x, 0.08f, goal->z - 0.22f}, {goal->x, 0.08f, goal->z + 0.22f}, Teal);
    }
    if (collisions) {
        DrawSphereWires(run.player.position, 0.48f, 6, 8, Teal);
        DrawLine3D(run.player.position, run.player.aim, Teal);
    }
    missionEffects_.draw(camera);
    barricades.drawEffects(camera,missionEffects_.canyonGlow());
    lighting.beginPrimitives();
    rlDisableDepthMask();
    for(const auto &prop:run.arena.breakables)
        if(visible(prop.bounds)&&propOccludes(prop,camera,run.player.position))
            breakableModel(prop,float(run.stats.duration),Color{130,115,92,255},56,false,!breakableModels_.ready(prop));
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    lighting.endPrimitives();
    rlDisableDepthMask();
    drawBreakableModels(lighting.actorShader(),lighting.texture(),false,true);
    rlEnableDepthMask();
    westernScene_.drawOccluders(&postProcess_);
    westernScene_.drawGlass();
    if(run.arena.isCanyonCrossing()) {
        const auto &lamps=westernScene_.crossingLanterns();
        if(!postProcess_.drawLanterns(lamps,missionEffects_.canyonGlow(),climate.fog))
            missionEffects_.drawLanterns(camera,lamps);
    }
    if(canyonView) {
        const auto glow=missionEffects_.canyonGlow();
        postProcess_.drawContacts(contacts,glow,climate.fog);
        postProcess_.drawDust(run.arena,camera,dustTime,glow);
    }
    EndMode3D();
    postProcess_.end();
    auto outlineEligible = [](const Enemy &e) {
        return e.alive && !e.friendly && e.state != EnemyState::Buried && e.state != EnemyState::Teleporting;
    };
    if (visualHelpers && (std::any_of(drawnEnemies.begin(), drawnEnemies.end(),
                    [&](const Enemy *e) { return outlineEligible(*e); }) ||
        (coinBeggarModel_.ready()&&std::any_of(run.coinBeggars.begin(),run.coinBeggars.end(),[&](const auto &m){return m.room==run.room&&m.phase!=CoinBeggar::Phase::Gone;}))||
        (coffinKeeperModel_.ready()&&run.arena.rooms[size_t(run.room)].sourceSecretTemplate==8&&!run.arena.rooms[size_t(run.room)].keeper.destroyed)||
        (bloodPumpModel_.ready()&&std::any_of(run.bloodMachines.begin(),run.bloodMachines.end(),[&](const auto &m){return m.room==run.room&&m.phase!=BloodMachine::Phase::Broken;}))||
        (eagleFamiliarModel_.ready()&&!run.brotherBobbies.empty())||
        (flyHelperModels_.ready(false)&&!run.haloFlies.empty())||
        (flyHelperModels_.ready(true)&&!run.blueFlies.empty())))
        postProcess_.outlineOccluded(camera, [&] {
            for (const auto *e : drawnEnemies)
                if (outlineEligible(*e) && !enemyModels_.ready(*e))
                    enemyModel(*e, *run.content, false);
        }, [&](Shader shader) {
            for (const auto *e : drawnEnemies)
                if (outlineEligible(*e) && enemyModels_.ready(*e) && contributes(*e)) enemyModels_.draw(*e, shader);
            drawCoinBeggars(shader,{},true);
            drawSupportModels(shader,{},true);
            drawFlyHelpers(shader,{});
        });
    // After world grading and outlines, beneath health bars and the HUD.
    playerHurtVignette(run);
    for (const auto &e : run.enemies)
        if (e.alive && e.maxHp>0 && !e.dyingEggy() && !(e.adultLeech&&e.adultLeech->intangible) && (e.hp < e.maxHp || e.id == hoveredEnemy) && e.kind != EnemyKind::Boss) {
            const auto *environment=run.content->environmentActor(e.monster);
            if(environment&&environment->kind==EnvironmentActorKind::Fireplace)continue;
            Vector2 at = GetWorldToScreen(add(e.position, {0, 1.6f, 0}), camera);
            // Keep bars above the actual silhouette even for a raised wing
            // or a champion. Use the same posed mesh as the colour pass.
            if(run.arena.isCanyonJunction() && contributes(e) && enemyModels_.ready(e)) {
                if(const auto b=enemyModels_.bounds(e)) {
                    for(float x:{b->min.x,b->max.x}) for(float z:{b->min.z,b->max.z})
                        at.y=std::min(at.y,GetWorldToScreen({x,b->max.y,z},camera).y-3);
                }
            }
            if (!exhibitionPresentation_ && e.id == hoveredEnemy && e.kind == EnemyKind::Monster) {
                const auto &d = *run.content->monster(e.monster);
                const std::string label = d.name;
                text(label, at.x / sx_ - 60, at.y / sy_ - 25, 12, d.roomHazard ? Gold : Paper);
            }
            DrawRectangle(int(at.x) - 18, int(at.y) - 5, 36, 4, Ink);
            DrawRectangle(int(at.x) - 18, int(at.y) - 5, int(36 * std::max(0.0f, e.hp / e.maxHp)), 4, e.friendly?Teal:Rust);
        }
}
static bool showingDeparture(const Game &game) {
    return game.screen==Screen::Hub && game.signalJourney() && game.arrivalStage()==ArrivalStage::Departed &&
           game.departureSeconds<6;
}
Action Renderer::hub(const Game &game) {
    if (!loadedHub_ || *loadedHub_ != game.activeHub) {
        townScene_.load(game.hubDirectory());
        loadedHub_ = game.activeHub;
    }
    townScene_.setArtPoc(artPoc);
    townScene_.setVisualStyle(visualStyle);
    const bool canyonPalette = visualStyle == VisualStyle::Original && !townScene_.artPoc();
    townScene_.setExpeditionPalette(canyonPalette);
    townScene_.setDaylight(game.arrivalActive()?(ArrivalQuest::morning(game.campaign.data().world)?2:1):0);
    playerModel_.artPoc = characterModels_.artPoc = townScene_.artPoc();
    const auto &town = game.town;
    townScene_.applyAnimation(game.townObjects);
    townScene_.prepareFlags(game.townObjects.time(),sandstormStrength_);
    const auto &world = game.campaign.data().world;
    playerModel_.update(town.player, town.time, &town);
    animalModels_.prepare(game.animals);
    characterModels_.prepare(game.characters);
    characterModels_.prepare(game.questCharacters);
    storyPropModels_.prepareBoard();
    std::optional<Vector3> wagon;
    if(game.playingMercer()&&world.flags.contains("wheel.returned"))
        for(const auto &actor:game.questCharacters.residents())if(actor.definition.id=="tom-pike") {
            // Park east of the tent with Tom beside the rear wheel.
            wagon=add(actor.position,{2.65f,0,-1.6f});
            wagon->y=town.height(*wagon);
            shopCartModel_.prepare();
        }
    // Frame the existing walk and train departure without changing the player's camera.
    auto camera=game.camera;
    const bool departing=showingDeparture(game);
    float framing=0;
    if(departing) {
        const float t=std::clamp(std::min((game.departureSeconds+1.2f)/1.8f,(6-game.departureSeconds)/2),0.f,1.f);
        framing=t*t*(3-2*t);
        camera.fovy*=1-.10f*framing;
    }
    townScene_.setPlayerOcclusion(camera, town.player.position);
    townScene_.prepareLighting(camera, [&](Shader depth) {
        playerModel_.draw(town.player, false, depth);
        animalModels_.draw(game.animals, depth);
        characterModels_.draw(game.characters, depth);
        characterModels_.draw(game.questCharacters, depth, {}, game.signalJourney());
        if(wagon)shopCartModel_.drawAt(*wagon,false,depth,{});
        if(storyPropModels_.boardReady())storyPropModels_.board(town.mission,depth);
    });
    townScene_.prepareSandstorm(camera, sandstormStrength_, [&](Vector3 p) { return town.height(p); });
    const bool sunset = game.arrivalActive() && !ArrivalQuest::morning(world);
    postProcess_.begin(sunset ? Color{158,127,115,255} : WorldSky,
                       distance(camera.position, camera.target), townScene_.artPoc(), visualStyle, canyonPalette);
    if (canyonPalette)
        postProcess_.basinLight(townScene_.shadowTexture(), townScene_.shadowMatrix(), CanyonLight::hub(sunset).sun);
    BeginMode3D(camera);
    postProcess_.sandstorm(sandstormStrength_, float(town.time));
    townScene_.draw(town.player.position);
    const auto characterLighting = [&](int mode) {
        const auto shader = townScene_.actorShader();
        if (canyonPalette && shader.id)
            SetShaderValue(shader, GetShaderLocation(shader,"canyonCharacter"), &mode, SHADER_UNIFORM_INT);
    };
    characterLighting(1);
    animalModels_.draw(game.animals, townScene_.actorShader(), townScene_.shadowTexture());
    characterModels_.draw(game.characters, townScene_.actorShader(), townScene_.shadowTexture());
    characterModels_.draw(game.questCharacters, townScene_.actorShader(), townScene_.shadowTexture(), game.signalJourney());
    characterLighting(0);
    if(const auto marker=game.questMarker();game.visualSettings.visualHelpers&&marker&&!game.questDialogueOpen())
        DrawCircle3D(add(marker->approach,{0,.08f,0}),.85f,{1,0,0},90,Gold);
    if(wagon) {
        shopCartModel_.drawAt(*wagon,false,townScene_.actorShader(),townScene_.shadowTexture());
        StoryPropModels::freight(*wagon,!world.flags.contains("wheel.oil_spent"));
    }
    if(world.flags.contains("wheel.returned")) {
        for(const auto &actor:game.questCharacters.residents()) {
            const bool bench=actor.definition.id=="wheelwright";
            if(!bench && actor.definition.id!="railway-clerk")continue;
            const auto top=add(actor.position,{0,.93f,-.89f});
            StoryPropModels::workTable(top,bench,game.showingCompass()||world.flags.contains("report.bench"),
                                      world.flags.contains("report.amended")||world.flags.contains("report.draft"));
        }
    }
    const auto board = town.mission;
    if(storyPropModels_.boardReady())storyPropModels_.board(board,townScene_.actorShader(),townScene_.shadowTexture());
    else {
    DrawCylinder({board.x, board.y, board.z}, .09f, .12f, 1.8f, 6, Color{62, 42, 30, 255});
    DrawCube({board.x, board.y + 1.6f, board.z}, 1.5f, .95f, .12f, Color{91, 62, 39, 255});
    DrawCube({board.x, board.y + 1.6f, board.z + .075f}, 1.05f, .65f, .025f, Paper);
    }
    if(game.visualSettings.visualHelpers) DrawCircle3D({board.x, board.y + .06f, board.z}, 1.2f, {1, 0, 0}, 90, Gold);
    if(game.signalJourney()) {
        const auto lamp=game.lampPosition();
        DrawCylinder(add(lamp,{0,-1.45f,0}),.05f,.08f,1.29f,6,DARKBROWN);
        const bool turned=world.flags.contains("signal.answered");
        const auto ridge=sub(town.mission,lamp);
        const float turn=turned?game.lampTurn:0.f;
        const float angle=std::atan2(ridge.x,ridge.z)*turn*turn*(3-2*turn);
        const Vector3 facing{std::sin(angle),0,std::cos(angle)};
        const bool lit=(turned&&!world.flags.contains("wheel.oil_spent"))||game.lampFlashing();
        StoryPropModels::signalHead(lamp,facing,lit);
        if(lit) {
            auto ground=add(lamp,mul(facing,.8f));
            ground.y=town.height(ground)+.029f;
            for(int layer=7;layer>0;--layer) {
                const float radius=.17f*layer;
                DrawCylinder(ground,radius,radius,.012f,24,{255,191,68,16});
                ground.y+=.003f;
            }
        }
    }
    if (playerModel_.loaded()) {
        characterLighting(2);
        playerModel_.draw(town.player, false, townScene_.actorShader(), townScene_.shadowTexture());
        characterLighting(0);
    } else
        cowboy(town.player.position, town.player.facing, Teal, 1);
    if (auto target = town.destination(); game.visualSettings.visualHelpers && target)
        DrawCircle3D(add(*target, {0, .06f, 0}), .4f, {1, 0, 0}, 90, Teal);
    if (game.visualSettings.visualHelpers && game.collisionDebug)
        for (auto p : town.route())
            DrawCube(add(p, {0, .07f, 0}), .16f, .1f, .16f, Teal);
    townScene_.drawEffects(camera);
    townScene_.drawOccluders();
    townScene_.draw(town.player.position, true);
    EndMode3D();
    postProcess_.end();
    if(game.signalJourney()) {
        if(game.paused) {
            panel(415,240,450,295,Panel);
            text("FORT MERCY",445,269,26,Gold);
            text("WASD   Move      E   Talk      J   Notes",445,328,16,Paper);
            if(button(Action::Resume,"RESUME",445,379,390,48,true))return Action::Resume;
            if(button(Action::Quit,"QUIT",445,447,390,48))return Action::Quit;
            return Action::None;
        }
        if(departing) {
            const int bar=int(40*sy_*framing);
            DrawRectangle(0,0,GetScreenWidth(),bar,Ink);
            DrawRectangle(0,GetScreenHeight()-bar,GetScreenWidth(),bar,Ink);
            return Action::None;
        }
        if(!game.questDialogueOpen()) {
            if(game.canBrowseTales() && button(Action::TallTales,"TALL TALES   [B]",1032,701,224,61,true))
                return Action::TallTales;
            panel(24,701,520,61,Panel);
            text("WASD   Move      E   Talk      J   Notes      Esc   Pause",42,723,16,Paper,485);
        }
        return questUI(game);
    }
    if (game.activeHub == HubKind::Redstone) {
        const TownCharacterState *nearest = nullptr;
        const char *caption = nullptr;
        float closest = 8;
        for (const auto &resident : game.characters.residents()) {
            const auto &id = resident.definition.id;
            const char *name = id == "story-commander" ? "COMMANDER" :
                id == "story-outlaw" ? "CALEB ROURKE" : id == "story-wife" ? "ELEANOR BELL" :
                id == "story-spiritualist" ? "LT. MERCER" : id == "story-scout" ? "ELIAS COLE" :
                id == "story-merchant" ? "MERCHANT" : nullptr;
            const float d = distance(resident.position, town.player.position);
            if (name && d < closest) { nearest = &resident; caption = name; closest = d; }
        }
        if (nearest) {
            const auto point = GetWorldToScreen(add(nearest->position, {0,2.6f,0}), game.camera);
            if (point.x > 0 && point.y > 0 && point.x < GetScreenWidth() && point.y < GetScreenHeight()) {
                const float width = mainFont_.width(caption, 12 * std::min(sx_, sy_)) / sx_ + 20;
                panel(point.x / sx_ - width / 2, point.y / sy_ - 8, width, 25, Panel);
                text(caption, point.x / sx_ - width / 2 + 10, point.y / sy_ - 2, 12, Paper);
            }
        }
    }
    const auto at = GetWorldToScreen(add(board, {0, 2.7f, 0}), game.camera);
    if (at.x > 0 && at.x < GetScreenWidth() && at.y > 0 && at.y < GetScreenHeight()) {
        panel(at.x / sx_ - 48, at.y / sy_ - 10, 96, 24, Panel);
        text(game.activeHub == HubKind::Redstone ? "BADLANDS" : "MISSIONS",
             at.x / sx_ - 36, at.y / sy_ - 4, 13, Gold);
    }
    panel(24, 24, 386, 98, Panel);
    text(hubName(game.activeHub), 42, 38, 28, Paper);
    text((game.activeHub == HubKind::Redstone ? "RAIL LINE CLOSED / MONEY " : "HOME / MONEY ") +
             number(world.money), 43, 73, 12, Gold);
    text(game.arrivalActive()?(ArrivalQuest::morning(world)?"NEXT MORNING / THE LINE IS STILL CLOSED":"DAY ONE / THE SUN IS SETTING"):
         "PEOPLE " + std::to_string(world.population) + "   PROSPERITY " + std::to_string(world.prosperity) +
             "   LAW " + std::to_string(world.law),
         43, 98, 11, Muted);
    if(game.arrivalActive()&&!game.paused&&!game.missionMenu) {
        const auto action=questUI(game);
        if(action!=Action::None||game.questDialogueOpen()||game.sleeping())return action;
    }
    if (!game.missionMenu && !game.paused) {
        panel(24, 700, 676, 76, Panel);
        if (button(game.arrivalActive()?Action::QuestAction:Action::Missions, game.arrivalActive()?(game.walkingToQuest()?"WALKING TO OBJECTIVE":"CURRENT OBJECTIVE"):
                   game.walkingToMission ? "WALKING TO MISSIONS" : "MISSIONS", 38, 712, 255, 44, true))
            return game.arrivalActive()?Action::QuestAction:Action::Missions;
        if (button(Action::History, "RUN HISTORY", 305, 712, 179, 44))
            return Action::History;
        if (button(Action::Pause, "PAUSE", 496, 712, 188, 44))
            return Action::Pause;
        panel(856, 646, 400, 130, Panel);
        const auto other = secondaryTravelHub(game.activeHub);
        if (button(other == HubKind::Redstone ? Action::TravelRedstone : Action::TravelFrontier, std::string("TRAVEL TO ") + hubShortName(other), 870, 658, 372, 44))
            return other == HubKind::Redstone ? Action::TravelRedstone : Action::TravelFrontier;
        if (button(Action::TravelHub, std::string("TRAVEL TO ") + hubShortName(primaryTravelHub(game.activeHub)),
                   870, 712, 372, 44))
            return Action::TravelHub;
    }
    if (game.debug && game.debugPanelOpen && !game.missionMenu && !game.paused) {
        panel(24, 140, 456, 105, Panel);
        text("CHEATS ON / F10 route / G haunting", 40, 157, 13, Teal);
        if (button(Action::Reset, game.resetArmed ? "CONFIRM RESET (backup saved)" : "RESET CAMPAIGN", 40, 189, 420, 38))
            return Action::Reset;
    }
    if (game.missionMenu) {
        const auto &theme = missionTheme(game.offeredTheme());
        panel(0, 0, 1280, 800, Color{8, 14, 15, 155});
        panel(240, 104, 800, 588, Panel);
        text(std::string(hubName(game.activeHub)) + " / MISSIONS", 270, 130, 17, Gold);
        text(theme.title, 267, 173, 38, Paper);
        wrap(game.offeredTheme() == MissionTheme::Canyon
                 ? "Explore the Badlands, gather powers and defeat the guardians of the canyon."
             : world.bossDefeated
                 ? "Return to the mine, gather powers and face the threats below."
                 : "Face Western outlaws. Explore the mine and defeat the Hollow "
                   "Sheriff.",
             270, 238, 727, 21, Paper);
        text(game.expeditionPacing == ExpeditionPacing::Classic
                 ? "4-8 seeded floors, fifteen rooms each. Your build carries between floors."
                 : "4-8 seeded floors, growing from nine to fifteen rooms. Keep your build.", 270, 323, 15,
             Muted);
        if (button(Action::ThemeSeeded, "SEEDED THEME", 270, 354, 230, 34, game.themeChoice == ThemeChoice::Seeded))
            return Action::ThemeSeeded;
        if (button(Action::ThemeMine, "WESTERN MINE", 510, 354, 239, 34, game.themeChoice == ThemeChoice::Mine))
            return Action::ThemeMine;
        if (button(Action::ThemeCanyon, "REDSTONE CANYON", 759, 354, 249, 34, game.themeChoice == ThemeChoice::Canyon))
            return Action::ThemeCanyon;
        panel(270, 402, 460, 65, Ink);
        text("MISSION SEED", 287, 413, 12, Muted);
        text(game.seedText.empty() ? "Type a seed..." : game.seedText, 287, 437, 20, Gold);
        if (button(Action::NewSeed, "NEW MISSION", 748, 408, 260, 51))
            return Action::NewSeed;
        if (game.offeredTheme() == MissionTheme::Canyon) {
            if (button(Action::ToggleCanyonRiver, game.visualSettings.canyonRiver ? "RIVER ON" : "RIVER OFF", 748, 480, 260, 34))
                return Action::ToggleCanyonRiver;
        }
        if (button(Action::CycleExpeditionPacing, expeditionPacingName(game.expeditionPacing), 270, 480, 300, 34))
            return Action::CycleExpeditionPacing;
        if(button(Action::OpenBalance,"SIZE / TUNING",585,480,145,34))return Action::OpenBalance;
        if (button(Action::Launch, game.offeredTheme() == MissionTheme::Canyon ? "LEAVE FOR THE CANYON"
                                                               : "LEAVE FOR THE MINE",
                   270, 529, 738, 59, true))
            return Action::Launch;
        if (button(Action::CloseMissions, "BACK TO TOWN", 270, 609, 738, 43))
            return Action::CloseMissions;
    } else if (game.paused) {
        panel(0, 0, 1280, 800, Color{8, 14, 15, 155});
        panel(344, 134, 592, 578, Panel);
        text(hubName(game.activeHub), 377, 167, 30, Paper);
        wrap("Walk with WASD or click the ground. Scroll to zoom; hold the middle button and drag to "
             "rotate. Visit the mission board to depart.",
             378, 226, 514, 17, Muted);
        for (size_t i = 0; i < world.npcs.size(); ++i)
            wrap(world.npcs[i].name + ": " + npcDialogue(world, i), 378, 310 + float(i) * 48, 514, 13, Paper);
        if (button(Action::Resume, "KEEP EXPLORING", 378, 485, 514, 50, true))
            return Action::Resume;
        if (button(Action::EditTown, "TOWN EDITOR", 378, 547, 250, 43))
            return Action::EditTown;
        if (button(Action::Quit, "QUIT", 642, 547, 250, 43))
            return Action::Quit;
        if (button(Action::TravelHub, std::string("TRAVEL TO ") + hubShortName(primaryTravelHub(game.activeHub)),
                   378, 603, 514, 43))
            return Action::TravelHub;
        const auto other = secondaryTravelHub(game.activeHub);
        if (button(other == HubKind::Redstone ? Action::TravelRedstone : Action::TravelFrontier, std::string("TRAVEL TO ") + hubShortName(other), 378, 655, 514, 43))
            return other == HubKind::Redstone ? Action::TravelRedstone : Action::TravelFrontier;
    }
    return Action::None;
}
void Renderer::signalExchange(float seconds) const {
    // A field illustration, independent of the generated horizon and camera.
    // Leave the completed marks on paper even when the light goes dark.
    auto point=[&](float x,float y){return Vector2{x*sx_,y*sy_};};
    auto stroke=[&](float x,float y,float x2,float y2,float width,Color ink) {
        DrawLineEx(point(x,y),point(x2,y2),width*sx_,ink);
    };
    constexpr Color sky{48,69,75,255},mesa{91,91,78,255},ridge{43,52,49,255};
    panel(240,239,800,189,sky);
    auto peak=[&](float l,float x,float y,float r,Color color) {
        DrawTriangle(point(l,427),point(r,427),point(x,y),color);
    };
    peak(240,426,327,707,mesa);peak(441,619,355,951,mesa);peak(595,892,303,1040,mesa);
    peak(240,318,362,673,ridge);peak(584,894,349,1040,ridge);
    peak(240,292,385,586,Ink);peak(647,939,372,1040,Ink);
    stroke(377,307,377,405,7,Ink);stroke(350,323,404,323,5,Ink);
    stroke(377,349,355,322,3,Ink);stroke(377,349,399,322,3,Ink);
    panel(366,290,22,25,Ink);panel(362,287,30,5,Ink);
    panel(828,335,118,50,Ink);panel(921,307,11,26,Ink);
    DrawTriangle(point(813,338),point(961,338),point(866,304),Ink);
    int sent=0,reply=0;
    for(size_t i=0;i<Game::mastBeats.size();++i) {
        const float age=seconds-Game::mastBeats[i];
        if(age<0)continue;
        const bool out=i<2;
        const int n=out?sent++:reply++;
        const Color color=out?Gold:Teal;
        const auto mark=point((out?356.f:847.f)+n*25+(n==2?32:0),458);
        DrawCircleV(mark,7*sx_,color);
        if(age>=Game::flashLength)continue;
        const float x=out?377:868,y=out?302:351;
        const auto source=point(x,y);
        for(int ring=4;ring>0;--ring)DrawCircleV(source,ring*13*sx_,Fade(color,.16f));
        stroke(x-33,y,x+33,y,2,Paper);stroke(x,y-22,x,y+22,2,Paper);
        DrawCircleV(source,9*sx_,WHITE);
    }
    text("MAST",257,253,16,Gold);
    text("HOMESTEAD",884,253,16,Teal);
    text("SENT",255,448,16,Gold);
    text("REPLY",745,448,16,Teal);
    if(reply==3)text("+",895,446,19,Muted);
    const bool done=seconds>=Game::mastEnd;
    const char *caption=done?"Two back. A pause. One more.":
        seconds>=Game::mastBeats[4]?"One more!":
        seconds>=Game::mastBeats[3]+Game::flashLength?"[ Silence ]":
        reply==2?"Two back.":reply==1?"One back.":
        seconds>=Game::mastBeats[1]+Game::flashLength?"Waiting...":sent==2?"Two sent.":"Sending...";
    text(caption,240,496,24,Paper);
    if(done) {
        text(storyClaim(StoryRoom::SignalMast),240,537,20,Paper);
        text(storyObservation(StoryRoom::SignalMast),240,574,17,Paper,790);
        text(storyQuestion(StoryRoom::SignalMast),240,617,18,Gold,790);
    }
    text("[R]  REPLAY SIGNAL",838,157,15,Gold);
}
void Renderer::wheelPage(StoryRoom site,const Game &game,OilOrder order) const {
    if(site==StoryRoom::SpareWheel) {
        text("Spare fitted. The wagon stands level.",240,252,22,Gold);
        text("TOM",240,346,15,Teal);
        text("I could've got up that ladder easy enough.",240,376,20,Paper);
        text(game.tales.active?game.tales.name():"MERCER",240,455,15,Teal);
        text("I know.",240,485,20,Paper);
        text("Clear the road. Tom will follow when it's safe.",240,592,18,Gold);
    } else if(site==StoryRoom::WhiteStake) {
        text("[R]  REPLAY",893,157,15,Gold);
        text(game.tales.active?game.tales.name():"MERCER",240,250,15,Teal);
        text("The road doubles back behind the pump.",240,280,21,Paper);
        constexpr Color ink{83,56,36,255};
        panel(240,346,800,154,{233,210,167,255});
        auto line=[&](float x,float y,float a,float b) {
            DrawLineEx({x*sx_,y*sy_},{a*sx_,b*sy_},4*sx_,ink);
        };
        line(283,460,546,460);
        line(546,460,837,460);line(837,460,877,398);line(877,398,618,398);
        text("PUMP",625,366,15,ink);
        const float fold=std::clamp((game.unfoldSeconds-1.2f)/.65f,0.f,1.f);
        if(fold<1) {
            const float edge=546+494*fold;
            panel(edge,346,1040-edge,154,{198,172,129,255});
            DrawTriangle({edge*sx_,346*sy_},{edge*sx_,411*sy_},{(edge+60*(1-fold))*sx_,346*sy_},Paper);
        }
        panel(539,414,13,51,WHITE);
        text("WHITE STAKE",402,411,15,ink);
        if(fold==1) {
            text("TOM",240,543,15,Teal);
            text(game.tales.active?"That bend gives us cover.":"You've walked this line before.",240,573,21,Paper);
        }
    } else if(site==StoryRoom::OilFreight) {
        text(spentOil(order)?"SEALS BROKEN":"OIL SAVED",240,258,23,Gold);
        wrap(spentOil(order)?"I ordered Tom to make a charge. His name is on the tins.":
             "The seals stay on. Bring every tin home.",240,340,772,20,Paper);
        if(order==OilOrder::Armed)text("First direct gun hit at the blockade sets off one blast.",240,495,18,Teal);
        if(order==OilOrder::Fired)text("Charge used.",240,495,18,Teal);
    } else {
        text("The road is clear. I waved Tom through.",240,270,22,Paper);
        text("TOM",240,364,15,Teal);
        text(game.tales.active?"I've got the reins. Get us home.":"I've got the reins. Get us home, Lieutenant.",240,398,20,Paper);
        text("Use the exit to bring the wagon home.",240,571,19,Gold);
    }
}
void Renderer::drainPage(StoryRoom site,float seconds,const char *rider) const {
    if(site==StoryRoom::Homestead) {
        wrap(storyObservation(site),240,258,776,20,Paper);
        text(rider,240,361,15,Teal);
        text(storyClaim(site),240,390,21,Paper);
        text("TOM",240,451,15,Teal);
        text("He can't.",240,480,23,Paper);
    } else if(site==StoryRoom::ShaftLadder) {
        wrap(storyClaim(site),240,261,750,20,Paper);
        for(float x:{570.f,700.f})panel(x,335,11,132,Gold);
        for(int i=0;i<5;++i)panel(578,347+25*i,122,6,Muted);
        wrap(storyObservation(site),240,512,765,20,Paper);
    } else {
        const bool pump=site==StoryRoom::PumpDrain;
        text("[R]  REPLAY KNOCKS",826,157,15,Gold);
        wrap(storyClaim(site),240,245,780,20,Paper);
        // Keep the stroke count after each impact, even on a silent replay.
        const int beats=pump?6:3;
        int count=0;
        float lift=0;
        for(int i=0;i<beats;++i) {
            const float age=seconds-Game::knocks[i];
            if(age<0)break;
            ++count;
            if(age<.23f)lift=20*std::sin(age*Pi/.23f);
        }
        constexpr Color ink{58,55,49,255},brass{152,84,38,255},sheet{230,210,168,255};
        panel(240,302,800,154,sheet);
        panel(287,368,704,35,ink);
        panel(287,372,704,6,Muted);
        panel(602,356-lift,76,59,brass);
        for(float x:{598.f,664.f})panel(x,350-lift,17,70,ink);
        if(lift>0)for(float x:{577.f,690.f})panel(x,340-lift,6,16,brass);
        for(int i=0;i<beats;++i) {
            const float x=i<3?369+65*i:771+65*(i-3);
            DrawCircleV({x*sx_,385*sy_},10*sx_,i<count?(i<3?Gold:Teal):Border);
        }
        text(pump?rider:"BELOW THE CAMP",350,321,15,ink);
        if(pump)text("BELOW THE PUMP",751,321,15,ink);
        const auto taps=std::to_string(std::min(count,3));
        text(pump?"I tap  "+taps+" / 3       Faster reply  "+std::to_string(std::max(count-3,0))+" / 3":
                  "Knocks from below  "+taps+" / 3",240,477,18,Teal);
        if(pump && seconds>=3.45f)text("A man's voice    \"We're still here.\"",240,517,21,Paper);
        if(seconds>=(pump?3.45f:1.9f))wrap(storyObservation(site),240,560,790,17,Paper);
        else return;
    }
    wrap(storyQuestion(site),240,610,790,18,Gold);
}
void Renderer::signalSketch(float y,bool corrected,float move) const {
    constexpr Color ink{64,46,34,255},rust{144,50,29,255},faded{128,103,76,255};
    panel(240,y,800,154,{230,210,168,255});
    text("ROURKE'S SKETCH",265,y+12,14,ink);
    auto stroke=[&](float x,float v,float u,float w,float width,Color color) {
        DrawLineEx({x*sx_,(y+v)*sy_},{u*sx_,(y+w)*sy_},width*sx_,color);
    };
    auto mark=[&](float x,float v,Color color) {
        for(float sign:{-1.f,1.f})stroke(x-8,v-sign*8,x+8,v+sign*8,3,color);
    };
    // Two witness marks, never an illustration of the shooting.
    stroke(277,60,277,100,10,ink);stroke(277,60,277,100,6,WHITE);
    stroke(689,92,740,92,5,ink);stroke(705,91,705,42,8,ink);
    stroke(705,42,687,42,4,ink);stroke(687,42,674,62,4,ink);
    stroke(705,61,721,61,5,ink);stroke(721,61,721,70,4,ink);
    text("WHITE STAKE",302,y+87,14,ink);
    text("BELL   /   PUMP STEP",776,y+57,17,ink);
    mark(753,66,ink);
    mark(315,64,corrected?faded:rust);
    text(corrected?"At":"Rourke",338,y+54,18,corrected?faded:ink);
    if(corrected) {
        const float t=move*move*(3-2*move);
        stroke(334,65,363,61,2,rust);
        for(int i=0;i<9&&i<t*9;++i)stroke(383+i*13,63-i*2,390+i*13,62-i*2,2,faded);
        mark(315+203*t,64-20*t,rust);
        if(t>.85f)text("Near",544,y+35,18,rust);
    }
    stroke(265,112,1014,112,1,faded);
    text("Bell's effects   /   Long leather strap, cut at one end",265,y+123,14,ink);
}
Action Renderer::questUI(const Game &game) {
    if(game.sleeping()) {
        const auto alpha=static_cast<unsigned char>(255*game.sleepFade());
        panel(0,0,1280,800,{8,12,16,alpha});
        text("NEXT MORNING",475,348,34,{236,226,201,alpha});
        text("The storm has not finished with Fort Mercy.",415,404,17,{224,168,86,alpha});
        return Action::None;
    }
    if(const auto *line=game.questLine()) {
        const bool final=game.questLastLine();
        const auto stage=game.conversation();
        if(game.signalJourney()) {
            if(game.atDocument()) {
                const bool spent=game.campaign.data().world.flags.contains("wheel.oil_spent");
                panel(175,99,930,602,Panel);
                text("RAILWAY REPORT",211,127,30,Paper);
                text("UNSIGNED",916,134,17,Gold);
                text(spent?"The oil is gone. Who pays?":"The oil came home. Who gets credit?",211,188,21,Teal);
                for(bool amended:{false,true}) {
                    const auto choice=amended?Action::AmendReport:Action::DraftReport;
                    const float y=amended?398:238;
                    const bool chosen=game.reportChoice==choice;
                    panel(211,y,858,140,chosen?Color{56,64,59,255}:Ink);
                    if(button(choice,amended?"AMEND":"DRAFT",228,y+39,143,54,chosen))return choice;
                    wrap(CampaignStore::reportLine(spent,amended),397,y+22,645,20,Paper);
                    text(ArrivalQuest::reportEffect(spent,amended),397,y+98,16,Gold,642);
                }
                if(button(Action::QuestCancel,"LATER  [ESC]",211,594,217,58))return Action::QuestCancel;
                if(game.reportChoice==Action::None)
                    text("Choose a line for the graduate to sign.",475,613,18,Paper);
                else if(button(Action::SignReport,game.reportChoice==Action::AmendReport?
                        "SIGN THE AMENDMENT":"SIGN THE DRAFT",454,594,615,58,true))return Action::SignReport;
                return Action::None;
            }
            if(game.showingCompass()) {
                // A close view of the open lid, needle and severed leather.
                panel(423,291,434,212,Panel);
                constexpr Color silver{195,204,205,255},patina{92,112,113,255},leather{147,86,47,255};
                const float scale=std::min(sx_,sy_);
                auto point=[&](float x,float y){return Vector2{640*sx_+(x-640)*scale,394*sy_+y*scale};};
                auto circle=[&](float x,float r,Color color) {DrawCircleV(point(x,0),r*scale,color);};
                auto stroke=[&](float x,float y,float endX,float endY,float width,Color color) {
                    DrawLineEx(point(x,y),point(endX,endY),width*scale,color);
                };
                stroke(765,0,813,0,24,leather);
                for(float y:{-8.f,8.f})for(int x=781;x<811;x+=7)stroke(x,y,x+4,y,1,Paper);
                for(int i=0;i<5;++i)stroke(810,i*5-10,816+i%3*3,i*5-10,4,leather);
                stroke(617,0,635,0,34,patina);
                for(int i=-1;i<=1;++i)stroke(616,i*10,635,i*10,7,silver);
                for(float x:{547,704}) {
                    circle(x,78,patina);
                    circle(x,76,silver);
                    circle(x,72,patina);
                    circle(x,70,silver);
                    circle(x,68,Ink);
                    circle(x,66,x==547?Color{158,172,174,255}:Paper);
                }
                circle(547,60,patina);
                circle(547,58,silver);
                circle(547,56,{158,172,174,255});
                for(float y:{-23.f,23.f}) {
                    stroke(522,y,572,y,1,patina);
                    DrawPoly(point(547,y),4,4*scale,0,patina);
                }
                const auto initials=point(519,-12);
                text("S. B.",initials.x/sx_,initials.y/sy_,24,Ink);
                for(int i=0;i<60;++i) {
                    const float x=std::cos(i*Pi/30),y=std::sin(i*Pi/30);
                    const float length=i%5?59.f:54.f;
                    stroke(704+length*x,length*y,704+64*x,64*y,i%5?1.f:2.f,Ink);
                }
                for(int i=0;i<4;++i) {
                    const auto label=point(698+44*std::sin(i*Pi/2),-7-44*std::cos(i*Pi/2));
                    text(std::string(1,"NESW"[i]),label.x/sx_,label.y/sy_,14,i?Ink:MAROON);
                }
                DrawTriangle(point(677,39),point(712,5),point(696,-5),Ink);
                DrawTriangle(point(731,-39),point(696,-5),point(712,5),MAROON);
                circle(704,7,Ink);
                circle(704,5,Gold);
            }
            if(stage==ArrivalStage::Release && line->text==ArrivalQuest::Claim)signalSketch(344);
            if(stage==ArrivalStage::CorrectSketch)signalSketch(344,final,game.sketchMove);
            if(stage==ArrivalStage::RecognisePump)signalSketch(344,true);
            if(stage==ArrivalStage::Lamp && line->text==ArrivalQuest::Lesson) {
                panel(422,493,436,60,Panel);
                for(size_t i=0;i<3;++i) {
                    const auto age=game.lampSeconds-Game::lessonBeat(i);
                    const bool flash=age>=0&&age<Game::flashLength;
                    const float x=i==2?753:481+61.f*i;
                    if(flash)DrawCircleV({x*sx_,523*sy_},23*sx_,Fade(Gold,.32f));
                    DrawCircleV({x*sx_,523*sy_},10*sx_,flash?WHITE:age>=0?Gold:Border);
                }
                if(game.lampSeconds>=Game::lessonBeat(1)+Game::flashLength)
                    text("PAUSE",612,513,16,game.lampSeconds<Game::lessonBeat(2)?Paper:Muted);
                if(game.lampSeconds>=Game::lessonBeat(2))text("+1",784,513,17,Gold);
            }
            panel(200,575,880,180,Panel);
            text(line->speaker,226,592,17,Gold);
            wrap(line->text,226,621,828,19,Paper);
            const char *label=!final?"NEXT   [E]":stage==ArrivalStage::Release?"PLAY AS ROURKE   [E]":
                stage==ArrivalStage::ReportDesk?"READ THE REPORT   [E]":
                stage==ArrivalStage::Boarding?"SEND THE GRADUATE WEST   [E]":
                stage==ArrivalStage::MercerReady?"PLAY AS MERCER   [E]":
                stage==ArrivalStage::WheelGate?"TAKE THE WHEEL   [E]":
                stage==ArrivalStage::EleanorReady?"PLAY AS ELEANOR   [E]":
                stage==ArrivalStage::DrainGate?"LEAVE ON FOOT   [E]":
                stage==ArrivalStage::SignalGate?"LEAVE FOR SURVEY CAMP   [E]":
                stage==ArrivalStage::ReportSignal?"TELL MRS. PIKE   [E]":
                stage==ArrivalStage::CorrectSketch?"KEEP THE CORRECTION   [E]":"DONE   [E]";
            if(button(Action::QuestNext,label,568,696,486,40,true))return Action::QuestNext;
            if(button(Action::QuestCancel,"BACK   [ESC]",226,696,310,40))return Action::QuestCancel;
            return Action::None;
        }
        panel(0,0,1280,800,{8,12,16,110});
        panel(200,440,880,318,Panel);
        text(line->speaker,226,462,22,Gold);
        wrap(line->text,226,506,824,22,Paper);
        const std::string label=!final?"CONTINUE":stage==ArrivalStage::Tent?"SLEEP UNTIL MORNING":
            (stage==ArrivalStage::RourkeTrail||stage==ArrivalStage::RourkeSearching)?"FOLLOW HIS ACCOUNT":
            (stage==ArrivalStage::Trail||stage==ArrivalStage::Searching)?"RECOVER THE RECORDS":"CONTINUE";
        if(button(Action::QuestNext, label,566,686,488,46,true))return Action::QuestNext;
        if(button(Action::QuestCancel, "NOT YET",226,686,320,46))return Action::QuestCancel;
        return Action::None;
    }
    if(game.campaign.data().world.flags.contains("redstone.survey_recovered"))
        if(button(Action::ReadLetter, "READ ELEANOR'S LETTER",898,225,340,32))return Action::ReadLetter;
    if(const auto marker=game.questMarker()) {
        if(game.signalJourney()) {
            panel(24,24,490,82,Panel);
            text(marker->title,42,37,14,Gold);
            text(marker->instruction,42,68,17,Paper,454);
        } else {
            panel(880,30,376,188,Panel);
            text(marker->title,898,46,17,Gold);
            wrap(marker->instruction,898,79,340,18,Paper);
            if(button(Action::QuestAction, game.walkingToQuest()?"WALKING...":marker->action,898,166,340,36,true))return Action::QuestAction;
        }
        const auto p=game.questMarkerScreen();
        const Vector2 top{p.x*sx_,(p.y-25)*sy_}, left{(p.x-18)*sx_,p.y*sy_},
                      right{(p.x+18)*sx_,p.y*sy_}, bottom{p.x*sx_,(p.y+25)*sy_};
        DrawTriangle(top,left,bottom,Gold);DrawTriangle(top,bottom,right,Gold);
        const auto projected=GetWorldToScreen(add(marker->position,{0,3.4f,0}),game.camera);
        if(std::abs(projected.x/sx_-p.x)>.5f||std::abs(projected.y/sy_-p.y)>.5f) {
            const float dx=projected.x/sx_-p.x,dy=projected.y/sy_-p.y,length=std::max(.001f,std::hypot(dx,dy));
            const Vector2 direction{dx/length,dy/length};
            const Vector2 side{-direction.y,direction.x};
            const auto vertex=[&](float along,float across){return Vector2{(p.x+direction.x*along+side.x*across)*sx_,(p.y+direction.y*along+side.y*across)*sy_};};
            DrawTriangle(vertex(13,0),vertex(-8,-8),vertex(-8,8),Ink);
        } else text(marker->symbol,p.x-6,p.y-12,24,Ink);
        const int meters=int(std::round(distance(game.town.player.position,marker->approach)));
        const float labelY=game.signalJourney()?p.y-56:p.y+27;
        panel(p.x-110,labelY,220,29,Panel);
        const bool close=game.signalJourney()&&game.nearQuest(*marker);
        text(close?"[E]  "+marker->action:marker->action+" / "+std::to_string(meters)+"m",p.x-101,labelY+9,12,Paper,202);
    } else if(game.arrivalStage()==ArrivalStage::Departed) {
        const auto &record=game.campaign.data();
        panel(24,24,640,120,Panel);
        text("ACT I COMPLETE   /   WESTBOUND",42,39,20,Gold);
        wrap(record.history.back().consequences.back(),42,79,602,18,Paper);
    } else if(game.arrivalStage()==ArrivalStage::AccountComplete) {
        panel(880,30,376,160,Panel);
        text("ACCOUNTS DISAGREE",898,47,19,Teal);
        wrap("Eleanor disputes Rourke's story. Review your field journal. Her expedition is still to come.",898,84,338,17,Paper);
    } else {
        panel(880,30,376,138,Panel);
        wrap("The current quest landmark is missing from this map. Restore the passenger tent or commander in the town editor.",898,48,338,16,Gold);
    }
    return Action::None;
}
void Renderer::dungeonMap(const Game &game) {
    const auto &run = *game.run;
    panel(1040, 170, 216, 192, Panel);
    text(run.arena.theme == MissionTheme::Canyon ? "CANYON TRAILS" : "MINE PASSAGES", 1053, 183, 12, Gold);
    const auto totalPowers =
        std::count_if(run.arena.rooms.begin(), run.arena.rooms.end(),
                      [](const RoomLayout &room) { return room.kind == RoomKind::Power; });
    text(run.surveyTutorial?"SURVEY TRAIL":
             "KEYS " + std::to_string(run.keys) + (run.goldenKey?" + GOLD":"") + "   POWERS " + std::to_string(run.powerUpsTaken) + " / " + std::to_string(totalPowers),
         1053, 201, 11, Paper);
    text("MONEY " + number(run.money()), 1053, 216, 11, Gold);
    const auto bounds = run.arena.surfaceMapBounds();
    const float scale = std::min(188 / (bounds.max.x - bounds.min.x), 120 / (bounds.max.z - bounds.min.z));
    auto point = [&](Vector3 p) -> Vector2 {
        return {1148 + (p.x - (bounds.min.x + bounds.max.x) / 2) * scale,
                287 + (p.z - (bounds.min.z + bounds.max.z) / 2) * scale};
    };
    auto rectangle = [&](Box box, Color color) {
        auto a = point(box.min), b = point(box.max);
        DrawRectangleRec(
            {a.x * sx_, a.y * sy_, std::max(1.0f, (b.x - a.x) * sx_), std::max(1.0f, (b.y - a.y) * sy_)},
            color);
    };
    for (const auto &passage : run.arena.passages)
        if(!passage.secret)rectangle(passage.floor, passage.locked ? Gold : passage.open() ? Teal : Rust);
    for (int i = 0; i < run.arena.roomCount(); ++i) {
        if(!run.arena.roomShownOnMap(i))continue;
        for (const auto &box : run.arena.rooms[size_t(i)].floors)
            rectangle(box, i == run.room ? Gold : run.rooms[size_t(i)].cleared ? Teal : Border);
        auto at = point(run.arena.rooms[size_t(i)].center);
        const auto kind = run.arena.rooms[size_t(i)].kind;
        std::string label = run.arena.rooms[size_t(i)].sacrifice?"^":kind == RoomKind::Shop    ? "S"
                            : kind == RoomKind::Power ? "P"
                            : kind == RoomKind::Boss  ? "B"
                            : (kind == RoomKind::Empty || kind == RoomKind::Service) ? "E"
                                                      : std::to_string(i + 1);
        if(run.arena.rooms[size_t(i)].story!=StoryRoom::None||run.arena.rooms[size_t(i)].secret)label="?";
        for (const auto &key : run.arena.keys)
            if (key.room == i && !key.collected && run.rooms[size_t(i)].visited)
                label = "K";
        if(i==run.finalRoom()&&run.rooms[size_t(i)].cleared&&run.storySeen()&&
           (!run.surveyTutorial||run.surveyRecovered)) {
            label=">";
            DrawCircleLines(int(at.x*sx_),int(at.y*sy_),8*std::min(sx_,sy_),Paper);
        }
        text(label, at.x - 4, at.y - 4, 9, run.rooms[size_t(i)].visited ? Ink : Paper);
    }
    auto mapPlayer=run.player.position;
    if(run.arena.rooms[size_t(run.room)].secret) {
        const int link=run.arena.rooms[size_t(run.room)].passages.front();
        const auto &portal=run.arena.passages[size_t(link)];
        mapPlayer=run.arena.doorPosition(link,portal.rooms[0]==run.room?1:0);
    }
    auto at = point(mapPlayer);
    DrawCircleV({at.x * sx_, at.y * sy_}, 3.5f * std::min(sx_, sy_), Paper);
}
void Renderer::floorExitMarker(const Game &game) {
    const auto marker=game.floorExitMarker();
    if(!marker)return;
    const auto &run=*game.run;
    const bool ready=run.canUseFloorExit();
    const auto color=ready?Teal:Gold;
    const float x=marker->x,y=marker->y;
    const std::string label=!ready?"EXIT LOCKED":game.hubCanyon()&&run.lastFloor()?
        (run.surveyTutorial||run.testimony()?"RETURN TO FORT":"RETURN TO HUB"):
        game.canyonExpedition()?(run.lastFloor()?"FINISH RUN":"NEXT FLOOR"):
        game.exhibition?"FINISH DEMO":!run.lastFloor()?"NEXT FLOOR":
        run.surveyTutorial||run.testimony()?"RETURN TO FORT":"RETURN TO HUB";
    const auto rect=expeditionHud::exit(*marker);
    panel(rect.x,rect.y,rect.width,rect.height,Panel);
    DrawRectangleLinesEx({rect.x*sx_,rect.y*sy_,rect.width*sx_,rect.height*sy_},2*std::min(sx_,sy_),color);
    text(label,x-103,y-18,18,color);
    if(ready) {
        const int meters=int(std::round(distance(run.player.position,run.arena.exit)));
        text(distance(run.player.position,run.arena.exit)<2.8f?"E or Enter to continue":std::to_string(meters)+" m / click to approach",x-103,y+9,12,Paper);
    } else {
        if(game.signalJourney()) {
            const auto story=run.expedition.storyAt(run.floor,Journey::Signal);
            const auto hint=run.lastFloor()?(run.storySeen()?std::string("Check the guardian and journal"):run.expedition.account==WitnessAccount::Mercer?"Wave Tom through":run.expedition.account==WitnessAccount::Eleanor?"Talk to Tom":"Use the mast"):
                            std::string("Inspect ")+storyRoomName(story);
            text(hint,x-103,y+10,12,Paper,206);
        } else text(run.surveyTutorial&&!run.surveyRecovered?"Recover the survey records":"Examine the story site first",x-103,y+10,12,Paper);
    }
    if(!game.visualSettings.visualHelpers)return; // Keep the visible exit button usable.
    // A screen-space arrow remains readable through rock and at the view edge.
    const auto target=GetWorldToScreen(add(run.arena.exit,{0,.2f,0}),game.camera);
    const Vector2 delta{target.x/sx_-x,target.y/sy_-y};
    const float magnitude=std::max(.001f,std::hypot(delta.x,delta.y));
    const Vector2 direction{delta.x/magnitude,delta.y/magnitude},side{-direction.y,direction.x};
    const auto vertex=[&](float along,float across) {
        return Vector2{(x+direction.x*along+side.x*across)*sx_,(y-52+direction.y*along+side.y*across)*sy_};
    };
    DrawTriangle(vertex(14,0),vertex(-9,-10),vertex(-9,10),color);
}
void Renderer::itemIcon(ItemId item,Rectangle rect) const {
    const float scale=std::min(rect.width,rect.height)/28;
    const auto p=[&](float x,float y){return Vector2{(rect.x+rect.width*.5f+x*scale)*sx_,(rect.y+rect.height*.5f+y*scale)*sy_};};
    const Color color=item==ItemId::Judas||item==ItemId::Cap||item==ItemId::Braid?Gold:Teal;
    const auto line=[&](float x,float y,float a,float b){DrawLineEx(p(x,y),p(a,b),1.8f*scale*std::min(sx_,sy_),color);};
    const auto circle=[&](float x,float y,float radius){auto at=p(x,y);DrawCircleLines(int(at.x),int(at.y),radius*scale*std::min(sx_,sy_),color);};
    switch(item) {
    case ItemId::Ricochet: circle(0,0,10);line(-6,5,0,-5);line(0,-5,6,5);break;
    case ItemId::Split: line(0,10,0,0);line(0,0,-9,-9);line(0,0,9,-9);break;
    case ItemId::Judas: circle(0,0,10);text("6",rect.x+rect.width*.32f,rect.y+rect.height*.22f,int(rect.height*.5f),color);break;
    case ItemId::Powder:
        for(float x:{-8.f,8.f})line(x,-9,x,9);
        for(float y:{-9.f,-4.f,4.f,9.f})line(-8,y,8,y);
        break;
    case ItemId::Ghost: circle(0,-3,7);line(-7,-3,-7,9);line(7,-3,7,9);line(-7,9,0,5);line(0,5,7,9);break;
    case ItemId::Scatter: for(float x:{-9.f,0.f,9.f})line(0,9,x,-9);break;
    case ItemId::Rail: line(-6,9,6,-9);line(-3,10,9,-8);line(0,-10,11,-3);break;
    case ItemId::Lodestone: line(-8,-10,-8,7);line(-8,7,0,10);line(0,10,8,7);line(8,7,8,-10);line(-8,-4,-3,-4);line(3,-4,8,-4);break;
    case ItemId::Return: line(-9,7,8,7);line(8,7,8,-7);line(8,-7,-9,-7);line(-9,-7,-3,-12);line(-9,-7,-3,-2);break;
    case ItemId::Cap: circle(0,0,5);for(int i=0;i<8;++i){float a=float(i)*Pi/4;line(std::cos(a)*7,std::sin(a)*7,std::cos(a)*11,std::sin(a)*11);}break;
    case ItemId::Braid: for(float x:{-7.f,0.f,7.f})line(x,9,x,-5);line(-7,-5,0,-10);line(0,-10,7,-5);break;
    case ItemId::Count: circle(0,0,8);line(0,-5,0,2);circle(0,6,1);break;
    }
}
Action Renderer::buildStrip(const Game &game) {
    const int count=game.ownedItemTypes();
    if(!count)return Action::None;
    const bool canyon=game.run->arena.isCanyonJunction();
    const auto strip=expeditionHud::items(count,canyon);
    const float stride=strip.width/count;
    const float size=stride*expeditionHud::ItemSize/expeditionHud::ItemStride;
    const Vector2 mouse{GetMouseX()/sx_,GetMouseY()/sy_};
    const ItemDefinition *hovered=nullptr;
    int index=0;
    for(const auto &item:game.run->content->items()) {
        const auto stacks=game.run->itemStacks(item.id);if(!stacks)continue;
        const Rectangle rect{strip.x+float(index++)*stride,strip.y,size,size};
        const bool hover=CheckCollisionPointRec(mouse,rect);
        panel(rect.x,rect.y,rect.width,rect.height,hover?Border:Panel);
        itemIcon(item.id.legacy().value_or(ItemId::Count),rect);
        if(stacks>1)text(std::to_string(stacks),rect.x+size-12,rect.y+size-11,10,Paper);
        if(hover)hovered=&item;
    }
    if(hovered) {
        const float x=std::clamp(mouse.x-120,24.f,canyon?456.f:1012.f);
        const float y=canyon?670.f:680.f;
        panel(x,y,244,42,Panel);text(hovered->name,x+12,y+9,14,Gold);
        text("Click or Tab to inspect build",x+12,y+29,10,Muted);
        if(IsMouseButtonReleased(MOUSE_BUTTON_LEFT))return Action::InspectBuild;
    }
    return Action::None;
}
Action Renderer::buildDetails(const Game &game) {
    panel(0,0,1280,800,{8,12,16,235});panel(128,35,1024,730,Panel);
    text("YOUR BUILD",160,60,28,Gold);
    text("Powers last for this expedition. Copies are shown beside each name.",160,100,14,Muted);
    int index=0;
    if(game.run)for(const auto &item:game.run->content->items()) {
        const auto stacks=game.run->itemStacks(item.id);if(!stacks)continue;
        const float x=152+float(index%2)*496,y=133+float(index/2)*92;++index;
        panel(x,y,480,86,Ink);itemIcon(item.id.legacy().value_or(ItemId::Count),{x+8,y+10,38,38});
        text(std::string(item.name)+(stacks>1?" x"+std::to_string(stacks):""),x+58,y+10,16,Gold);
        wrap(item.description,x+58,y+35,408,12,Paper);
    }
    if(game.run&&game.run->heldTrinket) {
        const float x=152+float(index%2)*496,y=133+float(index/2)*92;++index;
        const bool whip=*game.run->heldTrinket==WhipWormKey;
        panel(x,y,480,86,Ink);text(std::string(trinketName(*game.run->heldTrinket))+" / HELD TRINKET",x+16,y+10,16,Gold);
        std::ostringstream bonus;bonus<<std::fixed<<std::setprecision(2)<<(whip?.5f*game.run->trinkets.whipStrength:game.run->trinkets.cancerStrength);
        wrap("+"+bonus.str()+(whip?" Shot Speed":" tears/s")+" while held. "+game.run->trinkets.keyName()+" drops it; other upgrades remain.",x+16,y+35,448,12,Paper);
    }
    if(!index)wrap("No powers collected yet. Look for caches, shops and boss rewards.",160,168,800,20,Paper);
    return button(Action::CloseBuild,"BACK",830,710,290,36,true)?Action::CloseBuild:Action::None;
}
Action Renderer::expedition(const Game &game) {
    const auto &run = *game.run;
    drawWorld(run, game.camera, game.collisionDebug, game.hoveredEnemy, game.deathTime,
              sandstormStrength_, game.visualSettings.visualHelpers,
              game.canyonDust.visible.value_or(0.),game.canyonSceneTime,
              game.mastFlashing(0)||game.mastFlashing(1));
    if(game.collisionDebug&&highRoutes::get(run.arena)){
        static highRoutes::CollisionView survey;
        survey.draw(run,game.camera);
    }
    if(!game.balanceOpen&&!game.buildOpen&&!game.paused) {
        if(game.reviewSceneModels)for(const auto &b:run.suppliedBombs)if(b.room==run.room&&b.state==SuppliedBombState::Pickup){
            const auto at=GetWorldToScreen(b.charge.position,game.camera);const float x=at.x/sx_-85,y=at.y/sy_+12;
            panel(x,y,170,23,Panel);text("TEST CARRY/THROW BOMB",x+5,y+5,11,Paper);
        }
        if(game.reviewMedicineModels&&run.room==0)for(const auto &p:run.pillPickups) {
            if(p.room!=0||!p.timing.collectible()||p.seed<MedicineModelReviewSeed||p.seed>=MedicineModelReviewSeed+4)continue;
            const auto at=GetWorldToScreen({p.position.x,0,p.position.z},game.camera);const float x=at.x/sx_-95,y=at.y/sy_+12;
            const std::string name=p.color==TemperanceCard?"XIV / TEMPERANCE":run.pills.known(p.color)?pillEffectName(run.resolvedPillEffect(p.color)):"UNKNOWN PILL / "+std::to_string(p.color);
            panel(x,y,190,23,Panel);text(name,x+5,y+5,12,Paper);
        }
        if(game.reviewPickupModels&&run.room==0) {
            const auto label=[&](Vector3 p,const std::string &name){const auto at=GetWorldToScreen({p.x,0,p.z},game.camera);const float x=at.x/sx_-61,y=at.y/sy_+12;panel(x,y,122,23,Panel);text(name,x+5,y+5,12,Paper);};
            for(const auto &p:run.heartPickups)if(p.room==0&&p.timing.collectible())label(p.position,p.amount==1?"HALF HEART +1":"FULL HEART +2");
            for(const auto &p:run.moneyPickups)if(p.room==0&&p.timing.collectible())label(p.position,"COIN +"+std::to_string(p.value));
            for(const auto &p:run.bombPickups)if(p.room==0&&p.timing.collectible())label(p.position,p.sourceSubtype==2?"DYNAMITE +2":"DYNAMITE +1");
        }
        if(game.reviewBreakableModels)for(const auto &prop:run.arena.breakables) {
            if(prop.room!=run.room||prop.id<BreakableModelReviewId||prop.id>=BreakableModelReviewId+3)continue;
            const auto at=GetWorldToScreen({prop.rewardPosition.x,0,prop.rewardPosition.z},game.camera);
            const float x=at.x/sx_-80,y=at.y/sy_+12;
            const auto index=size_t(prop.id-BreakableModelReviewId);
            const char *names[]{"TEST CLAY POT","TEST TNT BOX","TEST POWDER BARREL"};
            const char *hints[]{"DEMOLISH WITH DYNAMITE","SHOOT AND RETREAT","SHOOT AND RETREAT"};
            panel(x,y,160,40,Panel);text(names[index],x+6,y+5,13,Paper);
            text(prop.destroyed?"DESTROYED / WALK THROUGH":hints[index],x+6,y+24,10,Gold);
        }
        for(const auto &chest:run.chests)if(chest.room==run.room&&chest.golden&&!chest.opened) {
            auto at=chest.position;at.y=.1f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-90,y=screen.y/sy_+15;
            panel(x,y,180,44,Panel);text(game.reviewChestPool?"TEST CHEST "+std::to_string(size_t(&chest-run.chests.data())+1):"GOLDEN CHEST",x+8,y+5,14,Paper);
            const auto cost=run.goldenChests.keyCost;
            text(!run.goldenChests.enabled?"OPENING DISABLED":run.goldenKey?"GOLD KEY / FREE":cost==0?"FREE":std::to_string(cost)+(cost==1?" KEY":" KEYS"),x+8,y+24,13,Gold);
        }
        if(game.reviewChestPool||game.reviewSqueezy||game.reviewLatchKey||game.reviewProvisionModels||game.reviewFinalModels)for(const auto &drop:run.machineCollectibles)if(drop.room==run.room){
            const auto *item=run.content->item({"isaac",ItemKind::Collectible,uint32_t(drop.item)});
            if(!item)continue;
            auto at=drop.position;at.y=1.2f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-100,y=screen.y/sy_-18;panel(x,y,200,24,Panel);text(item->name,x+7,y+5,12,Paper);
        }
        if(game.reviewFinalModels)for(const auto &drop:run.trinketPickups)if(drop.room==run.room&&drop.item==CancerKey&&drop.timing.phase!=TrinketTiming::Phase::Gone&&drop.timing.phase!=TrinketTiming::Phase::Collect){
            auto at=drop.position;at.y=1.2f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-100,y=screen.y/sy_-18;panel(x,y,200,24,Panel);text("CANCER / TRINKET",x+7,y+5,12,Paper);
        }
        if(game.reviewChestPool){
            panel(28,126,530,96,Panel);
            text("TWO-ITEM POOL TEST / 4 CHESTS / 4 KEYS",42,138,14,Gold);
            const auto &pool=run.chestCollectiblePool;
            text("HANGER WEIGHT: "+std::to_string(int(std::round(pool.remaining[0]*100)))+"% / SCREW: "+std::to_string(int(std::round(pool.remaining[1]*100)))+"%",42,162,15,Paper);
            text(run.sourceChestPoolHistory?"OPEN IN ORDER / THEN COLLECT THE UPGRADES":"PREVIOUS DRAW MODE / HISTORY BYPASSED",42,190,13,Teal);
        }
        if(game.reviewLatchKey){
            DrawRectangle(28,112,640,78,Fade(Ink,.92f));
            text("LATCH KEY TEST / ONE CHEST AND ONE TEST KEY",42,122,16,Gold);
            text("Take the upgrade, then collect the two keys it drops.",42,142,15,Paper);
            text("LUCK: "+std::to_string(run.effectivePlayerStats().luck).substr(0,4)+" / SOUL HALF-HEARTS: "+std::to_string(run.player.sourceHealth().soul)+" / KEYS: "+std::to_string(run.keys),42,162,16,Paper);
        }
        if(game.reviewSqueezy){
            panel(28,126,550,96,Panel);
            text("SQUEEZY TEST / 1 GOLD CHEST / 1 TEST KEY",42,138,14,Gold);
            text("COPIES: "+std::to_string(run.itemStacks({"isaac",ItemKind::Collectible,196}))+" / TEARS: "+std::to_string(run.effectivePlayerStats().tearsPerSecond).substr(0,4)+" / SECOND",42,162,16,Paper);
            text("SHOOT / COLLECT SQUEEZY / COLLECT THE TWO BLUE HEARTS",42,190,12,Teal);
        }
        if(game.reviewWireCoatHanger){
            panel(28,126,500,72,Panel);
            text("HANGER STACKING TEST / POOL HISTORY BYPASSED",42,138,13,Gold);
            const auto copies=run.itemStacks({"isaac",ItemKind::Collectible,32});
            text("COPIES: "+std::to_string(copies)+" / TEARS: "+std::to_string(run.effectivePlayerStats().tearsPerSecond).substr(0,4)+" / SECOND",42,162,16,Paper);
        }
        if(game.reviewWoodenChests)for(const auto &chest:run.chests)if(chest.room==run.room&&!chest.golden&&!chest.opened) {
            int category;woodenChestContents(chest.seed,nullptr,&category);
            const char *label=!chest.nativeLoot?"PREVIOUS LOOT":category==0?"TRINKET":category==1?"WOOD INSIDE":category==2?"GOLD INSIDE":category==4?"PILL":"PICKUPS";
            auto at=chest.position;at.y=.1f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-65,y=screen.y/sy_+14;
            panel(x,y,130,26,Panel);text(label,x+6,y+6,12,Gold);
        }
        if(game.reviewGoldenChest)for(const auto &key:run.keyPickups)if(key.room==run.room&&key.timing.collectible()) {
            auto at=key.position;at.y=.1f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-85,y=screen.y/sy_+14;
            panel(x,y,170,26,Panel);text(key.sourceSubtype==2?"GOLD TEST KEY":"ORDINARY TEST KEY",x+6,y+6,12,Gold);
        }
        const auto priceTag=[&](Vector3 at,int price,const char *name=nullptr) {
            at.y=.1f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-(name?70:44),y=screen.y/sy_+12;
            panel(x,y,name?140:88,name?43:25,Panel);
            if(name)text(name,x+8,y+5,13,Paper);
            text(price==0?"FREE":std::to_string(price)+" COINS",x+8,y+(name?23:5),14,Gold);
        };
        if(run.hasSourceShop(run.room)&&run.shopVariationActive()&&!run.shopUpgradeSold)priceTag(run.shopUpgradePosition(),run.shopPrice(run.shopUpgradePrice,run.shopUpgradeSlot),run.shopUpgradeItem==195?"MOM'S COIN PURSE":run.shopUpgradeItem==250?"BOGO BOMBS":"STEAM SALE");
        if(run.hasSourceShop(run.room))for(const auto &offer:run.upgradedShop)if(offer.supported()&&!offer.sold&&offer.delivered) {
            const char *name=offer.category==8?(offer.item==195?"MOM'S COIN PURSE":offer.item==250?"BOGO BOMBS":"STEAM SALE"):offer.category==6?"XIV / TEMPERANCE":offer.category==2?"PILL":offer.category==5?"BATTERY":offer.category==7?"GRAB BAG":nullptr;
            priceTag(offer.position,run.upgradedShopPrice(offer.slot),name);
        }
        for(const auto &card:run.pillPickups)if(card.shopStock&&card.room==run.room&&card.timing.collectible())priceTag(card.position,run.shopPrice(run.bloodMachineTuning.cardPrice,run.shopCardSlot),"XIV / TEMPERANCE");
        for(const auto &m:run.coinDonationMachines)if(m.room==run.room&&m.phase!=CoinDonationMachine::Phase::Destroyed) {
            auto at=m.position;at.y=2.2f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-90,y=screen.y/sy_-45;panel(x,y,180,43,Panel);
            text("COIN BANK "+std::to_string(run.donation.bank%1000),x+8,y+5,13,Gold);
            text(m.phase==CoinDonationMachine::Phase::Jammed?"JAMMED":!run.coinDonationTuning.enabled?"DISABLED":"TOUCH: 1 COIN",x+8,y+23,13,Paper);
        }
        if(run.arena.sacrificeRoom==run.room) {
            const bool done=run.sacrificeState.offerings>=EnabledSacrificeOfferings;
            panel(450,115,480,52,Ink);
            text("SACRIFICE / "+std::to_string(run.sacrificeState.offerings)+" OF 2 OFFERINGS",465,124,15,Gold);
            text(done?"Later offerings are not available yet.":!run.sacrificeTuning.enabled?"Offerings are disabled in tuning.":"Walk onto spikes. Cost: "+std::to_string(run.sacrificeTuning.healthCost)+" half hearts.",465,147,12,Paper);
        }
        for(const auto &m:run.coinBeggars)if(m.room==run.room&&m.phase!=CoinBeggar::Phase::Gone&&planarDistance(m.position,run.player.position)<5) {
            auto at=m.position;at.y=2.1f;const auto screen=GetWorldToScreen(at,game.camera);
            const float x=screen.x/sx_-105,y=screen.y/sy_-45;panel(x,y,210,43,Panel);
            text("COIN BEGGAR",x+8,y+5,13,Gold);
            const auto cost=std::to_string(run.coinBeggarTuning.cost);
            text(!run.coinBeggarTuning.enabled?"DONATIONS DISABLED":run.money()<uint64_t(run.coinBeggarTuning.cost)?"NEED "+cost+" COIN(S)":"TOUCH: "+cost+" COIN(S)",x+8,y+23,13,Paper);
        }
        for(const auto &m:run.bloodMachines)if(m.room==run.room&&m.phase==BloodMachine::Phase::Idle&&planarDistance(m.position,run.player.position)<3){
            panel(420,558,440,48,Panel);
            text("DONATE "+std::to_string(run.bloodMachineTuning.healthCost)+" HALF-HEART",438,565,16,Gold);
            text("STEP AWAY TO STOP",438,586,13,Paper);break;
        }
        for(const auto &heart:run.heartPickups)if(heart.shopStock&&heart.room==run.room&&heart.timing.collectible())priceTag(heart.position,run.shopPrice(run.shopHeartBasePrice(),run.shopHeartSlot));
        for(const auto &key:run.keyPickups)if(key.shopStock&&key.room==run.room&&key.timing.collectible())priceTag(key.position,run.shopPrice(run.shopKeyPrice,run.shopKeySlot));
        for(const auto &bomb:run.bombPickups)if(bomb.shopStock&&bomb.room==run.room&&bomb.timing.collectible())priceTag(bomb.position,run.shopPrice(run.shopBombPrice,run.shopBombSlot));
    }
    const bool basin=run.arena.isCanyonJunction();
    if(!basin && run.stats.duration-run.roomEnteredAt<3.0) {
        panel(24,22,292,34,Panel);
        text(run.roomName(),40,31,18,Paper,260);
    }
    if(!game.exhibition) {
        panel(964, 22, 292, 131, Panel);
        if(run.surveyTutorial) {
            text("THE LOST SURVEY",982,37,13,Gold);
            wrap(run.surveyRecovered?"Records and letter recovered. Return to Fort Mercy.":"Recover Bell's records from the survey camp.",982,65,256,16,Paper);
            if(run.surveyRecovered&&button(Action::ReadLetter,"READ LETTER",982,120,256,26))return Action::ReadLetter;
            panel(330,568,620,88,Panel);
            wrap(run.tutorialHint(),348,584,584,17,Paper);
        } else if(run.testimony()) {
            text(game.tales.active?game.tales.name():accountName(run.expedition.account),982,37,12,Gold);
            const auto site=run.expedition.storyAt(run.floor,game.signalJourney()?Journey::Signal:Journey::Legacy);
            wrap(site==StoryRoom::None?"Follow the trails to the next floor.":
                std::string(run.storySeen()?"[+] Examined: ":"[?] Examine: ")+storyRoomName(site),982,65,256,16,Paper);
            if(button(Action::ReadJournal, "FIELD JOURNAL",982,120,256,26))return Action::ReadJournal;
        } else {
            text("EXPEDITION INTO THE BADLANDS", 982, 37, 12, Gold);
            text("Floor "+std::to_string(run.floor+1)+" / "+std::to_string(run.expedition.floorCount),982,65,15,Paper);
            wrap(run.bossKilled?(run.lastFloor()?"Guardian defeated. Return home.":"Guardian defeated. Find the descent."):
                "Find and defeat this floor's guardian.",982,91,256,15,run.bossKilled?Teal:Paper);
        }
        dungeonMap(game);
    }
    floorExitMarker(game);
    if (basin) {
        quickCanyonMap(run,game.mineMapActive());
        const auto r=CanyonMap::shortcut(GetScreenWidth(),GetScreenHeight(),run);
        const bool hover=CheckCollisionPointRec(GetMousePosition(),r);
        atlasStyle_.box(r,hover);
        const char *label="CANYON TRAILS [M]";
        const float cap=std::min(14.f,14*(r.width-20)/mainFont_.width(label,14));
        const float x=r.x+(r.width-mainFont_.width(label,cap))*.5f;
        mainFont_.draw(label,{std::round(x),std::round(r.y+(r.height-cap)*.5f)},cap,
                       hover?Color{24,30,28,255}:Color{255,244,216,255});
        if (const auto *boss=run.boss()) {
            const auto bar=CanyonMap::boss(GetScreenWidth(),GetScreenHeight());
            DrawRectangleRec(bar,{53,24,25,255});
            DrawRectangleRec({bar.x+2,bar.y+2,(bar.width-4)*run.bossHealthFraction(*boss),bar.height-4},{209,50,32,255});
        }
    } else if (const auto *boss = run.boss()) {
        panel(412, 24, 476, game.exhibition?34:70, Panel);
        const float barY=game.exhibition?37.f:66.f;
        const auto bossLabel=game.exhibition?std::string("CANYON GUARDIAN"):boss->bossKind==BossKind::Isaac?run.content->monster(boss->monster)->name:std::string(bossName(boss->bossKind));
        if(!game.exhibition)text(bossLabel+((boss->segmentedEncounter||boss->monstro||boss->duke)?"":" / PHASE " + std::to_string(boss->phase + 1)), 429, 37, 14, Paper,442);
        if(!game.exhibition&&canyonBoss(boss->bossKind))text(bossHint(*boss),429,53,10,Gold);
        panel(429, barY, 442, 9, Ink);
        DrawRectangle(int(429 * sx_), int(barY * sy_), int(442 * sx_ * run.bossHealthFraction(*boss)),
                      int(9 * sy_), Rust);
    } else if(!run.roomClear) {
        text(number(run.roomThreats())+" HOSTILES",440,38,14,Paper);
    } else if(run.arena.rooms[size_t(run.room)].kind==RoomKind::Combat&&run.stats.duration-run.roomClearedAt<1.4) {
        text("ROOM CLEAR",440,38,14,Teal);
    }
    if (!basin) {
        panel(24, 674, 344, 116, Panel);
        text("HEARTS",41,686,12,Muted);
    }
    if(!basin && game.exhibition)
        text("COINS "+number(run.money())+"   KEYS "+std::to_string(run.keys)+(run.goldenKey?" + GOLD":""),130,686,11,Gold,221);
    const auto &hp=run.player;
    const float inventoryScale=CanyonMap::inventoryScale(GetScreenWidth(),GetScreenHeight());
    const float heartXScale=basin?std::min(inventoryScale,1.15f):sx_;
    const float heartYScale=basin?heartXScale:sy_;
    if(playerModel_.guide && !run.dead && hp.shootPose>0) {
        // Six chamber positions, independent of projectile count and build.
        const auto center=GetWorldToScreen(add(hp.position,{0,1.65f,0}),game.camera);
        const int fired=(hp.nextRound+4)%6;
        for(int i=0;i<6;++i) {
            const Vector2 p{center.x+(i-2.5f)*9*sx_,center.y-7*sy_};
            DrawCircleV(p,4.2f*sx_,Ink);
            DrawCircleV(p,(i==fired?3.f:2.f)*sx_,i==fired?(i==5?WHITE:Gold):i==5?Gold:Muted);
        }
    }
    const float heartY=basin?(GetScreenHeight()*.035f+3)/heartYScale:705.f;
    const int redSlots=int(std::ceil(hp.maxHp/2));
    const int protectiveSlots=(hp.soulHearts+1)/2+hp.boneHearts;
    int soul=hp.soulHearts,bone=0;
    for(int slot=0;slot<redSlots+protectiveSlots+hp.brokenHearts&&slot<12;++slot) {
        const float x=(basin?.03f*GetScreenWidth()/heartXScale:41)+slot*26;
        Color color{222,65,62,255},empty{79,37,40,255};
        float filled=0;
        if(slot<redSlots) {
            filled=hp.hp-slot*2;
            if(slot>=int(std::ceil(hp.hp/2))-hp.rottenHearts)color={116,153,66,255};
        } else if(slot<redSlots+protectiveSlots) {
            const int protective=slot-redSlots;
            if(hp.boneHeartMask&(1u<<protective)) {
                color={222,65,62,255};empty={221,211,185,255};
                filled=hp.hp-hp.maxHp-2*bone++;
            } else {
                const int soulSlot=protective-bone;
                color=hp.blackHeartMask&(1u<<soulSlot)?Color{83,67,91,255}:Color{112,164,220,255};
                empty={34,43,59,255};filled=std::min(2,soul);soul-=std::min(2,soul);
            }
        } else {color={121,68,74,255};empty=color;filled=2;}
        if (basin) redHeart(x+1,heartY+2,2,heartXScale,heartYScale,hudIcons::Shadow,empty);
        redHeart(x,heartY,filled,heartXScale,heartYScale,color,empty);
        if(slot>=redSlots+protectiveSlots)DrawLine(int((x+12)*heartXScale),int((heartY+1)*heartYScale),int((x+8)*heartXScale),int((heartY+17)*heartYScale),Ink);
        const int occupiedRed=int(std::ceil(std::min(hp.hp,hp.maxHp)/2));
        const bool gold=slot<redSlots?slot<occupiedRed&&slot>=occupiedRed+protectiveSlots-hp.goldenHearts:
            slot<redSlots+protectiveSlots&&slot-redSlots>=occupiedRed+protectiveSlots-hp.goldenHearts-occupiedRed;
        if(gold)DrawRectangleLinesEx({(x-1)*heartXScale,(heartY-2)*heartYScale,25*heartXScale,21*heartYScale},heartXScale,Gold);
        if(hp.eternalHearts>0&&slot==std::max(0,redSlots-1))
            redHeart(x+12,heartY,1,heartXScale,heartYScale,Paper,Color{0,0,0,0});
    }
    if (basin) {
        const auto bar=CanyonMap::dodge(GetScreenWidth(),GetScreenHeight());
        const float fraction=1-std::clamp(hp.dodgeCooldown/1.1f,0.f,1.f);
        for(float d=1;d<=4;++d)DrawRectangleRec({bar.x-d,bar.y+1-d,bar.width+2*d,bar.height+2*d},{54,21,12,23});
        DrawRectangleRec(bar,{33,19,20,156});
        DrawRectangleRec({bar.x,bar.y,bar.width*fraction,bar.height},{255,207,116,255});
        const auto at=CanyonMap::stock(GetScreenWidth(),GetScreenHeight());
        // The dash meter has a fixed 25 px inset even on large displays.
        canyonIcon(hudIcons::Dash,at.x,bar.y+bar.height*.5f,.8f);
        const float size=std::round(15*inventoryScale);
        float x=at.x;
        auto counter=[&](const hudIcons::Icon &icon,const std::string &value) {
            canyonIcon(icon,x,at.y+size*.5f,heartXScale);
            const float label=x+std::round(29*heartXScale);
            for(auto offset:{Vector2{-1,0},Vector2{1,0},Vector2{0,-1},Vector2{0,1},Vector2{1,2}})
                mainFont_.draw(value.c_str(),{label+offset.x,at.y+offset.y},size,{33,9,19,205});
            mainFont_.draw(value.c_str(),{label,at.y},size,{255,244,220,255});
            // Stable slots for ordinary counts. Allow extra room for the gold key and large purses.
            x=std::round(std::max(x+60*heartXScale,label+mainFont_.width(value.c_str(),size)+10*heartXScale));
        };
        counter(hudIcons::Coin,number(run.money()));
        counter(run.goldenKey?hudIcons::GoldenKey:hudIcons::Key,std::to_string(run.keys)+(run.goldenKey?" + GOLD":""));
        counter(hudIcons::Dynamite,std::to_string(run.dynamite));
    } else {
    DrawRectangleRec({41*sx_,734*sy_,310*sx_,sy_},Border);
    text("DYNAMITE",41,744,12,Muted);
    constexpr int visibleDynamite=10;
    const int charges=std::clamp(run.dynamite,0,MaxDynamite);
    for(int i=0;i<std::max(1,std::min(charges,visibleDynamite));++i)
        hudIcon(hudIcons::Dynamite,(41+i*26)*sx_,765*sy_,sx_,sy_,charges>0?Color{}:Border);
    if(charges>visibleDynamite)text("+"+std::to_string(charges-visibleDynamite),309,765,14,Paper);
    }
    Action controls = Action::None;
    if (!game.paused && !game.buildOpen && !run.rewardOpen && !run.shopOpen && !run.dead) {
        const auto control=[&](Action action,const std::string &label,Rectangle r,bool primary=false) {
            return button(action,label,r.x,r.y,r.width,r.height,primary);
        };
        if(game.reviewActives) {
            const auto r=expeditionHud::categoryReview(run.activeReviewCollected>=2&&run.roomClear);panel(r.x,r.y,r.width,r.height,Panel);
            text("ACTIVE REVIEW / TEST OFFERINGS",354,33,18,Gold);
            text(run.activeReviewRoom<0?"Map regenerated: staged offerings ended; held build retained.":run.activeReviewCollected<2?"Touch pedestal: Yum Heart, step away, then Book. C: use.":"C: use. Touch pedestal to swap. Each item keeps its charge.",354,58,13,Paper);
            if(run.activeReviewCollected>=2&&run.roomClear&&control(Action::ReviewPowerupFight,"NEXT ENCOUNTER",expeditionHud::ReviewFight))controls=Action::ReviewPowerupFight;
        }
        if(game.reviewTrinkets) {
            const auto r=expeditionHud::categoryReview(false);panel(r.x,r.y,r.width,r.height,Panel);
            text("TRINKET REVIEW / TEST PICKUPS",354,33,18,Gold);
            text("Touch a charm to swap. Step away before swapping back. Tab: build.",354,58,13,Paper);
        }
        if(run.powerupReview) {
            const auto &review=*run.powerupReview;const auto r=expeditionHud::categoryReview(run.roomClear&&review.collected==4);
            panel(r.x,r.y,r.width,r.height,Panel);text("CATEGORY REVIEW / TEST OFFERINGS",354,33,18,Gold);
            const std::string hint=review.collected<4?"Pedestal "+std::to_string(review.collected+1)+"/4: collect, step away, return. Also take Cancer.":
                std::string(run.yumHeart.keyName())+": active / "+run.trinkets.keyName()+": drop trinket / Tab: build. "+(run.roomClear?"Choose a fight below.":"Clear this encounter.");
            wrap(hint,354,58,570,13,Paper);
            if(review.collected==4&&run.roomClear) {
                if(control(Action::ReviewPowerupFight,"NEXT ENCOUNTER",expeditionHud::ReviewFight))controls=Action::ReviewPowerupFight;
                if(control(Action::ReviewPowerupBoss,"BOSS / THEN FLOOR EXIT",expeditionHud::ReviewBoss))controls=Action::ReviewPowerupBoss;
            }
        }
        if(run.activeItem) {
            const int capacity=activeCapacity(run.activeItem->item);
            const bool portable=run.activeItem->item==IvBagKey;
            const std::string status=portable?(run.ivBagCooldown<=1e-7?" READY":" WAIT"):" "+std::to_string(run.activeItem->charge)+"/"+std::to_string(capacity);
            const auto label=std::string(run.yumHeart.keyName())+" / "+activeName(run.activeItem->item)+status;
            const bool ready=portable?run.ivBagCooldown<=1e-7:run.activeItem->charge==capacity;
            if(basin) {
                const auto r=CanyonMap::active(GetScreenWidth(),GetScreenHeight());
                const auto title=displayText(label);
                const bool hover=CheckCollisionPointRec(GetMousePosition(),r);
                DrawRectangleRec(r,ready?(hover?Paper:Gold):(hover?Color{49,63,63,255}:Panel));
                DrawRectangleLinesEx(r,1,ready?Gold:Border);
                if(keyboardFocus_==Action::UseActiveItem)
                    DrawRectangleLinesEx({r.x-3,r.y-3,r.width+6,r.height+6},2,Teal);
                float size=std::round(16*inventoryScale);
                while(size>10 && mainFont_.width(title.c_str(),size)>r.width-16)--size;
                const float y=r.y+std::round((r.height-size-(capacity?4:0))/2);
                mainFont_.draw(title.c_str(),{r.x+8,y},size,ready?Ink:Paper);
                // Reserve whole pixels for the gap even at the smallest size.
                for(int i=0;i<capacity;++i) {
                    const int start=i*(int(r.width)-4)/capacity;
                    const int end=(i+1)*(int(r.width)-4)/capacity;
                    DrawRectangle(int(r.x)+3+start,int(r.y+r.height)-5,end-start-2,3,
                                  i<run.activeItem->charge?Teal:Border);
                }
                if(hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))controls=Action::UseActiveItem;
            } else {
                const auto r=expeditionHud::Active;
                if(control(Action::UseActiveItem,label,r,ready))controls=Action::UseActiveItem;
                for(int i=0;i<capacity;++i)DrawRectangleRec({(r.x+3+i*(r.width-6)/capacity)*sx_,(r.y+r.height-4)*sy_,(r.width-10)*sx_/capacity,3*sy_},i<run.activeItem->charge?Teal:Border);
            }
        }
        if(run.bookProtectionRemaining>1e-7) {
            const float x=basin?38.f:452.f;
            panel(x,716,128,40,Panel);text("PROTECTED",x+10,722,12,Gold);
            text(TextFormat("%.1fs",run.bookProtectionRemaining),x+10,737,14,Paper);
        }
        if(run.pills.held) {
            if(control(Action::UsePill,std::string(run.pillTuning.useKey())+" / "+run.heldPillName(),expeditionHud::PillUse))controls=Action::UsePill;
            if(control(Action::DropPill,std::string(run.pillTuning.dropKey())+" / DROP",expeditionHud::PillDrop))controls=Action::DropPill;
        }
        if(run.heldTrinket&&control(Action::DropTrinket,std::string(run.trinkets.keyName())+" / DROP "+trinketName(*run.heldTrinket),expeditionHud::Trinket))controls=Action::DropTrinket;
        const auto dodge=expeditionHud::Dodge;
        if (basin) {
            const auto meter=CanyonMap::dodge(GetScreenWidth(),GetScreenHeight());
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(),meter))controls=Action::Dodge;
        } else if(control(Action::Dodge,"DODGE",dodge))controls=Action::Dodge;
        if(!basin && run.player.dodgeCooldown>0)
            DrawRectangleRec({dodge.x*sx_,(dodge.y+dodge.height-3)*sy_,dodge.width*sx_*(1-std::clamp(run.player.dodgeCooldown/1.1f,0.f,1.f)),3*sy_},Teal);
        if(const auto action=buildStrip(game);action!=Action::None)controls=action;
    }
    const auto warning=run.demolitionWarning();
    const std::string notice=displayText(game.expeditionNotice());
    if(!notice.empty()&&!game.paused&&!game.buildOpen&&!run.rewardOpen&&!run.shopOpen) {
        const float font=14*std::min(sx_,sy_);
        const float width=std::clamp(mainFont_.width(notice.c_str(),font)/sx_+32,180.f,560.f);
        int lines=1;std::string line,word;std::istringstream words(notice);
        while(words>>word) {
            const auto next=line.empty()?word:line+" "+word;
            if(!line.empty()&&mainFont_.width(next.c_str(),font)>(width-32)*sx_) {++lines;line=word;} else line=next;
        }
        const float height=18+21*float(lines),x=640-width*.5f,y=(run.surveyTutorial?550.f:run.pills.held?620.f:660.f)-height;
        panel(x,y,width,height,Panel);
        wrap(notice,x+16,y+10,width-32,14,warning.empty()?Paper:Gold);
    }
    if (run.rewardOpen && !game.paused) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{9, 15, 18, 210});
        text(run.arena.rooms[size_t(run.room)].kind==RoomKind::Boss?"SPOILS OF THE CANYON":"CHOOSE YOUR POWER", 204, 213, 37, Paper);
        text("Take ONE power. The other is lost. This cache can only be used once.", 204, 265, 16, Muted);
        for (int i = 0; i < int(run.offers.size()); ++i) {
            float x = 339 + float(i) * 301;
            const auto &item = itemDefinition(run.offers[size_t(i)],*run.content);
            panel(x, 314, 279, 279, Panel);
            text(item.rarity, x + 20, 337, 12, std::string(item.rarity) == "CURSED" ? Rust : Gold);
            wrap(item.name, x + 20, 377, 237, 25, Paper);
            wrap(item.description, x + 20, 453, 237, 16, Muted);
            if (button(Action(int(Action::Reward0) + i), "TAKE IT  [" + std::to_string(i + 1) + "]", x + 20, 540, 239, 36, true))
                return Action(int(Action::Reward0) + i);
        }
    }
    if(run.rewardOpen&&!game.paused&&button(Action::CloseShop,"LEAVE IT FOR NOW",430,628,420,40))return Action::CloseShop;
    if (run.shopOpen && !game.paused && run.arena.rooms[size_t(run.room)].kind!=RoomKind::Service) {
        panel(0, 0, 1280, 800, Color{9, 15, 18, 210});
        panel(170, 155, 940, 495, Panel);
        text("TRADER'S REST", 199, 181, 34, Paper);
        text("MONEY " + number(run.money()), 854, 189, 20, Gold);
        text("One of each, traveler. Powers last for this expedition.", 200, 231, 17, Muted);
        for (int i = 0; i < 3; ++i) {
            const auto &offer = run.shopOffers[size_t(i)];
            const bool medicine = offer.kind == ShopOfferKind::Medicine;
            const auto &item = itemDefinition(offer.item,*run.content);
            const float x = 200 + float(i) * 295;
            panel(x, 280, 275, 287, Ink);
            text(medicine ? "SUPPLIES" : item.rarity, x + 18, 298, 12,
                 !medicine && offer.item == ItemId::Judas ? Rust : Gold);
            const auto title=medicine ? "Field Medicine" : item.name;
            const auto description=medicine ? "Restore up to one red heart. Empty red containers stay available." : item.description;
            if(game.canyonExpedition()) {
                // Reserve the price and buy rows even with a long public item name.
                text(title,x+18,327,22,Paper,237);
                int size=15;
                for(;size>10;--size) {
                    const float font=float(size)*std::min(sx_,sy_);
                    std::istringstream words(displayText(description));
                    std::string word,line;
                    int lines=1;
                    while(words>>word) {
                        auto next=line.empty()?word:line+" "+word;
                        if(!line.empty()&&mainFont_.width(next.c_str(),font)>237*sx_) {
                            ++lines;
                            line=word;
                        } else line=std::move(next);
                    }
                    if(lines*(size+7)<=112)break;
                }
                wrap(description,x+18,370,237,size,Muted);
            } else {
                wrap(title,x+18,335,235,25,Paper);
                wrap(description,x+18,410,237,15,Muted);
            }
            text(std::to_string(offer.price) + " COINS", x + 18, 488, 16, Gold);
            const auto unavailable = run.shopUnavailable(i);
            if (unavailable.empty()) {
                if (button(Action(int(Action::BuyShop0) + i), "BUY", x + 18, 519, 239, 34, true))
                    return Action(int(Action::BuyShop0) + i);
            } else {
                panel(x + 18, 519, 239, 34, Border);
                text(unavailable, x + 29, 530, 12, Muted);
            }
        }
        const auto refillUnavailable = run.shopUnavailable(3);
        if (refillUnavailable.empty()) {
            if (button(Action::BuyShop3, "BUY 3 DYNAMITE / 15 COINS", 200, 591, 552, 38, true))
                return Action::BuyShop3;
        } else {
            panel(200, 591, 552, 38, Border);
            text("3 DYNAMITE / " + refillUnavailable, 218, 604, 13, Muted);
        }
        if (button(Action::CloseShop, "LEAVE SHOP", 779, 591, 295, 38))
            return Action::CloseShop;
    }
    if (game.paused) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{9, 15, 18, 210});
        panel(407,124,466,108,Panel);
        text(std::string("EXPEDITION / ")+(run.arena.profile.active()?run.arena.profile.name:missionTheme(run.arena.theme).region),435,138,12,Gold);
        text(run.roomName(),435,159,20,Paper);
        text("FLOOR "+std::to_string(run.floor+1)+" / "+std::to_string(run.expedition.floorCount)+
             "   ROOM "+std::to_string(run.room+1)+" / "+std::to_string(run.arena.roomCount()),435,186,12,Gold);
        text("SEED "+game.seedText+"   /   "+timeLabel(run.stats.duration),435,207,11,Muted);
        panel(407, 240, 466, 318, Panel);
        text("TAKE A BREATH", 435, 269, 30, Paper);
        wrap("Quit saves the expedition. Retreat ends it.", 436,
             326, 402, 17, Muted);
        text("WASD move / arrows fire / Space dodge", 436, 380, 12, Paper);
        text("B place dynamite / E or Enter interact", 436, 399, 12, Paper);
        if (button(Action::Resume, "KEEP GOING   [ESC]", 436, 423, 408, 45, true))
            return Action::Resume;
        if (button(Action::Retreat, std::string("RETREAT TO ") + hubShortName(game.activeHub) + "   [T]",
                   436, 486, 408, 45))
            return Action::Retreat;
        if(button(Action::Quit,"SAVE AND QUIT",436,566,408,38))return Action::Quit;
        if (game.debug && !run.dead) {
            panel(895, 240, 361, 318, Panel);
            text("PLAYER SETTINGS", 915, 263, 22, Gold);
            text("BASE HEALTH / HALF HEARTS", 915, 309, 13, Muted);
            text(std::to_string(int(run.player.baseHealth)), 915, 333, 25, Paper);
            if (button(Action::HealthDown, "-", 1134, 307, 44, 44))
                return Action::HealthDown;
            if (button(Action::HealthUp, "+", 1192, 307, 44, 44))
                return Action::HealthUp;
            text("Maximum with items: " + std::to_string(int(run.player.maxHp)), 915, 369, 13, Muted);
            text("SHOT DAMAGE", 915, 403, 13, Muted);
            text(std::to_string(int(run.player.shotDamage)), 915, 427, 25, Paper);
            if (button(Action::DamageDown, "-", 1134, 402, 44, 44))
                return Action::DamageDown;
            if (button(Action::DamageUp, "+", 1192, 402, 44, 44))
                return Action::DamageUp;
            if (button(Action::ResetPlayer, "RESTORE DEFAULTS", 915, 474, 321, 40))
                return Action::ResetPlayer;
            text("Applies now and to later missions this session.", 915, 532, 11, Muted);
        }
    }
    if(run.dead&&game.canRetryExpedition()&&button(Action::RetryExpedition,"RETRY EXPEDITION [ENTER]",420,650,440,48,true))
        return Action::RetryExpedition;
    return controls;
}
Action Renderer::summary(const Game &game, const RunSummary &s, bool history) {
    if(!history&&s.journey==Journey::Signal&&s.reason==EndReason::Victory) {
        panel(300,229,680,338,Panel);
        const bool drain=s.account==WitnessAccount::Eleanor;
        const bool wheel=s.account==WitnessAccount::Mercer;
        text(wheel?"THE WHEEL":drain?"THE DRAIN":"THE SIGNAL",340,263,16,Gold);
        text(outcomeTitle(s),340,312,30,Paper);
        wrap(wheel?(spentOil(s.oilOrder)?"Tom got the patient home. The oil shortage is against his name.":
                    "Tom got the patient home. There is oil for the lamps."):
             drain?"Tom stayed with the wounded man. They still need a wagon.":
             "Two flashes from the ruined homestead. Then one more.",340,376,600,19,Paper);
        return button(Action::Hub,"RETURN TO FORT MERCY   [ENTER]",340,476,600,50,true)?Action::Hub:Action::None;
    }
    text(std::string(hubName(game.activeHub)) + (history ? " / RUN HISTORY" : " / EXPEDITION RESOLVED"), 60,
         42, 14, Gold);
    text(outcomeTitle(s), 58, 92, 38, Paper);
    text("RUN " + number(s.id) + "  /  SEED " + number(s.seed) + "  /  " + timeLabel(s.stats.duration) +
             "  /  " + s.expedition + (s.interrupted ? "  /  PARTIAL CHECKPOINT" : ""),
         60, 150, 15, Muted);
    text("WALLET " + number(game.campaign.data().world.money), 60, 178, 13, Gold);
    text("FLOOR "+std::to_string(s.floor+1)+" / "+std::to_string(s.floorCount),410,178,13,Muted);
    text("SPENT THIS RUN " + number(s.moneySpent), 730, 178, 13, Muted);
    const std::array<std::pair<std::string, std::string>, 5> values{
        {{"ENEMIES KILLED", number(s.stats.kills)},
         {"BULLETS / PROJECTILES", number(s.stats.shots) + " / " + number(s.stats.projectiles)},
         {"EXPLOSIONS", number(s.stats.explosions)},
         {"LARGEST KILL CHAIN", number(s.stats.largestKillChain)},
         {"MONEY FOUND", number(s.moneyCollected)}}};
    for (size_t i = 0; i < values.size(); ++i) {
        float x = 60 + float(i) * 236;
        panel(x, 203, 216, 99, Panel);
        text(values[i].first, x + 16, 219, 12, Muted);
        text(values[i].second, x + 16, 250, 29, Paper);
    }
    panel(60, 336, 512, 316, Panel);
    text("WHAT YOU LOST", 80, 357, 16, Gold);
    int row = 0;
    std::map<ItemKey,size_t> lost;
    for(const auto &key:s.items)++lost[key];
    for(const auto &[key,n]:lost) {
        if(row==11&&lost.size()>12) {
            text("+"+std::to_string(lost.size()-11)+" more powers",326,554,16,Muted);
            break;
        }
        const auto *definition=defaultMechanics()->item(key);
        text((definition?definition->name:itemKeyText(key)) + (n > 1 ? " x" + std::to_string(n) : ""),
             81+float(row/6)*245,399+float(row%6)*31,16,Paper);
        ++row;
    }
    if (row == 0)
        wrap("A plain revolver. The next expedition may tell a different story.", 81, 405, 440, 19, Muted);
    text("Deepest chain: " + number(s.stats.maxDepth) +
             "   Peak projectiles: " + number(s.stats.maxProjectiles),
         81, 604, 13, Muted);
    text("Safety suppressions: " + number(s.stats.suppressed), 81, 627, 12, Muted);
    panel(594, 336, 626, 316, Panel);
    text("WHAT THE TOWN KEEPS", 614, 357, 16, Teal);
    float y = 398;
    for (const auto &line : s.consequences) {
        wrap(line, 614, y, 575, 15, Paper);
        y += line.size() > 68 ? 49 : 32;
    }
    text("THE BUILD IS GONE. THE CONSEQUENCES REMAIN.", 60, 693, 23, Gold);
    if (button(Action::Hub, std::string("RETURN TO ") + hubShortName(game.activeHub), 60,
               740, 341, 42, true))
        return Action::Hub;
    if(!history&&game.canRetryExpedition()&&button(Action::RetryExpedition,"RETRY SAME SEED [ENTER]",415,740,430,42,true))
        return Action::RetryExpedition;
    if (history) {
        text(std::to_string(game.historyIndex + 1) + " / " +
                 std::to_string(game.campaign.data().history.size()),
             641, 752, 14, Muted);
        if (button(Action::Previous, "< PREVIOUS", 755, 740, 216, 42))
            return Action::Previous;
        if (button(Action::Next, "NEXT >", 990, 740, 230, 42))
            return Action::Next;
    } else if (button(Action::History, "INSPECT RUN HISTORY", 871, 740, 349, 42))
        return Action::History;
    return Action::None;
}
void Renderer::debugPanel(const Game &game) {
    if (!game.run)
        return;
    const auto &run = *game.run;
    panel(24, 133, 515, 459, Color{12, 22, 25, 240});
    text("CHEAT SHORTCUTS / ` TO HIDE", 41, 148, 16, Teal);
    text("F2 invincible " + std::string(run.godMode ? "ON" : "OFF") + "    Shift+F2 heal", 41, 179, 13,
         Paper);
    text("F3 kill enemies    Shift+F3 clear whole room", 41, 199, 13, Paper);
    text("F4 spawn 20    F5 spawn 100    Shift+F4 selected", 41, 219, 13, Paper);
    text("F6 all items       Shift+F6 add 3 keys", 41, 239, 13, Paper);
    text(game.signalJourney()?"F7 final encounter   F9 die":"F7 final encounter  F8 win   F9 die", 41, 259, 13, Paper);
    text("F10 collisions     F11 stress scene", 41, 279, 13, Paper);
    text("F12 next room      Shift+F12 restart room", 41, 299, 13, Paper);
    text("P freeze " + std::string(game.paused ? "ON" : "OFF") + "    O slow " + (game.slow ? "ON" : "OFF"),
         41, 319, 13, Paper);
    text(game.signalJourney()?"M map   Reveal Map   T teleport":"[/] item   I grant   V five   M rescue   ,/. enemy", 41, 339, 13, Paper);
    const auto &testEnemy = monsterCatalog()[size_t(game.selectedMonster)];
    text(monsterIdText(testEnemy.id) + " / " + testEnemy.name, 41, 366, 14, Gold);
    text("ENEMIES " + number(run.livingEnemies()) + "   PROJECTILES " + number(run.projectiles.size()) +
             "   EVENTS " + number(run.queuedEvents()),
         41, 397, 13, Paper);
    text("CHAINS " + number(run.chains.size()) + "   DEPTH " + number(run.stats.maxDepth) + "   SUPPRESSED " +
             number(run.stats.suppressed),
         41, 420, 13, Paper);
    text("SPLITS " + number(run.stats.splits) + "   BOUNCES " + number(run.stats.bounces) + "   GHOSTS " +
             number(run.stats.ghosts),
         41, 443, 13, Paper);
    text("Shift+B refill dynamite   -/+ damage   Home defaults", 41, 466, 13, Teal);
    if (!run.chains.empty()) {
        auto oldest = std::min_element(run.chains.begin(), run.chains.end(),
                                       [](const auto &a, const auto &b) { return a.first < b.first; });
        const auto &chain = oldest->second;
        text("LIVE #" + number(oldest->first) + "  work " + number(chain.accepted) + "  queued " +
                 number(chain.queued) + "  flying " + number(chain.active),
             41, 493, 12, Teal);
    }
    float y = 519;
    int rows = 0;
    for (auto it = run.logs.rbegin(); it != run.logs.rend() && rows < 3; ++it, ++rows) {
        text("#" + number(it->id) + " " + it->reason + " x" + number(it->suppressed), 41, y, 12, Muted);
        y += 20;
    }
    if (run.logs.empty())
        text("No chains have reached a safety limit.", 41, y, 12, Muted);
}
Action Renderer::audioPanel(const Game &game) {
    panel(24, 240, 296, 370, Panel);
    text("AUDIO", 43, 263, 22, Gold);
    const char *status = game.audioStatus == AudioStatus::Disabled      ? "Disabled for this launch"
                         : game.audioStatus == AudioStatus::Unavailable ? "Audio unavailable"
                                                                        : "Sound, music and surroundings";
    text(status, 43, 294, 12, Muted);
    const std::array<const char *, 4> labels{"MASTER", "EFFECTS", "AMBIENCE", "MUSIC"};
    const auto &s = game.audioSettings;
    const std::array<float, 4> values{s.master, s.effects, s.ambience, s.music};
    for (size_t i = 0; i < labels.size(); ++i) {
        const float y = 321 + float(i) * 52;
        text(labels[i], 43, y, 12, Muted);
        text(std::to_string(int(std::round(values[i] * 100))) + "%", 43, y + 19, 18, Paper);
        if (button(Action(int(Action::MasterDown) + int(i) * 2), "-", 211, y, 38, 37))
            return Action(int(Action::MasterDown) + int(i) * 2);
        if (button(Action(int(Action::MasterUp) + int(i) * 2), "+", 264, y, 38, 37))
            return Action(int(Action::MasterUp) + int(i) * 2);
    }
    if (button(Action::AudioMute, s.muted ? "UNMUTE" : "MUTE", 43, 550, 122, 39))
        return Action::AudioMute;
    if (button(Action::AudioTest, "TEST", 180, 550, 122, 39))
        return Action::AudioTest;
    return Action::None;
}
Action Renderer::balancePanel(const Game &game) {
    const auto decimal=[](float n){std::ostringstream out;out<<std::fixed<<std::setprecision(2)<<n;return out.str();};
    panel(0,0,1280,800,{8,12,16,235});panel(170,60,940,710,Panel);
    text("EXPEDITION TUNING",205,86,30,Gold);
    text(game.balanceDraft.custom()?"CUSTOM PRESET":"REFERENCE / PARTIAL",800,96,15,Teal);
    if(button(Action::BalanceWorldTab,"MAP / MOVEMENT / VIEW",205,128,300,30,!game.balanceShootingOpen&&!game.balanceEnemiesOpen&&!game.balanceCombatOpen&&!game.balanceRewardsOpen))return Action::BalanceWorldTab;
    if(button(Action::BalanceRewardsTab,"REWARDS",525,128,100,30,game.balanceRewardsOpen))return Action::BalanceRewardsTab;
    if(button(Action::BalanceShootingTab,"SHOOTING",645,128,130,30,game.balanceShootingOpen))return Action::BalanceShootingTab;
    if(button(Action::BalanceCombatTab,"COMBAT",795,128,90,30,game.balanceCombatOpen))return Action::BalanceCombatTab;
    if(button(Action::BalanceEnemiesTab,"ENEMIES",905,128,170,30,game.balanceEnemiesOpen))return Action::BalanceEnemiesTab;
    if(game.balanceCombatOpen) {
        if(button(Action::BalanceDamageHealthTab,"DAMAGE / HP",560,175,165,28,!game.balanceBombsOpen&&!game.balanceDoorsOpen))return Action::BalanceDamageHealthTab;
        if(button(Action::BalanceBombsTab,"DYNAMITE",740,175,165,28,game.balanceBombsOpen))return Action::BalanceBombsTab;
        if(button(Action::BalanceDoorsTab,"DOORS",920,175,155,28,game.balanceDoorsOpen))return Action::BalanceDoorsTab;
    }
    if(game.balanceEnemiesOpen) {
        if(button(Action::BalanceChasersTab,"GAPER / SPIDER",470,175,240,28,!game.balancePooterOpen&&!game.balanceMonstroOpen&&!game.balanceFullFlyOpen&&!game.balanceRoundWormOpen&&!game.balanceFrowningOpen&&!game.balanceAttackFlyOpen))return Action::BalanceChasersTab;
        if(button(Action::BalancePooterTab,"POOTER",730,175,150,28,game.balancePooterOpen))return Action::BalancePooterTab;
    }
    if(game.balanceEnemiesOpen&&button(Action::BalanceMonstroTab,"BOSSES",905,175,170,28,game.balanceMonstroOpen))return Action::BalanceMonstroTab;
    if(game.balanceRewardsOpen) {
        if(button(Action::BalanceShopTab,"SHOP",470,175,90,28,game.balanceShopOpen))return Action::BalanceShopTab;
        if(button(Action::BalanceClearHeartsTab,"AFTER CLEAR",568,175,130,28,!game.balancePropsOpen&&!game.balanceRoomHeartsOpen&&!game.balanceShopOpen))return Action::BalanceClearHeartsTab;
        if(button(Action::BalanceRoomHeartsTab,"LAYOUTS",706,175,135,28,game.balanceRoomHeartsOpen))return Action::BalanceRoomHeartsTab;
        if(game.balanceShopOpen&&button(Action::BalanceBatteryTab,"BATTERIES",205,175,120,28,game.balanceBatteryOpen))return Action::BalanceBatteryTab;
        if(game.balanceShopOpen&&button(Action::BalanceGrabBagTab,"GRAB BAGS",335,175,120,28,game.balanceGrabBagOpen))return Action::BalanceGrabBagTab;
        if(game.balanceShopOpen&&button(Action::BalanceKeeperTab,"KEEPER",849,175,90,28,game.balanceKeeperOpen))return Action::BalanceKeeperTab;
        if(game.balanceShopOpen&&button(Action::BalanceCoinDonationTab,"DONATIONS",947,175,128,28,game.balanceCoinDonationOpen))return Action::BalanceCoinDonationTab;
        if(game.balancePropsOpen) {
            const auto &p=game.balancePreset.roomProps;const int mode=game.balanceDraft.roomProps.layouts;
            text("FIRE / POOP",205,184,22,Gold);
            if(button(Action::PropsOff,"LEGACY",205,224,200,40,mode==0))return Action::PropsOff;
            if(button(Action::PropsSource,"SOURCE ROOMS",425,224,300,40,mode==1))return Action::PropsSource;
            if(button(Action::PropsTest,"TEST BOTH",745,224,330,40,mode==2))return Action::PropsTest;
            text("Source: selected opening-floor layouts. Test: two fires, three poop piles.",205,278,14,Muted);
            text("FIRE CONTACT",205,321,18,Paper);text(decimal(float(p.fireDamageHalfHearts)*.5f)+" HEARTS",485,313,24,Paper);
            if(button(Action::FireDamageDown,"- 0.5",795,305,130,40))return Action::FireDamageDown;
            if(button(Action::FireDamageUp,"+ 0.5",945,305,130,40))return Action::FireDamageUp;
            text("Ordinary fire: half a heart. Poop is harmless; shoot or blast both props.",205,361,14,Teal);
            if(button(Action::TogglePropRewards,p.rewards?"DESTRUCTION DROPS: ON":"DESTRUCTION DROPS: OFF",205,390,460,40))return Action::TogglePropRewards;
            text("Future destructions only; existing rolls stay fixed.",680,404,12,Muted);
            if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",205,449,420,40))return Action::ApplyMapChanges;
            text(game.hasPendingMapChanges()?"PENDING / RESETS FLOOR":"MAP SETTINGS APPLIED",655,465,14,Muted);
        } else if(game.balanceShopOpen&&game.balanceGrabBagOpen) {
            const auto &t=game.balancePreset.grabBags;
            text("SHOP GRAB BAGS",205,218,22,Gold);
            if(button(Action::ToggleGrabBags,t.enabled?"PURCHASES ON":"PURCHASES OFF",205,260,270,40,t.enabled))return Action::ToggleGrabBags;
            if(button(Action::ToggleBagGoldenKeys,t.goldenKeys?"GOLD KEYS ON":"GOLD KEYS OFF",505,260,270,40,t.goldenKeys))return Action::ToggleBagGoldenKeys;
            text("Base price: "+std::to_string(t.price)+" / source 7 coins",205,340,20,Paper);
            if(button(Action::GrabBagPriceDown,"- 1",655,325,200,40))return Action::GrabBagPriceDown;
            if(button(Action::GrabBagPriceUp,"+ 1",875,325,200,40))return Action::GrabBagPriceUp;
            text("Lit bomb fuse: "+std::to_string(int(std::lround(t.bombFuse*100)))+"%",205,390,20,Paper);
            if(button(Action::BagBombFuseDown,"- 5%",655,375,200,40))return Action::BagBombFuseDown;
            if(button(Action::BagBombFuseUp,"+ 5%",875,375,200,40))return Action::BagBombFuseUp;
            text("Megatroll movement: "+std::to_string(int(std::lround(t.bombMovement*100)))+"%",205,440,20,Paper);
            if(button(Action::BagBombMovementDown,"- 5%",655,425,200,40))return Action::BagBombMovementDown;
            if(button(Action::BagBombMovementUp,"+ 5%",875,425,200,40))return Action::BagBombMovementUp;
            text("Bomb edits apply at birth. Gold key drops pause while disabled.",205,480,14,Muted);
            if(button(Action::ResetGrabBags,"RESET GRAB BAGS",805,260,270,40))return Action::ResetGrabBags;
        } else if(game.balanceShopOpen&&game.balanceBatteryOpen) {
            const auto &t=game.balancePreset.batteries;
            text("SHOP BATTERIES / ACTIVE ITEM RECHARGE",205,218,22,Gold);
            if(button(Action::ToggleBatteries,t.enabled?"COLLECTION ON":"COLLECTION OFF",205,260,420,40,t.enabled))return Action::ToggleBatteries;
            text("Charge added: "+std::to_string(t.charges)+" / source 6",205,325,20,Paper);
            if(button(Action::BatteryChargeDown,"- 1",655,310,200,40))return Action::BatteryChargeDown;
            if(button(Action::BatteryChargeUp,"+ 1",875,310,200,40))return Action::BatteryChargeUp;
            text("Base price: "+std::to_string(t.price)+" / source 5 coins",205,380,20,Paper);
            if(button(Action::BatteryPriceDown,"- 1",655,365,200,40))return Action::BatteryPriceDown;
            if(button(Action::BatteryPriceUp,"+ 1",875,365,200,40))return Action::BatteryPriceUp;
            text("Needs an active item below capacity. Full charge / IV Bag: no purchase.",205,430,14,Muted);
            if(button(Action::ResetBatteries,"RESET BATTERIES",205,465,420,36))return Action::ResetBatteries;
        } else if(game.balanceShopOpen&&game.balanceCoinDonationOpen&&game.balanceShopProgressOpen) {
            const int flags=game.run?game.run->donation.unlocks:game.campaign.data().world.donationUnlocks;
            const int earned=donationShopLevel(uint16_t(flags)),choice=game.balanceDraft.shopLevelOverride;
            text("SHOP UPGRADES / EARNED LEVEL "+std::to_string(earned),205,218,22,Gold);
            text("Earned at 20 / 100 / 200 / 600 donations. Withdrawals never remove upgrades.",205,260,14,Paper);
            text(choice<0?"USE EARNED LEVEL":"TEST LEVEL "+std::to_string(choice),205,310,22,Paper);
            if(button(Action::ShopLevelDown,"- 1",655,300,200,40))return Action::ShopLevelDown;
            if(button(Action::ShopLevelUp,"+ 1",875,300,200,40))return Action::ShopLevelUp;
            text("Default layouts: 2 / 3 / 4 / 5 / 6 stock positions. Changes apply on regeneration.",205,361,14,Muted);
            text("Current shop level: "+std::to_string(game.run?game.run->shopLevel:earned),205,392,18,Gold);
            if(button(Action::ShopLevelEarned,"USE EARNED LEVEL",655,390,420,36,choice<0))return Action::ShopLevelEarned;
            if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",205,450,420,40))return Action::ApplyMapChanges;
            if(button(Action::BalanceCoinDonationTab,"DONATION SETTINGS",655,450,420,40))return Action::BalanceCoinDonationTab;
        } else if(game.balanceShopOpen&&game.balanceCoinDonationOpen) {
            const auto &t=game.balancePreset.coinDonation;
            text("COIN DONATIONS / BANK "+std::to_string(game.run?game.run->donation.bank%1000:game.campaign.data().world.donationBank%1000),205,218,22,Gold);
            if(button(Action::ToggleCoinDonation,t.enabled?"DONATIONS: ON":"DONATIONS: OFF",205,255,420,36))return Action::ToggleCoinDonation;
            if(button(Action::ToggleDonationDestruction,t.destructible?"DESTRUCTION: ON":"DESTRUCTION: OFF",655,255,420,36))return Action::ToggleDonationDestruction;
            text("CYCLE "+std::to_string(int(std::round(t.cycleSpeed*100)))+"%",205,313,18,Paper);
            if(button(Action::DonationCycleDown,"- 5%",440,300,110,36))return Action::DonationCycleDown;
            if(button(Action::DonationCycleUp,"+ 5%",565,300,110,36))return Action::DonationCycleUp;
            text("JAM "+std::to_string(int(std::round(t.jamScale*100)))+"%",205,357,18,Paper);
            if(button(Action::DonationJamDown,"- 5%",440,344,110,36))return Action::DonationJamDown;
            if(button(Action::DonationJamUp,"+ 5%",565,344,110,36))return Action::DonationJamUp;
            const char *modes[]={"SOURCE JAM ROLLS","TEST: NEVER JAM","TEST: JAM NEXT DONATION"};
            if(button(Action::CycleDonationOutcome,modes[t.outcome],705,300,370,80))return Action::CycleDonationOutcome;
            text("Walk into the register: 1 coin each. Step away to stop. Jams last this expedition.",205,407,14,Paper);
            text("Bank saves with this campaign. Presets store controls; they do not overwrite the bank.",205,431,13,Muted);
            if(button(Action::ResetCoinDonation,"RESET DONATION SETTINGS",205,463,420,36))return Action::ResetCoinDonation;
            if(button(Action::BalanceShopProgressTab,"SHOP UPGRADES",655,463,420,36))return Action::BalanceShopProgressTab;
        } else if(game.balanceShopOpen&&game.balanceKeeperOpen) {
            const auto &t=game.balancePreset.keeper;
            text("KEEPER",205,184,22,Gold);
            text("Dynamite destroys the wagon. Stock remains for sale.",205,225,15,Paper);
            if(button(Action::ToggleKeeperDestruction,t.destructible?"DESTRUCTION: ON":"DESTRUCTION: OFF",205,267,420,40))return Action::ToggleKeeperDestruction;
            if(button(Action::ToggleKeeperRewards,t.rewards?"DROPS: ON":"DROPS: OFF",655,267,420,40))return Action::ToggleKeeperRewards;
            const char *modes[]={"SOURCE ROLLS","TEST: NOTHING","TEST: TWO COINS","TEST: TWO SPIDERS","TEST: STEAM SALE"};
            if(button(Action::CycleKeeperOutcome,modes[t.outcome],205,330,870,40))return Action::CycleKeeperOutcome;
            text("Future destruction only. Existing drops stay fixed; no resurrection or reroll.",205,396,14,Muted);
            text("Recorded shop only. Head of the Keeper / Coupon drops are not supported yet.",205,426,13,Muted);
            if(button(Action::ResetKeeper,"RESET KEEPER",205,463,420,36))return Action::ResetKeeper;
        } else if(game.balanceShopOpen) {
            const bool key=game.balanceShopKeyOpen,stock=game.balanceShopStockOpen,bomb=game.balanceShopBombOpen,soul=game.balanceShopSoulHeartOpen;
            text(soul?"SHOP SOUL HEART":bomb?"SHOP DYNAMITE":stock?"SHOP STOCK":key?"SHOP KEY":"SHOP HEART",205,184,22,Gold);
            text(soul?"Adds one protective soul heart, up to available health capacity. Walk up to buy.":bomb?"Dynamite when selected. Walk up to buy; capacity 99 charges.":stock?"Steam Sale or BOGO Bombs beside supplies. Unfinished stock keeps the fixed pair.":key?"Ordinary key when selected. Walk up to buy; capacity 99 keys.":"Opening-floor heart when selected. Walk up to buy when injured.",205,221,14,Paper);
            if(button(Action::BalanceShopStockTab,"STOCK",535,252,130,40,stock))return Action::BalanceShopStockTab;
            if(button(Action::BalanceShopHeartTab,"HEART",675,252,130,40,!key&&!stock&&!bomb))return Action::BalanceShopHeartTab;
            if(button(Action::BalanceShopKeyTab,"KEY",815,252,130,40,key))return Action::BalanceShopKeyTab;
            if(button(Action::BalanceShopBombTab,"DYNAMITE",955,252,120,40,bomb))return Action::BalanceShopBombTab;
            const auto toggle=(stock||bomb||soul)?Action::ToggleShopVariation:key?Action::ToggleShopKey:Action::ToggleShopHeart;
            const bool enabled=(stock||bomb||soul)?game.balanceDraft.sourceShopVariation:key?game.balanceDraft.sourceShopKey:game.balanceDraft.sourceShopHeart;
            if(button(toggle,(stock||bomb||soul)?(enabled?"VARY STOCK":"FIXED PAIR"):key?(enabled?"KEY ENABLED":"NO KEY OFFER"):(enabled?"SOURCE SHOP":"LEGACY SHOP MENU"),205,252,310,40,enabled))return toggle;
            text(stock?"UPGRADE BASE":"BASE PRICE",205,324,18,Paper);
            text(std::to_string(soul?game.balancePreset.shopSoulHeartPrice:bomb?game.balancePreset.shopBombPrice:stock?game.balancePreset.shopUpgradePrice:key?game.balancePreset.shopKeyPrice:game.balancePreset.shopHeartPrice)+" COINS",475,318,24,Paper);
            const auto down=soul?Action::ShopSoulHeartPriceDown:bomb?Action::ShopBombPriceDown:stock?Action::ShopUpgradePriceDown:key?Action::ShopKeyPriceDown:Action::ShopHeartPriceDown;
            const auto up=soul?Action::ShopSoulHeartPriceUp:bomb?Action::ShopBombPriceUp:stock?Action::ShopUpgradePriceUp:key?Action::ShopKeyPriceUp:Action::ShopHeartPriceUp;
            const auto reset=soul?Action::ResetShopSoulHeartPrice:bomb?Action::ResetShopBombPrice:stock?Action::ResetShopUpgradePrice:key?Action::ResetShopKeyPrice:Action::ResetShopHeartPrice;
            if(button(down,"- 1",795,310,130,40))return down;
            if(button(up,"+ 1",945,310,130,40))return up;
            text((bomb||soul)?"Reference: 5 coins before discounts. Other base prices are testing overrides.":stock?"Base 15 coins. Steam Sale lowers prices; BOGO doubles new dynamite pickups.":key?"Reference: 5 coins before discounts. Other base prices are testing overrides.":"Reference: 3 coins before discounts. Other base prices are testing overrides.",205,370,14,Teal);
            if(stock) {
                if(button(Action::ToggleSteamSaleDiscounts,game.balancePreset.steamSaleDiscounts?"ITEM DISCOUNT ON":"ITEM DISCOUNT OFF",205,399,350,36,game.balancePreset.steamSaleDiscounts))return Action::ToggleSteamSaleDiscounts;
                if(button(reset,"RESET BASE TO 15",600,399,350,36))return reset;
            } else if(button(reset,(key||bomb||soul)?"RESET PRICE TO 5":"RESET PRICE TO 3",205,399,350,36))return reset;
            if(!stock&&!key&&!bomb) {
                if(button(Action::BalanceShopRedHeartTab,"RED HEART",600,399,200,36,!soul))return Action::BalanceShopRedHeartTab;
                if(button(Action::BalanceShopSoulHeartTab,"SOUL HEART",825,399,250,36,soul))return Action::BalanceShopSoulHeartTab;
            }
            if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",205,449,350,36))return Action::ApplyMapChanges;
            if(stock) {
                const int pool=game.balanceDraft.shopCollectiblePool;
                if(button(Action::CycleShopCollectiblePool,pool==0?"STEAM SALE TEST":pool==3?"COIN PURSE TEST":pool==2?"BOGO BOMBS TEST":"THREE ITEM POOL",600,449,475,36))return Action::CycleShopCollectiblePool;
            }
            text(game.hasPendingMapChanges()?"PENDING / RESETS THIS FLOOR":"MAP SETTINGS APPLIED",stock?205:585,stock?495:461,14,Muted);
        } else if(game.balanceGoldenChestsOpen&&game.balanceLatchKeyOpen&&!game.balanceShopOpen&&!game.balancePropsOpen&&!game.balanceRoomHeartsOpen) {
            const auto &t=game.balancePreset.latchKey;
            text("LATCH KEY / LUCK, SOUL HEALTH AND KEYS",205,220,22,Gold);
            if(button(Action::ToggleLatchKeyAvailable,t.available?"CHEST ITEM: AVAILABLE":"CHEST ITEM: DISABLED",205,265,870,36,t.available))return Action::ToggleLatchKeyAvailable;
            text("LUCK EFFECT: "+std::to_string(int(std::round(t.luckStrength*100)))+"% / SOURCE 100%",205,320,18,Paper);
            if(button(Action::LatchLuckDown,"- 5%",795,309,130,34))return Action::LatchLuckDown;
            if(button(Action::LatchLuckUp,"+ 5%",945,309,130,34))return Action::LatchLuckUp;
            text("KEY DROPS: "+std::to_string(t.keys)+" / SOURCE 2",205,365,18,Paper);
            if(button(Action::LatchKeysDown,"- 1",795,354,130,34))return Action::LatchKeysDown;
            if(button(Action::LatchKeysUp,"+ 1",945,354,130,34))return Action::LatchKeysUp;
            text("SOUL HALF-HEARTS: "+std::to_string(t.soulHalfHearts)+" / SOURCE 2",205,410,18,Paper);
            if(button(Action::LatchSoulDown,"- 1",795,399,130,34))return Action::LatchSoulDown;
            if(button(Action::LatchSoulUp,"+ 1",945,399,130,34))return Action::LatchSoulUp;
            text("Luck changes now. Key and health rewards change for the next pickup.",205,440,13,Muted);
            if(button(Action::BalanceGoldenChestsTab,"BACK TO CHEST RULES",205,465,400,36))return Action::BalanceGoldenChestsTab;
            if(button(Action::ResetLatchKey,"RESET LATCH KEY",665,465,410,36))return Action::ResetLatchKey;
        } else if(game.balanceGoldenChestsOpen&&game.balanceSqueezyOpen&&!game.balanceShopOpen&&!game.balancePropsOpen&&!game.balanceRoomHeartsOpen) {
            const auto &t=game.balancePreset.squeezy;
            text("SQUEEZY / TEARS AND SOUL HEARTS",205,220,22,Gold);
            if(button(Action::ToggleSqueezyAvailable,t.available?"CHEST ITEM: AVAILABLE":"CHEST ITEM: DISABLED",205,265,870,40,t.available))return Action::ToggleSqueezyAvailable;
            text("TEARS EFFECT: "+std::to_string(int(std::round(t.tearsStrength*100)))+"% / SOURCE 100%",205,332,18,Paper);
            if(button(Action::SqueezyDown,"- 5%",795,320,130,36))return Action::SqueezyDown;
            if(button(Action::SqueezyUp,"+ 5%",945,320,130,36))return Action::SqueezyUp;
            text("FULL SOUL HEART DROPS: "+std::to_string(t.soulHearts)+" / SOURCE 2",205,386,18,Paper);
            if(button(Action::SqueezyHeartsDown,"- 1",795,374,130,36))return Action::SqueezyHeartsDown;
            if(button(Action::SqueezyHeartsUp,"+ 1",945,374,130,36))return Action::SqueezyHeartsUp;
            text("Hearts are fixed when Squeezy is collected. Pending drops keep their count.",205,428,13,Muted);
            if(button(Action::BalanceGoldenChestsTab,"BACK TO CHEST RULES",205,455,400,40))return Action::BalanceGoldenChestsTab;
            if(button(Action::ResetSqueezy,"RESET SQUEEZY",665,455,410,40))return Action::ResetSqueezy;
        } else if(game.balanceGoldenChestsOpen&&game.balanceChestPoolOpen&&!game.balanceShopOpen&&!game.balancePropsOpen&&!game.balanceRoomHeartsOpen) {
            text("GOLDEN CHEST ITEM HISTORY",205,220,22,Gold);
            const bool enabled=game.balancePreset.sourceChestPoolHistory;
            if(button(Action::ToggleChestPoolHistory,enabled?"NEW CHESTS: SOURCE HISTORY":"NEW CHESTS: PREVIOUS DRAWS",205,265,870,40,enabled))return Action::ToggleChestPoolHistory;
            if(game.run){const auto &pool=game.run->chestCollectiblePool;
                for(int row=0;row<4;++row){const int i=row>=2?row+7:row;const auto bit=uint16_t(1u<<i);
                    const std::string status=pool.removed&bit?" / REMOVED":pool.roomSeen&bit?" / USED IN THIS ROOM":" / ELIGIBLE";
                    text(std::string(i==0?"HANGER: ":i==1?"SCREW: ":i==9?"SQUEEZY: ":"LATCH KEY: ")+std::to_string(int(std::round(pool.remaining[size_t(i)]*100)))+"% WEIGHT"+status,205,308+25*row,18,Paper);
                }
            }
            text("Opening consumes a draw. Collecting excludes that item permanently.",205,410,14,Teal);
            text("Room entry clears temporary exclusions; retry starts fresh history.",205,432,14,Muted);
            if(button(Action::BalanceGoldenChestsTab,"BACK TO CHEST RULES",205,470,870,32))return Action::BalanceGoldenChestsTab;
        } else if(game.balanceGoldenChestsOpen&&game.balanceHangerOpen&&!game.balanceShopOpen&&!game.balancePropsOpen&&!game.balanceRoomHeartsOpen) {
            const auto &t=game.balancePreset.wireCoatHanger;
            text("WIRE COAT HANGER",205,220,22,Gold);
            if(button(Action::ToggleHangerAvailable,t.available?"CHEST ITEM: AVAILABLE":"CHEST ITEM: DISABLED",205,265,400,40,t.available))return Action::ToggleHangerAvailable;
            text("TEARS EFFECT: "+std::to_string(int(std::round(t.tearsStrength*100)))+"% / SOURCE 100%",205,340,20,Paper);
            if(button(Action::HangerDown,"- 5%",795,325,130,40))return Action::HangerDown;
            if(button(Action::HangerUp,"+ 5%",945,325,130,40))return Action::HangerUp;
            text("Availability affects newly created chests. Owned copies keep working.",205,390,14,Teal);
            text("Strength affects new shots; current firing wait and flying bullets stay fixed.",205,418,14,Muted);
            if(button(Action::BalanceGoldenChestsTab,"BACK TO CHEST RULES",205,455,400,40))return Action::BalanceGoldenChestsTab;
            if(button(Action::ResetHanger,"RESET HANGER",665,455,410,40))return Action::ResetHanger;
        } else if(game.balanceGoldenChestsOpen&&!game.balanceShopOpen&&!game.balancePropsOpen&&!game.balanceRoomHeartsOpen) {
            const auto &t=game.balancePreset.goldenChests;
            text("CHEST RULES",205,220,22,Gold);
            if(button(Action::BalanceHangerTab,"WIRE COAT HANGER",665,265,410,40))return Action::BalanceHangerTab;
            if(button(Action::ToggleGoldenChests,t.enabled?"GOLD: OPENING ON":"GOLD: OPENING OFF",205,265,400,40,t.enabled))return Action::ToggleGoldenChests;
            text("KEY COST: "+std::to_string(t.keyCost)+" / SOURCE 1",205,340,22,Paper);
            if(button(Action::GoldenChestCostDown,"- 1",795,325,130,40))return Action::GoldenChestCostDown;
            if(button(Action::GoldenChestCostUp,"+ 1",945,325,130,40))return Action::GoldenChestCostUp;
            if(button(Action::BalanceChestPoolTab,"ITEM POOL HISTORY",205,385,400,30))return Action::BalanceChestPoolTab;
            if(button(Action::BalanceSqueezyTab,"SQUEEZY",665,385,195,30))return Action::BalanceSqueezyTab;
            if(button(Action::BalanceLatchKeyTab,"LATCH KEY",880,385,195,30))return Action::BalanceLatchKeyTab;
            text("Gold keys open for free. Loot policy changes affect new chests.",205,418,14,Muted);
            if(button(Action::ToggleWoodenChestLoot,game.balancePreset.sourceWoodenChestLoot?"WOOD LOOT: SOURCE":"WOOD LOOT: PREVIOUS",665,455,410,40,game.balancePreset.sourceWoodenChestLoot))return Action::ToggleWoodenChestLoot;
            if(button(Action::ResetGoldenChests,"RESET GOLDEN CHESTS",205,455,400,40))return Action::ResetGoldenChests;
        } else if(game.balanceRoomHeartsOpen&&game.balanceSacrificeOpen) {
            const auto &t=game.balancePreset.sacrifice;
            text("SACRIFICE / FIRST TWO OFFERINGS",205,214,22,Gold);
            text("Source: one full heart; 50% chance of one penny.",205,249,14,Paper);
            if(button(Action::ToggleSacrificeRooms,game.balanceDraft.sourceSacrificeRooms?"ROOM: ON (APPLY)":"ROOM: OFF (APPLY)",205,280,420,35,game.balanceDraft.sourceSacrificeRooms))return Action::ToggleSacrificeRooms;
            if(button(Action::ToggleSacrifice,t.enabled?"OFFERINGS: ON":"OFFERINGS: OFF",655,280,420,35,t.enabled))return Action::ToggleSacrifice;
            text("COST: "+std::to_string(t.healthCost)+" HALF HEARTS"+(t.healthCost==2?"":" (TEST OVERRIDE)"),205,339,17,Paper);
            if(button(Action::SacrificeCostDown,"-1",820,327,100,35))return Action::SacrificeCostDown;
            if(button(Action::SacrificeCostUp,"+1",935,327,100,35))return Action::SacrificeCostUp;
            if(button(Action::ResetSacrifice,"RESET OFFERINGS",205,385,420,40))return Action::ResetSacrifice;
            if(button(Action::ApplyMapChanges,game.hasPendingMapChanges()?"APPLY MAP CHANGES":"MAP SETTINGS APPLIED",655,385,420,40,game.hasPendingMapChanges()))return Action::ApplyMapChanges;
            text("Cost/on-off edits apply on next contact; paid offerings stay fixed.",205,447,14,Teal);
            text("Later offerings and surrounding source props are still unfinished.",205,477,14,Muted);
        } else if(game.balanceRoomHeartsOpen&&game.balanceBeggarOpen&&game.balanceBeggarExplosionsOpen) {
            const auto &t=game.balancePreset.coinBeggar;
            text("COIN BEGGAR / DESTRUCTION",205,214,22,Gold);
            if(button(Action::BalanceBeggarTab,"DONATIONS",840,211,235,30))return Action::BalanceBeggarTab;
            text("Dynamite kills the traveler. Ordinary bullets do not.",205,258,15,Paper);
            if(button(Action::ToggleBeggarDestruction,t.destructible?"DESTRUCTION: ON":"DESTRUCTION: OFF",205,300,420,40,t.destructible))return Action::ToggleBeggarDestruction;
            if(button(Action::ToggleBeggarBlastRewards,t.blastRewards?"DROPS: ON":"DROPS: OFF",655,300,420,40,t.blastRewards))return Action::ToggleBeggarBlastRewards;
            const char *modes[]={"SOURCE DROPS","TEST: NOTHING","TEST: RED HEART","TEST: TWO PENNIES","TEST: TRINKET","TEST: PILL","TEST: WOODEN CHEST","TEST: GOLDEN CHEST","TEST: KEY","TEST: DYNAMITE"};
            if(button(Action::CycleBeggarBlastOutcome,modes[t.blastOutcome],205,365,420,40,t.blastOutcome!=0))return Action::CycleBeggarBlastOutcome;
            if(button(Action::ResetBeggarExplosions,"RESET DESTRUCTION",655,365,420,40))return Action::ResetBeggarExplosions;
            text("Edits affect the next explosion. Existing drops keep their identity.",205,440,14,Teal);
            text("Leave and return: the beggar stays gone and drops never repeat.",205,475,14,Muted);
        } else if(game.balanceRoomHeartsOpen&&game.balanceBeggarOpen) {
            const auto &t=game.balancePreset.coinBeggar;
            text("COIN BEGGAR",205,214,22,Gold);
            if(button(Action::BalanceBeggarExplosionsTab,"DESTRUCTION",840,211,235,30))return Action::BalanceBeggarExplosionsTab;
            text("Walk up to donate. Step away to stop. Gifts land beside the traveler.",205,249,14,Paper);
            if(button(Action::ToggleCoinBeggar,t.enabled?"DONATIONS: ON":"DONATIONS: OFF",205,280,300,35,t.enabled))return Action::ToggleCoinBeggar;
            text("COINS / DONATION: "+std::to_string(t.cost),205,339,17,Paper);
            if(button(Action::BeggarCostDown,"-1",540,327,70,35))return Action::BeggarCostDown;
            if(button(Action::BeggarCostUp,"+1",620,327,70,35))return Action::BeggarCostUp;
            text("ANIMATION: "+std::to_string(int(std::round(t.cycleSpeed*100)))+"%",205,386,17,Paper);
            if(button(Action::BeggarCycleDown,"-5%",540,374,70,35))return Action::BeggarCycleDown;
            if(button(Action::BeggarCycleUp,"+5%",620,374,70,35))return Action::BeggarCycleUp;
            const char *modes[]={"SOURCE","TEST: NOTHING","TEST: HEART","TEST: KEY","TEST: DYNAMITE","TEST: FOOD","TEST: CARD","TEST: ITEM POOL"};
            if(button(Action::CycleBeggarOutcome,modes[t.outcome],735,280,340,35,t.outcome!=0))return Action::CycleBeggarOutcome;
            if(button(Action::ResetCoinBeggar,"RESET COIN BEGGAR",735,374,340,35))return Action::ResetCoinBeggar;
            text("Edits apply to the next donation; an already paid cycle stays fixed.",205,440,14,Teal);
            text("Export / Load / Remember retain these controls for the next expedition.",205,475,13,Muted);
        } else if(game.balanceRoomHeartsOpen) {
            const int mode=game.balanceDraft.roomHeartLayouts;
            text("SOURCE ROOM LAYOUTS",205,184,22,Gold);
            text("Placed hearts, coins, keys and chests, plus rocks and combat.",205,221,14,Paper);
            if(button(Action::RoomHeartsOff,"OFF",205,250,150,40,mode==0))return Action::RoomHeartsOff;
            if(button(Action::RoomHeartsSource,"SOURCE LAYOUTS",375,250,300,40,mode==1))return Action::RoomHeartsSource;
            if(button(Action::RoomHeartsTest,"FULL + HALF TEST",695,250,380,40,mode==2))return Action::RoomHeartsTest;
            if(button(Action::ToggleSuperSecretRooms,game.balanceDraft.sourceSuperSecretRooms?"SUPER-SECRET ACCESS: ON":"SUPER-SECRET ACCESS: OFF",655,301,420,34,game.balanceDraft.sourceSuperSecretRooms))return Action::ToggleSuperSecretRooms;
            if(button(Action::ToggleSecretRooms,game.balanceDraft.sourceSecretRooms?"SECRET ACCESS: ON":"SECRET ACCESS: OFF",205,301,420,34,game.balanceDraft.sourceSecretRooms))return Action::ToggleSecretRooms;
            text("Secret entrances are hidden. Dynamite can uncover an old mine.",205,347,13,Muted);
            text("Opening floor only. Room-clear rewards keep their separate settings.",205,364,14,Teal);
            std::string locations;
            if(game.run)for(int i=0;i<game.run->arena.roomCount();++i) {
                if(!game.run->arena.roomShownOnMap(i))continue;
                if(!game.run->arena.rooms[size_t(i)].bombSpawns.empty()||!game.run->arena.rooms[size_t(i)].keySpawns.empty()||!game.run->arena.rooms[size_t(i)].coinSpawns.empty()||!game.run->arena.rooms[size_t(i)].chestSpawns.empty()||
                   std::any_of(game.run->heartPickups.begin(),game.run->heartPickups.end(),[&](const auto &h){return h.placedInLayout&&h.room==i;}))
                    locations+=(locations.empty()?"":", ")+std::to_string(i+1);
            }
            text(locations.empty()?"Current floor: no placed pickup rooms.":"Current floor: placed pickup room(s) "+locations,205,395,14,Paper);
            if(button(Action::ApplyMapChanges,game.hasPendingMapChanges()?"APPLY MAP CHANGES":"MAP SETTINGS APPLIED",205,427,420,40,game.hasPendingMapChanges()))return Action::ApplyMapChanges;
            if(button(Action::BalancePropsTab,"FIRE / POOP",655,427,420,40))return Action::BalancePropsTab;
            if(button(Action::BalanceBeggarTab,"COIN BEGGAR",655,476,420,30))return Action::BalanceBeggarTab;
            if(button(Action::BalanceSacrificeTab,"SACRIFICE",205,476,420,30))return Action::BalanceSacrificeTab;
        } else {
        const auto &p=game.balancePreset;
        text("ROOM-CLEAR REWARDS",205,184,22,Gold);
        if(button(Action::ToggleRedHeartRewards,p.redHeartClearRewards?"RED HEARTS: ON":"RED HEARTS: OFF",205,224,300,40))return Action::ToggleRedHeartRewards;
        if(button(Action::ToggleCoinRewards,p.coinClearRewards?"COINS: ON":"COINS: OFF",535,224,300,40))return Action::ToggleCoinRewards;
        if(button(Action::ToggleChestRewards,p.chestClearRewards?"CHESTS: ON":"CHESTS: OFF",855,224,220,40))return Action::ToggleChestRewards;
        text("Future clears/drops; initial piles change on floor regeneration. Existing pickups stay.",205,270,13,Teal);
        if(button(Action::ToggleKeyRewards,p.keyClearRewards?"KEYS: ON":"KEYS: OFF",945,284,130,40))return Action::ToggleKeyRewards;
        if(button(Action::ToggleBombRewards,p.bombClearRewards?"DYNAMITE: ON":"DYNAMITE: OFF",945,363,130,40))return Action::ToggleBombRewards;
        text("LUCK",205,300,18,Paper);text(decimal(p.playerLuck),400,290,28,Paper);
        if(button(Action::RewardLuckDown,"- 1",650,284,130,40))return Action::RewardLuckDown;
        if(button(Action::RewardLuckUp,"+ 1",795,284,130,40))return Action::RewardLuckUp;
        text("Luck affects future reward rolls (source range 0-10). Existing rolls stay fixed.",205,338,13,Muted);
        text("APPEAR SPEED",205,379,18,Paper);text(decimal(p.redHeartAppearanceSpeed)+"x",465,371,24,Paper);
        if(button(Action::HeartAppearanceDown,"- 0.05",650,363,130,40))return Action::HeartAppearanceDown;
        if(button(Action::HeartAppearanceUp,"+ 0.05",795,363,130,40))return Action::HeartAppearanceUp;
        text("New hearts only. Base: 1x; faster appearance makes them collectible sooner.",205,422,13,Teal);
        if(button(Action::BalanceGoldenChestsTab,"CHEST RULES",795,465,280,36))return Action::BalanceGoldenChestsTab;
        if(button(Action::ResetRewardLuck,"RESET LUCK",205,465,250,36))return Action::ResetRewardLuck;
        if(button(Action::ResetHeartAppearance,"RESET APPEAR SPEED",475,465,300,36))return Action::ResetHeartAppearance;
        const auto next=game.nextBalancePreset.value_or(BalancePreset{});
        text("Next: Luck "+decimal(next.playerLuck)+" / appear "+decimal(next.redHeartAppearanceSpeed)+"x",795,442,12,Teal);
        }
    } else if(game.balanceCombatOpen&&game.balanceDoorsOpen) {
        const auto cost=game.balancePreset.keyedDoorCost;
        text("KEYED DOORS",205,185,22,Gold);
        text("KEYS PER LOCK",205,242,18,Paper);
        text(cost==0?"FREE":std::to_string(cost),480,232,28,Paper);
        if(button(Action::DoorKeyCostDown,"- 1",795,224,130,40))return Action::DoorKeyCostDown;
        if(button(Action::DoorKeyCostUp,"+ 1",945,224,130,40))return Action::DoorKeyCostUp;
        text("Reference: 1 key. Other costs, including free, are testing overrides.",205,290,14,Teal);
        text("ROOM LOCK RULES",205,326,18,Paper);
        if(button(Action::ToggleSourceRoomLocks,game.balanceDraft.sourceRoomLocks?"SOURCE STAGE RULES":"LEGACY COMPARISON",575,312,500,36,game.balanceDraft.sourceRoomLocks))return Action::ToggleSourceRoomLocks;
        text("Source: first stage free; later shops / treasure rooms locked.",205,365,14,Paper);
        if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",205,389,320,36))return Action::ApplyMapChanges;
        text(game.hasPendingMapChanges()?"PENDING / RESETS THIS FLOOR":"MAP SETTINGS APPLIED",555,402,14,Muted);
        if(button(Action::ResetKeyedDoors,"RESET KEY COST",205,438,320,40))return Action::ResetKeyedDoors;
    } else if(game.balanceCombatOpen&&game.balanceBombsOpen) {
        const auto &t=game.balancePreset.inventoryBombs;
        text("ORDINARY DYNAMITE",205,185,22,Gold);
        const auto row=[&](const char *label,const std::string &value,float y,Action down,Action up,const char *step) {
            text(label,205,y+12,17,Paper);text(value,435,y+9,21,Paper);
            if(button(down,std::string("- ")+step,795,y,130,40))return down;
            if(button(up,std::string("+ ")+step,945,y,130,40))return up;
            return Action::None;
        };
        auto action=row("FUSE",decimal(t.fuseMultiplier*100)+"% / "+decimal(t.fuseSeconds())+"s",220,Action::BombFuseDown,Action::BombFuseUp,"5%");if(action!=Action::None)return action;
        action=row("BLAST SIZE",decimal(t.radiusMultiplier*100)+"%",272,Action::BombRadiusDown,Action::BombRadiusUp,"5%");if(action!=Action::None)return action;
        action=row("ENEMY DAMAGE",decimal(t.damage),324,Action::BombDamageDown,Action::BombDamageUp,"5");if(action!=Action::None)return action;
        action=row("SELF DAMAGE",(t.selfDamageHalfHearts<0?"AUTO / ":"")+decimal(float(t.selfDamage())*.5f)+" HEARTS",376,Action::BombSelfDamageDown,Action::BombSelfDamageUp,"0.5");if(action!=Action::None)return action;
        text("New charges only. Lit charges keep their selected settings.",205,429,14,Teal);
        if(button(Action::ToggleRockBlastShielding,t.rocksBlockBlast?"ROCK SHIELDING: ON":"ROCK SHIELDING: OFF",650,449,425,30))return Action::ToggleRockBlastShielding;
        text("Off: nearby plain rocks break together. Walls still block.",205,453,12,Muted);
        if(button(Action::ResetInventoryBombs,"RESET DYNAMITE",205,472,320,30))return Action::ResetInventoryBombs;
        text("Rock shielding: On restores the old rock-to-rock protection.",545,486,12,Teal);
    } else if(game.balanceCombatOpen) {
        const auto &p=game.balancePreset;
        text("DAMAGE AND ENEMY HEALTH",205,185,22,Gold);
        text("DAMAGE",205,238,18,Paper);text(decimal(p.playerDamage),450,230,28,Paper);
        if(button(Action::CombatDamageDown,"- 0.10",650,224,130,40))return Action::CombatDamageDown;
        if(button(Action::CombatDamageUp,"+ 0.10",795,224,130,40))return Action::CombatDamageUp;
        text("Reference 3.50. New attacks use edits; flying shots keep their damage.",205,278,14,Teal);
        text("REGULAR ENEMY HP",205,334,18,Paper);text(decimal(p.regularHealthMultiplier*100)+"%",450,326,28,Paper);
        if(button(Action::RegularHealthDown,"- 5%",650,320,130,40))return Action::RegularHealthDown;
        if(button(Action::RegularHealthUp,"+ 5%",795,320,130,40))return Action::RegularHealthUp;
        text("APPLIED to living enemies and new spawns; remaining HP fraction retained.",205,373,13,Teal);
        text("5 - 400%. Boss HP and player hearts stay unchanged.",205,397,13,Muted);
        if(game.run) {
            const auto &r=*game.run;
            const auto shot=primaryPlayerAttack(r,r.player.shotDamage,false);
            text("Ordinary damage with owned upgrades: "+decimal(shot.damage/CombatHealthUnitsPerSource),205,423,14,Paper);
            text("Gaper/Spider contact or Pooter shot: half a heart; hurt immunity retained.",205,446,13,Muted);
        }
        if(button(Action::ResetCombat,"RESET DAMAGE / HP",205,465,370,36))return Action::ResetCombat;
        const auto next=game.nextBalancePreset.value_or(BalancePreset{});
        text("Next: "+decimal(next.playerDamage)+" damage / "+decimal(next.regularHealthMultiplier*100)+"% HP",600,478,13,Teal);
    } else if(game.balanceEnemiesOpen&&game.balanceMonstroOpen&&game.balanceBossRewardOpen) {
        if(button(Action::BalanceMonstroTab,"< BOSS VALUES",205,175,240,28))return Action::BalanceMonstroTab;
        const auto &draft=game.balanceDraft;const auto &t=game.balancePreset.screw;
        if(button(Action::SelectBreakfastReward,"BREAKFAST",205,220,190,36,draft.bossRewardItem==25))return Action::SelectBreakfastReward;
        if(button(Action::SelectScrewReward,"SCREW",410,220,190,36,draft.bossRewardItem==255))return Action::SelectScrewReward;
        if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",870,220,205,36))return Action::ApplyMapChanges;
        text("SCREW EFFECT STRENGTH",205,268,13,Gold);
        const char *labels[]={"TEARS","SHOT SPEED"};const float values[]={t.tearsStrength,t.shotSpeedStrength};
        for(int i=0;i<2;++i) {
            const float y=290+i*64;const auto down=Action(int(Action::ScrewTearsDown)+i*2),up=Action(int(down)+1);
            text(labels[i],205,y+10,17,Paper);text(decimal(values[i]*100)+"%",485,y+7,24,Paper);
            if(button(down,"- 5%",760,y,130,38))return down;
            if(button(up,"+ 5%",905,y,130,38))return up;
        }
        text("Permanent passive. Effects stack per copy and apply to new shots.",205,415,13,Teal);
        text("Reward choice applies when you regenerate the floor. Range is retained.",205,442,13,Muted);
        if(button(Action::ResetScrew,"RESET SCREW EFFECTS",205,468,350,35))return Action::ResetScrew;
        text(game.hasPendingMapChanges()?"REWARD / MAP CHANGES PENDING":"REWARD / MAP SETTINGS APPLIED",585,480,13,Muted);
    } else if(game.balanceEnemiesOpen&&game.balanceMonstroOpen) {
        const auto &t=game.balancePreset.monstro;
        const bool duke=game.balanceDukeValues;const auto &d=game.balancePreset.duke;
        if(button(Action::CycleBossTuning,duke?"DUKE VALUES >":"MONSTRO VALUES >",205,175,240,28))return Action::CycleBossTuning;
        const auto &draft=game.balanceDraft;
        if(button(Action::SelectSeededBosses,"SEEDED",205,220,130,36,draft.seededBosses))return Action::SelectSeededBosses;
        if(button(Action::ToggleMonstro,"MONSTRO",350,220,155,36,!draft.seededBosses&&draft.monstro.enabled&&!draft.duke.enabled))return Action::ToggleMonstro;
        if(button(Action::ToggleDuke,"DUKE OF FLIES",520,220,190,36,!draft.seededBosses&&draft.duke.enabled))return Action::ToggleDuke;
        if(button(Action::SelectLegacyBoss,"FLOOR POOL",725,220,130,36,!draft.seededBosses&&!draft.monstro.enabled&&!draft.duke.enabled))return Action::SelectLegacyBoss;
        if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",870,220,205,36))return Action::ApplyMapChanges;
        if(game.run&&game.balancePreset.seededBosses) {
            const auto type=seededOpeningBossType(game.run->expedition.floorSeed(0));
            text(type==67?"THIS SEED: DUKE OF FLIES / OPENING FLOOR":"THIS SEED: MONSTRO / OPENING FLOOR",205,260,12,Teal);
        } else if(!draft.seededBosses&&!draft.monstro.enabled&&!draft.duke.enabled) {
            text("SUPPORTED FLOOR BOSSES / MONSTRO FALLBACK",205,260,12,Teal);
        }
        const char *labels[]={"HEALTH","MOVEMENT",duke?"FLY SPEED":"SHOT SPEED"};const float values[]={duke?d.health:t.health,duke?d.movement:t.movement,duke?d.flySpeed:t.shotSpeed};
        for(int i=0;i<3;++i) {
            const float y=277+i*54;const auto down=Action(int(Action::MonstroHealthDown)+i*2),up=Action(int(down)+1);
            text(labels[i],205,y+10,17,Paper);text(decimal(values[i]*100)+"%",485,y+7,24,Paper);
            if(button(down,"- 5%",760,y,130,38))return down;
            if(button(up,"+ 5%",905,y,130,38))return up;
        }
        text(duke?"Health keeps injury fraction. Movement and fly speed apply live.":"Health keeps damage taken proportionally. New volleys use new shot speed.",205,442,13,Teal);
        if(button(Action::ResetMonstro,"RESET BOSS VALUES",205,468,350,35))return Action::ResetMonstro;
        if(button(Action::BalanceBossRewardTab,game.balanceDraft.bossRewardItem==255?"REWARD: SCREW >":"REWARD: BREAKFAST >",585,468,490,35))return Action::BalanceBossRewardTab;
    } else if(game.balanceEnemiesOpen&&game.balanceAttackFlyOpen) {
        text("ATTACK FLY",205,185,22,Gold);
        text("MOVEMENT",205,248,18,Paper);
        text(decimal(game.balancePreset.attackFlyMovementMultiplier*100)+"%",490,240,28,Paper);
        if(button(Action::AttackFlyMovementDown,"- 5%",650,235,130,40))return Action::AttackFlyMovementDown;
        if(button(Action::AttackFlyMovementUp,"+ 5%",795,235,130,40))return Action::AttackFlyMovementUp;
        text("Ordinary room flies. 100% uses the accepted base-player scale.",205,310,14,Teal);
        text("10 - 200%. Applies at the next steering tick; momentum is retained.",205,350,14,Muted);
        text("Duke offspring and Full Fly have independent controls.",205,384,14,Muted);
        text("Mixed encounter: SOURCE ROOM LAYOUTS + PROPS, in compatible rooms.",205,422,13,Teal);
        if(button(Action::AttackFlyMovementReset,"RESET ATTACK FLY TO 100%",205,466,450,36))return Action::AttackFlyMovementReset;
        if(button(Action::BalanceFullFlyTab,"FULL FLY >",865,466,210,36))return Action::BalanceFullFlyTab;
    } else if(game.balanceEnemiesOpen&&game.balanceFrowningOpen) {
        text("FROWNING GAPER",205,185,22,Gold);
        text("MOVEMENT",205,248,18,Paper);
        text(decimal(game.balancePreset.frowningMovementMultiplier*100)+"%",490,240,28,Paper);
        if(button(Action::FrowningMovementDown,"- 5%",650,235,130,40))return Action::FrowningMovementDown;
        if(button(Action::FrowningMovementUp,"+ 5%",795,235,130,40))return Action::FrowningMovementUp;
        text("100%: about 45% of base player pace, rising to 54% after waking.",205,310,14,Teal);
        text("10 - 200%. Applies at the next steering tick.",205,350,14,Muted);
        text("Current momentum and awakening are retained. Ordinary Gaper is independent.",205,384,13,Muted);
        text("Recorded room uses SOURCE ROOM LAYOUTS + PROPS / Apply map changes.",205,422,13,Teal);
        if(button(Action::FrowningMovementReset,"RESET FROWNING TO 100%",205,466,450,36))return Action::FrowningMovementReset;
        if(button(Action::BalanceChasersTab,"GAPER / SPIDER >",805,466,270,36))return Action::BalanceChasersTab;
    } else if(game.balanceEnemiesOpen&&game.balanceRoundWormOpen) {
        const auto &t=game.balancePreset.roundWorm;
        text("ROUND WORM",205,185,22,Gold);
        const float values[]={t.cycleSpeed,t.shotSpeed};
        const char *labels[]={"CYCLE SPEED","SHOT SPEED"};
        for(int i=0;i<2;++i) {
            const float y=235+i*70;const auto down=Action(int(Action::RoundWormCycleDown)+i*2),up=Action(int(down)+1);
            text(labels[i],205,y+12,18,Paper);text(decimal(values[i]*100)+"%",490,y+7,26,Paper);
            if(button(down,"- 5%",650,y,130,40))return down;
            if(button(up,"+ 5%",795,y,130,40))return up;
        }
        text("10 - 200%. Cycle speed applies when the next phase begins.",205,380,14,Muted);
        text("Shot speed applies at emergence; current attacks retain their setting.",205,409,14,Muted);
        text("Recorded two-worm encounter uses SOURCE ROOM LAYOUTS / Apply map changes.",205,438,13,Teal);
        if(button(Action::ResetRoundWorm,"RESET ROUND WORM TO 100%",205,466,410,36))return Action::ResetRoundWorm;
        if(button(Action::BalanceFullFlyTab,"FULL FLY >",865,466,210,36))return Action::BalanceFullFlyTab;
    } else if(game.balanceEnemiesOpen&&game.balanceFullFlyOpen) {
        const auto &t=game.balancePreset.fullFly;
        text("FULL FLY",205,185,22,Gold);
        if(button(Action::BalanceAttackFlyTab,"ATTACK FLY >",865,348,210,28))return Action::BalanceAttackFlyTab;
        const float values[]={t.movement,t.shotSpeed};
        const char *labels[]={"MOVEMENT","DEATH SHOT SPEED"};
        for(int i=0;i<2;++i) {
            const float y=235+i*70;const auto down=Action(int(Action::FullFlyMovementDown)+i*2),up=Action(int(down)+1);
            text(labels[i],205,y+12,18,Paper);text(decimal(values[i]*100)+"%",490,y+7,26,Paper);
            if(button(down,"- 5%",650,y,130,40))return down;
            if(button(up,"+ 5%",795,y,130,40))return up;
        }
        text("10 - 200%. Movement applies at the next steering tick.",205,380,14,Muted);
        text("Six death shots use the setting at death; flying shots retain their speed.",205,409,14,Muted);
        text("Recorded two-fly encounter uses SOURCE ROOM LAYOUTS / Apply map changes.",205,438,13,Teal);
        if(button(Action::ResetFullFly,"RESET FULL FLY TO 100%",205,466,410,36))return Action::ResetFullFly;
        if(button(Action::BalanceRoundWormTab,"ROUND WORM >",865,466,210,36))return Action::BalanceRoundWormTab;
    } else if(game.balanceEnemiesOpen&&game.balancePooterOpen) {
        const auto &p=game.balancePreset;
        text("ORDINARY POOTER",205,185,22,Gold);
        const auto row=[&](const char *label,float value,float y,Action down,Action up){
            text(label,205,y+14,18,Paper);text(decimal(value*100)+"%",450,y+6,28,Paper);
            if(button(down,"- 5%",650,y,130,40))return down;
            if(button(up,"+ 5%",795,y,130,40))return up;
            return Action::None;
        };
        auto action=row("MOVEMENT",p.pooterMovementMultiplier,224,Action::PooterMovementDown,Action::PooterMovementUp);if(action!=Action::None)return action;
        action=row("SHOT SPEED",p.pooterShotSpeedMultiplier,288,Action::PooterShotDown,Action::PooterShotUp);if(action!=Action::None)return action;
        action=row("ATTACK DELAY",p.pooterAttackIntervalMultiplier,352,Action::PooterDelayDown,Action::PooterDelayUp);if(action!=Action::None)return action;
        text("Movement/shot speed: 10 - 200%. Delay: 25 - 200%; higher means longer waits.",205,408,13,Muted);
        bool pending=false;
        if(game.run)for(const auto &e:game.run->enemies)if(e.alive&&e.monster==monsterId(14)&&e.buzz) {
            const auto &r=*e.buzz;
            pending|=(r.attackFrame>=0&&std::abs(r.attackShotSpeed-7*Simulation::GaperMovementScale*30*p.pooterShotSpeedMultiplier)>.0001f)||
                     (e.cooldown>0&&r.attackIntervalMultiplier!=p.pooterAttackIntervalMultiplier);
        }
        text(pending?"PENDING for active attacks/waits; shot settings apply when the next attack starts.":
             "APPLIED for next attacks. Movement uses the next steering tick.",205,434,13,pending?Gold:Teal);
        if(button(Action::ResetPooter,"RESET POOTER TO 100%",205,465,370,36))return Action::ResetPooter;
        const auto next=game.nextBalancePreset.value_or(BalancePreset{});
        text("Next: "+decimal(next.pooterMovementMultiplier*100)+" / "+decimal(next.pooterShotSpeedMultiplier*100)+" / "+decimal(next.pooterAttackIntervalMultiplier*100)+"%",600,478,13,Teal);
    } else if(game.balanceEnemiesOpen) {
        text("ORDINARY GAPER",205,185,22,Gold);
        if(button(Action::BalanceFullFlyTab,"FULL FLY >",945,224,130,40))return Action::BalanceFullFlyTab;
        text("MOVEMENT",205,238,18,Paper);
        text(decimal(game.balancePreset.gaperMovementMultiplier*100)+"%",400,230,28,Paper);
        if(button(Action::GaperMovementDown,"- 5%",650,224,130,40))return Action::GaperMovementDown;
        if(button(Action::GaperMovementUp,"+ 5%",795,224,130,40))return Action::GaperMovementUp;
        text("100% reference: pursuit at about 38% of base player pace.",205,278,14,Teal);
        if(button(Action::BalanceFrowningTab,"FROWNING >",930,339,145,40))return Action::BalanceFrowningTab;
        text("ORDINARY SPIDER",205,309,22,Gold);
        text("BURST MOVEMENT",205,353,18,Paper);
        text(decimal(game.balancePreset.spiderMovementMultiplier*100)+"%",450,345,28,Paper);
        if(button(Action::SpiderMovementDown,"- 5%",650,339,130,40))return Action::SpiderMovementDown;
        if(button(Action::SpiderMovementUp,"+ 5%",795,339,130,40))return Action::SpiderMovementUp;
        text("10 - 200%. Next steering tick; momentum, burst targets and pause timing retained.",205,392,14,Muted);
        if(button(Action::GaperMovementReset,"RESET GAPER MOVEMENT TO 100%",205,423,490,36))return Action::GaperMovementReset;
        text("Next: Gaper "+decimal(game.nextBalancePreset?game.nextBalancePreset->gaperMovementMultiplier*100:100)+"%",720,435,14,Teal);
        if(button(Action::SpiderMovementReset,"RESET SPIDER MOVEMENT TO 100%",205,465,490,36))return Action::SpiderMovementReset;
        text("Next: Spider "+decimal(game.nextBalancePreset?game.nextBalancePreset->spiderMovementMultiplier*100:100)+"%",720,477,14,Teal);
    } else if(!game.balanceShootingOpen) {
        text("SPEED",205,181,18,Muted);text(decimal(game.balancePreset.playerSpeed),296,172,32,Paper);
        if(button(Action::SpeedDown,"- 0.10",405,169,118,45))return Action::SpeedDown;
        if(button(Action::SpeedUp,"+ 0.10",535,169,118,45))return Action::SpeedUp;
        if(button(Action::ResetBalance,"RESET SPEED TO 1.00",675,169,400,45))return Action::ResetBalance;
        text("DEFAULT ZOOM",205,229,14,Gold);text(decimal(game.balancePreset.defaultZoomPercent)+"%",380,225,20,Paper);
        if(button(Action::DefaultZoomDown,"- 1%",490,220,90,28))return Action::DefaultZoomDown;
        if(button(Action::DefaultZoomUp,"+ 1%",590,220,90,28))return Action::DefaultZoomUp;
        if(button(Action::DefaultZoomCurrent,"USE CURRENT",700,220,180,28))return Action::DefaultZoomCurrent;
        if(button(Action::DefaultZoomReset,"RESET 160%",895,220,180,28))return Action::DefaultZoomReset;
        text("ROOM SIZE",205,266,16,Gold);text(decimal(game.balanceDraft.roomSizeScale*100)+"%",330,263,20,Paper);
        if(button(Action::RoomSizeDown,"- 1%",475,253,118,38))return Action::RoomSizeDown;
        if(button(Action::RoomSizeUp,"+ 1%",610,253,118,38))return Action::RoomSizeUp;
        text("75 - 150% / fine canyon sizing",750,265,13,Muted);
        const auto [minimum,maximum]=game.roomSizeRange();
        text("MIN "+std::to_string(minimum*2)+" TILES",205,310,14,Paper);
        if(button(Action::RoomMinDown,"-",355,299,44,34))return Action::RoomMinDown;
        if(button(Action::RoomMinUp,"+",407,299,44,34))return Action::RoomMinUp;
        text("MAX "+std::to_string(maximum*2)+" TILES",495,310,14,Paper);
        if(button(Action::RoomMaxDown,"-",645,299,44,34))return Action::RoomMaxDown;
        if(button(Action::RoomMaxUp,"+",697,299,44,34))return Action::RoomMaxUp;
        if(button(Action::RoomRangeAuto,"AUTO RANGE",795,299,280,34))return Action::RoomRangeAuto;
        text("ROUTE LENGTH",205,353,16,Gold);text(decimal(game.balanceDraft.routeLengthScale*100)+"%",380,350,20,Paper);
        if(button(Action::RouteLengthDown,"- 1%",540,342,118,34))return Action::RouteLengthDown;
        if(button(Action::RouteLengthUp,"+ 1%",675,342,118,34))return Action::RouteLengthUp;
        text("25 - 200% / width unchanged",810,353,12,Muted);
        if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",205,389,350,40))return Action::ApplyMapChanges;
        text(game.hasPendingMapChanges()?"PENDING / map has not changed":"APPLIED / no pending map changes",585,402,15,
             game.hasPendingMapChanges()?Gold:Teal);
        text(game.run?"Apply regenerates this floor for testing: encounters/pickups reset; player/build retained.":
                     "Apply saves map settings before generation. Range is before room size %.",205,441,12,Muted);
        if(button(Action::ToggleSourceCombatRoom,game.balanceDraft.sourceCombatRoom?"SOURCE COMBAT ROOM: ON":"SOURCE COMBAT ROOM: OFF",205,462,380,34))return Action::ToggleSourceCombatRoom;
        if(button(Action::ToggleSourceFloorContents,game.balanceDraft.sourceFloorContents?"WHOLE ROOM CONTENTS: ON":"WHOLE ROOM CONTENTS: OFF",610,462,465,34))return Action::ToggleSourceFloorContents;
    } else if(game.balancePillsOpen&&game.balanceTemperanceOpen) {
        const auto &t=game.balancePreset.temperance;
        text("TEMPERANCE / BLOOD",205,182,22,Gold);
        if(button(Action::BalanceBloodExplosionsTab,"EXPLOSIONS",740,169,190,40,game.balanceBloodExplosionsOpen))return Action::BalanceBloodExplosionsTab;
        if(button(Action::BalancePillsTab,"BACK",945,169,130,40))return Action::BalancePillsTab;
        text("One shared card / pill slot. Touch the machine to donate; step away to stop.",205,218,13,Muted);
        const auto row=[&](const char *name,std::string value,float y,Action down,Action up,const char *step){
            text(name,205,y+12,17,Gold);text(value,570,y+9,20,Paper);
            if(button(down,std::string("- ")+step,760,y,130,36))return down;
            if(button(up,std::string("+ ")+step,905,y,130,36))return up;
            return Action::None;
        };
        Action a=Action::None;
        if(game.balanceBloodExplosionsOpen) {
            const auto &bomb=game.balancePreset.bloodExplosions;
            if(button(Action::ToggleBloodDestruction,bomb.destructible?"DESTRUCTION: ON":"DESTRUCTION: OFF",205,258,400,40))return Action::ToggleBloodDestruction;
            if(button(Action::ToggleBloodExplosionRewards,bomb.rewards?"DROPS: ON":"DROPS: OFF",635,258,400,40))return Action::ToggleBloodExplosionRewards;
            const char *modes[]={"SOURCE ROLLS","TEST: NOTHING","TEST: FULL RED HEART","TEST: TWO PENNIES"};
            if(button(Action::CycleBloodExplosionOutcome,modes[bomb.outcome],205,325,830,40))return Action::CycleBloodExplosionOutcome;
            text("Bombing can release hearts or coins. It does not award Blood Bag or IV Bag.",205,391,13,Muted);
            text("Future blasts only. Current drops stay fixed; broken machines stay broken.",205,420,13,Muted);
        } else if(!game.balanceBloodRewardsOpen) {
            a=row("CARD PRICE",std::to_string(t.cardPrice)+" COINS",242,Action::CardPriceDown,Action::CardPriceUp,"1");if(a!=Action::None)return a;
            a=row("DONATION COST",std::to_string(t.healthCost)+" HALF-HEARTS",294,Action::BloodCostDown,Action::BloodCostUp,"1");if(a!=Action::None)return a;
            a=row("CYCLE SPEED",decimal(t.cycleSpeed*100)+"%",346,Action::BloodCycleDown,Action::BloodCycleUp,"5%");if(a!=Action::None)return a;
            a=row("BREAK CHANCE",decimal(t.breakScale*100)+"%",398,Action::BloodBreakDown,Action::BloodBreakUp,"5%");if(a!=Action::None)return a;
        }else {
            a=row("COIN PAYOUT",decimal(t.payoutScale*100)+"%",242,Action::BloodPayoutDown,Action::BloodPayoutUp,"5%");if(a!=Action::None)return a;
            a=row("BLOOD BAG SPEED",decimal(t.bloodBagStrength*100)+"%",294,Action::BloodBagDown,Action::BloodBagUp,"5%");if(a!=Action::None)return a;
            a=row("IV BAG COOLDOWN",decimal(t.ivCooldown)+" s",346,Action::IvCooldownDown,Action::IvCooldownUp,"0.05 s");if(a!=Action::None)return a;
            const char *modes[]={"OUTCOME: SOURCE ROLLS","TEST: COINS ONLY","TEST: BREAK / BLOOD BAG","TEST: BREAK / IV BAG"};
            if(button(Action::CycleBloodOutcome,modes[t.outcome],205,398,830,36))return Action::CycleBloodOutcome;
        }
        if(game.balanceBloodExplosionsOpen) {
            if(button(Action::BalanceTemperanceTab,"MACHINE SETTINGS",205,465,350,36))return Action::BalanceTemperanceTab;
            if(button(Action::ResetBloodExplosions,"RESET EXPLOSIONS",685,465,350,36))return Action::ResetBloodExplosions;
        } else {
        if(button(Action::BalanceBloodRewardsTab,game.balanceBloodRewardsOpen?"MACHINE SETTINGS":"REWARDS / TESTING",205,465,350,36))return Action::BalanceBloodRewardsTab;
        if(button(Action::ResetTemperance,"RESET TEMPERANCE",685,465,350,36))return Action::ResetTemperance;
        }
    } else if(game.balancePillsOpen) {
        const auto &t=game.balancePreset.pills;
        text("PILLS / MOM'S COIN PURSE",205,182,22,Gold);
        if(button(Action::BalanceTemperanceTab,"TEMPERANCE",740,169,190,40))return Action::BalanceTemperanceTab;
        if(button(Action::BalanceShootingTab,"BACK",945,169,130,40))return Action::BalanceShootingTab;
        text("Health and stat pills. Hold one; use it to reveal its color for this expedition.",205,218,13,Muted);
        text("PILLS PER PURSE",205,250,18,Gold);text(std::to_string(t.purseCount),560,247,22,Paper);
        if(button(Action::PurseCountDown,"- 1",760,238,130,40))return Action::PurseCountDown;
        if(button(Action::PurseCountUp,"+ 1",905,238,130,40))return Action::PurseCountUp;
        text("STAT EFFECT STRENGTH",205,303,18,Gold);text(decimal(t.statStrength*100)+"%",560,300,22,Paper);
        if(button(Action::PillStrengthDown,"- 5%",760,291,130,40))return Action::PillStrengthDown;
        if(button(Action::PillStrengthUp,"+ 5%",905,291,130,40))return Action::PillStrengthUp;
        if(button(Action::CyclePillBinding,std::string(t.useKey())+" USE / "+t.dropKey()+" DROP / CHANGE",205,354,475,40))return Action::CyclePillBinding;
        text("Walk away after dropping to rearm pickup.",705,369,12,Muted);
        if(game.run){const auto s=game.run->effectivePlayerStats();
            text("SPEED "+decimal(s.speed)+" / TEARS "+decimal(s.tearsPerSecond)+" / SHOT "+decimal(s.shotSpeed),205,416,15,Teal);
            text("RANGE "+decimal(s.rangeTiles)+" / LUCK "+decimal(s.luck),205,440,15,Teal);}
        if(button(Action::ResetPills,"RESET PILL SETTINGS",205,469,350,36))return Action::ResetPills;
        text("Purse count: next purchase. Strength: consumed stat effects, live.",585,480,12,Muted);
    } else if(game.balanceTrinketOpen) {
        text("TRINKETS",205,182,22,Gold);
        if(button(Action::BalanceTreasureTab,"TREASURE",945,169,130,40))return Action::BalanceTreasureTab;
        const auto &t=game.balancePreset.trinkets;
        text("Cancer +1 tear/s / Whip Worm +0.5 Shot Speed; Range stays independent.",205,218,13,Muted);
        text("CANCER STRENGTH",205,250,18,Gold);text(decimal(t.cancerStrength*100)+"%",495,247,22,Paper);
        if(button(Action::CancerDown,"- 5%",760,238,130,40))return Action::CancerDown;
        if(button(Action::CancerUp,"+ 5%",905,238,130,40))return Action::CancerUp;
        text("WHIP WORM STRENGTH",205,303,18,Gold);text(decimal(t.whipStrength*100)+"%",560,300,22,Paper);
        if(button(Action::WhipDown,"- 5%",760,291,130,40))return Action::WhipDown;
        if(button(Action::WhipUp,"+ 5%",905,291,130,40))return Action::WhipUp;
        if(button(Action::ToggleTrinketRewards,t.clearRewards?"CLEAR REWARDS: ON":"CLEAR REWARDS: OFF",205,354,350,40))return Action::ToggleTrinketRewards;
        text("Rare trinket outcome; Cancer / Whip Worm pool.",585,369,14,Muted);
        if(button(Action::CycleTrinketBinding,std::string("DROP KEY: ")+t.keyName()+" / CHANGE",205,407,350,40))return Action::CycleTrinketBinding;
        text("Drop, walk away, then return to collect.",585,421,14,Muted);
        if(button(Action::ResetTrinkets,"RESET TRINKET SETTINGS",205,459,350,36))return Action::ResetTrinkets;
        if(game.run)text(std::string(game.run->heldTrinket?trinketName(*game.run->heldTrinket):"EMPTY SLOT")+" / SHOT SPEED "+decimal(game.run->effectivePlayerStats().shotSpeed),585,470,14,Teal);
    } else if(game.balanceActiveOpen&&game.balanceBookOpen) {
        text("ACTIVE / BOOK OF SHADOWS",205,182,22,Gold);
        if(button(Action::BalanceActiveTab,"YUM HEART",710,169,220,40))return Action::BalanceActiveTab;
        if(button(Action::BalanceTreasureTab,"TREASURE",945,169,130,40))return Action::BalanceTreasureTab;
        const auto &t=game.balancePreset.bookOfShadows;
        text("PROTECTION",205,250,18,Gold);text(decimal(t.duration)+" SECONDS",460,250,22,Paper);
        if(button(Action::BookDurationDown,"- 0.5s",760,238,130,40))return Action::BookDurationDown;
        if(button(Action::BookDurationUp,"+ 0.5s",905,238,130,40))return Action::BookDurationUp;
        text("CHARGE / COMBAT CLEAR",205,313,18,Gold);text(std::to_string(t.recharge),590,313,22,Paper);
        if(button(Action::BookRechargeDown,"- 1",760,301,130,40))return Action::BookRechargeDown;
        if(button(Action::BookRechargeUp,"+ 1",905,301,130,40))return Action::BookRechargeUp;
        if(button(Action::CycleActiveBinding,std::string("USE KEY: ")+game.balancePreset.yumHeart.keyName()+" / CHANGE",205,364,350,40))return Action::CycleActiveBinding;
        text("One use action for your held active item.",585,378,14,Muted);
        text("Reference: 10 seconds; three charges. Dodge stays independent.",205,427,14,Muted);
        if(button(Action::ResetBook,"RESET BOOK SETTINGS",205,453,350,40))return Action::ResetBook;
        text("Edits apply on next use / future first combat clears.",585,468,13,Teal);
    } else if(game.balanceActiveOpen) {
        text("ACTIVE / YUM HEART",205,182,22,Gold);
        if(button(Action::BalanceBookTab,"BOOK OF SHADOWS",650,169,280,40))return Action::BalanceBookTab;
        if(button(Action::BalanceTreasureTab,"TREASURE",945,169,130,40))return Action::BalanceTreasureTab;
        const auto &t=game.balancePreset.yumHeart;
        text("HEALING",205,250,18,Gold);text(std::to_string(t.healing)+" HALF-HEARTS",460,250,22,Paper);
        if(button(Action::YumHealingDown,"- 1",760,238,130,40))return Action::YumHealingDown;
        if(button(Action::YumHealingUp,"+ 1",905,238,130,40))return Action::YumHealingUp;
        text("CHARGE / COMBAT CLEAR",205,313,18,Gold);text(std::to_string(t.recharge),590,313,22,Paper);
        if(button(Action::YumRechargeDown,"- 1",760,301,130,40))return Action::YumRechargeDown;
        if(button(Action::YumRechargeUp,"+ 1",905,301,130,40))return Action::YumRechargeUp;
        if(button(Action::CycleActiveBinding,std::string("USE KEY: ")+t.keyName()+" / CHANGE",205,364,350,40))return Action::CycleActiveBinding;
        text("Four charges per use, including at full health.",585,378,14,Muted);
        text("Reference: heals 2 half-hearts; +1 charge per first combat clear.",205,427,14,Muted);
        if(button(Action::ResetYumHeart,"RESET ACTIVE SETTINGS",205,453,350,40))return Action::ResetYumHeart;
        text("Charge is expedition state; presets never refill it.",585,468,13,Teal);
    } else if(game.balanceFamiliarOpen&&game.balanceHaloOpen) {
        text("FAMILIAR / HALO OF FLIES",205,182,22,Gold);
        if(button(Action::BalanceFamiliarTab,"BROTHER BOBBY",710,169,220,40))return Action::BalanceFamiliarTab;
        if(button(Action::BalanceTreasureTab,"TREASURE",945,169,130,40))return Action::BalanceTreasureTab;
        const auto &t=game.balancePreset.haloOfFlies;
        const std::array<float,3> values{t.orbitSpeed,t.orbitRadius,t.contactRadius};
        const std::array<const char *,3> labels{"ORBIT SPEED","ORBIT SIZE","CONTACT SIZE"};
        for(int i=0;i<3;++i) {
            const float y=240+i*60;const auto down=Action(int(Action::HaloSpeedDown)+i*2),up=Action(int(down)+1);
            text(labels[size_t(i)],205,y+12,18,Gold);text(decimal(values[size_t(i)]*100)+"%",495,y+7,22,Paper);
            if(button(down,"- 5%",650,y,130,40))return down;
            if(button(up,"+ 5%",795,y,130,40))return up;
        }
        text("Two protective flies per copy, up to ten. Contact kills fly enemies.",205,423,14,Muted);
        if(button(Action::ResetHalo,"RESET HALO",205,453,290,40))return Action::ResetHalo;
        text("FLIES "+std::to_string(game.run?game.run->haloFlies.size():0)+" / gaps between flies still let shots through",515,468,13,Teal);
    } else if(game.balanceFamiliarOpen) {
        text("FAMILIAR / BROTHER BOBBY",205,182,22,Gold);
        if(button(Action::BalanceHaloTab,"HALO OF FLIES",710,169,220,40))return Action::BalanceHaloTab;
        if(button(Action::BalanceTreasureTab,"TREASURE",945,169,130,40))return Action::BalanceTreasureTab;
        const auto &t=game.balancePreset.brotherBobby;
        const std::array<float,4> values{t.movement,t.interval,t.damage,t.shotSpeed};
        const std::array<const char *,4> labels{"FOLLOW SPEED","SHOT INTERVAL","SHOT DAMAGE","SHOT SPEED"};
        for(int i=0;i<4;++i) {
            const float y=240+i*51;const auto down=Action(int(Action::BobbyMovementDown)+i*2),up=Action(int(down)+1);
            text(labels[size_t(i)],205,y+12,18,Gold);text(decimal(values[size_t(i)]*100)+"%",495,y+7,22,Paper);
            if(button(down,"- 5%",650,y,130,40))return down;
            if(button(up,"+ 5%",795,y,130,40))return up;
        }
        if(button(Action::ResetBrotherBobby,"RESET FAMILIAR",205,453,290,40))return Action::ResetBrotherBobby;
        text("Owned "+std::to_string(game.run?game.run->itemStacks({"isaac",ItemKind::Collectible,8}):0)+" / own shots; unaffected by player weapon upgrades",515,468,13,Teal);
    } else if(game.balanceTreasureOpen&&game.balanceMomsEyeOpen) {
        text("MOM'S EYE",205,182,22,Gold);
        text("CHANCE MULTIPLIER",205,245,18,Gold);
        text(decimal(game.balancePreset.momsEyeChanceMultiplier*100)+"%",485,240,24,Paper);
        if(button(Action::MomsEyeChanceDown,"- 5%",760,235,130,40))return Action::MomsEyeChanceDown;
        if(button(Action::MomsEyeChanceUp,"+ 5%",905,235,130,40))return Action::MomsEyeChanceUp;
        text("LUCK",205,320,18,Gold);text(decimal(game.balancePreset.playerLuck),485,315,24,Paper);
        if(button(Action::RewardLuckDown,"- 1",760,310,130,40))return Action::RewardLuckDown;
        if(button(Action::RewardLuckUp,"+ 1",905,310,130,40))return Action::RewardLuckUp;
        const float chance=std::clamp((.5f+.1f*game.balancePreset.playerLuck)*game.balancePreset.momsEyeChanceMultiplier,0.f,1.f);
        text("BACKWARD SHOT CHANCE "+decimal(chance*100)+"% / NEXT VOLLEY",205,382,16,Teal);
        text("One extra shot on success. Extra copies do not stack. Aim and cadence stay unchanged.",205,416,13,Paper);
        if(button(Action::ResetMomsEye,"RESET CHANCE",205,468,350,35))return Action::ResetMomsEye;
        if(button(Action::BalanceTreasureTab,"BACK TO TREASURE",585,468,490,35))return Action::BalanceTreasureTab;
    } else if(game.balanceTreasureOpen) {
        text("TREASURE",205,182,22,Gold);
        if(button(Action::BalanceMomsEyeTab,"MOM'S EYE",365,169,170,40))return Action::BalanceMomsEyeTab;
        if(button(Action::BalanceTrinketTab,"TRINKETS",545,169,170,40))return Action::BalanceTrinketTab;
        if(button(Action::BalanceActiveTab,"ACTIVES",725,169,170,40))return Action::BalanceActiveTab;
        if(button(Action::BalanceFamiliarTab,"FAMILIARS",905,169,170,40))return Action::BalanceFamiliarTab;
        text("One upgrade per opening-floor treasure pedestal. Touch it to collect once.",205,220,14,Paper);
        if(button(Action::ToggleTreasureUpgrade,game.balanceDraft.sourceTreasureUpgrade?"COLLECTIBLE PEDESTAL":"LEGACY RELIC CHOICES",205,252,490,40,game.balanceDraft.sourceTreasureUpgrade))return Action::ToggleTreasureUpgrade;
        const int treasurePool=game.balanceDraft.treasureCollectiblePool;
        if(button(Action::CycleTreasureCollectiblePool,treasurePool==1?"POOL: SEVEN ITEMS":treasurePool==7?"RECORDED: MOM'S EYE":treasurePool==6?"TEST: BOOK OF SHADOWS":treasurePool==5?"TEST: HALO OF FLIES":treasurePool==4?"TEST: YUM HEART":treasurePool==3?"TEST: BROTHER BOBBY":treasurePool==2?"TEST: CRICKET'S HEAD":"TEST: SAD ONION",720,252,355,40))return Action::CycleTreasureCollectiblePool;
        text("SAD ONION STRENGTH",205,324,18,Gold);
        text(decimal(game.balancePreset.sadOnionStrength*100)+"%",470,319,24,Paper);
        if(button(Action::SadOnionDown,"- 5%",650,310,130,40))return Action::SadOnionDown;
        if(button(Action::SadOnionUp,"+ 5%",795,310,130,40))return Action::SadOnionUp;
        text("Live owned effects. Flying shots keep their settings.",205,357,14,Muted);
        if(button(Action::ResetSadOnion,"RESET",940,310,135,40))return Action::ResetSadOnion;
        if(game.run)text("OWNED "+std::to_string(game.run->itemStacks({"isaac",ItemKind::Collectible,1}))+" / NEXT VOLLEY "+decimal(1/primaryCadence(*game.run))+" /s",720,357,14,Teal);
        if(button(Action::ApplyMapChanges,"APPLY MAP CHANGES",205,441,350,40))return Action::ApplyMapChanges;
        text(game.hasPendingMapChanges()?"PENDING / resets floor rewards; keeps build":"APPLIED / no pending map changes",580,452,13,game.hasPendingMapChanges()?Gold:Teal);
        text("CRICKET STRENGTH",205,393,18,Gold);text(decimal(game.balancePreset.cricketHeadStrength*100)+"%",470,388,24,Paper);
        if(button(Action::CricketHeadDown,"- 5%",650,379,130,40))return Action::CricketHeadDown;
        if(button(Action::CricketHeadUp,"+ 5%",795,379,130,40))return Action::CricketHeadUp;
        if(button(Action::ResetCricketHead,"RESET",940,379,135,40))return Action::ResetCricketHead;
        if(game.run)text("OWNED "+std::to_string(game.run->itemStacks({"isaac",ItemKind::Collectible,4}))+" / DAMAGE "+decimal(game.run->effectivePlayerStats().damage)+" / affects new shots",205,424,13,Teal);
    } else {
        const auto &preset=game.balancePreset;
        if(button(Action::BalanceTreasureTab,"TREASURE",945,169,130,40))return Action::BalanceTreasureTab;
        text("TEARS",205,183,18,Gold);text(decimal(preset.tearsPerSecond)+" /s",400,174,28,Paper);
        if(button(Action::TearsDown,"- 0.10",650,169,130,40))return Action::TearsDown;
        if(button(Action::TearsUp,"+ 0.10",795,169,130,40))return Action::TearsUp;
        text("More shots per second. Reference 2.73 / editor range 0.10 - 10.00.",205,220,14,Muted);
        if(button(Action::BalancePillsTab,"PILLS",945,248,130,40))return Action::BalancePillsTab;
        text("SHOT SPEED",205,262,18,Gold);text(decimal(preset.shotSpeed),400,253,28,Paper);
        if(button(Action::ShotSpeedDown,"- 0.05",650,248,130,40))return Action::ShotSpeedDown;
        if(button(Action::ShotSpeedUp,"+ 0.05",795,248,130,40))return Action::ShotSpeedUp;
        text("Faster travel, same reach. Reference 1.00 / editor range 0.10 - 3.00.",205,299,14,Muted);
        text("RANGE",205,341,18,Gold);text(decimal(preset.rangeTiles)+" tiles",400,332,28,Paper);
        if(button(Action::RangeDown,"- 0.25",650,327,130,40))return Action::RangeDown;
        if(button(Action::RangeUp,"+ 0.25",795,327,130,40))return Action::RangeUp;
        text("Farther travel, same speed. Reference 6.50 / editor range 0.50 - 20.00.",205,378,14,Muted);
        text("New shots use edits. Current firing wait finishes; shots already flying keep their settings.",205,400,12,Muted);
        if(button(Action::ResetShooting,"RESET SHOOTING BASE",205,423,350,36))return Action::ResetShooting;
        if(game.run) {
            const auto &run=*game.run;const auto shot=primaryPlayerAttack(run,run.player.shotDamage,run.player.nextRound==6);
            const auto base=AcceptedPlayerShooting.resolve(SourcePlayerStats{});
            text("Next volley: "+decimal(1/primaryCadence(run))+" /s  |  "+std::to_string(primaryPellets(run))+" projectile(s)",585,434,14,Teal);
            text("With upgrades: Shot Speed "+decimal(shot.speed/base.launchSpeed)+" / Range "+decimal(shot.maxDistance/base.reach*6.5f)+
                 " tiles (adapted) / Damage "+decimal(shot.damage),205,472,13,Paper);
        }
        text(game.hasPendingMapChanges()?"Map draft still pending on the MAP / MOVEMENT / VIEW tab.":
             "Base settings shown above. Owned upgrades continue to apply.",205,492,12,Muted);
    }
    text("PRESET FILE / JSON / PLAYER + SHOOTING + ENEMIES + VIEW + MAP",205,507,12,Gold);
    auto path=game.balanceFile;
    if(path.size()>98)path="..."+path.substr(path.size()-95);
    if(button(Action::EditBalancePath,path.empty()?"Click to enter a preset path":path,205,525,870,34,game.balancePathEditing))
        return Action::EditBalancePath;
    text(game.balancePathEditing?"Editing: Ctrl+A clear / Ctrl+V paste / Ctrl+C copy / Enter done / Esc cancel":"Click the path to edit it. Export and Load use this file.",205,566,12,Muted);
    if(button(Action::ExportBalance,"EXPORT",205,586,260,38))return Action::ExportBalance;
    if(button(Action::LoadBalance,"LOAD PRESET",480,586,260,38))return Action::LoadBalance;
    if(button(Action::RememberBalance,"USE NEXT EXPEDITION",755,586,320,38))return Action::RememberBalance;
    text("Next expedition: Speed "+decimal(game.nextBalancePreset?game.nextBalancePreset->playerSpeed:1)+
         " / rooms "+decimal((game.nextBalancePreset?game.nextBalancePreset->roomSizeScale:1)*100)+"%"+
         " / routes "+decimal((game.nextBalancePreset?game.nextBalancePreset->routeLengthScale:1)*100)+"%"+
         " / zoom "+decimal(game.nextBalancePreset?game.nextBalancePreset->defaultZoomPercent:BalancePreset::ReferenceZoom)+"%"+
         (game.nextBalancePreset?" / remembered":" / default"),205,640,12,Teal);
    const auto remembered=game.nextBalancePreset.value_or(BalancePreset{});
    text("Next shooting: Tears "+decimal(remembered.tearsPerSecond)+" / Shot Speed "+decimal(remembered.shotSpeed)+
         " / Range "+decimal(remembered.rangeTiles)+" tiles",205,657,12,Teal);
    wrap(game.error.empty()?game.balanceNotice:game.error,205,682,870,14,game.error.empty()?Paper:Rust);
    text("Source movement and full first-floor parity are still pending.",205,731,12,Muted);
    if(button(Action::CloseBalance,"BACK [ESC]",790,718,285,34,true))return Action::CloseBalance;
    return Action::None;
}
Action Renderer::exhibitionPanel(const Game &game) {
    if(game.run)drawWorld(*game.run,game.camera,false,0,game.deathTime,0,false,
                          game.canyonDust.visible.value_or(0.),game.canyonSceneTime);
    panel(0,0,1280,800,{12,15,19,220});
    text("ROUGHSHOD",80,64,76,Paper);
    if(game.canyonExpedition()) {
        const int floor=game.run?game.run->floor:game.lastSummary.floor;
        const int total=game.run?game.run->expedition.floorCount:game.lastSummary.floorCount;
        text("CANYON EXPEDITION   /   FLOOR "+std::to_string(floor+1)+" OF "+std::to_string(total)+
             "   /   SEED "+game.exhibition->seed,84,156,18,Gold,1100);
    } else text(game.shortDevelopment()?"SHORT DEVELOPMENT / GDS BASE":"GDS PRAGUE / PLAYABLE PREVIEW",84,156,18,Gold);
    Action action=Action::None;
    const auto soundLabel=game.audioStatus==AudioStatus::Disabled?"AUDIO DISABLED AT LAUNCH":
        game.audioStatus==AudioStatus::Unavailable?"AUDIO DEVICE UNAVAILABLE":
        game.audioSettings.muted?"SOUND OFF / TURN ON":"SOUND ON / MUTE";
    const auto choose=[&](Action a,const char *label,float y,bool primary=false) {
        if(button(a,label,84,y,470,52,primary))action=a;
    };
    const auto &demo=*game.exhibition;
    if(game.controlsOpen) {
        text("MAKE YOURSELF AT HOME",84,230,30,Paper);
        const std::array<std::pair<const char *,const char *>,10> rows{{
            {"W A S D","Move"},{"RIGHT MOUSE","Shoot toward the cursor"},
            {"ARROW KEYS","Alternative firing / combine for diagonals"},
            {"SPACE","Dodge"},{"Q","Place dynamite"},{"E / ENTER","Interact / use the exit"},
            {"LEFT MOUSE","Click ground to walk / an enemy to shoot"},
            {"TAB","Inspect your collected items"},{"MOUSE WHEEL","Zoom"},{"ESC","Pause / return"}
        }};
        float y=290;
        for(const auto &[key,meaning]:rows){text(key,84,y,17,Gold);text(meaning,365,y,17,Paper);y+=32;}
        choose(Action::CloseControls,"BACK",660,true);
    } else if(demo.confirmRestart) {
        text("START A NEW VISITOR?",84,245,34,Paper);
        wrap("This ends the current attempt and restores the starting setup.",84,310,900,23,Muted);
        choose(Action::ExhibitionCancel,"KEEP THIS RUN",425,true);
        choose(Action::ExhibitionTitle,"RESET TO TITLE",495);
    } else if(demo.title) {
        text("ONE CANYON. ONE BOSS.",84,235,32,Paper);
        wrap("Explore, find an upgrade and fight your way to the exit.",84,296,465,23,Muted);
        choose(Action::ExhibitionPlay,"PLAY  [ENTER]",420,true);
        choose(Action::Controls,"ALL CONTROLS",488);
        choose(Action::AudioMute,soundLabel,556);
        choose(Action::ExhibitionFullscreen,"TOGGLE FULLSCREEN",624);
        choose(Action::ExhibitionTrailer,"PLAY TRAILER",692);
        panel(650,230,550,450,Panel);
        text("YOUR FIRST STEPS",680,260,26,Gold);
        const std::array<std::pair<const char *,const char *>,4> steps{{
            {"WASD","MOVE"},{"RIGHT MOUSE","SHOOT"},
            {"SPACE","DODGE"},{"Q","PLACE DYNAMITE"}
        }};
        float y=320;
        for(const auto &[key,meaning]:steps) {
            text(key,680,y,20,Paper,240);
            text(meaning,950,y,20,Muted,220);
            y+=50;
        }
        DrawRectangleRec({680*sx_,513*sy_,490*sx_,sy_},Border);
        wrap("Walk into pickups to collect them.",680,535,490,18,Paper);
        wrap("Find an upgrade. Defeat the boss, collect its reward, then use the exit.",680,576,490,18,Paper);
    } else if((game.run&&game.run->dead)||game.screen==Screen::Summary) {
        const bool won=game.screen==Screen::Summary&&game.lastSummary.reason==EndReason::Victory;
        text(won?"YOU MADE IT OUT.":"DUST YOURSELF OFF.",84,245,38,Paper);
        if(demo.canyonExpedition)
            wrap(won?"Every guardian defeated. The trail is clear.":"Your expedition has ended. Try the same route again.",84,320,950,24,Muted);
        else wrap(won?"Thanks for playing Roughshod. Tell us what you thought!":"Try the canyon again. Dodge with Space when danger closes in.",84,320,950,24,Muted);
        const auto &stats=game.run?game.run->stats:game.lastSummary.stats;
        text("TIME "+timeLabel(stats.duration)+"  /  KILLS "+number(stats.kills),84,400,20,Gold);
        choose(Action::ExhibitionRestart,demo.canyonExpedition?"RETRY SEED  [ENTER]":"PLAY AGAIN  [ENTER]",480,true);
        if(game.hubCanyon()) {
            choose(Action::Hub,game.tales.active?"RETURN TO BOOKS":"RETURN TO TOWN",550);
            choose(Action::Quit,"QUIT",620);
        } else if(demo.canyonExpedition)choose(Action::Quit,"QUIT",550);
        else {
            choose(Action::ExhibitionTitle,"NEXT VISITOR / TITLE",550);
            choose(Action::ExhibitionTrailer,"PLAY TRAILER",620);
        }
    } else {
        if(game.signalJourney()&&game.run&&game.run->finished) {
            text("RETURN NOT SAVED",84,235,32,Paper);
            choose(Action::Resume,"RETRY RETURN   [ESC]",320,true);
            choose(Action::Quit,"RETRY AND QUIT",388);
            wrap(game.error,84,504,1024,16,Rust);
            return action;
        }
        text("TAKE A BREATH",84,235,34,Paper);
        choose(Action::Resume,"KEEP GOING  [ESC]",320,true);
        choose(Action::Controls,"CONTROLS",388);
        choose(Action::AudioMute,soundLabel,456);
        choose(Action::ExhibitionFullscreen,"TOGGLE FULLSCREEN",524);
        if(demo.canyonExpedition) {
            choose(Action::Quit,game.tales.active?"END TALE AND QUIT":"SAVE AND QUIT",592);
            if(game.hubCanyon()) {
                choose(Action::Retreat,game.tales.active?"END TALE":"RETREAT TO TOWN",660);
                text("Retreat ends this expedition.",84,730,16,Muted);
            } else text("Reopen the same save to resume.",84,665,16,Muted);
        } else {
            choose(Action::ExhibitionNewVisitor,"NEW VISITOR",592);
            choose(Action::ExhibitionTrailer,"PLAY TRAILER",660);
        }
        if(game.signalToolsEnabled()) {
            panel(650,282,550,276,Panel);
            text("DEVELOPER TOOLS",681,308,21,Gold);
            text("F2   Invincible       F3   Kill enemies",681,359,17,Paper);
            text("Shift + F3   Clear room       F12   Next room",681,397,17,Paper);
            text("M   Map       Reveal Map       T   Teleport",681,435,17,Paper);
            text(game.storyVisuals()?"F8   STORY LIGHT":"F8   ORIGINAL",681,473,17,Gold);
            text(game.debug?"F1   Disable shortcuts":"F1   Enable shortcuts",681,513,14,Muted);
        }
        if(game.shortDevelopment()) {
            panel(650,252,550,450,Panel);
            text("DEVELOPER TOOLS",680,275,24,Gold);
            if(button(Action::OpenOverridesEditor,"GAME TUNING",680,315,490,40))action=Action::OpenOverridesEditor;
            text("View settings and saved experiments",680,368,15,Muted);
            const auto cap=game.exhibition->frameCap;
            text("FPS LIMIT  "+(cap?std::to_string(cap):std::string("UNCAPPED")),680,409,17,Paper,210);
            if(button(Action::DevelopmentFpsDown,"-",900,395,50,42))action=Action::DevelopmentFpsDown;
            if(button(Action::DevelopmentFpsUp,"+",960,395,50,42))action=Action::DevelopmentFpsUp;
            if(button(Action::DevelopmentFpsUncapped,"UNCAPPED",1020,395,150,42))action=Action::DevelopmentFpsUncapped;
            text("F1   Enable / disable developer shortcuts",680,469,17,Paper);
            text("`    Show / hide cheat panel",680,504,17,Paper);
            text("F2   Invincibility    F3   Clear enemies",680,539,17,Paper);
            text("F12  Next room    Shift+F12  Restart room",680,574,17,Paper);
            text("No automatic idle reset",680,625,15,Muted);
            text("Next launch: --fps-cap "+(cap?std::to_string(cap):std::string("uncapped")),680,658,14,Teal);
        }
    }
    if(!game.error.empty()) {
        panel(70,706,1140,48,{76,34,30,250});wrap(game.error,84,717,1100,14,Paper);
    }
    text("Tab / arrows select   Enter confirm",84,768,14,Muted);
    return action;
}
Action Renderer::draw(const Game &game) {
    const auto action=drawContent(game);
    if(game.shortDevelopment()) {
        const float left=game.canyonMap.open?24.f:1160.f;
        panel(left,2,96,18,Panel);
        text(std::to_string(GetFPS())+" FPS",left+10,5,12,Teal);
        const auto &pilot=game.pilot;
        if(game.run && game.run->arena.isCanyonFloor() && !game.canyonMap.open && !game.paused &&
           pilot.overlay && (pilot.active() || !pilot.result.empty())) {
            const auto &k=pilot.controls;
            const auto controls=std::string(k.w?"W":"")+(k.a?"A":"")+(k.s?"S":"")+(k.d?"D":"")+
                                (k.rightMouse?"  RMB":"")+(k.space?"  SPACE":"")+(k.e?"  E":"")+
                                (k.place?"  Q":"");
            if(pilot.active()) {
                panel(444,19,392,67,Panel);
                const auto label=!pilot.driving?std::string("RECORDING"):
                    (pilot.frozen?"PAUSED / ":"AUTOPLAY / ")+pilot.profile.name;
                text(label,457,28,14,Gold,218);
                text(controls,683,28,14,Teal,139);
                const auto progress=pilot.floorLimit>1?"Floor "+std::to_string(game.run->floor+1)+
                    " / "+std::to_string(game.run->expedition.floorCount)+"   ":std::string{};
                text(pilot.driving?progress+pilot.intent.description():"Manual play",457,48,13,Paper,360);
                text(pilot.driving?"G  Take over     1  Pause     2  Step     3  Hide":"4  End recording     3  Hide",
                     457,67,11,Muted,364);
                if(pilot.driving && k.rightMouse) {
                    DrawCircleLines(int(k.cursor.x),int(k.cursor.y),9,Ink);
                    DrawCircleLines(int(k.cursor.x),int(k.cursor.y),8,Gold);
                    DrawCircleV(k.cursor,2,Paper);
                }
            } else {
                panel(444,19,392,32,Panel);
                text(pilot.result,457,29,14,Gold,205);
                text("G  Autoplay    3  Hide",676,29,12,Paper,145);
            }
        }
    }
    return action;
}
Action Renderer::taleShelf(const Game &game) const {
    const auto &s=game.tales;
    const auto &wins=s.wins[s.priceOfLead];
    const int cleared=int(std::count_if(wins.begin(),wins.end(),[](auto n){return n>0;}));
    const bool dusk=s.book==1;
    const Color sky=dusk?Color{97,85,134,255}:s.book==0?Color{211,96,55,255}:Color{215,157,92,255};
    const Color rock=dusk?Color{54,47,83,255}:Color{136,61,44,255};
    auto rect=[&](float x,float y,float w,float h,Color c){DrawRectangleRec({x*sx_,y*sy_,w*sx_,h*sy_},c);};
    auto line=[&](float x,float y,float a,float b,float w,Color c){
        DrawLineEx({x*sx_,y*sy_},{a*sx_,b*sy_},w*std::min(sx_,sy_),c);
    };
    text("TALL TALES",82,48,44,Paper);
    text("FORT MERCY   /   RAILWAY EDITIONS",85,101,15,Teal);
    text(std::to_string(cleared)+" / 9   CLEARED",788,72,18,Gold);
    if(button(Action::TaleClose,"BACK   [ESC]",1000,54,196,48))return Action::TaleClose;
    // A printed canyon, with one silhouette for each book.
    rect(88,168,370,453,{9,14,16,255});
    const auto first=wins.begin()+s.book*3;
    const bool mastered=std::all_of(first,first+3,[](auto n){return n>0;});
    rect(80,158,370,453,mastered?Gold:Paper);
    rect(88,166,354,437,sky);
    rect(105,166,5,437,rock);
    text("NO. 0"+std::to_string(s.book+1),132,193,16,Ink);
    text(signalTitle(s.account()),132,229,37,Paper,290);
    const auto px=std::min(sx_,sy_);
    DrawCircleV({301*sx_,364*sy_},64*px,dusk?Paper:Gold);
    rect(110,354,58,139,rock);rect(168,377,33,116,rock);
    rect(201,399,39,94,rock);rect(357,387,85,106,rock);
    rect(390,338,52,155,rock);rect(110,438,332,58,rock);
    rect(110,463,332,140,Ink);
    if(s.book==0) {
        line(180,463,208,310,7,Ink);line(236,463,208,310,7,Ink);
        line(187,342,229,342,6,Ink);line(194,380,223,380,6,Ink);
        line(184,419,226,419,6,Ink);line(208,323,236,300,8,Ink);
        DrawCircleV({208*sx_,310*sy_},7*px,Paper);
    } else if(dusk) {
        line(139,386,412,421,14,Ink);
        for(float x:{172.f,365.f}) {
            const float y=386+(x-139)*.128f;
            line(x,y-30,x,464,8,Ink);line(x+37,y+5,x+37,464,8,Ink);
            line(x,y,x+37,464,5,Ink);line(x+37,y,x,464,5,Ink);
            DrawCircleV({x*sx_,(y-32)*sy_},8*px,Gold);
        }
    } else {
        for(int i=0;i<8;i++) {
            const float a=Pi*float(i)/4;
            line(286,408,286+56*std::cos(a),408+56*std::sin(a),6,Ink);
        }
        DrawRing({286*sx_,408*sy_},50*px,59*px,0,360,36,Ink);
        DrawCircleV({286*sx_,408*sy_},12*px,Ink);
    }
    text(mastered?"GOLD EDITION":"STARRING",132,489,15,mastered?Gold:Teal);
    text(s.name(),132,521,27,Paper);
    text(wins[3*s.book+s.hero]?"CLEARED   *   "+std::to_string(wins[3*s.book+s.hero]):"FIRST PRINTING",132,565,16,Gold);
    for(int row=0;row<2;++row) {
        float y=row?310:158;
        text(row?"RIDER":"BOOK",514,y,16,Teal);
        for(int i=0;i<3;++i) {
            float x=514+i*232.f;
            const bool available=row?game.taleUnlocked(s.book,i):game.taleUnlocked(i,i);
            const auto action=Action(int(row?Action::TaleRourke:Action::TaleSignal)+i);
            const char *names[]{"Q   ROURKE","W   ELEANOR","E   MERCER"};
            const auto label=row?std::string(names[i]):std::to_string(i+1)+"   "+signalTitle(WitnessAccount(i+1));
            if(available) {
                if(button(action,label,x,y+30,218,54,(row?s.hero:s.book)==i))return action;
            } else {
                panel(x,y+30,218,54,Panel);
                text("LOCKED",x+19,y+48,16,Muted);
            }
            if(row && wins[3*s.book+i])rect(x,y+88,218,4,Teal);
        }
    }
    text(game.taleUnlocked(0,1)?"Any rider can take any book.":"Finish Act I to mix books and riders.",514,260,17,Paper);
    text(s.hero==0?"Revolver   /   Ricochet Coin":s.hero==1?"Revolver   /   10% faster movement":
         "Rifle   /   Rail Spike   /   10% slower movement",514,412,18,Paper);
    if(button(Action::TaleEdition,s.priceOfLead?"THE PRICE OF LEAD   [TAB]":"STANDARD EDITION   [TAB]",514,473,332,48))
        return Action::TaleEdition;
    text(s.priceOfLead?"1 dynamite   /   10 before discounts":"Ordinary shop prices.",515,536,17,Paper,332);
    if(button(Action::TaleSeed,"NEW SEED   [N]",884,473,312,48))return Action::TaleSeed;
    text("SEED   "+s.seed,885,536,17,Paper,310);
    text("Closing the game ends the run. Scores save separately.",514,587,17,Muted);
    text(s.result.empty()?"Finish four inspections and take the final exit.":s.result,83,683,19,Paper,781);
    if(button(Action::TalePlay,"RIDE OUT   [ENTER]",884,655,312,73,true))return Action::TalePlay;
    return Action::None;
}
Action Renderer::drawContent(const Game &game) {
    playerModel_.mercer=game.tales.active?game.tales.hero==2:game.playingMercer();
    playerModel_.eleanor=game.tales.active?game.tales.hero==1:game.playingEleanor();
    playerModel_.guide=game.tales.active?game.tales.hero==0:game.rourkeReleased()&&!playerModel_.eleanor&&!game.playingMercer();
    playerModel_.passenger=game.signalJourney()&&!game.rourkeReleased();
    exhibitionPresentation_=game.exhibition.has_value();
    keyboardFocus_=game.keyboardFocus();
    visualStyle = game.visualStyle;
    shotSize = game.visualSettings.shotSize;
    missionEffects_.combatSettings = game.visualSettings.combatEffects;
    missionEffects_.coverStyle = game.visualSettings.breakableCover;
    if (game.screen == Screen::Hub || game.screen == Screen::Expedition) {
        const float step = std::clamp(GetFrameTime(), 0.f, .1f) * .65f;
        sandstormStrength_ += std::clamp((game.sandstorm ? 1.f : 0.f) - sandstormStrength_, -step, step);
    } else
        sandstormStrength_ = 0;
    westernScene_.setCliffExtension(game.visualSettings.extendCliffs);
    breakableModels_.setCoverStyle(game.visualSettings.breakableCover);
    westernScene_.setBackgroundCliffLift(game.visualSettings.backgroundCliffLift);
    const bool preview=game.storyVisuals();
    westernScene_.setStoryLight(preview?game.run->expedition.account:WitnessAccount::None,
        preview?float(game.run->floor)/std::max(1,game.run->expedition.floorCount-1):-1.f,
        preview?float(game.run->stats.duration):0.f);
    westernScene_.setPassageScenery(game.visualSettings.passageScenery,game.visualSettings.creekStyles);
    westernScene_.setVegetationDensity(game.visualSettings.vegetation);
    setGroundDetail(game.visualSettings.groundDetail);
    sx_ = float(GetScreenWidth()) / 1280;
    sy_ = float(GetScreenHeight()) / 800;
    ClearBackground(Ink);
    if(game.tales.open)return taleShelf(game);
    if(game.exhibition&&game.exhibition->attract) {
        ClearBackground(BLACK);
        if(!trailer_.start(sourceAssetDirectory()/"gds/attract")) {
            exhibitionPanel(game);
            return Action::ExhibitionTrailer;
        }
        trailer_.update(GetFrameTime(),game.audioSettings.muted?0:game.audioSettings.master*game.audioSettings.music);
        trailer_.draw({0,0,float(GetScreenWidth()),float(GetScreenHeight())});
        panel(360,736,560,42,{16,22,23,225});
        text(game.exhibition->title?"PRESS ANY KEY OR CLICK TO START":"PRESS ANY KEY OR CLICK TO RETURN",382,749,18,Paper,516);
        return Action::None;
    }
    trailer_.stop();
    if(game.exhibition&&(game.exhibition->title||game.exhibition->confirmRestart||game.controlsOpen||
        game.paused||(game.run&&game.run->dead)||game.screen==Screen::Summary))return exhibitionPanel(game);
    Action action = Action::None;
    if (game.run && game.run->arena.isCanyonJunction() && game.canyonMap.open) {
        drawCanyonMap(game);
        return Action::None;
    }
    switch (game.screen) {
    case Screen::Hub:
        action = hub(game);
        break;
    case Screen::Expedition:
        if (game.run)
            action = expedition(game);
        if(game.signalToolsEnabled() && preview && !game.journalVisible() && !game.letterVisible()) {
            panel(570,4,140,22,Panel);
            text(game.run->expedition.account==WitnessAccount::Eleanor?"F8   TWILIGHT":game.run->expedition.account==WitnessAccount::Mercer?"F8   DAYLIGHT":"F8   SUNSET",585,9,13,Gold);
        }
        break;
    case Screen::Summary:
        action = summary(game, game.lastSummary, false);
        break;
    case Screen::History:
        if (const auto *s = game.inspectedHistory())
            action = summary(game, *s, true);
        else {
            text("NO EXPEDITIONS YET", 80, 140, 40, Paper);
            text("Bring back a story worth remembering.", 82, 211, 20, Muted);
            if (button(Action::Hub, std::string("BACK TO ") + hubShortName(game.activeHub), 82,
                       290, 365, 51, true))
                action = Action::Hub;
        }
        break;
    }
    if(game.reviewStoryModel>=0&&!game.journalVisible()&&!game.letterVisible()&&!game.balanceOpen&&!game.buildOpen&&!game.controlsOpen&&!game.questDialogueOpen()){
        panel(420,82,440,73,Panel);
        text(game.storyModelReviewLabel(),435,92,16,Gold);
        if(button(Action::NextStoryModelReview,"NEXT SCENE",530,118,220,30))action=Action::NextStoryModelReview;
    }
    if (game.paused && (game.screen == Screen::Hub || game.screen == Screen::Expedition)) {
        if(game.run&&button(Action::InspectBuild,"BUILD",915,124,150,34))action=Action::InspectBuild;
        if(button(Action::OpenBalance,"TUNING",game.run?1080.f:915.f,124,game.run?156.f:321.f,34))action=Action::OpenBalance;
        if(button(Action::Controls,"KEYBOARD CONTROLS [H]",915,170,321,42))action=Action::Controls;
        panel(24, 124, 296, 104, Panel);
        text("VISUAL HELPERS", 43, 142, 20, Gold);
        if(button(Action::ToggleVisualHelpers, game.visualSettings.visualHelpers ? "HELPERS ON" : "HELPERS OFF", 43, 178, 258, 34))
            action = Action::ToggleVisualHelpers;
        const auto audioAction = audioPanel(game);
        if (audioAction != Action::None)
            action = audioAction;
        panel(24, 624, 296, 137, Panel);
        text("VEGETATION", 43, 644, 22, Gold);
        text("Generated missions", 43, 674, 12, Muted);
        text(std::to_string(game.visualSettings.vegetation) + "%", 43, 707, 22, Paper);
        if (button(Action::VegetationLess, "LESS", 143, 700, 75, 39))
            action = Action::VegetationLess;
        if (button(Action::VegetationMore, "MORE", 229, 700, 75, 39))
            action = Action::VegetationMore;
        panel(344, 24, 592, 94, Panel);
        text("VISUAL STYLE", 365, 46, 20, Gold);
        text("SHOT SIZE "+std::to_string(game.visualSettings.shotSize)+"%",365,87,16,Paper);
        if(button(Action::ShotSizeLess,"LESS",554,82,175,28))action=Action::ShotSizeLess;
        if(button(Action::ShotSizeMore,"MORE",744,82,168,28))action=Action::ShotSizeMore;
        if (button(Action::CycleVisualStyle, visualStyleName(game.visualStyle), 554, 38, 358, 38))
            action = Action::CycleVisualStyle;
        if (game.screen == Screen::Expedition) {
            panel(895, 580, 361, 105, Panel);
            text("GROUND SURFACE", 915, 599, 22, Gold);
            if (button(Action::ToggleGroundDetail, game.visualSettings.groundDetail ? "DETAIL ON" : "DETAIL OFF", 915, 634, 321, 34))
                action = Action::ToggleGroundDetail;
        }
        panel(895, 697, 361, 64, Panel);
        if (button(Action::ToggleSandstorm, game.sandstorm ? "SANDSTORM ON [K]" : "SANDSTORM OFF [K]", 915, 711, 321, 36))
            action = Action::ToggleSandstorm;
    }
    if (game.debug && game.debugPanelOpen && game.run && !game.paused && !game.run->rewardOpen &&
        !game.run->shopOpen)
        debugPanel(game);
    if (!game.error.empty()) {
        panel(24, 560, 1232, 81, Color{76, 34, 30, 250});
        wrap(game.error, 42, 578, 1196, 15, Paper);
    }
    const bool hideStats=showingDeparture(game) && !game.paused;
    if (!hideStats && (game.screen == Screen::Hub || game.screen == Screen::Expedition)) {
        panel(1040, 2, 116, 18, Panel);
        text("ZOOM " + std::to_string(int(std::lround(game.cameraZoomPercent()))) + "%", 1050, 5, 12, Teal);
    }
    if(!game.exhibition && !hideStats) {
        panel(1160, 2, 96, 18, Panel);
        text(std::to_string(GetFPS()) + " FPS", 1170, 5, 12, Teal);
    } else if(game.exhibition&&!game.exhibition->canyonJunction&&game.run&&!game.buildOpen&&game.run->stats.duration<35) {
        panel(964,22,292,131,Panel);
        text("CONTROLS",982,37,13,Gold);
        text("WASD   Move",982,61,13,Paper);
        text("Right mouse   Shoot",982,83,13,Paper);
        text("Space   Dodge     Q   Dynamite",982,105,13,Paper,256);
        text("E   Interact     Esc   Pause",982,127,13,Paper,256);
    }
    if(keyboardFocus_!=Action::None&&!game.controlsOpen&&!game.buildOpen&&
       !(game.signalJourney()&&game.questDialogueOpen())) {
        panel(380,778,520,20,Panel);
        text("Tab / arrows select    Enter confirm    Esc back",394,783,12,Teal);
    }
    if(game.balanceOpen)return balancePanel(game);
    if(game.buildOpen)return buildDetails(game);
    if(game.controlsOpen) {
        panel(0,0,1280,800,{8,12,16,235});panel(235,80,810,650,Panel);
        text("KEYBOARD CONTROLS",267,110,30,Gold);
        const std::array<std::pair<const char *,const char *>,17> rows{{
            {"W A S D","Move relative to the camera"},{"Arrow keys","Fire; combine two for diagonal shots"},
            {"Space","Dodge in your movement / facing direction"},{"E / Enter","Use nearby doors, evidence, trades and exits"},
            {"B","Place dynamite at your feet"},
            {game.balancePreset.pills.useKey(),"Use held card or pill; pills reveal their effect"},
            {game.balancePreset.pills.dropKey(),"Drop held card or pill; rebind in Tuning / Shooting / Pills"},
            {game.balancePreset.trinkets.keyName(),"Drop held trinket; rebind in Tuning / Shooting / Trinkets"},
            {game.balancePreset.yumHeart.keyName(),"Use active item; rebind in Tuning / Shooting / Actives"},
            {"Q / R","Rotate the camera"},{"Page Up / Down","Zoom in / out"},{"Insert / Delete","Tilt the camera"},
            {"J / L","Field journal / reread Eleanor's letter"},{"1 / 2 / 3 / 4","Choose a reward or buy a shop offer"},
            {"Tab during play","Inspect your build; Tab or Escape closes"},
            {"Tab / arrows","Select menu buttons; Enter / Space confirms"},{"Escape","Close a panel or pause"}
        }};
        for(size_t i=0;i<rows.size();++i) {
            const float y=160+float(i)*27;
            text(rows[i].first,267,y,16,Teal);text(rows[i].second,492,y,15,Paper);
        }
        text("Walk into lit dynamite to nudge it. T while paused retreats.",267,636,14,Muted);
        return button(Action::CloseControls,"BACK",644,672,365,38,true)?Action::CloseControls:Action::None;
    }
    if(game.screen==Screen::Hub&&!game.signalJourney()&&!game.paused&&!game.questDialogueOpen()&&!game.sleeping()&&!game.missionMenu)
        if(button(Action::ReadJournal, "JOURNAL",24,636,178,32))action=Action::ReadJournal;
    if(game.journalVisible()) {
        panel(0,0,1280,800,{8,12,16,225});panel(208,78,864,660,Panel);
        const auto entries=game.journalEntries();
        int index=std::clamp(game.journalIndex,0,std::max(0,int(entries.size())-1));
        if(game.run&&game.run->storyOpen!=StoryRoom::None)
            for(size_t i=0;i<entries.size();++i)if(entries[i].room==game.run->storyOpen)index=int(i);
        text("FIELD JOURNAL",240,102,16,Gold);
        if(game.signalJourney()) {
            if(!game.rourkeReleased()) {
                text("FORT MERCY",240,151,27,Paper);
                if(auto marker=game.questMarker())text(marker->instruction,240,206,21,Gold);
                wrap("My family sent for me out west. A sandstorm stopped our train at Fort Mercy.",240,271,766,19,Paper);
                if(game.arrivalStage()!=ArrivalStage::Station)
                    wrap("The track crew is missing. Tom Pike went to bring them supplies.",240,358,766,19,Paper);
                if(game.arrivalStage()==ArrivalStage::Release)wrap(ArrivalQuest::Lesson,240,441,766,19,Gold);
            } else if(game.run && game.run->awaitingOilOrder()) {
                text("THE OIL ORDER",240,151,27,Paper);
                text("TOM PIKE",240,215,16,Teal);
                wrap(game.tales.active?"I can rig a fire charge with the families' lamp oil.":"I can rig a fire charge. But that's the families' lamp oil, Lieutenant.",240,250,772,20,Paper);
                text("SAVE",240,335,19,Gold);
                wrap("No extra blast. The lamps stay lit.",374,335,652,18,Paper);
                text("SPEND",240,398,19,Gold);
                wrap("One extra blast on your first direct gun hit in the final fight.",374,398,655,18,Paper);
                wrap(game.tales.active?"Only this printing changes. The signed account stays intact.":"The lamps go dark. The Pikes owe for the oil even if you never fire.",374,465,655,17,Paper);
                if(button(Action::SaveOil,"SAVE OIL",240,556,240,44,game.proposedOil==OilOrder::Saved))return Action::SaveOil;
                if(button(Action::SpendOil,"SPEND OIL",518,556,240,44,game.proposedOil==OilOrder::Armed))return Action::SpendOil;
                if(button(Action::CloseJournal,"LATER",796,556,240,44))return Action::CloseJournal;
                if(game.proposedOil!=OilOrder::Pending &&
                   button(Action::ConfirmOil,spentOil(game.proposedOil)?"CONFIRM   /   SPEND THE OIL":"CONFIRM   /   SAVE THE OIL",
                          240,638,796,50,true))return Action::ConfirmOil;
                return Action::None;
            } else if(!entries.empty()&&((game.run&&game.run->storyOpen!=StoryRoom::None)||game.journalIndex>=2)) {
                if(!game.run||game.run->storyOpen==StoryRoom::None)
                    index=std::clamp(game.journalIndex-2,0,int(entries.size())-1);
                const auto &entry=entries[size_t(index)];
                const auto site=entry.room;
                const bool live=game.run&&std::find(game.run->evidence.begin(),game.run->evidence.end(),entry)!=game.run->evidence.end();
                text(storyRoomName(site),240,151,27,Paper);
                text((live?"THIS EXPEDITION":entry.account==WitnessAccount::Mercer?"THE WHEEL":entry.account==WitnessAccount::Eleanor?"THE DRAIN":game.campaign.data().world.flags.contains("signal.returned")?"THE SIGNAL":"EARLIER EXPEDITION")+std::string("    /    FLOOR ")+std::to_string(entry.floor+1),240,199,14,Teal);
                if(entry.account==WitnessAccount::Mercer) {
                    auto order=live?game.run->oilOrder:OilOrder::Pending;
                    if(!live && site==StoryRoom::OilFreight)
                        for(const auto &trip:game.campaign.data().history)
                            if(std::find(trip.evidence.begin(),trip.evidence.end(),entry)!=trip.evidence.end())order=trip.oilOrder;
                    wheelPage(site,game,order);
                } else if(entry.account==WitnessAccount::Eleanor) {
                    drainPage(site,game.knockSeconds,game.tales.active?game.tales.name():"ELEANOR");
                } else if(site==StoryRoom::SignalMast) {
                    signalExchange(game.mastSeconds);
                } else {
                    const bool guest=game.tales.active && game.tales.rider()!=WitnessAccount::Rourke;
                    wrap(guest && site==StoryRoom::SignalCamp?"Bell crossed out the wagon road and drew a new trail uphill.":
                         storyObservation(site),240,254,790,20,Paper);
                    if(site==StoryRoom::BlindBend)signalSketch(340,!game.tales.active&&game.campaign.data().world.flags.contains("signal.corrected"));
                    else {
                        constexpr Color pencil{86,58,40,255};
                        panel(240,340,800,154,{226,206,164,255});
                        auto line=[&](float x,float y,float endX,float endY,Color color) {
                            DrawLineEx({x*sx_,y*sy_},{endX*sx_,endY*sy_},3*std::min(sx_,sy_),color);
                        };
                        if(site==StoryRoom::SignalCutting) {
                            text("TRACK CREW",267,363,16,pencil);
                            text("Reply with two flashes",267,413,21,pencil);
                            line(728,413,807,368,pencil);line(807,368,960,368,pencil);
                            line(807,368,866,413,pencil);line(960,368,1019,413,pencil);
                            line(866,413,1019,413,pencil);
                            for(int i=0;i<6;++i)line(859+i*7,380,885+i*7,402,pencil);
                            for(float x:{746.f,866.f,997.f})line(x,413,x,466,pencil);
                            line(746,466,997,466,pencil);
                        } else {
                            text("BELL'S MAP",267,363,16,pencil);
                            text("Wagon road",779,449,16,pencil);
                            text("Uphill",779,362,16,pencil);
                            line(298,448,744,448,pencil);line(437,448,570,373,pencil);line(570,373,744,373,pencil);
                            line(570,418,625,476,Rust);line(570,476,625,418,Rust);
                        }
                    }
                    if(guest && site==StoryRoom::BlindBend) {
                        wrap("Rourke says he saw Bell draw on this step from the white stake.",240,520,790,19,Paper);
                        wrap("Could Rourke see the step from the stake?",240,605,790,18,Gold);
                    } else {
                        wrap(guest && site==StoryRoom::SignalCamp?"The new trail takes twice as long.":storyClaim(site),240,520,790,19,Paper);
                        wrap(storyQuestion(site),240,605,790,18,Gold);
                    }
                }
            } else if(game.tales.active && game.journalIndex==1) {
                const auto &t=game.tales;
                text(t.priceOfLead?"THE PRICE OF LEAD":"STANDARD EDITION",240,151,27,Paper);
                text("SEED   "+t.seed,240,240,19,Gold);
                text(t.priceOfLead?"Single dynamite costs 10 before discounts.":"Ordinary shop prices.",240,295,18,Paper);
                text("Clear this book with all three riders to earn its gold cover.",240,421,18,Teal);
            } else if(game.tales.active && game.run) {
                const auto &s=*game.run;
                text(signalTitle(s.expedition.account),240,151,27,Paper);
                text(std::string("TALL TALES   /   ")+game.tales.name(),240,211,18,Gold);
                const auto site=s.expedition.storyAt(s.floor,Journey::Signal);
                text(std::to_string(s.evidence.size())+" / 4   INSPECTED",240,303,21,Teal);
                wrap(site==StoryRoom::None || s.storySeen()?"Reach the exit.":std::string("Inspect ")+storyRoomName(site),240,375,780,20,Paper);
                if(s.oilOrder!=OilOrder::Pending)
                    text(s.oilOrder==OilOrder::Saved?"Oil sealed":s.oilOrder==OilOrder::Armed?"Fire charge ready":"Fire charge used",240,462,19,Gold);
            } else if(game.journalIndex==0) {
                if(game.arrivalStage()>=ArrivalStage::Boarding) {
                    const auto &record=game.campaign.data();
                    const auto &flags=record.world.flags;
                    const bool spent=flags.contains("wheel.oil_spent");
                    text("SIGNED RAILWAY REPORT",240,151,27,Paper);
                    wrap(record.history.back().consequences.back(),240,251,772,22,Gold);
                    wrap(ArrivalQuest::reportEffect(spent,flags.contains("report.amended")),240,361,772,19,Paper);
                    text(spent?"The lamps went dark early.":"The lamps stayed lit.",240,416,19,Paper);
                    text("The wheelwright kept Bell's compass.",240,500,18,Teal);
                    text("Rourke still faces a hearing.",240,543,18,Teal);
                } else if(game.playingMercer()) {
                    text("THE WHEEL   /   LT. MERCER",240,151,27,Paper);
                    if(game.campaign.data().world.flags.contains("wheel.returned")) {
                        wrap("Tom set the brake at the infirmary. The rail hand is in the doctor's care.",240,242,760,20,Paper);
                        if(auto marker=game.questMarker())wrap(marker->instruction,240,385,780,19,Gold);
                    } else {
                        wrap("Get the wagon through. Bring back the lamp oil if we can.",240,236,760,20,Paper);
                        text(game.run&&!game.run->evidence.empty()?"Spare wheel fitted":"Spare wheel secured",240,329,20,Gold);
                        if(game.run && game.run->oilOrder!=OilOrder::Pending)
                            text(game.run->oilOrder==OilOrder::Saved?"Oil sealed":
                                 game.run->oilOrder==OilOrder::Armed?"Fire charge ready":"Fire charge used",240,390,19,Teal);
                    }
                } else if(game.playingEleanor()) {
                    text("THE DRAIN   /   ELEANOR BELL",240,151,27,Paper);
                    if(game.campaign.data().world.flags.contains("drain.returned")) {
                        wrap("Everyone who could climb is home. Tom stayed with the wounded man.",240,231,780,20,Paper);
                        if(auto marker=game.questMarker())wrap(marker->instruction,240,488,780,20,Gold);
                    } else {
                        wrap("I know a path under the ridge. I can bring back anyone who can climb.",240,231,780,20,Paper);
                        if(game.run) {
                            const auto site=game.run->expedition.storyAt(game.run->floor,Journey::Signal);
                            text(game.run->storySeen()?"Reach the exit.":std::string("Inspect ")+storyRoomName(site),240,380,19,Gold);
                        }
                    }
                } else if(game.campaign.data().world.flags.contains("signal.returned")) {
                    text("THE SIGNAL",240,151,27,Paper);
                    wrap("Rourke reported two flashes from the ruined homestead. Then one more.",240,231,780,20,Paper);
                    if(game.campaign.data().world.flags.contains("signal.answered"))
                        wrap("Mrs. Pike lit the lamp and turned it toward the ridge. Tom's place at the table is empty.",240,340,780,19,Paper);
                    if(auto marker=game.questMarker())wrap(marker->instruction,240,488,780,20,Gold);
                } else {
                text("THE MISSING CREW",240,151,27,Paper);
                text(ArrivalQuest::Objective,240,206,21,Gold);
                wrap("Sand buried the tracks. The crew went to clear them. Tom Pike took them supplies. Nobody came back.",240,271,766,19,Paper);
                text("MRS. PIKE'S LAMP",240,393,16,Teal);
                text("1     2          PAUSE          + 1",240,439,26,Gold);
                wrap(ArrivalQuest::Lesson,240,496,766,19,Paper);
                text("She put the lamp out to save oil.",240,542,17,Muted);
                }
            } else {
                text("ROURKE'S ACCOUNT   /   THREE DAYS EARLIER",240,151,22,Paper);
                wrap("Silas Bell rode with Eleanor, Mercer and me. Cole was nearby. Tom wasn't with us.",240,204,780,18,Paper);
                wrap("Shots at dusk. Then the storm. Cole reported a body next morning. A patrol brought Bell back.",240,278,780,18,Paper);
                const bool corrected=game.campaign.data().world.flags.contains("signal.corrected");
                signalSketch(362,corrected);
                wrap(ArrivalQuest::Claim,240,537,790,18,Gold);
                if(corrected)wrap("I saw him move his mark. Now he says he was near the stake.",240,601,790,17,Paper);
            }
        } else if(entries.empty()) {
            text("No sites examined yet",240,151,28,Paper);
            wrap("Listen to the witnesses at Fort Mercy, then inspect the marked sites on their routes. Their claims, your observations and unanswered questions will be kept here.",240,244,794,22,Paper);
        } else {
            const auto &entry=entries[size_t(index)];
            text(storyRoomName(entry.room),238,139,32,Paper);
            text(accountName(entry.account),240,190,16,Gold);
            text("FLOOR "+std::to_string(entry.floor+1)+"   /   FLOOR SEED "+number(entry.floorSeed),240,219,12,Muted);
            text("WITNESS CLAIM",240,263,14,Gold);
            wrap(storyClaim(entry.room),240,291,794,20,Paper);
            text("RECOVERED OBSERVATION",240,380,14,Teal);
            wrap(storyObservation(entry.room),240,408,794,20,Paper);
            text("OPEN QUESTION",240,513,14,Gold);
            wrap(storyQuestion(entry.room),240,541,794,18,Paper);
            text(std::to_string(index+1)+" / "+std::to_string(entries.size()),240,630,14,Muted);
        }
        if(game.rourkeReleased()||entries.size()>1) {
            if(button(Action::JournalPrevious, "PREVIOUS",240,671,210,38))return Action::JournalPrevious;
            if(button(Action::JournalNext, "NEXT",466,671,210,38))return Action::JournalNext;
        }
        return button(Action::CloseJournal, "CLOSE JOURNAL",728,671,312,38,true)?Action::CloseJournal:Action::None;
    }
    if(game.letterVisible()) {
        panel(0,0,1280,800,{8,12,16,220});panel(240,160,800,470,Panel);
        text("ELEANOR'S LETTER",272,189,29,Gold);
        text("Found with Silas Bell's survey records",272,239,16,Muted);
        wrap(ArrivalQuest::Letter,272,292,736,22,Paper);
        wrap("An undated letter. It records Eleanor's words, not an explanation of Bell's death.",272,497,736,16,Muted);
        return button(Action::CloseLetter, "KEEP THE LETTER",728,564,280,42,true)?Action::CloseLetter:Action::None;
    }
    return action;
}
} // namespace dw
