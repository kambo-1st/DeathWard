"""Rebase the approved shot controllers onto the current native renderer. No game edits."""

from pathlib import Path
import subprocess, shlex
from concurrent.futures import ThreadPoolExecutor

here = Path(__file__).resolve().parent
root = here.parents[1]
build = root / "build"
work = build / "canyon-trailer-check"
work.mkdir(exist_ok=True)
if not (work / "assets").exists():
    (work / "assets").symlink_to(build / "assets")
cmake = build / "CMakeFiles/deathward.dir"
flags = [
    v
    for line in (cmake / "flags.make").read_text().splitlines()
    if line.startswith("CXX_")
    for v in shlex.split(line.split(" = ", 1)[1])
]


def replace(src, old, new):
    assert src.count(old) == 1, old
    return src.replace(old, new)


def splice(src, a, b, text):
    first = src.index(a)
    return src[:first] + text + src[src.index(b, first) :]


def compile_source(name, text):
    path = work / (name + ".cpp")
    obj = path.with_suffix(".o")
    if not path.exists() or path.read_text() != text:
        path.write_text(text)
    if (
        not obj.exists()
        or max(path.stat().st_mtime, (cmake / "src/render/Renderer.cpp.o").stat().st_mtime)
        > obj.stat().st_mtime
    ):
        with (work / (name + ".log")).open("w") as log:
            subprocess.run(
                ["c++", *flags, "-O1", "-c", path, "-o", obj],
                stdout=log,
                stderr=subprocess.STDOUT,
                check=True,
            )
    return str(obj)


def link(name, obj, renderer):
    cmd = shlex.split((cmake / "link.txt").read_text())
    cmd[cmd.index("CMakeFiles/deathward.dir/src/main.cpp.o")] = obj
    cmd[cmd.index("CMakeFiles/deathward.dir/src/render/Renderer.cpp.o")] = renderer
    cmd[cmd.index("-o") + 1] = str(work / name)
    subprocess.run(cmd, cwd=build, check=True)


renderer = (root / "src/render/Renderer.cpp").read_text()
renderer = replace(
    renderer,
    "                enemyWarning(e, run, visualHelpers);",
    "                (void)e; // omit warning guides",
)
renderer = replace(
    renderer,
    "    if (game.activeHub == HubKind::Redstone) {",
    "    return Action::None; // omit Fort overlay\n    if (game.activeHub == HubKind::Redstone) {",
)
renderer = replace(
    renderer,
    "    playerHurtVignette(run);",
    "    playerHurtVignette(run);\n    return; // omit enemy labels and health bars",
)
renderer = replace(
    renderer,
    "    Action action = Action::None;",
    "    if(game.screen==Screen::Hub) return hub(game);\n    Action action = Action::None;",
)
renderer = replace(
    renderer,
    "townScene_.setDaylight(game.arrivalActive()?(ArrivalQuest::morning(game.campaign.data().world)?2:1):0);",
    "townScene_.setDaylight(2);",
)
hub = (here.parent / "fort-scenes-v2/hub_capture.cpp").read_text()
hub = hub.replace("/tmp/roughshod-fort-scenes-v2", "build/canyon-trailer-check/sessions").replace(
    "/home/kambo/.local/share/deathward/visual.cfg", "assets/gds/visual.cfg"
)
hub = splice(hub, "  if(f%30==0", "  if(fd>=0)", "")
src = (here.parent / "weather-cut/capture.cpp").read_text()
src = src.replace("extern unsigned long long TrailerSuppressedWarnings,TrailerSuppressedRings;", "")
src = src.replace("/tmp/roughshod-weather-trailer", "build/canyon-trailer-check/sessions")
src = splice(src, ' if(o.mode=="audit")', " check(o.fps", "")
src = splice(
    src,
    "g.visualSettings=loadVisualSettings",
    " if(o.room>=0)",
    """
 g.visualSettings=loadVisualSettings("assets/gds/visual.cfg");
 g.visualSettings.visualHelpers=false;g.visualSettings.vegetation=o.vegetation;
 g.enableCanyonExpedition(false);
 check(g.run&&g.run->arena.isCanyonFloor()&&g.camera.projection==CAMERA_ORTHOGRAPHIC,"current canyon expedition");
 auto &s=*g.run;
 for(int i=0;i<s.arena.roomCount();i++){
    auto &room=s.arena.rooms[i];auto c=room.center;
    std::cout<<"ROOM "<<i<<" "<<c.x<<" "<<c.y<<" "<<c.z<<" kind "<<int(room.kind)<<" actors ";
    for(auto &e:s.roomEnemies(i))if(e.alive&&!e.environment)std::cout<<e.monster.type<<"."<<e.monster.variant<<",";
    std::cout<<"\\n";
 }
 """,
)
src = src.replace("int vegetation=300;", "int vegetation=350,first=0,stride=1;float dx=0,dz=0;")
src = src.replace(
    'if(k=="--vegetation")',
    'if(k=="--first")o.first=std::stoi(v);else if(k=="--stride")o.stride=std::stoi(v);else if(k=="--dx")o.dx=std::stof(v);else if(k=="--dz")o.dz=std::stof(v);else if(k=="--vegetation")',
)
src = src.replace(
    "const std::filesystem::path &out) {", "const std::filesystem::path &out,const Options &o) {"
).replace("prepareTrailerRoom(s,o.stage,o.out)", "prepareTrailerRoom(s,o.stage,o.out,o)")
src = src.replace("add(center,{x,.85f-center.y,z})", "add(center,{x+o.dx,0,z+o.dz})")
src = src.replace("if(s.arena.roomAt(at)!=s.room", "at.y=center.y;if(s.arena.roomAt(at)!=s.room")
src = src.replace("at.x-half,0,at.z-half", "at.x-half,at.y-.85f,at.z-half").replace(
    'at.x+half,type=="barrel"?1.5f:1.35f', 'at.x+half,at.y-.85f+(type=="barrel"?1.5f:1.35f)'
)
src = src.replace("target.y=1.5f;", "target.y=s.player.position.y+.45f;")
src = src.replace(
    "s.step(control.next(s,o.mode,tick));",
    "s.step(control.next(s,o.mode,tick));g.canyonSceneTime+=Tick;g.canyonDust.advance(Tick,false);",
)
src = src.replace(
    "  auto before=encodeExpedition",
    "  if(f>=o.first && (f-o.first)%o.stride==0) {\n  auto before=encodeExpedition",
)
src = src.replace(
    "renderer.drawWorld(s,g.camera,false,0,0,storm,false);",
    "renderer.drawWorld(s,g.camera,false,0,0,storm,false,g.canyonDust.visible.value_or(0.),g.canyonSceneTime);",
)
src = src.replace("if(f%o.fps==0||f==o.frames-1)", "if(o.fd<0)")
src = src.replace("  trace<<f", "  }\n  trace<<f")
src = splice(src, ' std::cout<<"CLEAN_CAPTURE', "renderer.unload();", " ")
src = '#include "world/CanyonAppearance.hpp"\n' + src
src = src.replace("goal.y=.85f;", "goal.y=enemy->position.y;")
src = src.replace(
    'if(mode=="loot"&&tick<45)',
    """
  if(mode=="boat")return in;
  if(mode=="bridge"){in.movement={1,0,0};in.dodge=tick==41;return in;}
  if(mode=="trail"){in.movement={0,0,-1};in.dodge=tick==53;return in;}
  if(mode=="loot"&&tick<45)""",
)
src = src.replace(
    " Renderer renderer;",
    """
 for(auto &route:s.arena.canyon->basin()->canoes) {
    std::cout<<"RIVER "<<route.stops[0].room<<" "<<route.stops[1].room<<" passage="<<route.passage<<" duration="<<route.duration()<<'\\n';
    if(o.mode=="boat" && route.side(s.room)>=0 && !s.canoeTrip){
        const int from=route.side(s.room);
        if(route.passage<0){
            s.jumpDebug(route.stops[1-from].room);
            s.jumpDebug(o.room);
        }
        s.player.position=route.stops[from].shore;
        std::cout<<s.canoePrompt()<<'\\n';
        s.interact();
    }
 }
 if(o.mode=="boat")check(bool(s.canoeTrip),"board canoe");
 if(o.mode=="bridge") {
    auto &c=*s.arena.canyon->basin()->crossing;
    s.player.position={-5.8f,.85f+c.deck(-5.8f),0};
 }
 if(o.mode=="trail")s.player.position={0,.85f,10};
 g.updateCamera(10);
 Renderer renderer;""",
)
src = src.replace(
    "  if(f>=o.first",
    "  if(o.stage.empty())g.camera.position=add(g.camera.target,rotateY(sub(g.camera.position,g.camera.target),o.yaw));\n  if(f>=o.first",
)
with ThreadPoolExecutor(3) as pool:
    objects = dict(
        zip(
            ["hub", "capture", "world"],
            pool.map(compile_source, ["hub", "capture", "world"], [hub, src, renderer]),
        )
    )
for name in ["hub", "capture"]:
    link(name, objects[name], objects["world"])
