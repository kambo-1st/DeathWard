#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <iostream>
using namespace dw;
void check(bool ok,const std::string &message){if(!ok)throw std::runtime_error(message);}
int main(int argc,char **argv){try{
    check(argc==2,"supply a fresh review save path");
    check(!std::filesystem::exists(argv[1]),"refuse to overwrite an existing save");
    SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Normal first-floor model review");
    Game game(argv[1]);game.seedText="2";
    const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
    game.nextBalancePreset=preset;game.launch(true);check(game.run&&game.error.empty(),game.error);
    const auto &s=*game.run;
    check(s.room==0&&s.player.hp==6&&s.player.maxHp==6&&s.money()==0&&s.dynamite==3&&s.items.empty()&&!s.activeItem&&!s.heldTrinket&&!s.godMode&&!s.debugScenario,"ordinary starting health/build/supplies");
    check(!game.reviewModelBatch&&!game.reviewFinalModels&&!game.reviewProvisionModels&&!game.reviewPowerups&&game.balancePreset.json()==preset.json(),"ordinary generation and complete accepted preset");
    const auto snapshot=[&](Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);};
    Renderer renderer;game.updateCamera(10);const auto before=snapshot(game);
    BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();auto image=LoadImageFromScreen();
    check(ExportImage(image,"docs/reports/first-floor-model-validation/ordinary-entry.png"),"entry capture");UnloadImage(image);EndDrawing();
    check(snapshot(game)==before,"entry rendering leaves gameplay unchanged");
    game.close();Game restored(argv[1]);check(restored.run&&restored.paused&&snapshot(restored)==snapshot(game),"exact paused ordinary expedition resume");
    std::cout<<"PASS ordinary expedition prepared: seed2 room="<<s.room+1<<" rooms="<<s.arena.roomCount()<<" health="<<s.player.hp<<" money="<<s.money()<<" dynamite="<<s.dynamite<<" zoom="<<game.balancePreset.defaultZoomPercent<<" no model/test fixtures; exact paused resume\n";
    renderer.unload();CloseWindow();return 0;
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
