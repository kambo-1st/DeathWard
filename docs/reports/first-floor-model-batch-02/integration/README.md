# Selected support models in the main game

User selection: **A/A/A — coffin keeper, quarry-machine blood pump, eagle familiar**. The user accepted the scoped main-game review ("Cool, I love it, commit!"); this report accompanies the requested checkpoint.

## Interactive check

Seed **4**, displayed room **2**, uses its real generated secret keeper, one explicitly labelled test blood pump and one test Brother Bobby item. The review opens its existing mine for exit/revisit. This fixture is CLI-only; ordinary expeditions receive neither the test machine/item nor an opened mine. Three full red hearts, no god mode, original165% preset and existing controls remain.

- Move and shoot: inspect the eagle following and firing.
- Touch the pump: it consumes one red half-heart per normal donation and resolves the original reward cycle. Move away to avoid donating repeatedly.
- Put dynamite beside the coffin or pump and retreat: each has its own broken presentation and original destruction rules.
- Retry after death restores the review. Apply map changes remains unrestricted: it resets floor props and retains the owned familiar/build; Retry restores the fixture.

Fresh direct launch from the repository:

```sh
./build/deathward --expedition --seed 4 --review-support-models --mute --balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-02/campaign.save
```

An existing live save resumes instead of recreating the fixture. The supplied handoff is prepared paused using the actual Game save path. See `interactive-launch.json` for the exact running command and binary hash. Seed2 safely omits this fixture because it lacks the compatible secret room; seed4 is the verified witness with this preset. Incompatible resized maps remain allowed.

## Presentation and provenance

`src/render/SupportModels.hpp` connects all three models to normal lighting, shadow depth and occlusion outlines. Primitive fallbacks remain available when an asset cannot load. Render state does not alter Simulation state, RNG or balance.

- Coffin: original Town prefab body/lid, upright at1.5 height plus.025 ground clearance,45° rotation, fitted within the original keeper body. Destroyed: original body/lid fallen and separated, with shallow passable remains.
- Pump: original Frontier quarry machinery on a resized Town crate. A red recoloring of the original bottle provides the reservoir; brass pipes/cap and cream/red heart signs are authored mesh attachments. Active saved donation frames drive small vibration and reservoir tint. Original parts become low broken remains after payout or blast. No new health cost, reward rule or collider.
- Eagle: unchanged `assets/animals/eagle.glb`, fixed1.6 reference flight span. Original FlyIdle/Fly clips follow the saved expedition clock and native familiar motion. Successful shot count/cooldown blend toward a held FlyingAttack pose at phase.45, anchored to Root_M; this is a visual cue, not full authored attack scheduling. Original familiar position, projectile origin, cadence and damage remain authoritative. The same asset replaces the item's treasure/machine collectible presentation.

`scripts/export_support_models.py` regenerates all five new GLBs. `assets/props/support-models/manifest.json` records original prefab names, child transforms and source/output hashes. `runtime-assets.json` verifies staged files against source. Native staging and web preload declarations include the new assets; a web build was not tested.

[Main game](entry.png) · [coffin](detail-0.png) · [fallen coffin](detail-1.png) · [pump](detail-2.png) · [donation](detail-3.png) · [broken pump](detail-4.png) · [eagle](detail-5.png) · [firing pose](detail-6.png).

## Verification

- Native main-game build passes; existing KeyModel indentation warning remains. Before committing, the three staged Renderer/GameTuning/main translation units also pass syntax compilation against an index-only source tree, independently of the pending batch01 changes (`staged-compile.log`).
- Actual Game/Renderer harness passes: seven detailed lit views,32 eagle aim/cooldown bounds and repeated-pose samples, all three occluded outlines, original body bounds,600 rendered-versus-undrawn Simulation steps with exact state/RNG/preset equality and actual familiar projectiles.
- Real click/contact donation consumes the original health cost and resolves its natural outcome. Real inventory bombs destroy both props and release original bodies. The demolition-only harness uses god mode to isolate lifecycle; the user handoff does not.
- Actual automatic mine exit/re-entry preserves destroyed keeper/drops, single pump and familiar. Exact same-build donation/broken-state saves resume; Retry restores the fixture; staged Apply resets floor props and retains owned item/health.
- Three CTest suites pass: secret contents, blood-machine explosions and Temperance.
- The original Brother Bobby CTest fails its old **natural seed4 treasure witness**, after315 supplied follow comparisons and48 birth comparisons pass. All331 inspected test/header/combat/world/item/mechanics inputs match HEAD (`bobby-baseline-inputs.json`). This model delivery leaves that historical test unchanged.
- A separately labelled copy uses the existing Bobby-only pool3 for that one acquisition fixture. It passes lifecycle/copies/removal/room/Apply/floor, cadence at30/60/120Hz, real friendly damage/wall collision, modifiers, presets and ownership serialization. Its inherited “natural acquisition” output is **not** evidence of natural pool selection; only the supplied pool changed. Source: `bobby-forced-pool.cpp`; log: `bobby-forced-pool.log`.

Reproduce the integration check after building `deathward`:

```sh
python3 docs/reports/first-floor-model-batch-02/integration/run-review.py
```

The harness creates isolated temporary saves. `--prepare FRESH_SAVE` creates a paused handoff and refuses an existing path. No production combat/world/mechanics files changed in this batch.

## Next and unfinished

The three selected presentations are human-accepted and included in this checkpoint. Next: resolve the remaining model reviews and collectible-symbol decisions. The separate batch01 remains uncommitted and still needs explicit mounted-gun/Miner01 acceptance; Cape buffalo is already acknowledged. Remaining art/collectible decisions, original Bobby seed-witness repair, recorded Princess Charger23.3/canyon-shadow failures, web and broader performance checks, full native parity and cross-build save migration remain open. These scoped visual checks do not establish complete first-floor parity.
