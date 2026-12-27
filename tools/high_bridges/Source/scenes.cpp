#include "base.hpp"
#include "render/Renderer.hpp"
#include "study.hpp"

struct View { const char *name;float yaw,alt,span; };
int main(int argc,char **argv){
 if(argc<3)return 1;
 const fs::path frames(argv[1]);
 fs::create_directories(frames);
 SetTraceLogLevel(LOG_ERROR);
 SetConfigFlags(FLAG_WINDOW_HIDDEN);
 InitWindow(1440,900,"High crossings");
 SetTargetFPS(0);
 {
 auto game=setup(72,fs::path(std::getenv("TMPDIR"))/("run-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())));
 auto&s=*game->run;
 auto& c=*s.arena.canyon->basin()->crossing;
 s.jumpDebug(2,false);
 if(!s.roomClear)s.clearRoomDebug();
 s.keyPickups.clear();
 std::cout<<"Height "<<c.height(2)<<" "<<c.height(3)<<std::endl;
 const auto residents=s.rooms[3].residents;
 for(char code:std::string(argv[2])){
    bridgeStudy::choice=code-'0';
    s.rooms[3].residents=residents;for(auto& e:s.rooms[3].residents)e.position=add(e.position,bridgeStudy::shift(1));
    s.player.position=add({-7.5f,c.height(2)+.85f,0},bridgeStudy::shift(-1));
    s.player.aim={1,0,0};
    game->updateCamera(10);
    auto cam=game->camera;
    auto dist=length(sub(cam.target,cam.position));
    auto renderer=std::make_unique<Renderer>();
    BeginDrawing();renderer->draw(*game);EndDrawing();
    for(View v:std::initializer_list<View>{{"game",45,43,21.6f},{"profile",5,19,21.6f},{"plan",0,70,25.f}}){
        auto path=frames/(std::string(1,code)+"-"+v.name+".png");
        float a=v.alt*DEG2RAD,y=v.yaw*DEG2RAD;
        cam.target={0,2.4f,0};
        cam.position=add(cam.target,mul({sinf(y)*cosf(a),sinf(a),cosf(y)*cosf(a)},dist));
        cam.fovy=v.span;
        BeginDrawing();ClearBackground(BLACK);renderer->drawWorld(s,cam,false);
        rlDrawRenderBatchActive(); auto im=LoadImageFromScreen();
        if(!ExportImage(im,path.string().c_str()))throw std::runtime_error(path.string());
        UnloadImage(im);EndDrawing();
        std::cout<<"Saved "<<path<<" "<<dist<<std::endl;
    }
    renderer->unload();
 }
 }
 CloseWindow();
}
