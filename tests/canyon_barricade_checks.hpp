#pragma once
#include "render/CanyonBarricades.hpp"

namespace junction {
inline void barricades(const std::filesystem::path &directory,const std::filesystem::path &out) {
    using Style=CanyonBarricades::Style;
    using C=CanyonCrossing;
    const auto path=directory/"entry.save";
    if(!out.empty())std::filesystem::create_directories(out);
    auto game=std::make_unique<Game>(path);
    game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText="715";
    game->enableCanyonExpedition(true);
    auto &start=*game->run;
    require(start.roomClear && start.room==0 && !CanyonBarricades::active(start),"quiet entrance");
    const auto &door=start.arena.passages.at(4);
    require(!door.secret && door.open() && door.rooms[0]==0 && door.rooms[1]==1,"715 east route");
    auto renderer=std::make_unique<Renderer>();
    auto &art=renderer->barricades;
    const auto mouth=art.gate(start.arena,door,1);
    require(mouth.outward.x<-.99f && mouth.width>2 && mouth.base.y<.01f,"ground mouth");
    const auto approach=start.arena.doorApproach(4,1);
    start.walkWithoutInteraction(approach);
    std::cout<<"WALK "<<approach.x<<","<<approach.z<<" gate "<<mouth.base.x<<","<<mouth.base.z
             <<" width "<<mouth.width<<std::endl;
    for(int i=0;i<1800 && start.moveDestination() && start.player.position.x<mouth.base.x-2;++i)start.step({});
    require(start.room==0 && start.moveDestination() && start.player.position.x>=mouth.base.x-2,"real approach walk");
    game->perform(Action::Quit);
    if(!out.empty())std::filesystem::copy_file(path,out/"barricade.save",std::filesystem::copy_options::overwrite_existing);
    std::vector<Color> timber;
    auto capture=[&](const std::string &name,std::optional<Vector3> focus={}) {
        const auto snapshot=[&]{
            return encodeExpedition(*game->run,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
        };
        game->updateCamera(10);
        if(focus) {
            auto &camera=game->camera;
            camera.position=add(*focus,sub(camera.position,camera.target));
            camera.target=*focus;
            camera.fovy=18;
        }
        const auto before=snapshot();
        BeginDrawing();
        renderer->draw(*game);
        if(name.ends_with("-closed")) {
            rlDrawRenderBatchActive();
            auto image=LoadImageFromScreen();
            const auto at=GetWorldToScreen(mouth.at(0,1,0),game->camera);
            int different=0;
            size_t i=0;
            for(int y=int(at.y)-90;y<int(at.y)+90;++y)for(int x=int(at.x)-115;x<int(at.x)+115;++x,++i) {
                const auto c=GetImageColor(image,x,y);
                if(name=="timber-closed")timber.push_back(c);
                else {
                    const auto t=timber.at(i);
                    different+=std::abs(t.r-c.r)+std::abs(t.g-c.g)+std::abs(t.b-c.b)>40;
                }
            }
            UnloadImage(image);
            if(name=="rockfall-closed") {
                std::cout<<"Different gate pixels "<<different<<std::endl;
                require(different>1500,"two distinct barricades at the same entrance");
            }
        }
        if(out.empty())EndDrawing();
        else CanyonCliffCapture::frame(out/(name+".png"));
        require(before==snapshot(),"barricade render changed gameplay");
    };
    std::string firstRun;
    for(Style style:{Style::Timber,Style::Rockfall}) {
        const std::string prefix=style==Style::Timber?"timber-":"rockfall-";
        art.overrideStyle=style;
        game=std::make_unique<Game>(path);
        require(game->paused && game->run && !game->run->godMode,"resume real approach");
        game->enableCanyonExpedition(true);
        game->perform(Action::Resume);
        auto &s=*game->run;
        auto &a=s.arena;
        require(s.room==0 && s.moveDestination() && !CanyonBarricades::active(s),"queued entry");
        capture(prefix+"before");
        for(int i=0;i<300 && s.room==0;++i)s.step({});
        require(s.room==1 && !s.roomClear && s.roomThreats() && CanyonBarricades::active(s),"fight on foot");
        const int hp=s.player.hp;
        for(int link:a.rooms[1].passages) {
            const auto &p=a.passages[link];
            if(p.secret)continue;
            const int side=p.rooms[1]==1;
            const auto &b=p.gates[side];
            require(p.sealed[side] && !p.sealed[1-side] && a.blocked(mul(add(b.min,b.max),.5f),.48f),"every exit sealed");
        }
        int slams=0;
        const int expected=style==Style::Timber?1:0;
        auto audio=[&] {
            s.audioCues.clear();
            art.audio(s);art.audio(s);
            for(const auto &cue:s.audioCues.cues()) {
                require(style==Style::Timber && cue.kind==AudioCueKind::Door,"only timber adds a barricade sound");
                ++slams;
            }
        };
        const auto d=[&] {return s.player.position.x-mouth.base.x;};
        std::cout<<prefix<<"arrival x="<<d()<<" threats="<<s.roomThreats()<<std::endl;
        for(int tick=0;tick<57;++tick) {
            audio();
            if(tick==9)capture(prefix+"impact");
            if(tick==20)capture(prefix+"fall");
            if(tick==29)capture(prefix+"dust");
            if(tick==52)capture(prefix+"closed");
            s.step({});
        }
        require(slams==expected && hp==s.player.hp,"closing sound and no blast damage");
        Input input;
        input.movement=mouth.outward;input.dodge=true;
        const float initial=d();
        s.step(input);
        require(s.player.dodge>0,"dodge started");
        input.dodge=false;
        for(int i=0;i<23;++i) {
            s.step(input);
            require(s.room==1 && !s.roomClear && d()>.6f,"dash or walking leaked through gate");
        }
        std::cout<<prefix<<"dodge "<<initial<<" to "<<d()<<std::endl;
        require(d()<.85f,"witness touches gate");
        const auto sealed=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
        if(firstRun.empty())firstRun=sealed;
        else require(firstRun==sealed,"variant changed combat");
        s.killAll();
        for(int i=0;i<180 && !s.roomClear;++i)s.step({});
        require(s.roomClear && a.passages[4].open() && CanyonBarricades::active(s),"victory releases collision at once");
        for(int i=0;i<42;++i) {
            audio();
            if(i==13)capture(prefix+"collapse");
            s.step({});
        }
        require(!CanyonBarricades::active(s) && slams==2*expected,"opening sound and complete collapse");
        capture(prefix+"clear");
        for(int i=0;i<70 && d()>-1;++i)s.step(input);
        require(d()<-1,"walking back through after victory");
        std::cout<<"PASS "<<prefix<<"entry, dodge, victory, return, barricade sounds="<<slams<<std::endl;
    }
    art.overrideStyle.reset();
    auto &s=*game->run;
    const auto &a=s.arena;
    const auto &deck=a.passages[C::Deck];
    const auto &stairs=a.passages[C::Stairs];
    const auto &road=a.passages[C::Road];
    const auto &chute=a.passages[C::Chute];
    for(auto choice:{std::optional<Style>{},std::optional<Style>{Style::Rockfall}}) {
        art.overrideStyle=choice;
        for(int side:{0,1}) {
            require(art.style(a,stairs,side)==Style::Timber && art.style(a,deck,side)==Style::Timber &&
                    art.style(a,chute,side)==Style::Timber,"boards always use timber on both ends");
            require(art.style(a,road,side)==Style::Rockfall,"lower road stays separate from overhead boards");
        }
    }
    art.overrideStyle.reset();
    const auto upper=art.gate(a,deck,0);
    const auto lower=art.gate(a,stairs,1);
    const auto cut=art.gate(a,road,1);
    require(lower.style==Style::Timber && cut.style==Style::Rockfall && stairs.rooms[0]==road.rooms[1],
            "one encounter has two materials");
    s.jumpDebug(stairs.rooms[0],false);
    require(stairs.sealed[0] && road.sealed[1],"mixed exits sealed");
    auto soundAt=[&](const CanyonBarricades::Gate &gate,int expected) {
        auto trial=std::make_unique<Simulation>(s);
        trial->player.position=gate.at(0,.85f,-1);
        trial->stats.duration=trial->roomEnteredAt+.32;
        trial->audioCues.clear();
        CanyonBarricades check;
        check.audio(*trial);
        require(int(trial->audioCues.cues().size())==expected,"nearest exit controls the sound");
    };
    soundAt(cut,0);soundAt(lower,1);
    for(int i=0;i<54;++i)s.step({});
    capture("mixed",mul(add(lower.base,cut.base),.5f));
    s.clearRoomDebug();
    s.walkWithoutInteraction(a.doorApproach(C::Stairs,0));
    for(int i=0;i<1200 && s.moveDestination();++i)s.step({});
    require(planarDistance(s.player.position,lower.base)<3,"approach wooden stair");
    s.walkWithoutInteraction(a.doorApproach(C::Stairs,1));
    require(s.moveDestination().has_value(),"route up stairs");
    if(!out.empty()) {
        s.checkpointNeeded=true;
        game->advanceRun(Tick,{});
        std::filesystem::copy_file(path,out/"stairs.save",std::filesystem::copy_options::overwrite_existing);
        auto resumed=std::make_unique<Game>(out/"stairs.save");
        require(resumed->paused && resumed->run && resumed->run->moveDestination() &&
                resumed->run->room==stairs.rooms[0],"resumable stair approach");
    }
    for(int i=0;i<600 && s.roomClear && s.moveDestination();++i)s.step({});
    require(s.room==C::West && upper.style==Style::Timber && CanyonBarricades::active(s) && upper.base.y>2.8f &&
            std::abs(lower.base.y)<.01f && deck.sealed[0] && stairs.sealed[1],"mesa and stair foot heights");
    require(!sphereBox({upper.base.x,.85f,upper.base.z},.48f,deck.gates[0]) &&
            sphereBox(upper.at(0,.85f,0),.48f,deck.gates[0]),"deck gate isolated from lower layer");
    for(int i=0;i<54;++i)s.step({});
    capture("mesa");
    s.clearRoomDebug();
    s.jumpDebug(1,false);
    require(s.roomClear && !art.active(s),"cleared revisit stays open");
    s.jumpDebug(7,false);
    require(s.roomClear && !art.active(s),"shop stays open");
    renderer->unload();
    std::cout<<"PASS mixed exits, timber stairs, deck, chute, separate layers, cleared revisit and shop"<<std::endl;
}
} // namespace junction
