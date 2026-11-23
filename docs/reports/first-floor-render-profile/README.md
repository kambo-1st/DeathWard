# First-floor rendering and startup profile

The native baseline is committed as **`3ad4ffd6`**. The selected follow-up profiles the same 1440×900 / 165% main-game workload with the full accepted preset. All instrumentation stays in temporary builds; production code, the game executable, models, controls, balance and saves are unchanged.

## Findings

**Repeated pose calculation is the largest measured CPU rendering cost.** The crowded scene performs about **85.8 pose calculations per frame**, corresponding to about28.6 nearby asset-backed enemies drawn in shadow, color and outline passes. The renderer includes nearby rooms within its existing65-unit distance filter, so this count exceeds the17–20 active-room enemies. Actor clocks and geometry are sampled again for each pass.

| CPU scope, crowded scene | Mean per frame | Calls per frame |
| --- | ---: | ---: |
| Complete renderer submission | 10.768ms | 1.0 |
| Animation sampling and deformation, all passes | 5.400ms | 85.8 |
| Vertex deformation within animation work | 3.814ms | 85.8 |
| Bone matrices within deformation | 0.373ms | 85.8 |
| Vertex-buffer uploads within deformation | 0.639ms | 85.8 |
| Shadow pass, including its pose work | 2.868ms | 1.0 |
| Enemy color pass, including its pose work | 1.862ms | 1.0 |
| Outline pass, including its pose work | 1.920ms | 1.0 |
| Canyon/scenery color draw | 0.628ms | 1.0 |

Rows are **inclusive and overlap**; do not add them together. Animation totals include deformation and uploads. Shadow/color/outline pass totals include their own animation calls. Scope timings are CPU wall time and may include driver/GPU waits at graphics API calls. They are not GPU timer-query measurements.

Approximately187,704 vertices are deformed and4,504,900 bytes (4.30MiB) are uploaded per frame. The current shared-model design recalculates an actor's pose before each pass. Reusing a per-actor pose/buffer across passes is the first optimization candidate. The possible frame-rate gain is **not measured yet**; removing duplicate work must retain every actor's individual phase, status, tint, clipping, shadow, outline and picking behavior.

## First rendered frame

Three fresh-process profiles give a median renderer time of about2.79s. Selected first-frame costs:

| Scope | Median first-frame CPU wall time |
| --- | ---: |
| Scenery preparation, inclusive | 1191.8ms |
| Canyon generation within preparation | 923.1ms |
| Visual cliff geometry within generation | 520.1ms |
| 104 terrain mesh uploads within generation | 201.7ms |
| Western asset/shader load within preparation | 233.7ms |
| Enemy preparation, including four new model loads | 216.9ms |
| Postprocess shader/target initialization | 163.6ms |
| First outline pass, inclusive | 878.5ms |
| Four render-target creations, nested in postprocess/outline | 811.1ms |

Again, these scopes overlap. Texture creation appeared to take about0.8–1.0s at first outline use, but the targeted diagnostic shows why that cannot be treated as pure allocation cost:

- In the unsynchronized diagnostic, the outline color-texture call takes **931.284ms**.
- With a diagnostic `glFinish` immediately before that target, the explicit wait takes **983.848ms** and color-texture creation takes **0.653ms**.
- Gameplay ends in exactly the same state. The wait is only in a temporary first-frame diagnostic and is never added to the production game or the reported steady-state profile.

This demonstrates that the texture API call is exposing previously queued GPU/driver work. It does **not** isolate the exact driver compilation or GPU pass responsible. Allocating targets earlier alone is not proven to remove the total startup work. Startup follow-up should distinguish CPU canyon generation from first-use GPU completion, and consider prewarming/loading presentation with fresh measurements.

## Validation and measurement limits

- Three detailed crowded runs, one entrance profile and two uninstrumented control runs use the baseline's120 static warmup draws and360 fixed1/60s updates. Controls use the original committed temporary baseline binary; profiles replace only instrumented renderer objects and the entry point.
- Detailed crowded mean frame time is22.26ms. The two controls are21.64ms and22.17ms, in the same observed range as the earlier baseline. This is not an isolated profiler-overhead estimate or an optimization result.
- All six final profile/control runs and both startup diagnostics match the baseline's complete final gameplay hash. Warmup does not advance gameplay, the complete preset stays equal, normal health remains, real eight-direction firing emits12 shots in the encounter, and no pause/death/menu frames enter the samples.
- The same WSL2/D3D12 RTX4070 Ti SUPER and Ryzen5600X are used. Pre-run GPU activity for the three final crowded profiles is0–4%; clocks/background activity vary. These are local measurements, not native-Windows, browser, minimum-spec or broad hardware certification.
- No production file or executable changed; SHA-256 checks are recorded in the build manifest and checked at completion. No new gameplay feature or visual tradeoff is enabled.

## Evidence and reproduction

[Aggregated results](results.json) · [Instrumentation diff](instrumentation.diff) · [Build manifest](build.json) · [Crowded capture](crowded-detail-2.png) · [Entrance capture](entrance-detail-1.png). `crowded-detail-2/3/4.csv.profile.csv` and `entrance-detail-1.csv.profile.csv` preserve per-frame timing/call counts. Matching `.csv`, `.log` and `.json` files contain whole-frame timings, state assertions, exact command and GPU context. Initial coarse profile1 is retained with its own initial manifest/header/diff and excluded from final medians.

The startup diagnostic has [allocation call output](crowded-startup-1.log), [explicit-wait output](crowded-startup-sync.log), a [targeted diff](startup-instrumentation.diff), and separate allocation/startup build manifests. Duplicate screenshots are omitted; all timing records remain.

```sh
python3 docs/reports/first-floor-render-profile/build_profile.py
python3 docs/reports/first-floor-render-profile/run_batch.py
python3 docs/reports/first-floor-render-profile/summarize.py
python3 docs/reports/first-floor-render-profile/build_startup_probe.py
DW_PROFILE_BINARY=/tmp/deathward-first-floor-render-profile/deathward-startup-profile python3 docs/reports/first-floor-render-profile/run_profile.py crowded startup-new
DW_PROFILE_SYNC_TARGETS=1 DW_PROFILE_BINARY=/tmp/deathward-first-floor-render-profile/deathward-startup-profile python3 docs/reports/first-floor-render-profile/run_profile.py crowded startup-sync-new
```

Build the committed baseline probe first if its temporary executable is absent. Existing measurement names are protected from overwriting; use fresh labels for new runs. No artifacts or campaigns are written over user saves.

## Deferred follow-up

On 2026-11-23 the user explicitly deferred optimization. The steps below are retained for a future return to this work; they are not the active next delivery. No production optimization has been implemented.

1. Checkpoint this profile.
2. Implement a bounded per-actor animation cache so pose/deformation work is shared across shadow, color and outline passes. Keep source assets and rendered results unchanged; explicitly invalidate across actor removal, room/floor changes and asset reloads.
3. Compare the exact same workloads and verify animated silhouettes, picking, status/phase handling and serialized gameplay before offering the optimization for visual review.
4. Address first-use loading separately after the runtime change is measured. GPU-pass detail, browser/hardware/stress coverage, cross-build migration and full native parity remain open.

**Status:** profiling complete; optimization deferred by the user and unimplemented. This report and profiling helpers are ready for checkpoint.
