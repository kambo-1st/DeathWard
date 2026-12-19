#pragma once
#include "core/CanyonMap.hpp"
#include "world/CanyonAppearance.hpp"
#include "render/CanyonMapInk.hpp"
#include "render/HudIcons.hpp"
#include <iomanip>

namespace dw {
struct CanyonAtlasChecks {
    using Path=std::filesystem::path;
    using C=CanyonCrossing;
    using Map=CanyonMap;
    static void exportBranches(const Arena &arena) {
        const auto &trails=arena.canyon->trails;
        const auto &branches=arena.canyon->basin()->crossing->branches;
        for(int side:{0,1}) {
            const auto &branch=branches[side];
            const auto &path=trails[side?C::Chute:C::Stairs];
            // A mesa, twelve stair samples, twelve approach samples and
            // the junction. Any continuation belongs to the ground road.
            junction::require(branch.size()==26 && branch.size()<=path.size(),"atlas branch size");
            for(size_t i=0;i<branch.size();++i)
                junction::require(distance(branch[i],path[side?i:path.size()-1-i])==0,"atlas branch direction");
            if(path.size()>branch.size()) {
                bool shared=false;
                for(size_t j=C::Chute+1;j<trails.size();++j)
                    for(auto p:trails[j])shared|=distance(p,branch.back())==0;
                junction::require(shared,"atlas branch must stop at a shared road");
            }
        }
    }
    // Export matching scenes for the actual atlas, clean survey and numbered
    // key. Only the test controls discovery. The graph and assets come from
    // the main game, including each generated river and its fitted span.
    static void riverViews(const Path &directory,const Path &out) {
        using junction::require;
        std::filesystem::create_directories(out);
        auto renderer=std::make_unique<Renderer>();
        struct Case { const char *name; int seed,rooms,scale; };
        for(auto v:{Case{"west",14,9,110},Case{"wide",14,9,150},Case{"key",5,12,110},Case{"bend",42,14,110}}) {
            std::string name=v.name;
            auto game=std::make_unique<Game>(directory/(name+".save"));
            game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
            game->rememberBalancePreset();
            game->seedText=std::to_string(v.seed);
            game->enableCanyonExpedition(true);
            auto profile=game->currentOverrides();
            profile.setValue("canyon.rooms",v.rooms);
            profile.balance->roomSizeScale=v.scale/100.f;
            if(v.scale==150)profile.balance->roomMinHalfTiles=profile.balance->roomMaxHalfTiles=10;
            game->applyOverrides(profile,game->overrideEditRevision());
            auto &sim=*game->run;
            const auto &a=sim.arena;
            exportBranches(a);
            const auto &f=a.canyon->basin()->ford.value();
            require(a.roomCount()==v.rooms && (f.room==0)==(name=="bend"),"river atlas room");
            auto capture=[&](std::string suffix,bool reveal=false) {
                game->canyonMap={};
                game->canyonMap.open=true;
                game->canyonMap.reveal=reveal;
                game->canyonMap.selected=sim.room;
                BeginDrawing();
                renderer->draw(*game);
                CanyonCliffCapture::frame(out/(name+suffix+".png"));
                return canyonInk::fog(sim,game->canyonMap);
            };
            if(f.room!=0) {
                capture("-unvisited");
                sim.jumpDebug(f.room,false);
            }
            require(sim.room==f.room,"active crossing room");
            const auto mask=capture("-active");
            const auto full=capture("-reveal",true);
            require(mask!=full && capture("-restored")==mask,"river reveal leaked into discovery");
            exportState(out,name,sim,sim.room);
            const Map::Survey survey(a);
            auto save=[&](Image image,const char *suffix) {
                if(image.width==2*Map::Width) {
                    const auto *pixels=static_cast<const Color *>(image.data);
                    require(image.data && image.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 &&
                        std::all_of(pixels,pixels+image.width*image.height,[](Color p){return p.a==255;}),
                        "opaque river export "+name+suffix);
                }
                if(image.data && std::string_view(suffix)=="-clean") {
                    // This is the render target clear colour, visible when
                    // the orthographic camera reaches beyond the terrain.
                    const auto *pixels=static_cast<const Color*>(image.data);
                    require(image.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 &&
                        std::none_of(pixels,pixels+image.width*image.height,[](Color p) {
                            return p.r==16 && p.g==30 && p.b==33;
                        }),"bare background on river export "+name);
                }
                if(image.data && std::string_view(suffix)=="-key") {
                    const Color border=GetImageColor(image,survey.keyLeft*2+1,20);
                    require(border.r==255 && border.g==203 && border.b==84,"river key position "+name);
                }
                const bool ok=image.data && ExportImage(image,(out/(name+suffix+".png")).string().c_str());
                UnloadImage(image);
                require(ok,"river atlas export "+name);
            };
            auto bitmap=GenImageColor(Map::Width,Map::Height,WHITE);
            for(size_t i=0;i<mask.size();++i)static_cast<Color*>(bitmap.data)[i].a=mask[i];
            save(bitmap,"-mask");
            save(renderer->captureSurvey(*game,1,false),"-land");
            save(renderer->captureSurvey(*game,2,false),"-clean");
            save(renderer->captureSurvey(*game,2,true),"-key");
            std::cout<<"PASS river views "<<name<<" owner "<<f.room+1<<" scale "<<survey.scale<<std::endl;
        }
    }
    static void mapBends() {
        using canyonInk::DashStrip;
        using junction::require;
        // Measured #valley room buttons in desktop Chrome. The compact CSS
        // rule caps width even when a short landscape window has large type.
        struct Button { int w,h; float width,tall,shortLine; };
        for(const auto sample:std::array<Button,10>{{
            {640,480,20,23,20},{850,600,20,23,20},{851,600,21,23,21},
            {1024,768,22.515625f,25,22.515625f},{1280,480,20,30,26},
            {1280,800,28.15625f,30,28.15625f},{1366,768,30.046875f,31,30.046875f},
            {1440,900,31.671875f,33,31.671875f},{1920,1080,40,40,40},{3840,2160,40,40,40}}}) {
            for(int symbol:{0x2726,0x2713,0x2605,0x2620,0x25b2,0x2022,Map::ShopPin,Map::InsideMine}) {
                const auto r=Map::pinRadii(sample.w,sample.h,symbol);
                const float h=symbol<0?sample.width:
                    (symbol==0x25b2 || symbol==0x2022)?sample.shortLine:sample.tall;
                require(2*r.x==sample.width && 2*r.y==h,"room marker dimensions "+std::to_string(sample.w));
            }
        }
        const auto check=Map::pinRadii(640,480,0x2713);
        require(Map::pinContains({0,11},{},check,false) && !Map::pinContains({11,0},{},check,false) &&
                !Map::pinContains({8,8},{},check,false) && Map::pinContains({11,0},{},check,true) &&
                !Map::pinContains({12,0},{},check,true),"marker ellipse and selected hit target");
        // The SVG probe draws 1024 subpixel translations of each cap.
        // Check the measured subdivisions from the smallest viewport to 4K.
        struct Probe : canyonInk::SvgInk {
            Probe():SvgInk(1,1) {}
            using SvgInk::capSegments;
            using SvgInk::line;
            Color sample() const {return withShadow(2,BLACK).front();}
        };
        require(Probe::capSegments(1.01f)==3 && Probe::capSegments(1.61f)==3 &&
                Probe::capSegments(2.01f)==4 && Probe::capSegments(2.72f)==4 &&
                Probe::capSegments(3.63f)==5 && Probe::capSegments(5.45f)==6,
                "desktop SVG round caps");
        // Use the top row to isolate coverage from the one-pixel shadow.
        Probe probe;
        constexpr unsigned char levels[]{64,127,191,255};
        constexpr float offsets[]{.375f,.875f,.125f,.625f};
        for(int i=0;i<4;++i) {
            const float x=offsets[i],y=(i+.5f)*.25f;
            const Vector2 a{x-.0625f,y},b{x+.0625f,y};
            probe.line(a,b,.125f,WHITE);
            probe.line(a,b,.125f,WHITE);
            const auto c=probe.sample();
            require(c.a==levels[i] && c.r==255 && c.g==255 && c.b==255,
                    "SVG paths resolve once per covered sample");
        }
        // Both legs are shorter than the radius. Only the outside
        // endpoints should move, even for a turn in the other direction.
        for(float side:{1.f,-1.f}) {
            DashStrip a({0,0},{1,0},{1,0},2),b({1,0},{1,side},{0,side},2);
            require(a.miter(b,{1,0},2),"right-angle route join");
            auto along=side>0?a.rightEnd:a.leftEnd,across=side>0?b.rightStart:b.leftStart;
            require(along.x==3 && along.y==-2*side && across.x==along.x && across.y==along.y,
                    "shared outer endpoint");
            auto u=side>0?a.leftEnd:a.rightEnd,v=side>0?b.leftStart:b.rightStart;
            require(u.x==1 && u.y==2*side && v.x==-1 && v.y==0,"short inside edges stay in place");
        }
        DashStrip in({0,0},{1,0},{1,0},1),back({1,0},{0,0},{-1,0},1);
        require(!in.miter(back,{1,0},1) && in.rightEnd.x==1 && back.rightStart.x==1,
                "reversing path falls back to a bevel");
        DashStrip limit({1,0},{.125f,std::sqrt(15.f)/8},{-.875f,std::sqrt(15.f)/8},1);
        require(in.miter(limit,{1,0},1) && std::abs(std::hypot(in.rightEnd.x-1,in.rightEnd.y)-4)<.00001f,
                "four-radius miter limit is inclusive");
    }
    static void mapBlur() {
        // A 2px canvas mask blur has box widths 4, 4 and 5. Their
        // convolution is symmetric, with a single rounding per axis.
        constexpr int w=33,h=25;
        constexpr int kernel[]{1,3,6,10,13,14,13,10,6,3,1};
        canyonInk::Mask original(w*h);
        // Include all four edges. Cropping intermediate box passes used to
        // conceal part of a crossing that reached the left edge.
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)
            original[y*w+x]=static_cast<unsigned char>((13*x+29*y+41*x*y)%256);
        auto mask=original;
        canyonInk::blur(mask,w,h,0);
        junction::require(mask==original,"map zero blur");
        canyonInk::blur(mask,w,h,2);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
            int vertical=0;
            for(int j=std::max(-y,-5);j<=std::min(h-1-y,5);++j) {
                int horizontal=0;
                for(int i=std::max(-x,-5);i<=std::min(w-1-x,5);++i)
                    horizontal+=kernel[i+5]*original[(y+j)*w+x+i];
                vertical+=kernel[j+5]*((horizontal+40)/80);
            }
            junction::require(mask[y*w+x]==(vertical+40)/80,"map shadow coverage");
        }
        // The odd widths 3, 3 and 3 give a 7/27 central weight. A
        // one-pixel image needs both tails even though they fall outside it.
        canyonInk::Mask impulse{255};
        canyonInk::blur(impulse,1,1,1.6f);
        junction::require(impulse[0]==17,"odd map kernel extends beyond canvas");
        constexpr unsigned char steps[]{0,64,64,128,128,192,192,255,255};
        for(int i=0;i<=8;++i) {
            const float centre=84+i/8.f;
            junction::require(canyonInk::horizontalCoverage(centre,16,100)==steps[i] &&
                              canyonInk::horizontalCoverage(centre,16,68)==steps[std::max(0,7-i)],
                              "horizontal map stroke coverage");
        }
    }
    // The survey uses world coordinates. Rotate the samples with each
    // bridge and read both the terrain photo and the composited map.
    static std::vector<unsigned char> river(const Renderer &renderer,const Game &game) {
        using junction::require;
        const auto &arena=game.run->arena;
        const auto &f=*arena.canyon->basin()->ford;
        const Map::Survey survey(arena);
        const auto &photo=renderer.surveyPhoto_;
        require(photo.size()==Map::Width*Map::Height,"river survey dimensions");
        auto plate=LoadImageFromTexture(renderer.surveyTexture_);
        require(plate.data && plate.width==Map::Width && plate.height==Map::Height,"river map dimensions");
        auto sample=[&](float x) {
            int raw=0,shown=0,count=0;
            auto teal=[](Color p){return int(std::min(p.g,p.b))-p.r;};
            // The course bends immediately beyond a rail. Sample the
            // actual wet channel there, avoiding dry sand and stone.
            for(int i=-5;i<=5;++i)for(int j=-7;j<=7;++j) {
                const auto site=f.at(x+i*.16f,j*.17f);
                if(x!=0 && arena.canyon->height(site.x,site.z)>=CanyonTerrain::WaterLevel)continue;
                const auto p=survey.pixel(add(site,{0,.85f,0}));
                if(p.x<0 || p.y<0 || p.x>=Map::Width || p.y>=Map::Height)continue;
                raw+=teal(photo.at(int(p.y)*Map::Width+int(p.x)))>20;
                shown+=teal(GetImageColor(plate,int(p.x),int(p.y)))>20;
                ++count;
            }
            require(count>0,"empty bridge sample");
            return std::pair{100*raw/count,100*shown/count};
        };
        const auto [west,left]=sample(-4.3f);
        const auto [east,right]=sample(4.3f);
        const auto [deck,wood]=sample(0);
        const auto *pixels=static_cast<unsigned char *>(plate.data);
        std::vector<unsigned char> copy(pixels,pixels+GetPixelDataSize(plate.width,plate.height,plate.format));
        UnloadImage(plate);
        std::cout<<"RIVER MAP water % terrain "<<west<<' '<<deck<<' '<<east
                 <<" visible "<<left<<' '<<wood<<' '<<right<<std::endl;
        require(west>=50 && east>=50 && deck<10,"water and wooden bridge in terrain survey");
        if(game.canyonMap.reveal)require(left>=50 && right>=50 && wood<10,"water and planks on revealed map");
        else if(Map::seen(*game.run,f.room))
            require(left>=25 && right>=25 && wood<10,"missing active river crossing");
        else require(left<10 && right<10,"undiscovered water visible through fog");
        return copy;
    }
    static const char *role(int i,const RoomLayout &r) {
        return !i?"start":r.center.y>2.85f?"upper":r.kind==RoomKind::Boss?"boss":
               r.kind==RoomKind::Power?"treasure":r.kind==RoomKind::Shop?"rest":"fight";
    }
    static void exportState(const Path &out,const std::string &name,const Simulation &sim,int selected,
                            const Map *preview=nullptr) {
        const auto &arena=sim.arena;
        const Map::Survey survey(arena);
        std::ofstream data(out/(name+".json"));
        data<<std::setprecision(10)<<std::boolalpha;
        const int w=GetScreenWidth(),h=GetScreenHeight();
        const auto box=Map::mini(w,h);
        data<<"{\"width\":"<<w<<",\"height\":"<<h<<",\"box\":["<<box.x<<','<<box.y<<','<<box.width<<','<<box.height
            <<"],\"level\":"<<sim.room<<",\"selected\":"<<selected<<",\"scale\":"<<survey.scale;
        // The donor camera and discovery renderer need world geometry, even
        // for the original atlas suite when its entrance contains a ford.
        if(const auto *basin=arena.canyon->basin();basin && basin->ford) {
            const auto &f=*basin->ford;
            data<<",\"ford\":["<<f.room<<','<<f.centre.x<<','<<f.centre.z<<','<<f.across.x<<','
                <<f.across.z<<','<<f.halfSpan<<','<<f.fall.x<<','<<f.fall.z<<']';
        }
        data<<",\"rooms\":[";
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
            data<<",\"bounds\":["<<room.bounds.min.x<<','<<room.bounds.min.z<<','
                <<room.bounds.max.x<<','<<room.bounds.max.z<<']';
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
                <<",\"open\":"<<link.open()<<",\"locked\":"<<link.locked<<",\"points\":[";
            bool sep=false;
            for(auto p:arena.canyon->trails.at(i)) {
                if(sep)data<<',';
                sep=true;
                data<<'{';location(p);data<<'}';
            }
            data<<"]}";
        }
        data<<"],\"reveal\":"<<(preview && preview->reveal)<<",\"route\":[";
        comma=false;
        for(auto p:Map::thread(sim,preview?preview->inspect(sim,false).links:Map::route(sim,selected))) {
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
        std::ofstream controls;
        if(!out.empty())controls.open(out/"hud-controls.tsv");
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
            const auto active=Map::active(w,h);
            const auto stock=Map::stock(w,h);
            require(stock.y>dash.y+dash.height && active.y>=stock.y+18 && active.height>=27 &&
                    !CheckCollisionRecs(active,Map::mini(w,h)),"inventory spacing "+name);
            // Look for opaque sprite pixels in the actual HUD. The golden key
            // shares the coin palette, so check the two slots separately.
            const float scale=std::min(Map::inventoryScale(w,h),1.15f);
            auto iconPixels=[&](float x,float right,float top,float bottom,Color color) {
                int n=0;
                for(int y=int(top);y<bottom;++y)for(int col=int(x);col<right;++col)
                    n+=ColorIsEqual(GetImageColor(image,col,y),color);
                return n;
            };
            const auto &key=sim.goldenKey?hudIcons::GoldenKey:hudIcons::Key;
            require(iconPixels(stock.x,dash.x,dash.y-3,stock.y,hudIcons::Dash.palette[1])>=12 &&
                    iconPixels(stock.x,stock.x+32*scale,stock.y-2,active.y,hudIcons::Coin.palette[1])>=12 &&
                    iconPixels(stock.x+56*scale,stock.x+104*scale,stock.y-2,active.y,key.palette[1])>=12 &&
                    iconPixels(stock.x+115*scale,active.x+active.width,stock.y-2,active.y,hudIcons::Dynamite.palette[1])>=12 &&
                    iconPixels(stock.x+115*scale,active.x+active.width,stock.y-2,active.y,hudIcons::Dynamite.palette[3])>=12,
                    "visible dash, coin, key and dynamite icons "+name);
            int segments=0,lettersHigh=0;
            bool previous=false;
            for(int x=int(active.x);x<active.x+active.width;++x) {
                const auto p=GetImageColor(image,x,int(active.y+active.height)-4);
                const bool lit=p.r==112 && p.g==204 && p.b==180;
                if(lit&&!previous)++segments;
                previous=lit;
            }
            for(int y=int(active.y)+2;y<active.y+active.height-5;++y) {
                for(int x=int(active.x)+4;x<active.x+active.width-4;++x) {
                    const auto p=GetImageColor(image,x,y);
                    if(sim.activeItem->charge==4 ? p.r<90 : p.r>175) {++lettersHigh;break;}
                }
            }
            require(segments==sim.activeItem->charge && lettersHigh>=11,"readable flask label and distinct charges "+name);
            std::cout<<"INVENTORY "<<name<<" "<<w<<" "<<h<<" label rows "<<lettersHigh<<" charges "<<segments<<std::endl;
            const auto shortcut=Map::shortcut(w,h,sim);
            const auto physical=[&](Rectangle r) {
                return Rectangle{r.x*w/1280,r.y*h/800,r.width*w/1280,r.height*h/800};
            };
            const auto strip=physical(expeditionHud::items(game.ownedItemTypes(),true));
            require(game.ownedItemTypes()>0 && !CheckCollisionRecs(strip,shortcut) &&
                    !CheckCollisionRecs(strip,bar) && (!hp||!CheckCollisionRecs(shortcut,bar)) &&
                    (!sim.heldTrinket||!CheckCollisionRecs(shortcut,physical(expeditionHud::Trinket))),
                    "separate map, inventory, charm and boss targets "+name);
            int panel=0,letters=0;
            for(int y=int(shortcut.y)+3;y<shortcut.y+shortcut.height-3;++y)
                for(int x=int(shortcut.x)+3;x<shortcut.x+shortcut.width-3;++x) {
                    const auto pixel=GetImageColor(image,x,y);
                    panel+=pixel.r<40 && pixel.g<55 && pixel.b<55;
                    letters+=pixel.r>200 && pixel.g>185 && pixel.b>150;
                }
            require(panel>shortcut.width*13 && letters>80,"map shortcut visible after collecting an item "+name);
            if(!out.empty()) {
                require(ExportImage(image,(out/("hud-"+name+".png")).string().c_str()),"export HUD");
                data<<name<<'\t'<<w<<'\t'<<h<<'\t'<<ready<<'\t'<<hp<<'\t'<<gold<<'\t'<<red<<'\n';
                controls<<std::setprecision(10)<<name<<'\t'<<shortcut.x<<'\t'<<shortcut.y<<'\t'
                        <<shortcut.width<<'\t'<<shortcut.height<<'\t'<<game.ownedItemTypes()
                        <<'\t'<<panel<<'\t'<<letters<<'\n';
            }
            UnloadImage(image);
            if(!out.empty() && (name=="damaged"||name=="cooldown"||name.starts_with("full-")||name.starts_with("loaded-"))) {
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
            resize(width,height);
            check("full-"+std::to_string(width));
            if(width==640) {
                const auto collected=sim.moneyCollected;
                const int oldKeys=sim.keys,oldCharges=sim.dynamite;
                const bool golden=sim.goldenKey;
                sim.moneyCollected+=99-sim.money();
                sim.keys=sim.dynamite=99;
                sim.goldenKey=true;
                check("gold-640");
                sim.moneyCollected=collected;
                sim.keys=oldKeys;sim.dynamite=oldCharges;sim.goldenKey=golden;
            }
        }
        sim.jumpDebug(sim.finalRoom(),true);
        sim.messageTime=0;
        require(sim.boss() && sim.bossHealthFraction(*sim.boss())==1,"boss present");
        check("boss");
        // Stress only presentation. Restore the original inventory before
        // stepping combat. Press at the edges of the real, resized targets.
        const auto items=sim.items;
        const auto charm=sim.heldTrinket;
        const auto duration=sim.stats.duration;
        const auto shots=sim.stats.shots;
        for(int i=0;i<ItemCount;++i)sim.items.emplace_back(ItemId(i));
        sim.heldTrinket=WhipWormKey;
        auto event=[](unsigned type,int code,int y=0){PlayAutomationEvent({0,type,{code,y,0,0}});};
        auto hudFrame=[&] {
            game.update(0);
            BeginDrawing();
            const auto action=renderer.draw(game);
            EndDrawing();
            game.perform(action);
        };
        auto click=[&](int x,int y) {
            event(7,x,y);hudFrame();
            require(game.pointerOverControls(),"HUD click reached the world");
            event(6,MOUSE_BUTTON_LEFT);hudFrame();
            event(5,MOUSE_BUTTON_LEFT);hudFrame();
        };
        for(auto [width,height]:{std::pair{640,480},{1024,640},{1024,768},{1368,797},{1920,1080},{1280,800}}) {
            resize(width,height);
            event(7,width/2,height/2);hudFrame();
            check(height==640?"loaded-minimum":"loaded-"+std::to_string(width));
            const auto shortcut=Map::shortcut(width,height,sim);
            const auto mini=Map::mini(width,height);
            for(auto target:{shortcut,mini}) {
                click(int(target.x+3),int(target.y+3));
                require(game.canyonMap.open && !game.buildOpen,"map opens in combat with inventory");
                event(2,KEY_ESCAPE);hudFrame();event(1,KEY_ESCAPE);hudFrame();
                require(!game.canyonMap.open && !game.paused,"Escape closes only the map");
            }
            const auto strip=expeditionHud::items(game.ownedItemTypes(),true);
            click(int((strip.x+15)*width/1280),int((strip.y+15)*height/800));
            require(game.buildOpen && !game.canyonMap.open,"inventory click opens build");
            game.perform(Action::CloseBuild);
            require(sim.stats.duration==duration && sim.stats.shots==shots && !sim.moveDestination() &&
                    sim.boss() && sim.bossHealthFraction(*sim.boss())==1,"HUD input changed combat");
            std::cout<<"PASS inventory and both map controls at "<<width<<" x "<<height
                     <<" with "<<game.ownedItemTypes()<<" items, charm and live boss"<<std::endl;
        }
        event(7,640,400);
        sim.items=items;
        sim.heldTrinket=charm;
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
        resize(640,480);
        const auto flask=Map::active(640,480);
        const auto previousShots=sim.stats.shots;
        require(sim.activeItem->charge==YumHeartCharges,"charged after boss");
        click(int(flask.x+flask.width)-2,int(flask.y+flask.height)-2);
        game.update(Tick);
        require(sim.activeItem->charge==0 && sim.stats.shots==previousShots && !sim.moveDestination(),
                "resized flask edge uses item without world input");
        resize(1280,800);
        std::cout<<"PASS HUD half-heart hit, pickups, active use, dodge, 12 hearts at 3 sizes, boss damage and defeat"<<std::endl;
    }

    static void resize(int w,int h) {
        if(GetScreenWidth()!=w || GetScreenHeight()!=h) {
            SetWindowSize(w,h);
            // GLFW reports the requested size before an asynchronous window
            // resize has necessarily reached the back buffer. Check a blank
            // frame at all four corners before recording any game pixels.
            bool ready=false;
            for(int frame=0;frame<12 && !ready;++frame) {
                const Color probe{41,static_cast<unsigned char>(83+frame),171,255};
                BeginDrawing();
                ClearBackground(BLACK);
                for(int y:{0,h-2})for(int x:{0,w-2})DrawRectangle(x,y,2,2,probe);
                rlDrawRenderBatchActive();
                auto image=LoadImageFromScreen();
                EndDrawing();
                ready=image.width==w && image.height==h;
                for(int y:{0,h-1})for(int x:{0,w-1})
                    ready=ready && ColorIsEqual(GetImageColor(image,x,y),probe);
                UnloadImage(image);
            }
            junction::require(ready,"map back buffer resize to "+std::to_string(w)+"x"+std::to_string(h)+
                                    ", received "+std::to_string(GetRenderWidth())+"x"+std::to_string(GetRenderHeight()));
        }
        junction::require(GetScreenWidth()==w&&GetScreenHeight()==h,"map resize");
    }
    static void captureMini(Renderer &renderer,const Simulation &sim,const Path &out,
                            const std::string &name,int selected) {
        const auto box=Map::mini(GetScreenWidth(),GetScreenHeight());
        if(!out.empty())exportState(out,name,sim,selected);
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
            junction::require(contrast>25,"minimap drawn on both backgrounds "+name);
            if(!out.empty())junction::require(ExportImage(image,(out/(name+(i?"-dark":"-sand")+"-roughshod.png")).string().c_str()),"map crop");
            UnloadImage(image);
            junction::require(sim.roomClear==clear,"map render leaves state unchanged");
        }
        junction::require(renderer.miniTexture_.id,"minimap texture "+name);
    }

    // Exercise the same native renderer when the public graph grows or the
    // CSS width switches between its lower clamp, fractional range and cap.
    static void mapRange(const Path &directory,const Path &out,bool checkSnap) {
        using junction::require;
        require(!out.empty(),"map range output path");
        std::filesystem::create_directories(out/"presets");
        Renderer renderer;
        struct Case { int seed,count,percent,span; };
        const Case cases[]={{42,9,110,0},{42,9,111,0},{72,10,75,10},{13,11,110,0},
                            {15,12,150,20},{38,13,75,10},{83,14,111,0},{879,15,150,20}};
        std::ofstream index(out/"states.txt");
        int views=0;
        for(auto [seed,count,percent,span]:cases) {
            const auto tag=std::to_string(seed)+"-"+std::to_string(count)+"-"+std::to_string(percent);
            Game game(directory/(tag+".save"));
            game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
            game.rememberBalancePreset();
            game.seedText=std::to_string(seed);
            game.enableExhibition(true,0,true,true,true);
            auto settings=game.currentOverrides();
            settings.name="Canyon map "+tag;
            settings.setValue("canyon.rooms",count);
            settings.balance->roomSizeScale=percent/100.f;
            if(span)settings.balance->roomMinHalfTiles=settings.balance->roomMaxHalfTiles=span/2;
            game.applyOverrides(settings,game.overrideEditRevision());
            auto &sim=*game.run;
            require(sim.arena.isCanyonFloor() && sim.arena.roomCount()==count &&
                    std::abs(sim.roomSizeScale-percent/100.f)<.00001f && sim.room==0 &&
                    (!span || (sim.roomMinHalfTiles==span/2 && sim.roomMaxHalfTiles==span/2)),
                    "map range layout "+tag);
            // Save the applied profile. Recreate it via the normal expedition
            // startup, with only the seed and imported settings provided.
            const auto file=out/"presets"/(tag+".json");
            const auto applied=game.currentOverrides();
            applied.save(file);
            const auto loaded=OverrideProfile::load(file);
            require(loaded==applied,"map experiment round trip "+tag);
            auto campaign=std::make_unique<Game>(directory/(tag+"-campaign.save"));
            campaign->seedText=std::to_string(seed);
            campaign->enableCanyonExpedition(true,{},&loaded);
            const auto &fresh=*campaign->run;
            require(campaign->currentOverrides()==applied && fresh.room==0 &&
                    fresh.expedition.seed==uint64_t(seed) && fresh.arena.roomCount()==count &&
                    fresh.arena.canyon->trails.size()==sim.arena.canyon->trails.size(),
                    "fresh campaign settings "+tag);
            for(int i=0;i<count;++i) {
                const auto &a=sim.arena.rooms[i], &b=fresh.arena.rooms[i];
                require(distance(a.center,b.center)==0 && a.secret==b.secret &&
                        role(i,a)==std::string(role(i,b)),"campaign room marker "+tag);
            }
            for(size_t i=0;i<sim.arena.canyon->trails.size();++i) {
                const auto &a=sim.arena.canyon->trails[i], &b=fresh.arena.canyon->trails[i];
                require(a.size()==b.size() && std::equal(a.begin(),a.end(),b.begin(),
                    [](Vector3 from,Vector3 to){return distance(from,to)==0;}),
                    "campaign trail "+tag);
            }
            std::cout<<"PRESET "<<tag<<" public and secret sites "<<count
                     <<" trails "<<sim.arena.canyon->trails.size()<<std::endl;
            for(bool explored:{false,true}) {
                if(explored) {
                    // Controlled discovery only. Keep the active upper marker and
                    // uncleared boss. Do not visit any detached mine pockets.
                    for(int i=0;i<sim.arena.roomCount();++i) {
                        if(!sim.arena.roomShownOnMap(i))continue;
                        sim.rooms[i].visited=true;
                        sim.rooms[i].cleared=i!=sim.finalRoom() && i!=C::West;
                    }
                    sim.room=C::West;
                    sim.roomClear=false;
                }
                // At the second set of widths the CSS left edge lands at
                // exactly half a pixel after layout. Both sides of the
                // 155px clamp exercise the fixed right margin.
                constexpr std::array normal{640,700,701,1111,1409,1410};
                constexpr std::array snaps{768,968,1118,1368,1417,1917};
                for(int width:checkSnap?snaps:normal) {
                    resize(width,width<900?481:797);
                    if(checkSnap) {
                        const auto box=Map::mini(GetScreenWidth(),GetScreenHeight());
                        require(box.x-std::floor(box.x)==.5f,"SVG half-pixel origin at "+std::to_string(width));
                    }
                    const auto name=tag+(explored?"-upper-":"-entry-")+std::to_string(width);
                    captureMini(renderer,sim,out,name,sim.room);
                    index<<name<<'\n';
                    ++views;
                }
            }
        }
        require(index.good() && views==96,"map range count");
        std::cout<<"PASS "<<views<<" minimap states on two backgrounds"<<std::endl;
    }

    // The preview frames below change the selected room without moving the
    // player. Walk each displayed route on its own copy of the real floor.
    static void walkPreview(const Simulation &start,const std::string &name,
                            int from,int to,const std::vector<int> &links) {
        using junction::require;
        auto run=std::make_unique<Simulation>(start);
        run->jumpDebug(from,false);
        Map walker;
        walker.selected=to;
        const auto preview=walker.inspect(*run,false);
        require(preview.walkable && preview.links==links,name+" walkable preview");
        walker.walkTo=to;
        size_t leg=0;
        int ticks=0;
        const int clears=run->stats.rooms;
        while(walker.walkTo>=0 && ticks<5000) {
            const int before=run->room;
            walker.advanceTravel(*run,false);
            run->step({});
            ++ticks;
            if(before==run->room)continue;
            require(leg<links.size(),name+" unexpected extra room");
            const auto &ends=run->arena.passages[links[leg]].rooms;
            require((ends[0]==before && ends[1]==run->room) || (ends[1]==before && ends[0]==run->room),
                    name+" left preview at leg "+std::to_string(leg)+" from "+std::to_string(before)+
                    " to "+std::to_string(run->room));
            ++leg;
        }
        require(walker.walkTo<0 && leg==links.size() && run->room==to && run->roomClear &&
                run->stats.rooms==clears && !run->dead && !run->moveDestination(),
                name+" stopped in room "+std::to_string(run->room)+" after "+std::to_string(ticks)+" ticks");
        std::cout<<"PASS walked "<<name<<" through "<<leg<<" preview legs in "<<ticks<<" ticks"<<std::endl;
    }

    static void run(const Path &directory,const Path &out,bool routesOnly=false,bool displays=false,
                    bool perimeter=false) {
        using junction::require;
        mapBends();
        mapBlur();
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
        exportBranches(arena);
        if(!out.empty())std::filesystem::create_directories(out);
        auto frame=[&](std::string name) {
            BeginDrawing();renderer.draw(game);
            if(!out.empty())CanyonCliffCapture::frame(out/(name+"-roughshod.png"));else EndDrawing();
        };
        auto click=[&](Rectangle r) {
            PlayAutomationEvent({0,7,{int(r.x+3),int(r.y+3),0,0}});
            PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT,0,0,0}});
            game.update(0);
            BeginDrawing();EndDrawing();
            PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT,0,0,0}});
            BeginDrawing();EndDrawing();
        };
        frame("game");
        const auto &road=arena.passages[C::Road];
        if(routesOnly) {
            auto cleared=std::make_unique<Simulation>(sim);
            auto prepare=[&](int i) {
                cleared->jumpDebug(i,false);
                if(!cleared->roomClear)cleared->clearRoomDebug();
                sim.rooms[i].visited=sim.rooms[i].cleared=true;
            };
            // Same terrain and discovery for the selected and unselected
            // frames. Only the presentation state changes between them.
            for(int i:{road.rooms[0],road.rooms[1],int(C::West),int(C::East)})
                prepare(i);
            // The stair, chute and trestle stay in the transparent center
            // of #valley:after. The northwest trail reaches its shaded rim.
            if(perimeter)for(int i:{5,8})prepare(i);
            sim.roomClear=true;
            game.canyonMap.open=true;
            // Let the exhibition startup release guard see a neutral frame
            // before the first button press, just as a real visitor does.
            game.update(0);
            require(game.exhibition->inputReady && game.canyonMap.open,"atlas input ready");
            const int south=road.rooms[0];
            using Size=std::pair<int,int>;
            constexpr std::array<Size,5> reference{{{640,480},{1024,768},{1280,800},{1368,797},{1920,1080}}};
            constexpr std::array<Size,5> additional{{{1280,720},{1366,768},{1440,900},{2560,1440},{3840,2160}}};
#if defined(_WIN32)
            // Win32 can clamp the hidden GLFW window to the monitor's tracking
            // limit. Give the test window enough room for the largest sample.
            if(displays) {
                SetWindowState(FLAG_WINDOW_RESIZABLE);
                SetWindowMaxSize(additional.back().first,additional.back().second);
            }
#endif
            for(auto [width,height]:displays?additional:reference) {
                resize(width,height);
                const auto ui=Map::controls(arena,width,height);
                if(!out.empty()) {
                    std::ofstream data(out/("panels-"+std::to_string(width)+".tsv"));
                    auto row=[&](const char *id,Rectangle r) {
                        data<<std::setprecision(10)<<id<<'\t'<<r.x<<'\t'<<r.y<<'\t'<<r.width<<'\t'<<r.height<<'\n';
                    };
                    row("log",ui.log);row("location",ui.location);row("backAtlas",ui.back);
                    row("exportMap",ui.exportMap());row("exportTerrain",ui.exportTerrain());
                    row("devMap",ui.reveal());row("ride",ui.ride());
                }
                auto pair=[&](std::string prefix,int from,int to,std::vector<int> links) {
                    sim.room=from;
                    require(Map::route(sim,to)==links,"route direction "+prefix);
                    const auto name=prefix+"-"+std::to_string(width);
                    if(!out.empty())exportState(out,name,sim,to);
                    game.canyonMap.selected=to;
                    auto exportPins=[&](const char *view) {
                        if(out.empty())return;
                        std::ofstream file(out/(name+view+"-pins.tsv"));
                        file<<"room\tx\ty\twidth\theight\tsymbol\tactive\n"<<std::setprecision(10);
                        for(const auto &marker:Map::pins(arena,width,height,false)) {
                            if(!game.canyonMap.visible(sim,marker.room,false))continue;
                            const auto &b=renderer.atlasStyle_.badges.at(marker.room);
                            const float scale=b.selected?Map::SelectedScale:1.f;
                            file<<marker.room<<'\t'<<b.x<<'\t'<<b.y<<'\t'<<2*scale*b.rx<<'\t'
                                <<2*scale*b.ry<<'\t'<<b.symbol<<'\t'<<b.selected<<'\n';
                        }
                    };
                    frame(name+"-atlas");
                    exportPins("-atlas");
                    require(renderer.atlasStyle_.lettering.id &&
                            renderer.atlasStyle_.lettering.id!=rlGetShaderIdDefault(),"map lettering shader");
                    const int divisor=width==640?2:1;
                    require(renderer.surveyTexture_.width==Map::Width/divisor &&
                            renderer.surveyTexture_.height==Map::Height/divisor &&
                            renderer.surveyPhoto_.size()==size_t(Map::Width)*Map::Height,
                            "wrong survey texture level or changed source photograph "+name);
                    const auto &layer=renderer.surveyRoute_;
                    require(layer.texture.id && layer.links==links && layer.from==from &&
                            layer.width==width && layer.height==height,"wrong route layer "+name);
                    if(width==(displays?additional:reference).front().first)
                        walkPreview(*cleared,prefix,from,to,layer.links);
                    if(perimeter) {
                        // Inspect the actual layer before the pins cover it. The
                        // inner dashes stay cream. The outer ones pass through
                        // the first interval of the original CSS gradient.
                        auto ink=LoadImageFromTexture(layer.texture);
                        require(ink.data,"missing perimeter route "+name);
                        const auto box=Map::viewport(width,height);
                        std::array<int,3> solid{};
                        for(int y=0;y<ink.height;++y)for(int x=0;x<ink.width;++x) {
                            const auto p=GetImageColor(ink,x,y);
                            if(p.a!=255)continue;
                            const double u=(layer.x+x+.5-box.x)/box.width-.46;
                            const double v=(layer.y+y+.5-box.y)/box.height-.46;
                            const double d=std::hypot(u,v)/(.54*std::sqrt(2.));
                            const double a=std::clamp((d-.42)/.37,0.,1.)/3.;
                            // Partial coverage over the blurred shadow can also
                            // reach alpha 255. It must stay below the solid ink.
                            const int r=int(std::round(255-198*a)),g=int(std::round(242-216*a));
                            const int b=int(std::round(182-160*a));
                            require(p.r<=r && p.g<=g && p.b<=b,"route brighter than solid ink "+name);
                            if(p.r==r && p.g==g && p.b==b)++solid[d<=.42?0:d<.49?1:2];
                        }
                        UnloadImage(ink);
                        require(solid[0] && solid[1] && solid[2],"missing solid route colour "+name);
                    }
                    const auto id=layer.texture.id;
                    const auto &style=renderer.atlasStyle_;
                    require(style.glyphs && style.badges.at(to).selected && style.badges.at(to).texture.id,
                            "selected marker rendered "+name);
                    const auto pin=style.badges.at(to).texture.id;
                    BeginDrawing();renderer.draw(game);EndDrawing();
                    require(layer.texture.id==id && style.badges.at(to).texture.id==pin,"unchanged route rebuilt");
                    game.canyonMap.selected=from;
                    frame(name+"-off");
                    exportPins("-off");
                    require(sim.room==from && sim.roomClear && Map::route(sim,from).empty() &&
                            Map::route(sim,to)==links && !sim.moveDestination(),"preview changed travel");
                };
                if(perimeter) {
                    pair("outbound",5,8,{9});
                    pair("inbound",8,5,{9});
                    pair("ridge",C::West,8,{C::Stairs,8,9});
                } else {
                    pair("climb",south,C::East,{C::Road,C::Stairs,C::Deck});
                    pair("drop",C::East,south,{C::Chute});
                    pair("return",C::West,south,{C::Stairs,C::Road});
                }
                // Use real pointer events, including the edges of the controls
                // where a 1280 x 800 hit box can miss at another aspect ratio.
                auto &state=game.canyonMap;
                if(perimeter && width==640) {
                    // This pixel is in the cleared button but outside the old
                    // ten-pixel circle. Exercise the real map input path.
                    for(const auto &pin:Map::pins(arena,width,height,false))if(pin.room==8) {
                        click({std::round(pin.center.x)-3,std::round(pin.center.y)+8,6,6});
                        require(state.selected==8,"compact marker vertical edge");
                    }
                }
                click(ui.reveal());
                require(state.open && state.reveal,"reveal target "+std::to_string(width));
                click(ui.reveal());
                require(state.open && !state.reveal,"hide target");
                click(ui.back);
                require(!state.open && state.walkTo<0,"return target");
                state={};state.open=true;state.selected=south;
                click(ui.ride());
                require(!state.open && state.walkTo==south,"travel target");
                state={};state.open=true;
            }
            if(!out.empty()) {
                auto land=renderer.captureSurvey(game,1,false);
                require(ExportImage(land,(out/"land.png").string().c_str()),"route terrain");
                UnloadImage(land);
            }
            std::cout<<"PASS 15 route previews and deselections at five viewport sizes"<<std::endl;
            return;
        }
        auto mini=[&](const std::string &name,int selected) {
            const auto before=renderer.miniKey_;
            captureMini(renderer,sim,out,name,selected);
            require(name=="start" || (name=="w1920")==(renderer.miniKey_==before),"cache "+name);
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
        const auto ui=Map::controls(arena,GetScreenWidth(),GetScreenHeight(),false);
        auto preview=[&](const std::string &name,int to,bool reveal,const std::vector<int> &links,
                         std::string_view status) {
            auto &state=game.canyonMap;
            const auto from=sim.room;
            const auto pos=sim.player.position;
            const bool seen=Map::seen(sim,to);
            const auto fog=canyonInk::fog(sim,state);
            state.open=true;state.selected=from;
            game.update(0); // Exhibition startup requires a neutral input frame.
            require(game.exhibition->inputReady && state.open,"preview input ready");
            require(state.inspect(sim,false).status==std::string_view("CURRENT LOCATION"),"combat location");
            if(reveal) {
                require(!seen && !state.visible(sim,to),"hidden before reveal");
                click(ui.reveal());
            }
            for(const auto &pin:Map::pins(arena,GetScreenWidth(),GetScreenHeight(),false))
                if(pin.room==to)click({pin.center.x-3,pin.center.y-3,6,6});
            const auto choice=state.inspect(sim,false);
            require(state.selected==to && state.reveal==reveal,"select "+name);
            require(choice.links==links && !choice.walkable,"preview path "+name);
            require(choice.status==status,"inspect "+name+" received "+choice.status);
            frame(name+"-atlas");
            require(renderer.surveyRoute_.links==links && Map::route(sim,to).empty(),"preview only "+name);
            if(!out.empty())exportState(out,name,sim,to,&state);
            click(ui.ride());
            require(state.open && state.selected==to && state.walkTo==-1 && !sim.moveDestination() &&
                    sim.room==from && distance(pos,sim.player.position)==0,"ride blocked "+name);
            if(reveal) {
                click(ui.reveal());
                require(!state.reveal && state.selected==from && !state.visible(sim,to),"pin hidden again");
            }
            require(Map::seen(sim,to)==seen && canyonInk::fog(sim,state)==fog,"discovery intact "+name);
            state={};
        };
        // The two three-link routes tie. The road appears first in trail.js.
        preview("boss",8,true,{C::Road,8,9},"BOSS ENCOUNTER");
        preview("descent",C::East,true,{C::Road,C::Stairs,C::Deck},"ONE-WAY DESCENT");
        visit(road.rooms[0],true);visit(road.rooms[1],true);
        mini("road",sim.room);
        visit(C::West,false);
        sim.arena.sealRoom(sim.room);
        preview("combat",road.rooms[0],false,{C::Stairs,C::Road},"CLEARED");
        sim.arena.passages[C::Stairs].locked=true;
        game.canyonMap.selected=road.rooms[0];
        require(game.canyonMap.inspect(sim,false).links.empty(),"preview respects key lock");
        sim.arena.passages[C::Stairs].locked=false;
        game.canyonMap={};
        sim.arena.sealRoom(-1);
        mini("climb",C::West);atlas("climb",C::West);
        visit(C::West,true);visit(C::East,false);
        sim.arena.sealRoom(sim.room);
        preview("chute",road.rooms[0],false,{C::Chute},"CLEARED");
        sim.arena.sealRoom(-1);
        std::cout<<"PASS 4 preview routes, combat seals, key lock, one-way descent, disabled ride and discovery"<<std::endl;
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
