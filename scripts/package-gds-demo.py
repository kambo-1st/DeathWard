#!/usr/bin/env python3
"""Package an already-built, executable-relative GDS build; never build or overwrite it."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--runtime", required=True, type=Path)
parser.add_argument("--output", required=True, type=Path, help="New package directory; must not exist")
parser.add_argument("--platform", required=True, choices=("windows", "linux"))
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
runtime = args.runtime.resolve()
output = args.output.resolve()
executable = "deathward.exe" if args.platform == "windows" else "deathward"
cache = runtime.parent / "CMakeCache.txt" if args.platform == "windows" else runtime / "CMakeCache.txt"
if "DEATHWARD_PACKAGED_ASSETS:BOOL=ON" not in cache.read_text():
    raise SystemExit("Refusing a build that can load assets from the developer checkout.")
for path in (runtime / executable, runtime / "assets/props/actor-models/rifle.glb",
             runtime / "assets/gds/preset.json", runtime / "assets/gds/visual.cfg", runtime / "assets/gds/demo.cfg", runtime / "assets/gds/presentation.txt",
             runtime / "assets/gds/attract.cfg", runtime / "assets/gds/attract/trailer.mpg", runtime / "assets/gds/attract/trailer.ogg"):
    if not path.is_file():
        raise SystemExit(f"Missing runtime input: {path}")
archive = output.with_suffix(".zip")
if output.exists() or archive.exists():
    raise SystemExit("Choose a new output name; existing packages are preserved.")
game = output / "game"
game.mkdir(parents=True)
shutil.copy2(runtime / executable, game / executable)
# Incremental build folders can still contain models retired from CMake staging.
# Exclude those known leftovers from releases without deleting the user's files.
retired = {"enemies/western/frontier_bandit.glb", "enemies/western/miner.glb",
           "props/actor-models/README.md", "props/actor-models/manifest.json",
           "props/actor-models/revolver-manifest.json",
           "props/actor-models/revolver.glb", "props/actor-models/rifle.manifest.json",
           "props/actor-models/skull.glb", "npcs/surgeon"}
def ignore_runtime(directory, names):
    relative = Path(directory).relative_to(runtime / "assets")
    return [name for name in names if name.endswith((".save", ".bak", ".tmp"))
            or (relative / name).as_posix() in retired]
shutil.copytree(runtime / "assets", game / "assets", ignore=ignore_runtime)
if args.platform == "windows":
    (output / "Play Roughshod.cmd").write_bytes(
        b'@echo off\r\npushd "%~dp0game"\r\ndeathward.exe --gds-demo --fullscreen %*\r\npopd\r\n')
else:
    launcher = output / "Play Roughshod.sh"
    launcher.write_text('#!/usr/bin/env bash\nset -euo pipefail\ncd -- "$(dirname -- "$0")/game"\nexec ./deathward --gds-demo --fullscreen "$@"\n')
    launcher.chmod(0o755)
shutil.copy2(root / "docs/gds_operator_guide.txt", output / "READ ME.txt")
shutil.copy2(root / "docs/gds_controls.txt", output / "CONTROLS.txt")
shutil.copy2(root / "src/third_party/pl_mpeg-LICENSE.txt", output / "pl_mpeg-LICENSE.txt")
raylib = next((line.split("=", 1)[1] for line in cache.read_text().splitlines() if line.startswith("raylib_SOURCE_DIR:STATIC=")), "")
if args.platform == "windows" and raylib:
    raylib = subprocess.check_output(["wslpath", "-u", raylib], text=True).strip()
raylib = Path(raylib)
if not (raylib / "LICENSE").is_file():
    raylib = raylib.parent
for source, name in ((raylib / "LICENSE", "raylib-LICENSE.txt"), (raylib / "src/external/glfw/LICENSE.md", "glfw-LICENSE.txt")):
    if not source.is_file():
        raise SystemExit(f"License missing: {source}; package not ready")
    shutil.copy2(source, output / name)
def sha(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()
inputs = {str(p.relative_to(root)): sha(p) for p in sorted((root / "src").rglob("*")) if p.is_file()}
inputs["CMakeLists.txt"] = sha(root / "CMakeLists.txt")
source_changes = subprocess.check_output(
    ["git", "status", "--porcelain", "--untracked-files=normal", "--",
     "src", "assets", "CMakeLists.txt", "scripts/package-gds-demo.py"], cwd=root, text=True)
build = {"name": "Roughshod GDS preview", "platform": args.platform, "seed": int((game / "assets/gds/demo.cfg").read_text().split()[2]),
         "base_commit": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=root, text=True).strip(),
         "enemy_copies": int((game / "assets/gds/demo.cfg").read_text().split()[3]),
         "sacrifice_enabled": False, "enemy_names_visible": False,
         "working_tree_build": bool(source_changes.strip()), "human_booth_acceptance": "pending",
         "source_sha256": inputs, "preset_sha256": sha(game / "assets/gds/preset.json")}
(output / "BUILD.json").write_text(json.dumps(build, indent=2) + "\n")
files = {p.relative_to(output).as_posix(): sha(p) for p in sorted(output.rglob("*")) if p.is_file()}
(output / "SHA256SUMS.txt").write_text("".join(f"{digest}  {path}\n" for path, digest in files.items()))
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for path in sorted(output.rglob("*")):
        if path.is_file():
            z.write(path, (Path(output.name) / path.relative_to(output)).as_posix())
archive.with_suffix(".zip.sha256").write_text(f"{sha(archive)}  {archive.name}\n")
print(json.dumps({"package": str(output), "archive": str(archive), "bytes": archive.stat().st_size, "sha256": sha(archive)}))
