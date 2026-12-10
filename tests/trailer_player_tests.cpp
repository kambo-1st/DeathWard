#include "render/TrailerPlayer.hpp"
#include "platform/Assets.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>

void check(bool value,const char *message) { if(!value)throw std::runtime_error(message); }
int main(int argc,char **argv) {
    try {
        SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Trailer playback checks");
        check(IsWindowReady(),"graphics context");SetTargetFPS(0);
        dw::TrailerPlayer player;
        check(player.start(dw::sourceAssetDirectory()/"gds/attract"),"bundled video opens without an audio device");
        check(!player.hasAudio(),"silent launch needs no sound device");
        for(int i=0;i<925;++i)player.update(1.0/30,0);
        check(player.frames()>=900&&player.loops()==1,"whole 30-second video decodes and loops");
        const auto landscape=dw::TrailerPlayer::fit({0,0,1280,800},1280,720);
        check(landscape.x==0&&landscape.y==40&&landscape.width==1280&&landscape.height==720,"16:10 letterboxing preserves picture");
        const auto wide=dw::TrailerPlayer::fit({0,0,1920,1080},1280,720);
        check(wide.x==0&&wide.y==0&&wide.width==1920&&wide.height==1080,"16:9 fullscreen fitting");
        player.stop();check(!player.playing()&&!player.hasAudio(),"stop releases decoder and streams");
        dw::TrailerPlayer missing;check(!missing.start(dw::sourceAssetDirectory()/"missing-attract-test"),"missing media fails safely");
        std::cout<<"PASS silent full decode, loop, letterbox, stop and missing media\n";
        if(argc>1&&std::string(argv[1])=="--audio") {
            InitAudioDevice();check(IsAudioDeviceReady(),"audio device initializes");
            check(player.start(dw::sourceAssetDirectory()/"gds/attract")&&player.hasAudio(),"real streaming soundtrack opens");
            const double start=GetTime();
            while(GetTime()-start<31.5) {
                player.update(.01,0); // Exercise the real audio clock without audible test music.
                BeginDrawing();ClearBackground(BLACK);player.draw({0,0,1280,800});EndDrawing();
                WaitTime(.01);
            }
            check(player.frames()>=900&&player.loops()>=1,"soundtrack-driven video loops after complete playback");
            check(player.time()>0&&player.time()<3,"audio and video restart together");
            player.stop();CloseAudioDevice();
            std::cout<<"PASS 31.5-second real audio-clock playback and synchronized loop\n";
        }
        CloseWindow();return 0;
    } catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
