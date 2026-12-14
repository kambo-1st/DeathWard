#pragma once
#include "core/CanyonMap.hpp"
#include "render/CanyonMapInk.hpp"
#include <iomanip>

namespace dw {
struct CanyonAtlasChecks {
    using Path=std::filesystem::path;
    using C=CanyonCrossing;
    using Map=CanyonMap;
    static const char *role(int i,const RoomLayout &r) {
        return !i?"start":r.center.y>2.85f?"upper":r.kind==RoomKind::Boss?"boss":
               r.kind==RoomKind::Power?"treasure":r.kind==RoomKind::Shop?"rest":"fight";
    }
    static void exportState(const Path &out,const std::string &name,const Simulation &sim,int selected) {
        const auto &arena=sim.arena;
        const Map::Survey survey(arena);
        std::ofstream data(out/(name+".json"));
        data<<std::setprecision(10)<<std::boolalpha;
        const int w=GetScreenWidth(),h=GetScreenHeight();
        const auto box=Map::mini(w,h);
        data<<"{\"width\":"<<w<<",\"height\":"<<h<<",\"box\":["<<box.x<<','<<box.y<<','<<box.width<<','<<box.height
            <<"],\"level\":"<<sim.room<<",\"selected\":"<<selected<<",\"scale\":"<<survey.scale<<",\"rooms\":[";
        auto location=[&](Vector3 p){
            auto q=survey.pixel(p);
            data<<"\"x\":"<<p.x<<",\"z\":"<<p.z<<",\"height\":"<<p.y-.85f<<",\"u\":"<<q.x<<",\"v\":"<<q.y;
        };
        bool comma=false;
        for(int i=0;i<arena.roomCount();++i) if(arena.roomShownOnMap(i)) {
            const auto &room=arena.rooms[size_t(i)];
            if(comma)data<<',';
            comma=true;
            data<<"{\"index\":"<<i<<",\"type\":\""<<role(i,room)<<"\",\"seen\":"<<Map::seen(sim,i)
                <<",\"cleared\":"<<Map::cleared(sim,i)<<',';
            location(room.center);
            data<<'}';
        }
        data<<"],\"links\":[";
        comma=false;
        for(size_t i=0;i<arena.passages.size();++i) {
            const auto &link=arena.passages[i];
            if(link.secret)continue;
            if(comma)data<<',';
            comma=true;
            data<<"{\"id\":"<<i<<",\"from\":"<<link.rooms[0]<<",\"to\":"<<link.rooms[1]
                <<",\"open\":"<<link.open()<<",\"points\":[";
            bool sep=false;
            for(auto p:arena.canyon->trails.at(i)) {
                if(sep)data<<',';
                sep=true;
                data<<'{';location(p);data<<'}';
            }
            data<<"]}";
        }
        data<<"],\"route\":[";
        comma=false;
        for(auto p:Map::thread(sim,Map::route(sim,selected))) {
            if(comma)data<<',';
            comma=true;
            const auto v=survey.pixel(p);
            data<<'['<<v.x<<','<<v.y<<']';
        }
        data<<"]}\n";
    }

    static void hud(const Path &directory,const Path &out,Renderer &renderer) {
        using junction::require;
        Game game(directory/"hud-campaign.save");
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText="42";
        game.enableExhibition(true,0,true,true,true);
        auto &sim=*game.run;
        require(!game.visualSettings.visualHelpers && !sim.godMode,"unchanged play defaults");
        std::ofstream data;
        if(!out.empty())data.open(out/"hud.tsv");
        auto check=[&](const std::string &name) {
            const int w=GetScreenWidth(),h=GetScreenHeight();
            game.updateCamera(10);
            BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();
            auto image=LoadImageFromScreen();
            EndDrawing();
            const auto bar=Map::boss(w,h),dash=Map::dodge(w,h);
            const float hp=sim.boss()?sim.bossHealthFraction(*sim.boss()):0;
            const float ready=1-std::clamp(sim.player.dodgeCooldown/1.1f,0.f,1.f);
            auto count=[&](Rectangle rect,Color c) {
                int n=0;
                for(int x=int(rect.x);x<rect.x+rect.width;++x) {
                    const auto p=GetImageColor(image,x,int(rect.y+rect.height*.5f));
                    if(p.r==c.r && p.g==c.g && p.b==c.b)++n;
                }
                return n;
            };
            const int gold=count(dash,{255,207,116,255}),red=count(bar,{209,50,32,255});
            if(!out.empty()) {
                require(ExportImage(image,(out/("hud-"+name+".png")).string().c_str()),"export HUD");
                data<<name<<'\t'<<w<<'\t'<<h<<'\t'<<ready<<'\t'<<hp<<'\t'<<gold<<'\t'<<red<<'\n';
            }
            UnloadImage(image);
            if(!out.empty() && (name=="damaged"||name=="cooldown"||name.starts_with("full-"))) {
                exportState(out,"hud-"+name,sim,sim.room);
                BeginDrawing();
                renderer.drawWorld(sim,game.camera,false,0,game.deathTime,renderer.sandstormStrength_,false);
                CanyonCliffCapture::frame(out/("scene-"+name+".png"));
            }
            require(std::abs(gold-ready*dash.width)<1.1f,"cooldown fill "+name+" "+std::to_string(gold));
            require(std::abs(red-hp*(bar.width-4))<1.1f,"boss fill "+name+" "+std::to_string(red));
            require(!CheckCollisionRecs(Map::mini(w,h),dash),"HUD input separation");
        };
        sim.grant(YumHeartKey);
        require(sim.activeItem && sim.activeItem->charge==4 && sim.takeHeartDamage(1) && sim.player.hp==5,"half-heart hit");
        const auto at=sim.player.position;
        const auto money=sim.money();
        const int keys=sim.keys,dynamite=sim.dynamite;
        sim.moneyPickups.push_back({at,1,0,true});
        require(sim.spawnOrdinaryKey(at,1,85,true)&&sim.spawnOrdinaryBomb(at,1,86,true),"spawn ordinary supplies");
        for(int i=0;i<60;++i)sim.step({});
        require(sim.money()==money+1 && sim.keys==keys+1 && sim.dynamite==dynamite+1,"collect ordinary supplies");
        check("hit");
        Input input;
        input.dodge=true;input.useActive=true;input.aim=sim.player.aim;
        sim.step(input);
        require(sim.activeItem->charge==0 && sim.player.hp==6 && sim.player.dodgeCooldown>1,"use and dodge");
        check("use");
        for(int i=0;i<33;++i)sim.step({});
        check("cooldown");
        for(int i=0;i<66;++i)sim.step({});
        // Controlled capacity and charge for the 12-slot stress frame.
        sim.player.maxHp=sim.player.hp=18;
        sim.player.soulHearts=6;
        sim.activeItem->charge=4;
        for(auto [width,height]:{std::pair{640,480},{1920,1080},{1280,800}}) {
            SetWindowSize(width,height);
            BeginDrawing();EndDrawing();
            require(GetScreenWidth()==width && GetScreenHeight()==height,"resize HUD");
            check("full-"+std::to_string(width));
        }
        sim.jumpDebug(sim.finalRoom(),true);
        sim.messageTime=0;
        require(sim.boss() && sim.bossHealthFraction(*sim.boss())==1,"boss present");
        check("boss");
        sim.godMode=true;
        bool damaged=false;
        for(int tick=0;tick<15000 && !sim.roomClear;++tick) {
            Input attack;
            float best=1.e6f;
            for(const auto &e:sim.enemies)if(e.alive&&!e.friendly) {
                const float d=distance(sim.player.position,e.position);
                if(d<best){best=d;attack.aim=e.position;attack.fire=true;}
            }
            if(best>6)attack.movement=unit(horizontal(sub(attack.aim,sim.player.position)));
            sim.step(attack);
            if(!damaged && sim.boss() && sim.bossHealthFraction(*sim.boss())<.78f) {
                check("damaged");
                damaged=true;
            }
        }
        require(damaged && !sim.boss() && sim.bossKilled && sim.roomClear,"actual fight and boss disappearance");
        check("defeated");
        std::cout<<"PASS HUD half-heart hit, pickups, active use, dodge, 12 hearts at 3 sizes, boss damage and defeat"<<std::endl;
    }

    static void run(const Path &directory,const Path &out) {
        using junction::require;
        Game game(directory/"atlas-campaign.save");
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText="42";
        game.enableExhibition(true,0,true,true,true);
        Renderer renderer;
        auto &sim=*game.run;
        const auto &arena=sim.arena;
        require(arena.roomCount()==9 && arena.isCanyonFloor() && sim.room==0,"seed 42 generated atlas");
        if(!out.empty())std::filesystem::create_directories(out);
        auto frame=[&](std::string name) {
            BeginDrawing();renderer.draw(game);
            if(!out.empty())CanyonCliffCapture::frame(out/(name+"-roughshod.png"));else EndDrawing();
        };
        frame("game");
        const auto &road=arena.passages[C::Road];
        auto resize=[&](int w,int h) {
            if(GetScreenWidth()!=w || GetScreenHeight()!=h) {
                SetWindowSize(w,h);
                BeginDrawing();EndDrawing();
            }
            require(GetScreenWidth()==w&&GetScreenHeight()==h,"map resize");
        };
        auto mini=[&](const std::string &name,int selected=-1) {
            const auto box=Map::mini(GetScreenWidth(),GetScreenHeight());
            if(!out.empty())exportState(out,name,sim,selected);
            const auto before=renderer.miniKey_;
            const bool clear=sim.roomClear;
            for(int i=0;i<2;++i) {
                BeginDrawing();ClearBackground(i?Color{60,28,40,255}:Color{247,182,111,255});
                renderer.quickCanyonMap(sim);
                rlDrawRenderBatchActive();
                auto image=LoadImageFromScreen();
                EndDrawing();
                const Rectangle crop{std::floor(box.x)-10,std::floor(box.y)-10,std::ceil(box.width)+21,std::ceil(box.height)+21};
                ImageCrop(&image,crop);
                int contrast=0;
                for(int y=0;y<image.height;++y)for(int x=0;x<image.width;++x)
                    if(std::abs(GetImageColor(image,x,y).r-(i?60:247))>24)++contrast;
                require(contrast>25,"minimap drawn on both backgrounds "+name);
                if(!out.empty())require(ExportImage(image,(out/(name+(i?"-dark":"-sand")+"-roughshod.png")).string().c_str()),"map crop");
                UnloadImage(image);
                require(sim.roomClear==clear,"map render leaves state unchanged");
            }
            require(renderer.miniTexture_.id && (name=="start" || (name=="w1920")==(renderer.miniKey_==before)),"cache "+name);
        };
        auto atlas=[&](const std::string &name,int selected,bool reveal=false) {
            game.canyonMap.open=true;game.canyonMap.reveal=reveal;game.canyonMap.selected=selected;
            const auto old=renderer.miniKey_;
            frame(name+"-atlas");
            require(renderer.surveyTexture_.id && old==renderer.miniKey_,"map mode leaves minimap untouched");
            if(!out.empty()) {
                const auto mask=canyonInk::fog(sim,game.canyonMap);
                auto masked=GenImageColor(Map::Width,Map::Height,WHITE);
                for(size_t i=0;i<mask.size();++i)static_cast<Color*>(masked.data)[i].a=mask[i];
                require(ExportImage(masked,(out/(name+"-mask.png")).string().c_str()),"survey mask");
                UnloadImage(masked);
            }
            game.canyonMap={};
        };
        mini("start",0);atlas("start",0);
        if(!out.empty()) {
            auto land=renderer.captureSurvey(game,1,false);
            require(ExportImage(land,(out/"land.png").string().c_str()),"native terrain");
            UnloadImage(land);
            auto key=renderer.captureSurvey(game,2,true);
            require(ExportImage(key,(out/"legend.png").string().c_str()),"numbered legend");
            UnloadImage(key);
        }
        // Controlled discovery states for the same floor. End-to-end walks
        // through all these links run in canyon_floor and canyon_crossing.
        auto visit=[&](int i,bool clear) {
            sim.room=i;
            sim.rooms[size_t(i)].visited=true;
            sim.rooms[size_t(i)].cleared=sim.roomClear=clear;
        };
        visit(road.rooms[0],true);visit(road.rooms[1],true);
        mini("road",sim.room);
        visit(C::West,false);
        mini("climb",C::West);atlas("climb",C::West);
        visit(C::West,true);visit(C::East,false);
        mini("half",C::East);atlas("half",C::East,true);
        visit(C::East,true);visit(road.rooms[0],true);
        require(Map::route(sim,C::East)==std::vector<int>{C::Road,C::Stairs,C::Deck},"approach route");
        mini("clear",C::East);atlas("clear",C::East);
        for(int i=0;i<arena.roomCount()-1;++i)visit(i,true);
        visit(0,true);
        mini("all",0);atlas("all",0,true);
        for(auto [width,height]:{std::pair{640,480},{1024,768},{1440,900},{1920,1080}}) {
            resize(width,height);
            mini("w"+std::to_string(width),0);
        }
        resize(1280,800);
        hud(directory,out,renderer);
        std::cout<<"PASS 10 minimap views, two backgrounds, five discovery/route/atlas modes"<<std::endl;
    }
};
} // namespace dw
