# First-floor native performance baseline

Accepted regression cleanup is committed as **`6cc46964`**. The user selected ordinary/crowded first-floor performance measurement next. This report measures the current game; no production optimization or gameplay change is included.

## Result

At **1440×900, 165% zoom**, the crowded encounter falls below the game's normal60FPS budget in all three repeats. Simulation update is under0.7ms on average; drawing and presentation account for most of the measured frame time. These wall-clock stages do not separate CPU drawing work from driver/GPU waiting.

Values below are medians of three run-level measurements (1,080 measured frames per scene). Equivalent FPS is1,000 divided by each run's mean frame time; it is uncapped throughput, not a promised visible frame rate. P95 is the frame time at the95th percentile.

| Scene | Live enemies | Mean frame | Equivalent FPS | P95 frame | Mean range across repeats |
| --- | ---: | ---: | ---: | ---: | ---: |
| Entrance, seed2 / room1 | 0 | 12.39ms | 80.7 | 17.15ms | 11.54–16.18ms |
| Ordinary Full Fly room704, seed2 / room4 | 2 | 13.38ms | 74.8 | 17.31ms | 13.22–14.35ms |
| Mixed room414, seed207 / room4 | 20 → 17 | 22.73ms | 44.0 | 26.64ms | 21.14–23.00ms |

| Scene | Update | Draw submission | Presentation / frame tail |
| --- | ---: | ---: | ---: |
| entrance | 0.67ms | 5.97ms | 5.82ms |
| ordinary | 0.57ms | 6.37ms | 6.50ms |
| crowded | 0.56ms | 11.14ms | 11.26ms |

Each phase is aggregated independently, so the phase medians need not sum exactly to the median total. The entrance shows noticeable repeat variance. The crowded scene remains slower in every repeat. Different camera positions/terrain are present, so this is not an isolated measurement of cost per enemy.

The first rendered frame after each fresh process costs about **2.75–2.85 seconds** (scene medians), after roughly0.55–0.57 seconds of setup. The renderer loads assets/builds scene resources on that first draw. This is a fresh-process observation with existing OS/driver caches, not a cold-disk startup measurement.

## Workload and controls

- Actual native `main.cpp` loop, Game, renderer, input mapping, postprocessing, shadows and ordinary event/save boundaries. The probe substitutes only a generated temporary entry-point object and links the same existing optimized game objects/libraries. [Instrumentation diff](instrumentation.diff) and [build manifest](build.json) record the exact changes. The normal executable and source remain unchanged.
- The accepted full [165% preset](../isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json) is loaded through the ordinary CLI. Vegetation100%, ground detail and canyon river enabled match the preceding review's default visual settings. Each run uses a new temporary campaign, with mute enabled and no test items, extra health, god mode or forced source templates. Direct-room review only enters naturally generated recorded encounters.
- Hidden1440×900 window with the normal4×MSAA hint; frame cap and vsync hint disabled. Timings include normal EndDrawing/presentation work; no `glFinish` or GPU timer query is inserted. Compositor/display conditions can affect these numbers.
- 120 static warmup draws are excluded. Complete gameplay hash remains unchanged during warmup. Then360 updates at fixed1/60s cover six simulated seconds. Fixed simulation time makes each workload identical despite different frame rates; these short stationary slices are not a full human playthrough.
- Entrance remains idle. Both encounters hold Up+Left through raylib's normal automation/input path, retaining eight-direction firing. Each emits12 real player shots. Ordinary room retains2 Full Flies, ends at5 half-hearts, and reaches2 simultaneous projectiles; crowded room begins with8 Pooters/12 Attack Flies plus20 poop grids, ends with17 enemies and6 half-hearts, and reaches3 simultaneous projectiles. No menu/death/paused frames enter the samples.
- Three serial runs per scene, with rotated scene order. All initial and final complete gameplay hashes match across repeats; full preset equality, warmup-state equality and empty game error are asserted. No other DeathWard game or concurrent local build/test was running during the final batch.

## Machine and limits

AMD Ryzen5 5600X, NVIDIA RTX4070 Ti SUPER, driver610.88, Linux/WSL2 using **D3D12 (NVIDIA GeForce RTX4070 Ti SUPER)** through Mesa. See [machine metadata](machine.json); each run manifest records GPU state before and after. Initial unrelated GPU activity was approximately64%; the final measured batch had **3–10% pre-run GPU activity**, with variable GPU clocks. This is an observed local baseline, not isolated hardware capacity, native-Windows performance, browser performance or minimum-spec certification.

The report does not cover long sessions, camera traversal, every room/boss, high-stat projectile swarms,500% vegetation, other resolutions, GPU memory budgets or cross-build save migration. Existing full native-parity gaps remain separate.

## Evidence and reproduction

[Per-run metrics and hashes](results.json) · [Compact results CSV](results.csv) · [Entrance capture](entrance-1.png) · [Ordinary encounter capture](ordinary-1.png) · [Crowded encounter capture](crowded-1.png). All nine `scene-N.csv` files retain individual warmup and measured frames; matching `.log`/`.json` files retain workload/assertions, exact command, backend and GPU context. Duplicate repeat images were removed; all frame measurements remain. The earlier four-second idle pilot is retained as `crowded-pilot.*` with its separate build/diff and excluded from the reported results.

```sh
python3 docs/reports/first-floor-performance/build_probe.py
python3 docs/reports/first-floor-performance/run_batch.py
python3 docs/reports/first-floor-performance/summarize.py
```

The runner refuses to overwrite existing measurements. For another batch, use fresh repeat labels via `run_probe.py entrance LABEL`, `ordinary LABEL` and `crowded LABEL`; compare against this preserved baseline. Temporary binaries and test campaigns are outside the repository.

## Next steps

1. This baseline and its reproducible probe are included in the requested checkpoint.
2. The user selected profiling individual rendering passes in the crowded encounter, including animated-model preparation and dynamic shadows, before choosing an optimization. The current stage timings locate the cost broadly but do not identify a specific expensive function.
3. Measure first-frame asset/resource loading separately and reduce any confirmed avoidable repeated work.
4. After a targeted optimization, compare against these exact workloads and repeat the relevant visual/state checks. Browser, broader hardware/stress coverage, cross-build migration and full native parity remain open.

No optimization has been implemented or visually accepted by this measurement-only delivery.
