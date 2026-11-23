"""Build an instrumented copy of the native entry point; never edit the game."""
from pathlib import Path
import difflib, hashlib, json, shlex, subprocess
root = Path(__file__).resolve().parents[3]
report = Path(__file__).resolve().parent
build = root / 'build'
work = Path('/tmp/deathward-first-floor-performance')
work.mkdir(exist_ok=True)
original = (root / 'src/main.cpp').read_text()
source = original

def replace(old, new):
    global source
    assert source.count(old) == 1, old[:100]
    source = source.replace(old, new, 1)

replace('#include <numeric>', '#include <numeric>\n#include <iomanip>\n#include <cstdlib>\n#include "persistence/ExpeditionSave.hpp"')
replace('        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);', '''        const auto floorPerfStart = std::chrono::steady_clock::now();
        const char *floorPerfPath = std::getenv("DW_FLOOR_PERF_CSV");
        if (!floorPerfPath || !startExpedition || !explicitSave || smoke || benchmark || !mute)
            throw std::runtime_error("Performance probe requires explicit fresh save, expedition, mute and CSV path");
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);''')
replace('        SetTargetFPS(benchmark ? 0 : 60);', '        ClearWindowState(FLAG_VSYNC_HINT);\n        SetTargetFPS(0);')
replace('        int frame = 0;', '''        int frame = 0;
        constexpr int perfWarmup = 120, perfSamples = 360;
        struct PerfRow { int frame; double update, draw, present, total; size_t enemies, projectiles; float hp; };
        std::vector<PerfRow> perfRows;
        perfRows.reserve(perfWarmup + perfSamples);
        if (!game.run || game.paused || !game.error.empty() || game.run->godMode || game.run->debugScenario)
            throw std::runtime_error("Invalid ordinary performance start: " + game.error);
        const auto perfPreset = game.balancePreset.json();
        const auto perfExpected = dw::BalancePreset::load(balancePresetPath, dw::defaultMechanics()->fingerprint()).json();
        if(perfPreset != perfExpected || game.balancePreset.defaultZoomPercent != 165)
            throw std::runtime_error("Accepted preset changed");
        const int perfRoom = game.run->room;
        game.updateCamera(10);
        auto stateHash = [&] {
            const auto bytes=dw::encodeExpedition(*game.run,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
            uint64_t hash=14695981039346656037ULL;
            for(unsigned char c:bytes){hash^=c;hash*=1099511628211ULL;}
            return hash;
        };
        const auto perfInitialHash = stateHash();
        std::cout << "PERF_SETUP seed=" << expeditionSeedText << " room=" << perfRoom+1
                  << " enemies=" << game.run->livingEnemies() << " hp=" << game.run->player.hp
                  << " zoom=" << game.balancePreset.defaultZoomPercent << " vegetation=" << game.visualSettings.vegetation
                  << " ground_detail=" << game.visualSettings.groundDetail << " river=" << game.visualSettings.canyonRiver
                  << " setup_ms=" << std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-floorPerfStart).count()
                  << " initial_state=" << perfInitialHash << std::endl;''')
replace('            } else if (!smoke && !benchmark)\n                game.update(GetFrameTime(), pickScenery);', '''            } else if (!smoke && !benchmark && frame >= perfWarmup) {
                // Exercise the normal eight-direction keyboard firing path.
                if(game.reviewSourceRoomTemplate) {
                    PlayAutomationEvent({0,2,{KEY_UP,0,0,0}});
                    PlayAutomationEvent({0,2,{KEY_LEFT,0,0,0}});
                }
                game.update(dw::Tick, pickScenery);
            }''')
replace('            const auto end = std::chrono::steady_clock::now();', '''            const auto end = std::chrono::steady_clock::now();
            if (!game.run || game.paused || game.run->dead || game.run->room != perfRoom || !game.error.empty())
                throw std::runtime_error("Performance slice left live unpaused encounter: " + game.error);
            if(frame==perfWarmup-1 && stateHash()!=perfInitialHash)
                throw std::runtime_error("Static warmup changed gameplay");
            const auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
            perfRows.push_back({frame,ms(start,simulated),ms(simulated,drawn),ms(drawn,end),ms(start,end),
                               game.run->livingEnemies(),game.run->projectiles.size(),game.run->player.hp});
            if(frame+1==perfWarmup+perfSamples) {
                if(game.balancePreset.json()!=perfPreset)throw std::runtime_error("Measurement changed preset");
                std::ofstream csv(floorPerfPath);csv << std::setprecision(10);
                csv << "frame,phase,update_ms,draw_submit_ms,present_tail_ms,total_ms,enemies,projectiles,hp\\n";
                for(const auto &r:perfRows)csv << r.frame << ',' << (r.frame<perfWarmup?"warmup":"sample") << ','
                    << r.update << ',' << r.draw << ',' << r.present << ',' << r.total << ',' << r.enemies << ',' << r.projectiles << ',' << r.hp << '\\n';
                csv.close();if(!csv)throw std::runtime_error("Cannot write frame samples");
                const auto picture=std::filesystem::path(floorPerfPath).replace_extension(".png");
                auto capture=LoadImageFromScreen();bool saved=ExportImage(capture,picture.string().c_str());UnloadImage(capture);
                if(!saved)throw std::runtime_error("Cannot write performance capture");
                std::cout << "PERF_COMPLETE samples=" << perfSamples << " fixed_dt=" << dw::Tick
                          << " final_state=" << stateHash() << " hp=" << game.run->player.hp
                          << " shots=" << game.run->stats.shots << " enemies=" << game.run->livingEnemies() << " projectiles=" << game.run->projectiles.size()
                          << " error_empty=1 preset_unchanged=1 warmup_state_unchanged=1" << std::endl;
                break;
            }''')
(work/'main.cpp').write_text(source)
(report/'instrumentation.diff').write_text(''.join(difflib.unified_diff(original.splitlines(True),source.splitlines(True),fromfile='src/main.cpp',tofile='temporary/performance-main.cpp')))
flags = {line.split(' = ',1)[0]:shlex.split(line.split(' = ',1)[1]) for line in (build/'CMakeFiles/deathward.dir/flags.make').read_text().splitlines() if ' = ' in line}
obj,binary=work/'main.o',work/'deathward-performance'
with (report/'build.log').open('w') as log:
    subprocess.run(['/usr/bin/c++',*flags['CXX_DEFINES'],*flags['CXX_INCLUDES'],*flags['CXX_FLAGS'],'-c',str(work/'main.cpp'),'-o',str(obj)],cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
    link=shlex.split((build/'CMakeFiles/deathward.dir/link.txt').read_text())
    link[link.index('CMakeFiles/deathward.dir/src/main.cpp.o')]=str(obj)
    link[link.index('-o')+1]=str(binary)
    subprocess.run(link,cwd=build,stdout=log,stderr=subprocess.STDOUT,check=True)
manifest={'base_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip(),'main_source_sha256':hashlib.sha256(original.encode()).hexdigest(),'generated_main_sha256':hashlib.sha256(source.encode()).hexdigest(),'binary':str(binary),'binary_sha256':hashlib.sha256(binary.read_bytes()).hexdigest(),'production_binary_sha256':hashlib.sha256((build/'deathward').read_bytes()).hexdigest(),'flags':flags,'link':link}
(report/'build.json').write_text(json.dumps(manifest,indent=2)+'\n')
print(binary)
