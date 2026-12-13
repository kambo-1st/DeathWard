# Per-frame enemy deformation cache — 13 December 2026

This implements the first optimization selected after the [Windows gameplay
profile](../windows-profile/README.md): reuse each actor's fully deformed mesh
across shadow, colour and optional outline/effect passes.

**Result: the live Windows combat view improves from 90.9 FPS in the preserved
previous build to 118.2 FPS in both optimized repeats (about 30%).** The
same-build cache OFF/ON pair measures 86–87 versus 118 FPS. The fixed-step pair
preserves the exact final gameplay hash while improving 88.8 → 120.6 FPS.
All Linux/Windows model and actual Game regression checks pass. No commit/push.

## Measurements

Native Windows Release, Ryzen 5 5600X / RTX 4070 Ti SUPER, 1440×900, seed 72,
165% zoom, 250% vegetation, helpers OFF, four-sample MSAA, audio and normal
health, rendering uncapped. Sixteen fresh-process runs completed all 420 samples.

| Workload, same executable | Cache OFF | Cache ON |
| --- | ---: | ---: |
| Live entrance, two repeats | 68.1 / 75.6 FPS | 103.4 / 108.0 FPS |
| Live room 3, two repeats | 86.0 / 87.3 FPS | 118.2 / 118.2 FPS |
| Room 3, identical fixed simulation steps | 88.8 FPS | 120.6 FPS |
| Room 3, identical frozen state | 93.4 FPS | 129.5 FPS |

The original unmodified profiling control was also rerun from its preserved
binary: 79.3 FPS at the entrance and 90.9 FPS in room 3. Those are below the
preceding day's 82.5/96.7 FPS, and the first new uncached entrance run is slower
than its repeat. The table retains that variation; the first entrance sample
also records higher total-device GPU utilization. No single percentage is
claimed for every scene or desktop workload. The exact fixed-step pair gives
the stronger comparable-state result: frame time **11.265 → 8.291 ms**, with
420 identical simulation updates and matching initial and final hashes between
the cache OFF/ON runs of the same diagnostic executable.

| Detailed cached workload | Entrance | Room 3 |
| --- | ---: | ---: |
| Deformations per frame, previous → cached | 58 → 29 | 50 → 25 |
| Vertices deformed per frame | 111,348 | 91,828 |
| Animation sampling/deformation | 3.802 ms | 3.179 ms |
| Snapshot capture | 0.083 ms | 0.068 ms |
| Snapshot restoration, including GPU upload | 0.281 ms | 0.214 ms |
| Active snapshot storage | 2.60 MiB | 2.15 MiB |

Buffer uploads remain necessary when actors share model buffers; this change
saves deformation rather than eliminating all uploads. The one model whose
pose stays installed also avoids its second upload. Helpers-enabled regression
scenes reuse the pose for outlines too (room 3: 75 → 25 deformations).

The remaining measured CPU animation cost is still substantial. Next proposed
work is conservative camera/shadow visibility filtering, followed by another
same-state comparison. Offscreen shadow casters must be retained. GPU skinning
is a larger later change. These measurements do not support a 2,500 FPS target.

## Implementation

`Renderer::drawWorld` owns an immutable render-frame scope. Within it,
`EnemyModels` keys each snapshot by actor address, entity ID and selected asset.
The snapshot contains the complete world bone transforms, vertex positions and
normals. When another actor has overwritten the shared model, restoring the
snapshot restores both CPU arrays and GPU buffers. A pose already installed in
that model needs neither deformation nor another upload.

Cache validity ends with each drawWorld call. The next frame recomputes poses,
including after room changes, pause/resume, status changes, ID reuse and reset.
Model generations reject snapshots captured before unloading/reloading. Bounds
and attached joint effects use the same restored geometry. Material, tint,
clipping and placement logic remain unchanged.

The cache allows at most 128 actors and 32 MiB of active snapshot data per frame;
overflow follows the original uncached path. Pool allocations are reused and
unused trailing entries are released at frame end. Previous-frame allocations
can temporarily coexist with new snapshots, so 32 MiB is not a strict total
process-memory limit. This change does not add persistent actor meshes or a
saved setting. A diagnostic Renderer switch supports same-build A/B checks.

## Correctness checks

`deathward_pose_cache_tests` compares cached results with the original path:

- Exact bones, vertex positions, normals, transformed bounds and neck joint.
- Atomic rejection of malformed, foreign, unloaded and reloaded snapshots.
- 28 actors across all 11 animated slots, including distinct phases on shared
  meshes, champion/status tint, flashes, humanoids, headless attached effects,
  flying enemies, burrowing enemies and boss/charger poses.
- Exact lit pixels after shadow and colour rendering; reversed effect order.
- Next-frame pose changes, duplicate IDs at different addresses, model reload
  and 131-actor overflow with correct bounds after shared buffers are overwritten.
- Actual GDS entrance/combat views, helpers OFF/ON, exact pixels and complete
  expedition state; 120 simulation steps with 12 moving-frame comparisons.

The existing actual Game/Renderer GDS suite also covers visitor reset, controls,
reward/exit, manual/idle trailer, fullscreen, developer tuning/export and FPS cap.
Per-platform results are retained beside this report; raw captures/logs are in
the C: working directory below.

Linux and Windows both pass every listed check. Windows required a complete
recompile of dependent translation units. The first WSL build wrapper exited
143 while native compiler children finished; the final build recheck exits 0.
The GDS test process started after its new executable was linked and passes;
its evidence is from the new binary. No incomplete-build result is accepted.

## Benchmark method

The new harness uses the same scene selection, assets, audio, 120 warmup draws
and 420 sampled frames as the preceding Windows profile. The uninstrumented
control can switch only the cache ON/OFF in the same binary. Repeated live runs
reverse order; frozen pairs isolate rendering; fixed-step pairs compare the
same 420 simulation updates and complete final expedition hashes. Detailed
copies add CPU scopes for snapshot capture/restoration and retain GPU queries.
Buffer-upload byte totals include restores as well as deformations.

Detailed timings are attribution, not the headline FPS comparison. Inclusive
CPU scopes must not be summed; GPU timestamp intervals can include CPU submission
gaps. Live stationary-player runs are representative views, not a replay of the
user's exact route. Fixed-step and frozen controls complement those live runs.

No graphic quality, vegetation, combat values or accepted assets are reduced.
Camera/shadow visibility filtering and GPU skinning are separate future work.

## Artifacts and reproduction

Working directory:
`C:\Users\bohus\AppData\Local\Roughshod\short-dev-pose-cache`.
The original `short-dev-profile` binaries/evidence and frozen GDS packages are
preserved. The previous Linux/Windows playable executables are under `before/`.
New application builds remain in the usual build directories. No commit/push
is part of this task.

Run the graphics regression explicitly on a desktop:

```sh
cmake --build build --target deathward deathward_pose_cache_tests deathward_gds_tests -j4
build/deathward_pose_cache_tests artifacts/pose-cache
build/deathward_gds_tests artifacts/gds-cache
```

Windows needs all translation units dependent on changed class layouts rebuilt.
`build.py` creates separate instrumented sources and links the current Windows
application objects into profiling/control executables. Run its emitted
`build.cmd`, then `batch.ps1`, with no other benchmark/build running. The runner
refuses to overwrite existing results. `summarize.py` aggregates the raw runs.
`run-baseline.ps1` runs a copied original control binary using its earlier CLI.
`protected-inputs.json` records GDS input/model hashes before the change.
`verification.json` confirms all 229 protected inputs and all 102 original
profiling artifacts remain exact, alongside complete runs and matched states.

The updated native Windows game was opened with `--short-dev --fps-cap uncapped`
in a fresh isolated session. Its window is responsive and WASAPI initialization
succeeds. Human appearance/performance acceptance remains pending.
