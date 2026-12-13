#include "Profile.hpp"
#include "core/Game.hpp"
#include "core/ExhibitionConfig.hpp"
#include "render/Renderer.hpp"
#include "audio/AudioSystem.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "platform/Assets.hpp"
#include "rlgl.h"
#include <iostream>
#include <algorithm>
using namespace dw;
int main(int argc,char **argv){
    try{
        if(argc!=11)throw std::runtime_error("profile OUTPUT ROOM(-1 busiest) WIDTH HEIGHT FROZEN(0/1) DETAIL(0/1) GPU(0/1) SAMPLES VISIBILITY(0/1) FIXED_STEP(0/1)");
        const bool cached=std::stoi(argv[9]),fixedStep=std::stoi(argv[10]);
        const std::string output=argv[1];const int requestedRoom=std::stoi(argv[2]),width=std::stoi(argv[3]),height=std::stoi(argv[4]);
        const bool frozen=std::stoi(argv[5]),detail=std::stoi(argv[6]),gpu=std::stoi(argv[7]);const int samples=std::stoi(argv[8]),warmup=120;
        if(samples<1||samples>3000)throw std::runtime_error("Invalid samples");
        if(std::filesystem::exists(output+".csv"))throw std::runtime_error("Refusing to overwrite an existing profile");
        SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE);InitWindow(width,height,"Roughshod | Windows gameplay profiling");SetExitKey(KEY_NULL);
        if(!IsWindowReady())throw std::runtime_error("No window");
        AudioSystem audio;const auto audioStatus=audio.initialize(true);
        Game game(output+".save");game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");game.seedText=exhibitionSeed();game.audioStatus=audioStatus;
        game.enableExhibition(true,0);game.perform(Action::ExhibitionPlay);game.exhibition->inputReady=true;
        if(!game.run||!game.error.empty())throw std::runtime_error(game.error);
        int selected=requestedRoom;
        if(selected<0){int most=-1;for(int i=1;i<game.run->arena.roomCount();++i){if(game.run->arena.rooms[size_t(i)].kind!=RoomKind::Combat)continue;int n=int(game.run->roomEnemies(i).size());if(n>most){most=n;selected=i;}}}
        if(selected<0||selected>=game.run->arena.roomCount())throw std::runtime_error("Invalid room");
        if(selected)game.run->jumpDebug(selected);
        game.updateCamera(10);SetMousePosition(width/2,height/2);
        const auto initialPreset=game.balancePreset.revision();
        auto hash=[&](){auto s=encodeExpedition(*game.run,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);uint64_t h=14695981039346656037ULL;for(unsigned char c:s){h^=c;h*=1099511628211ULL;}return h;};
        const auto initial=hash();
        if(game.run->godMode||game.visualSettings.vegetation!=250||game.visualSettings.visualHelpers||game.cameraZoomPercent()!=165)throw std::runtime_error("Unexpected baseline");
        Renderer renderer;renderer.setEnemyVisibilityEnabled(cached);const Game::SceneryPicker pick=[&](const auto &run,const auto &camera,Ray ray){perf::Scope scope(perf::Pick);return renderer.pickScenery(run,camera,ray);};
        perf::initialize(warmup+samples,detail,gpu);
        const auto utcStart=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        std::string stop="complete";
        for(int i=0;i<warmup+samples;++i){
            if(WindowShouldClose()){stop="window_closed";break;}
            if(game.run->dead||game.run->finished){stop="encounter_ended";break;}
            perf::begin(i);perf::Scope full(perf::Frame,true);
            {perf::Scope scope(perf::Update,true);if(i>=warmup&&!frozen)game.update(fixedStep?1.f/120:GetFrameTime(),pick);}
            if(game.paused||!game.run||game.exhibition->title)throw std::runtime_error("Not live gameplay");
            BeginDrawing();perf::GpuScope gpuFrame(perf::GpuFrame);
            Action action;
            {perf::Scope scope(perf::Render,true);action=renderer.draw(game);}
            {perf::Scope scope(perf::Present,true);rlDrawRenderBatchActive();gpuFrame.end();EndDrawing();}
            game.perform(action);
            {perf::Scope scope(perf::Audio,true);AudioFrame frame;frame.dt=GetFrameTime();frame.camera=game.camera;frame.context=game.audioContext;frame.music=game.musicScene();frame.environment=AudioEnvironment::Canyon;frame.player=game.run->player.position;frame.room=game.run->audioEpoch;frame.footsteps=game.run->player.dodge<=0&&game.run->player.pullTime<=0;audio.update(frame,game.audioSettings,game.run->audioCues.cues(),game.audioCues.cues());game.run->audioCues.clear();game.audioCues.clear();}
            const auto &visibility=renderer.enemyVisibilityStats();perf::current.considered=visibility.considered;perf::current.retained=visibility.retained;perf::current.skipped=visibility.skipped;perf::current.shadowOnly=visibility.shadowOnly;
            const auto &cache=renderer.enemyPoseCacheStats();perf::current.cacheRequests=cache.requests;perf::current.cacheHits=cache.hits;perf::current.deformations=cache.deformations;perf::current.cacheBytes=cache.bytes;
            perf::current.active=game.run->livingEnemies();perf::current.projectiles=int(game.run->projectiles.size());perf::current.hp=game.run->player.hp;
            full.end();perf::finish();
        }
        const auto final=hash();
        if(frozen&&initial!=final)throw std::runtime_error("Frozen control mutated gameplay");
        if(initialPreset!=game.balancePreset.revision())throw std::runtime_error("Preset changed");
        perf::write(output+".csv",warmup);
        BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();auto capture=LoadImageFromScreen();ExportImage(capture,(output+".png").c_str());UnloadImage(capture);EndDrawing();
        std::ofstream meta(output+".json");meta<<"{\n\"cache\":1,\"visibility_filter\":"<<cached<<",\"fixed_step\":"<<fixedStep<<",\"seed\":72,\"room\":"<<selected+1<<",\"width\":"<<width<<",\"height\":"<<height<<",\"frozen\":"<<frozen<<",\"detailed\":"<<detail<<",\"gpu\":"<<gpu<<",\"samples\":"<<std::max(0,int(perf::rows.size())-warmup)<<",\"stop\":"<<std::quoted(stop)<<",\"initial_hash\":"<<std::quoted(std::to_string(initial))<<",\"final_hash\":"<<std::quoted(std::to_string(final))<<",\"preset\":"<<std::quoted(initialPreset)<<",\"utc_start_ms\":"<<utcStart<<",\"hp\":"<<game.run->player.hp<<",\"dead\":"<<game.run->dead<<",\"vegetation\":250,\"zoom\":165,\"helpers\":false,\"god_mode\":false,\"frame_cap\":0,\"vsync_hint\":"<<IsWindowState(FLAG_VSYNC_HINT)<<"\n}\n";
        std::cout<<"PROFILE samples="<<std::max(0,int(perf::rows.size())-warmup)<<" room="<<selected+1<<" stop="<<stop<<" hp="<<game.run->player.hp<<" output="<<output<<'\n';
        renderer.unload();audio.unload();CloseWindow();return 0;
    }catch(const std::exception &e){std::cerr<<"PROFILE FAIL "<<e.what()<<'\n';CloseWindow();return 1;}
}
