# Windows gameplay profiling — 12 December 2026

**The dominant measured cost is CPU deformation of animated enemy meshes.**
The current renderer calculates the same actor pose separately for its shadow
and colour passes. It also draws nearby-room actors selected by a 65-unit
distance test, including many outside the active room.

The live entrance processes 29 enemy models despite having no active enemies:
58 pose/deformation calls, 222,696 deformed vertices and 5,344,704 uploaded bytes
per frame. Displayed room 3 contains eight hostiles and seven environmental
actors; its view processes 25 skinned enemy models across nearby rooms, making
50 pose calls and deforming 183,656 vertices per frame. Helpers remain OFF, so
the optional enemy-outline pass is absent in these measurements.

## Measurements

Native Windows Release code on Ryzen 5 5600X / RTX 4070 Ti SUPER, NVIDIA 610.88.
Seed 72, complete accepted GDS preset, 165% zoom, 250% vegetation, normal health,
audio enabled, four-sample MSAA, uncapped rendering. No assets, combat values or
visual settings were reduced. Both scene captures were inspected.

| Live gameplay workload, 1440×900 | Entrance | Ordinary room 3 |
| --- | ---: | ---: |
| Uninstrumented control mean FPS | 82.5 | 96.7 |
| Uninstrumented control frame time | 12.13 ms | 10.34 ms |
| Detailed CPU game update | 0.81 ms | 0.53 ms |
| Detailed CPU render submission | 11.23 ms | 9.21–9.23 ms |
| Animation sampling/deformation within rendering | **6.77 ms** | **5.81–5.83 ms** |
| Vertex deformation within animation | 5.66 ms | 4.70 ms |
| Vertex-buffer upload within animation | 0.24 ms | 0.34 ms |
| Device GPU utilization during samples | about 25–26% | about 21–27% |

CPU scopes are inclusive and overlap: do not sum the rows. Graphics API scopes
can include driver waits. The vertex-deformation scope covers CPU calculations
before buffer uploads, and is the largest individual CPU cost. Animation work
accounts for roughly 56–58% of the detailed frame time. Game update includes
mouse-to-world picking (about 0.41 ms in room 3); combat simulation is much smaller
than rendering in these samples. Audio update averages below 0.04 ms.

The two detailed room-3 runs measured 100.0 and 99.9 FPS. The control measured
96.7 FPS, so detailed timings should be treated as approximate attribution,
not an optimization result or a fixed profiler-overhead adjustment.

## Resolution and GPU checks

The same frozen room-3 state isolates rendering from changing AI/player state:

| Resolution | Pixels relative to low | Uninstrumented FPS | Detailed FPS |
| --- | ---: | ---: | ---: |
| 960×600 | 1× | 101.3 | 105.3 |
| 1440×900 | 2.25× | 101.5 | 105.6 |
| 1920×1200 | 4× | 99.6 | 106.5 |

Quadrupling pixels costs only about 1.7% in the controls. That, low device GPU
utilization and the measured CPU vertex work support a CPU rendering bottleneck
in these scenes. There is no observed fixed 90 FPS ceiling: the control executable
also runs above 100 FPS under the name `deathward.exe`.

GPU timestamps are issued asynchronously and read only after the timed run;
there are no per-frame `glFinish` waits. The room-3 GPU command interval averages
2.03–2.85 ms; the entrance interval is 11.62 ms. **Timestamp intervals can include
gaps while the CPU supplies commands, so they are not pure GPU-active time and
must not be added to CPU frame time.** Device utilization and resolution tests
provide the additional evidence needed to interpret them. No driver settings
were changed; this is not a complete audit of every driver profile.

## Method and limits

Eleven fresh-process runs each exclude 120 warmup draws and retain 420 sampled
frames. Five runs use live `Game::update` with normal AI, stationary player,
ordinary health and audio. No invincibility, simulation acceleration or synthetic
stress population is used; live combat ends at 5/6 health. Six matched frozen
rendering runs preserve identical complete initial/final expedition hashes.
The entry and room-3 views are representative GDS workloads, not a replay of
the user's exact camera/movement sequence, so the observed 88–89 FPS is not
claimed to be reproduced exactly.

The control reuses current uninstrumented Game/Renderer/application objects;
the detailed binary substitutes instrumented copies of six rendering files.
Both use the same profiling entry loop, original assets, libraries and compiler
settings. `baseline-working-tree.diff`, `build.json` and `verification.json`
identify the source/object/binary inputs. CPU and GPU polling is external to
the game. Device utilization includes other desktop activity; reported sample
intervals exclude startup/warmup approximately using frame durations.

Production source/executable hashes remain exact. The playable development
build, frozen GDS packages, presets, assets and user saves were not modified.
No optimization has been applied by this profiling task.

## Recommended next change

1. Cache each actor's **fully deformed mesh once per rendered frame**, then reuse
   it in shadow and colour passes. Caching bone matrices alone misses the large
   vertex-deformation cost. Preserve individual animation phase, clipping, tint,
   picking and correct invalidation after room/reset/actor changes. Shared mesh
   buffers still need correct per-actor binding/upload; simply skipping the
   second pose call would reuse another actor's geometry.
2. Re-run these exact workloads and compare gameplay hashes, screenshots,
   animation, shadows and picking. Any FPS gain must be measured after the fix.
3. Then consider separate camera-visible and shadow-caster filtering; dropping
   all neighbouring-room models blindly can remove visible shadows or cause
   popping. Lowering vegetation or resolution is not supported as the first fix
   by these measurements.

## Evidence and reproduction

[Aggregated measurements](results.json), [instrumentation](instrumentation.diff),
[build inputs](build.json), [verification](verification.json).

Full CSVs, logs, screenshots, telemetry and binaries are retained at
`C:\Users\bohus\AppData\Local\Roughshod\short-dev-profile` (the `runs` folder
contains all eleven named workloads). The assets directory is a junction to
the existing runtime assets, avoiding another large duplicate.

`build.py` creates temporary instrumented copies and MSVC response files from
the current built source; run its generated `build.cmd`, then `batch.ps1`.
Existing run names are protected from overwriting. `summarize.py` aggregates
CSV scopes and sample-period telemetry. Rebuild the ordinary Windows binaries
first if their source/object hashes no longer match the recorded baseline.
