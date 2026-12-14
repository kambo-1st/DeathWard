# Canyon transfer on Linux and Windows

13 December 2026 · [Return to the plan](../../../dust_devils_transfer.md) · [Character review](../actors/compare.html) · [Map review](../atlas/compare.html)

Both desktop builds use the main game. On Linux run `./build/deathward --short-dev --canyon-crossing --seed 42 --fps-cap 60`. On this Windows machine use PowerShell.

```powershell
$game = "$env:LOCALAPPDATA\Roughshod\canyon-transfer\cmake\Release\deathward.exe"
& $game --short-dev --canyon-crossing --seed 42 --fps-cap 60
```

For the generated nine-room opening use `--short-dev --canyon-floor --seed 42`. For persistent play use `--canyon-expedition --seed 42`. Add `--short-dev` for the Game Tuning window. Use a fresh `--save PATH` for each development build. An existing compatible save takes priority over a supplied seed. Live saves include a build identity, so each operating system was tested with its own file.

## Same cliff in three renders

The bend on the 15-room floor had the lowest measured silhouette overlap. Each image links to a lossless 590 × 550 crop starting at (600, 160) in a 1280 × 800 frame. Ground colour, texture and wagon tracks are deliberate Roughshod choices. The [full comparison](../cliffs/compare.html) covers the original passage and the landing.

| Dust Devils | Roughshod on Linux | Roughshod on Windows |
| --- | --- | --- |
| [![Source bend](source-bend.png)](source-bend.png) | [![Linux bend](linux-bend.png)](linux-bend.png) | [![Windows bend](windows-bend.png)](windows-bend.png) |
| [Reference mask](source-mask.png) | [Linux mask](linux-mask.png) | [Windows mask](windows-mask.png) |

The two runs regenerated the source at `ffc1a9f`. We compared all 18 source images and their 18 masks between runs. All 36 were identical after decoding. The existing thresholds were used unchanged. Both [Windows](windows-cliffs.md) and [Linux](linux-cliffs.md) passed 18 views, 11 vertex surveys and the positions of 347 rocks and 11 cacti. The lowest mask overlap measured 99.990568% on both platforms, with a maximum nearest-vertex difference of 0.00001666 units. The highest mean error per channel inside the common silhouette was 0.353 out of 255 on Windows. The source and native meshes differ at clipped edges and in triangulation. These are measurements of sampled walls, not a guarantee of identical pixels or every possible seed.

## Other comparisons against the source

- The [Windows camera](windows-camera.md) matched the eight floor projections to within 0.00014 pixels. Stair and slide offsets move the rendered boots vertically. The player still has a weaker contrast on the west rail, 14.7 versus 24.5 in the reference.
- [Windows character measurements](windows-actors.md) use the same poses, cameras, mask calculations and [area adaptation for different shapes](../actors/README.md) as on Linux. All 840 local poses and the seven walking paths passed the [native checks](windows-checks.txt).
- In [20 minimap comparisons and five atlas states](windows-map.json), the whole minimap crop differed on average by 0.394 per channel and the active ink by 2.994 out of 255. Minimum fog-mask overlap was 99.846%. The largest projection error was 0.000087 pixels. The atlas retains native terrain and lettering.
- [Windows executables versus JavaScript](windows-source.txt) covered 259 seeds, 1,295 formations, 23,051 rim points and 4,403 encounter positions. The resize test covers 401 seeds at seven room counts and four sizes.

## Desktop checks

The [Linux test selections](linux-tests.txt) include the 12 canyon tests, the geometry, override, save and service checks, three controller checks, secret rooms and the key. See also [Linux rendering and booth checks](linux-other.txt). The separate historical failures in [three general expedition tests](../expedition/README.md#regression-results) remain open.

The [15 Windows tests](windows-tests.txt) include the 12 canyon tests plus visual geometry, live overrides and snapshot restoration. [Four more Windows checks](windows-other.txt) exercised the booth and short development flows, pose cache, player model and Western scenery. The final Windows run includes all 12 canyon tests together.

[Windows saved game](windows-resume.txt) and [Linux saved game](linux-resume.txt) each started a new seed 13 expedition with the [mine experiment](../mines/mines.json), closed the window, launched a fresh process with seed 879 and resumed the stored expedition. The save stayed byte-identical across the restart within each build. Both runs used isolated paths and muted sound. The Windows build used VS 2022 x64 Release and NVIDIA OpenGL on an RTX 4070 Ti SUPER. Neither booth package was rebuilt.

Initial checks had two setup problems. The first Windows probe lost the process exit code after the window closed. Holding the process handle before waiting confirmed both exits were zero on the repeat. The initial Windows target list omitted `canyon_formation_samples`, so CTest reported the resize test as not run. The separate target passed after building it. The Linux build and cliff comparison also needed to resume after the command sessions ended early. The final metrics use complete datasets.

Human approval of the artwork, motion, audio, tuning experience and difficulty remains open. This review does not certify performance on other machines.

## Reproduce the Windows checks

The [newer movement checks](../motion/README.md#desktop-evidence) include a Windows incremental build failure. Use a fresh dedicated build directory after changing shared layouts such as `CanyonAppearance`. Close the running development game before staging assets and check a real launch, close and resume after the tests.

From WSL, use a dedicated build directory. The standard build script mirrors source folders into that directory. The path below is separate from the booth build. On a new machine omit the optional raylib source argument to let CMake acquire its pinned dependency.

```sh
bash scripts/build-windows.sh -BuildDirectory 'C:\Users\bohus\AppData\Local\Roughshod\canyon-transfer' -RaylibSourceDirectory 'C:\Users\bohus\AppData\Local\Roughshod\gds-build\cmake\_deps\raylib-src' -Jobs 8 -SkipPackage
```

From Windows PowerShell, in the same source revision, configure the test targets in that cache.

```powershell
$root = "$env:LOCALAPPDATA\Roughshod\canyon-transfer"
$build = "$root\cmake"
$env:CL = '/MP8'
cmake -S "$root\source" -B $build -DBUILD_TESTING=ON
cmake --build $build --config Release --parallel 3 --target deathward_gds_tests canyon_formation_samples deathward_canyon_travel_tests deathward_override_tests deathward_pose_cache_tests deathward_player_model_tests deathward_western_assets_tests deathward_canyon_appearance_tests deathward_expedition_save_tests
ctest --test-dir $build -C Release -R '^(canyon_junction|canyon_crossing|canyon_encounter|canyon_camera|canyon_actors|canyon_mines|canyon_expedition|canyon_travel|canyon_atlas|canyon_floor|canyon_floor_sweep|canyon_resize|development_overrides|canyon_visual_geometry|expedition_save_resume)$' --output-on-failure --parallel 2
foreach ($test in 'cliff-audit','canyon-actors','canyon-camera','canyon-atlas') {
    & "$build\Release\deathward_gds_tests.exe" "--$test" "$root\$test"
}
```

For source comparisons from WSL, use the generated directories as the input paths in the [cliff](../cliffs/README.md), [camera](../camera/README.md), [actor](../actors/README.md) and [atlas](../atlas/README.md) commands. The native tests and source measurements use separate executables. The source comparison scripts read the pinned revision without changing the Dust Devils checkout.
