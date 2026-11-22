# Eye lamp, defensive bumblebees and blue honeybee helpers

Selected **E-A/H-A/B-A** with **“A/A/A”**. All three visual replacements are enabled in the main game. Build, focused regressions and actual Game/Renderer checks pass. The user accepted this main-game review ("nice, commit nad next!") and requested its checkpoint commit.

## Short human check

The interactive main game opens paused in seed2/displayed room1 with three full red hearts, no pre-owned collectibles and the unchanged complete165% preset. This labelled CLI fixture places two pickups and supplies two blue attack helpers. Press Escape to resume.

1. Walk over the **eye lamp**. Fire several times; the existing chance occasionally produces a backward shot.
2. Collect the **mint bumblebee pair**. Two defensive bees now orbit you and intercept shots that actually reach them; the gaps remain vulnerable.
3. Enter an ordinary combat room. The smaller **blue honeybees** pursue enemies and are consumed on contact. Retry restores the review and its two helpers after death.

The supplied helpers use the existing rotten-heart helper producer only during fixture preparation, temporarily supplying its count input and then restoring the original health state. The player still starts with three red hearts and no rotten hearts. Ordinary expeditions receive neither these extra helpers nor the test pickups. The models apply to the existing ordinary producers globally.

Map edits remain staged until Apply. Apply removes fixture floor pickups, retains the owned build and carries existing helpers through ordinary regeneration; it does not refill the test helpers. Retry restores the fixture. No resize restriction was added.

```sh
./build/deathward --expedition --seed 2 --review-fly-models --mute --balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-04/campaign.save
```

An existing save resumes. `interactive-launch.json` records the exact fresh paused handoff and binary hash. Preparation refuses to overwrite an existing save. The handoff command uses its prepared saved preset.

[Main-game entry](entry.png) · [owned helpers](owned-helpers.png) · [lamp detail](detail-0.png) · [defensive pair](detail-1.png) · [blue helper](detail-2.png) · [Eye pedestal](eye-pedestal.png) · [Halo pedestal](halo-pedestal.png).

## Implementation

- `CollectibleModels.hpp` maps exact Mom's Eye55 to the complete owned Town lamp, centered/fitted with a small authored two-sided eye badge. Source body/glass/materials remain. `scripts/export_eye_lamp.py` is the editable recipe.
- `FlyHelperModels.hpp` maps existing Halo orbiters and blue-fly helpers to isolated mint bumblebee/blue honeybee material variants. `scripts/export_fly_helper_models.py` adds vertex colors from the source flat UV palette. Original positions, normals, UVs, indices, skin and all animation binary bytes remain intact. It does not edit raster images or change the enemy model files.
- Fly animation uses saved expedition duration/entity IDs. Existing positions and velocities drive anchoring/facing, and fixed presentation scale is fitted against16 source flight samples. Drawing introduces no actor timers, RNG, target, collision, shot, damage or reward changes. Actor liveness/current-room checks prevent stale helper draws. Models receive scene lighting, depth shadows and existing occlusion outlines.
- The shared collectible visitor handles treasure, ordinary/upgraded shop and spawned collectibles. Halo uses the same animated mint pair in supported item displays. The visitor now observes the existing boss-reward pedestal gate. Ordinary fallback geometry remains if a selected asset fails to load.
- Native staging and web preload declarations include the three models. No new configuration field or schema is needed; gameplay tuning, export/load, accepted controls, universal dodge and all preset values are retained.

## Verification

- Native build passes. Renderer/GameTuning/main also compile against index-only source headers, independent of the pending batch01 changes (`staged-compile.log`). Three focused CTests pass: `moms_eye_treasure_delivery`, `halo_of_flies`, `native_blue_fly`.
- Actual Game/Renderer:192 bounded flight samples over both models/eight headings/twelve phases; three detailed captures and165% main-game views inspected. Original enemy assets are unchanged; source/output hashes and three identical runtime staging hashes are recorded.
- Real click/contact acquisition is once-only. Mom's Eye emits a backward shot through the unchanged ordinary chance; base stats remain unchanged. A supplied stationary Gaper confirms ordinary blue-helper targeting, actual contact damage and once-only consumption. A supplied hostile projectile is intercepted through the real swept collision path while the defensive bee survives. These supplied situations are harness cases, not extra actors in the interactive handoff.
- 360 Simulation steps with rendered samples match an undrawn clone exactly, including serialized actor/RNG/preset state. Every actual Game capture verifies rendering leaves state unchanged. Real Eye/Halo pedestals use explicit existing offering controls to exercise both presentations; these do not establish native selection frequency.
- Same-build save/resume preserves exact state. Room transfer, normal-health Retry and staged Apply retain their existing boundaries and the complete preset. The fresh paused handoff is verified through the actual Game save/resume path.

```sh
python3 docs/reports/first-floor-model-batch-04/integration/run-review.py
ctest --test-dir build --output-on-failure -R '^(moms_eye_treasure_delivery|halo_of_flies|native_blue_fly)$'
```

## Next and unfinished

Next: owned-model candidates for BOGO Bombs250, Breakfast25 and Steam Sale64. This accepted batch is included in the checkpoint. Other collectible art remains; the bounded supported21-collectible/two-trinket audit now has7 asset-backed displays and16 authored/fallback displays. Blue attack helpers are a separate actor path, not another collectible in that count. This is not a first-floor completion percentage.

Earlier gun/Miner01 appearance acceptance and batch01 commit remain separate; Cape buffalo is accepted. The recorded Whip content-fingerprint/Bobby seed-witness/Charger23.3/canyon-shadow failures, broader performance/web checks, cross-build save migration and full first-floor/native parity remain open. The focused passes above do not close those unrelated gaps.
