#include "autoplay/Headless.hpp"
#include "autoplay/Trials.hpp"
#include "autoplay/Report.hpp"
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "render/Renderer.hpp"
#include "ExpeditionBuild.hpp"
#include <charconv>
#include <fstream>
#include <iostream>

namespace dw::autoplay {
namespace {
void require(bool ok,const std::string &message) {
    if(!ok)throw std::runtime_error(message);
}
Json read(const fs::path &path) {
    std::ifstream in(path);
    require(bool(in),"Missing comparison file "+path.string());
    return Json::parse(in);
}
template<class T> T number(std::string_view text) {
    T value{};
    auto end=text.data()+text.size();
    auto result=std::from_chars(text.data(),end,value);
    require(result.ec==std::errc{} && result.ptr==end && std::isfinite(double(value)),"Invalid replay number");
    return value;
}
struct Options {
    fs::path root;
    int pair=0;
    std::string side="A";
    bool headless=false;
    unsigned cpu=35;
    explicit Options(int argc,char **argv) {
        for(int i=1;i<argc;++i) {
            const std::string_view arg=argv[i];
            if(arg=="--headless"){headless=true;continue;}
            if(arg=="--mute")continue;
            require(i+1<argc,"Missing replay option value");
            const std::string_view value=argv[++i];
            if(arg=="--replay")root=fs::absolute(value).lexically_normal();
            else if(arg=="--pair"){pair=number<int>(value);require(pair>0,"Pair numbers start at 1");}
            else if(arg=="--side")side=value;
            else if(arg=="--cpu-percent")cpu=number<unsigned>(value);
            else throw std::invalid_argument("Replay only accepts the recording and playback options");
        }
        require(!root.empty() && (side=="A" || side=="B") && cpu>=1 && cpu<=100,
                "Use --replay DIR [--pair N --side A|B] [--headless --cpu-percent 1..100]");
        require(!headless || pair,"Headless replay requires a pair number");
    }
};
struct Pair {
    int index;
    uint64_t world,behavior;
    std::string player;
    Json a,b;
    const Json &run(const std::string &side) const {return side=="A"?a:b;}
    std::string label() const {
        return "#"+std::to_string(index)+"    World "+std::to_string(world)+"    "+player+
               "    Behavior "+std::to_string(behavior);
    }
};
Pair readPair(const fs::path &root,int index) {
    auto item=read(root/("pair-"+std::to_string(index))/"result.json");
    return {index,item.at("world"),item.at("behavior"),item.at("player"),item.at("A"),item.at("B")};
}
struct Frame {
    RecordedControls input;
    Vector3 position;
    float health,damage;
    int floor,room,shots,keys,charges;
    uint64_t wallet;
    std::string goal;
    int item,charge,canoe;
    std::string reward;
};

// Decode actual keyboard and cursor samples. Recorded positions are assertions,
// never destinations. Reject unknown formats before issuing any input.
std::vector<Frame> loadFrames(const fs::path &root,const Pair &pair,const std::string &side) {
    const auto &run=pair.run(side);
    require(run.contains("trace"),"No input recording for this attempt");
    const auto path=root/run.at("trace").get<std::string>();
    require(path.parent_path()==root/("pair-"+std::to_string(pair.index))/side/"autoplay","Unexpected trace path");
    std::ifstream stream(path);
    std::string line;
    const auto next=[&] {
        if(!std::getline(stream,line))return false;
        if(!line.empty() && line.back()=='\r')line.pop_back();
        return true;
    };
    require(next() && (line==TraceHeader || line==LegacyTraceHeader),"Missing or incompatible input trace");
    const bool legacy=line==LegacyTraceHeader;
    std::vector<Frame> frames;
    while(next()) {
        std::array<std::string_view,45> columns{};
        std::span fields(columns.data(),legacy?40:45);
        std::string_view remaining=line;
        for(auto &f:fields) {
            auto pos=remaining.find(',');
            require((pos==remaining.npos)==(&f==&fields.back()),"Malformed trace row");
            f=remaining.substr(0,pos);
            if(pos!=remaining.npos)remaining.remove_prefix(pos+1);
        }
        const auto n=number<size_t>(fields[0]);
        if(!fields.back().empty()) {
            require(n==frames.size() && n==run.at("ticks") && n && fields.back()==run.at("outcome").get<std::string>() &&
                    !next(),"Invalid terminal event");
            return frames;
        }
        require(n==frames.size()+1 && fields[1]=="0" && fields[35]==pair.player &&
                number<uint64_t>(fields[36])==pair.behavior,"Trace belongs to a different attempt");
        auto flag=[&](size_t i) {
            require(fields[i]=="0"||fields[i]=="1","Invalid recorded key");
            return fields[i]=="1";
        };
        auto integer=[&](size_t i){return number<int>(fields[i]);};
        auto real=[&](size_t i){return number<float>(fields[i]);};
        PlayerControls controls{flag(11),flag(12),flag(13),flag(14),{real(15),real(16)},flag(17),flag(18),flag(22),flag(28),
                                !legacy && flag(39)};
        const int reward=integer(23);
        require(reward>=0 && reward<=(legacy?1:2),"Invalid reward key");
        require(controls.cursor.x>=0 && controls.cursor.x<1280 && controls.cursor.y>=0 && controls.cursor.y<800,
                "Unsupported recorded viewport");
        frames.push_back({{controls,reward},{real(3),real(4),real(5)},real(6),real(20),
                          integer(27),integer(2),integer(19),integer(24),integer(29),number<uint64_t>(fields[30]),std::string(fields[10]),
                          legacy?-1:integer(40),legacy?-1:integer(41),legacy?-1:integer(42),std::string(columns[43])});
    }
    throw std::runtime_error("Truncated input trace");
}

struct TemporarySession {
    fs::path directory=fs::temp_directory_path()/("roughshod-replay-"+std::to_string(Clock::now().time_since_epoch().count()));
    TemporarySession(){require(fs::create_directory(directory),"Cannot create isolated playback session");}
    ~TemporarySession(){std::error_code ec;fs::remove_all(directory,ec);}
};
struct Playback {
    TemporarySession scratch;
    std::vector<Frame> frames;
    std::unique_ptr<Game> game;
    const Pair &pair;
    std::string side;
    size_t tick=0;
    Playback(const fs::path &root,const Pair &entry,const std::string &selection):
        frames(loadFrames(root,entry,selection)),pair(entry),side(selection) {
        auto setup=OverrideProfile::load(root/(side+".json"));
        game=startTrial(scratch.directory/"play",sourceAssetDirectory()/"gds/preset.json",&setup,pair.world);
    }
    bool done() const {return tick==frames.size();}
    void advance() {
        const auto &f=frames.at(tick++);
        require(game->run->floor+1==f.floor,"Trace begins a tick on the wrong floor");
        const auto shots=game->run->stats.shots;
        const auto damage=game->run->stats.damageDealt;
        game->advanceRun(Tick,{},{},&f.input);
        auto check=[&](bool ok,const char *detail) {
            if(!ok)throw std::runtime_error("Replay diverged at tick "+std::to_string(tick)+" ("+detail+")");
        };
        check(game->run && game->error.empty(),"simulation");
        const auto &s=*game->run;
        const auto &outcome=pair.run(side).at("outcome");
        // The trace records the exit before the game installs the next
        // floor. Require the actual E input and the matching next frame.
        const bool descent=done()?outcome=="Floor completed":frames[tick].floor==f.floor+1;
        if(descent) {
            check(f.input.keys.e && s.floor==f.floor && !s.dead && !s.finished,"descent");
            check(!s.goldenKey && s.keys==f.keys && s.money()==f.wallet && s.dynamite==f.charges,"carried inventory");
            return;
        }
        check(s.finished==(done() && outcome=="Expedition completed"),"expedition");
        check(s.floor+1==f.floor && s.room+1==f.room,"room");
        check(distance(s.player.position,f.position)<.001f,"position");
        check(s.player.totalHealth()==f.health && s.dead==(done() && outcome=="Defeated"),"health");
        check(s.keys==f.keys && s.money()==f.wallet && s.dynamite==f.charges,"inventory");
        if(f.item>=0) {
            check(f.item==(s.activeItem?int(s.activeItem->item.number):0) &&
                  f.charge==(s.activeItem?s.activeItem->charge:0),"active item");
            check(f.canoe==(s.canoeTrip?s.canoeTrip->route+1:0),"canoe");
            if(!f.reward.empty())check(s.rooms[s.room].rewardTaken && !s.items.empty() &&
                                        itemKeyText(s.items.back())==f.reward,"reward");
        }
        check(s.stats.shots-shots==uint64_t(f.shots) && std::abs(s.stats.damageDealt-damage-f.damage)<.001,"shooting");
    }
};

constexpr Color Ink{23,36,39,255},Paper{244,235,209,255},Gold{245,175,88,255},Teal{108,209,176,255},Muted{163,180,172,255};
void text(const std::string &s,int x,int y,int size,Color color=Paper) {
    DrawText(s.c_str(),x,y,size,color);
}
struct Browser {
    const Options &opts;
    int count,index;
    bool historical,paused=false,swings=false;
    std::string side,error;
    std::vector<Pair> pairs;
    std::vector<size_t> visible;
    std::unique_ptr<Playback> play;
    std::unique_ptr<Renderer> renderer;
    float elapsed=0;
    int speed=1;
    Browser(const Options &options,int total,bool older):
        opts(options),count(total),index(std::max(0,opts.pair-1)),historical(older),side(opts.side) {
        for(int i=1;i<=count;++i)pairs.push_back(readPair(opts.root,i));
        filter();
        if(opts.pair)open();
    }
    void filter() {
        visible.clear();
        for(size_t i=0;i<pairs.size();++i)
            if(!swings || pairs[i].a.at("outcome")!=pairs[i].b.at("outcome"))visible.push_back(i);
        index=std::clamp(index,0,std::max(0,int(visible.size())-1));
    }
    void close() {
        if(renderer)renderer->unload();
        renderer.reset();
        play.reset();
    }
    ~Browser(){close();}
    void open(size_t seek=0) {
        if(visible.empty())return;
        close();
        error.clear();
        try {
            play=std::make_unique<Playback>(opts.root,pairs.at(visible.at(index)),side);
            while(play->tick<seek && !play->done())play->advance();
            renderer=std::make_unique<Renderer>();
            renderer->visualStyle=play->game->visualStyle;
            elapsed=0;
            paused=false;
        } catch(const std::exception &e) {
            error=e.what();
            close();
        }
    }
    void list() {
        const int rows=11;
        if(IsKeyPressed(KEY_F)){swings=!swings;index=0;filter();}
        const auto key=[](int k){return IsKeyPressed(k) || IsKeyPressedRepeat(k);};
        auto delta=int(key(KEY_DOWN))-int(key(KEY_UP))+rows*(int(key(KEY_PAGE_DOWN))-int(key(KEY_PAGE_UP)));
        delta-=int(GetMouseWheelMove());
        if(IsKeyPressed(KEY_HOME))index=0;
        if(IsKeyPressed(KEY_END))index=int(visible.size())-1;
        index=std::clamp(index+delta,0,std::max(0,int(visible.size())-1));
        if(IsKeyPressed(KEY_TAB))side=side=="A"?"B":"A";
        if(IsKeyPressed(KEY_A)||IsKeyPressed(KEY_LEFT))side="A";
        if(IsKeyPressed(KEY_B)||IsKeyPressed(KEY_RIGHT))side="B";
        const int start=index/rows*rows;
        BeginDrawing();
        ClearBackground(Ink);
        DrawRectangle(0,0,1280,5,Gold);
        text("ROUGHSHOD   /   FIRST FLOOR",56,38,19,Gold);
        text("Recorded attempts",55,70,37);
        text(historical?"Different build   /   Checking each tick":"Recorded inputs   /   60 ticks per second",754,43,19,Muted);
        text(swings?"F   Show all pairs":"F   Only different outcomes",754,82,20,Teal);
        text("PAIR",68,144,16,Muted);text("WORLD",164,144,16,Muted);text("PLAYER",405,144,16,Muted);
        text("BEHAVIOR",633,144,16,Muted);text("A   BASELINE",817,144,16,side=="A"?Gold:Muted);
        text("B   CANDIDATE",1030,144,16,side=="B"?Gold:Muted);
        bool launch=IsKeyPressed(KEY_ENTER);
        for(int i=start;i<int(visible.size()) && i<start+rows;i++) {
            const auto &p=pairs[visible[i]];
            const int y=176+(i-start)*44;
            Rectangle row{54.f,float(y),1172.f,42.f};
            const bool over=CheckCollisionPointRec(GetMousePosition(),row);
            if(over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                index=i;
                if(GetMouseX()>=800)side=GetMouseX()>=1014?"B":"A";
                launch=true;
            }
            DrawRectangleRec(row,i==index?Color{56,79,78,255}:over?Color{45,62,62,255}:Color{31,47,50,255});
            if(i==index)DrawRectangle(side=="A"?802:1015,y+5,4,32,Gold);
            text(std::to_string(p.index),68,y+11,19);
            text(std::to_string(p.world),164,y+11,18);
            text(p.player,405,y+11,18);
            text(std::to_string(p.behavior),633,y+11,16,Muted);
            for(auto k:{"A","B"}) {
                const auto outcome=p.run(k).at("outcome").get<std::string>();
                text(outcome,(*k=='A'?817:1030),y+11,18,(outcome=="Floor completed" || outcome=="Expedition completed")?Teal:Gold);
            }
        }
        if(visible.empty())text("No pairs with different outcomes. Press F to return.",68,205,22);
        text(error.empty()?std::to_string(visible.size())+" pairs    /    "+(visible.empty()?"0":std::to_string(index+1))+" selected":error,
             56,680,18,error.empty()?Muted:Gold);
        text("Up / Down    Select        A / B    Choose side        Enter    Watch        Esc    Close",56,735,20);
        EndDrawing();
        if(launch)open();
    }
    void updatePlayback() {
        if(IsKeyPressed(KEY_ESCAPE)){close();return;}
        if(IsKeyPressed(KEY_SPACE))paused=!paused;
        if(IsKeyPressed(KEY_R)){open();return;}
        if(IsKeyPressed(KEY_TAB)){side=side=="A"?"B":"A";open();return;}
        if(IsKeyPressed(KEY_UP))speed=std::min(speed*2,8);
        if(IsKeyPressed(KEY_DOWN))speed=std::max(speed/2,1);
        if(IsKeyPressed(KEY_LEFT)){open(play->tick>300?play->tick-300:0);paused=true;return;}
        if(!paused)elapsed+=std::min(GetFrameTime(),.1f)*speed;
        int steps=paused?0:int(elapsed/Tick);
        elapsed-=steps*Tick;
        if(IsKeyPressed(KEY_RIGHT)){steps=paused?1:300;elapsed=0;}
        try {
            for(int j=0;j<steps && !play->done();++j)play->advance();
        } catch(const std::exception &e) {error=e.what();close();}
    }
    void watch() {
        updatePlayback();
        // Raylib consumes pressed keys at EndDrawing. Returning to the list
        // without drawing must still consume Esc before the next iteration.
        if(!play){PollInputEvents();return;}
        BeginDrawing();
        renderer->draw(*play->game);
        DrawRectangle(0,714,1280,86,Ink);
        DrawRectangle(0,714,int(1280*play->tick/play->frames.size()),4,Teal);
        text(side+"   /   "+play->pair.label(),20,730,18,Paper);
        const auto &frame=play->frames[play->tick?play->tick-1:0];
        const auto status=play->done()?play->pair.run(side).at("outcome").get<std::string>():
            (paused?"Paused":std::to_string(speed)+"x");
        text(status+"    Tick "+std::to_string(play->tick)+"    "+frame.goal,710,730,17,Gold);
        text("Space   Pause      Left   Back 5s      Right   Skip / step      Up / Down   Speed      Tab   Switch side      R   Restart      Esc   List",20,766,16,Muted);
        const auto &keys=frame.input.keys;
        const auto buttons=std::string(keys.w?"W":"")+(keys.a?"A":"")+(keys.s?"S":"")+(keys.d?"D":"")+
            (keys.rightMouse?"  RMB":"")+(keys.space?"  Space":"")+(keys.place?"  Q":"")+(keys.e?"  E":"")+
            (keys.active?std::string("  ")+play->game->run->yumHeart.keyName():"")+
            (frame.input.reward?"  "+std::to_string(frame.input.reward):"");
        if(!buttons.empty()) {
            DrawRectangle(505,24,270,34,Ink);
            text(buttons,520,32,18,Teal);
        }
        if(keys.rightMouse)DrawCircleLines(int(keys.cursor.x),int(keys.cursor.y),9,Gold);
        EndDrawing();
    }
};
} // namespace

int runReplay(int argc,char **argv) {
    try {
        Options opts(argc,argv);
        const auto manifest=read(opts.root/"manifest.json");
        const int count=manifest.at("pairs");
        require(count>0 && count<=10000 && opts.pair<=count,"Invalid pair index or experiment size");
        const bool older=manifest.at("build")!=ExpeditionBuild;
        if(older)std::cerr<<"Historical recording from a different build. Checking each tick.\n";
        if(opts.headless) {
            const auto item=readPair(opts.root,opts.pair);
            Budget budget(opts.cpu);
            Playback replay(opts.root,item,opts.side);
            while(!replay.done()){replay.advance();budget.rest();}
            std::cout<<"Replay matched "<<replay.tick<<" ticks, "<<item.label()<<" "<<opts.side<<std::endl;
            return 0;
        }
        SetConfigFlags(FLAG_MSAA_4X_HINT);
        InitWindow(1280,800,"Roughshod | Recorded attempts");
        if(!IsWindowReady())throw std::runtime_error("Cannot open replay browser");
        SetExitKey(KEY_NULL);
        SetTargetFPS(60);
        {
            Browser browser(opts,count,older);
            while(!WindowShouldClose()) {
                if(browser.play)browser.watch();
                else if(IsKeyPressed(KEY_ESCAPE))break;
                else browser.list();
            }
        }
        CloseWindow();
        return 0;
    } catch(const std::exception &e) {
        if(IsWindowReady())CloseWindow();
        std::cerr<<"Replay failed. "<<e.what()<<std::endl;
        return 1;
    }
}
} // namespace dw::autoplay
