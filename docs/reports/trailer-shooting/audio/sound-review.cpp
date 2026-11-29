#include "core/Game.hpp"
#include "audio/AudioSystem.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <atomic>
#include <chrono>
#include <thread>
#include <fstream>
#include <iostream>
using namespace dw;
namespace {
std::atomic<float> peak{0};std::atomic<uint64_t> samples{0},nonzero{0};
void meter(void *data,unsigned frames){auto *x=static_cast<float*>(data);float p=0;uint64_t audible=0;for(size_t i=0;i<size_t(frames)*2;++i){p=std::max(p,std::abs(x[i]));audible+=std::abs(x[i])>.0001f;x[i]=0;}if(p>peak)peak=p;samples+=size_t(frames)*2;nonzero+=audible;}
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_INFO);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Roughshod recorded gunfire check");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.debug=false;g.seedText="2";g.nextBalancePreset=preset;std::ifstream file("docs/reports/trailer-shooting/interactive-save-path.txt");std::string prior;std::getline(file,prior);g.visualSettings=loadVisualSettings(std::filesystem::path(prior).parent_path()/"visual.cfg");g.launch(true);check(bool(g.run)&&g.error.empty(),"normal run created");check(g.balancePreset.json()==preset.json(),"entire165 preset retained");check(g.run->player.hp==6&&!g.run->godMode,"normal health");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh isolated handoff");Game g(argv[2]);fresh(g);g.paused=true;g.close();auto dir=std::filesystem::path(argv[2]).parent_path();check(saveVisualSettings(dir/"visual.cfg",g.visualSettings),"retain visual preferences");check(saveAudioSettings(dir/"audio.cfg",AudioSettings{}),"enabled default audio preferences");
  Game loaded(argv[2]);check(loaded.run&&state(g)==state(loaded),"exact prepared resume");CloseWindow();std::cout<<"PASS normal paused seed2 handoff; sound enabled; full165 preset; retained shot-size setting; no supplied actors/items\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);std::ifstream in(std::string(argv[2])+".expected");std::string before((std::istreambuf_iterator<char>(in)),{});check(g.run&&state(g)==before,"exact fresh-process resume");CloseWindow();std::cout<<"PASS fresh-process shooting state resume\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-recorded-gunfire")/("save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);g.paused=false;auto silent=*g.run;
 AudioSystem audio;check(audio.initialize(true)==AudioStatus::Ready,"device and new recording available");AttachAudioMixedProcessor(meter);
 AudioSettings settings;settings.ambience=settings.music=0;AudioFrame frame;g.updateCamera(10);frame.camera=g.camera;frame.player=g.run->player.position;frame.music=MusicScene::Silent;frame.environment=AudioEnvironment::Canyon;frame.footsteps=false;frame.dt=Tick;
 size_t volleys=0,maxVoices=0;
 for(int tick=0;tick<360;++tick){Input in;in.fire=true;in.aimDirection=rotateY({1,0,0},int(tick/45)*Pi/4);g.run->step(in);silent.step(in);
  for(auto cue:g.run->audioCues.cues())volleys+=cue.kind==AudioCueKind::Shot;
  audio.update(frame,settings,g.run->audioCues.cues());g.run->audioCues.clear();silent.audioCues.clear();maxVoices=std::max(maxVoices,audio.activeVoices());std::this_thread::sleep_for(std::chrono::milliseconds(17));
 }
 check(volleys==g.run->stats.shots&&volleys>=10,"ordinary volleys retain one root sound cue");
 check(state(g)==encodeExpedition(silent,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"audio consumption does not alter360 simulation steps");check(nonzero>1000&&peak>.01f&&peak<=.951f,"recorded gunfire reaches limited stereo PCM");
 frame.paused=true;audio.update(frame,settings,{});check(audio.activeVoices()==0,"pause stops shot tails");frame.paused=false;++frame.context;frame.dt=.02f;
 const auto count=audio.played();std::array<AudioCue,1> cue{{{AudioCueKind::Shot,frame.player}}};
 for(int tick=0;tick<120;++tick){audio.update(frame,settings,tick%4==0?std::span<const AudioCue>(cue):std::span<const AudioCue>{});maxVoices=std::max(maxVoices,audio.activeVoices());std::this_thread::sleep_for(std::chrono::milliseconds(20));}
 check(audio.played()-count==30&&maxVoices<=AudioSystem::VoiceLimit&&peak<=.951f,"30 rapid test reports overlap within voice/peak limits");
 settings.muted=true;audio.update(frame,settings,{});check(audio.activeVoices()==0,"mute releases long shot tails");DetachAudioMixedProcessor(meter);audio.unload();g.paused=true;g.close();std::ofstream(dir/"campaign.save.expected")<<state(g);std::ofstream("docs/reports/trailer-shooting/audio/review-save-path.txt")<<(dir/"campaign.save").string()<<'\n';Game loaded(dir/"campaign.save");check(loaded.run&&state(loaded)==state(g),"exact current shooting save");
 CloseWindow();std::cout<<"PASS360 actual normal shooting steps identical with/without audio; volleys="<<volleys<<"; rapid_test_shots=30; max_voices="<<maxVoices<<"; PCM_peak="<<peak<<"; callback_samples="<<samples<<"; pause/mute/save\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
