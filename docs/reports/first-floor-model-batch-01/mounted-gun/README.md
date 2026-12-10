# Selected A: mounted gun Horf

**Superseded Charger visual:** the user subsequently selected the Cape buffalo. [Current combined review](../buffalo-integration/README.md) uses the same mounted gun/Miner01 with buffalo replacing wolf. Evidence below records the earlier wolf build.

The user selected **A**, the owned Western Frontier mounted chain gun, after rejecting the bandit for Horf's stationary role. Ordinary Horf12.0.0 now uses this model in the main game. The carriage stays fixed while the upper gun aims; saved attack frames drive barrel rotation/recoil and the existing successful shot triggers the flash. The wolf Charger and seated Miner01 beggar are unchanged and still await their separate visual acceptance. This batch is uncommitted; the last accepted model checkpoint is `645c9889`.

![Main-game review](entry.png)

Horf retains HP32, radius0.65, its stationary controller, acquisition, firing cadence, projectile origin/height/speed/damage, RNG and collision. Wolf HP64/radius0.6, existing charge behavior, all accepted player controls and the complete165% preset remain unchanged. The renderer neither advances AI nor fires shots.

## Human check

The separate review opens paused in displayed room1 with normal three-heart health and20 labelled test coins. Resume, move around the gun and watch its upper mechanism aim and fire. Check the wolf's rush; walk into the miner to test donations. Retry restores this combined fixture. Applying map edits restores ordinary generation with the existing player/build boundary; undersized rooms safely omit the fixture without blocking resize.

```sh
./build/deathward --expedition --seed 2 --review-model-batch --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-01/mounted-gun/campaign.save
```

The CLI fixture supplies convenient access and test coins; it is not a source-room or floor-selection claim. Ordinary expeditions use the same models for these exact identities. Earlier saves and the user's remembered preset are preserved.

## Verification

- Native game build passes. Four focused CTests pass: Horf stationary shooting, yellow plate, coin beggar and beggar explosions.
- The actual Game/Renderer harness passes:900-step rendered/undrawn state equality, real Horf firing and wolf charging, real player-projectile kills, HP/radius checks, Freeze/shrink/hit-flash reset and all three occlusion silhouettes.
- Twenty beggar phase samples, natural contact donations/prize/departure, body release, real dynamite destruction and revisit persistence pass. Same-build mid-payment save/resume, normal-health retry and pending map Apply preserve their established boundaries and the accepted preset.
- Twenty-eight aim/frame samples keep the carriage fixed and the barrel at0.69 height. Reassembled resting geometry differs from the original selected candidate at only3 pixels above the comparison threshold in a1280×800 render. Front/side/reverse/firing captures were inspected; see [rest](gun-detail-0.png), [side](gun-detail-1.png), [reverse](gun-detail-2.png), [firing](gun-detail-3.png).
- All six active asset files match runtime staging hashes. Combat/world/mechanics source files are unchanged. Web preload entries are supplied, but a web build/playtest and broader performance acceptance were not performed.

Reproduce with `python3 docs/reports/first-floor-model-batch-01/mounted-gun/run-review.py`. The assembly comparison uses the original candidate exported by `stationary-candidates/export.py` into `/tmp/deathward-stationary-horf`. The resulting harness's `--prepare SAVE` mode creates a separate pristine paused snapshot and refuses to overwrite an existing save. See `game-review.log`, `regressions.log`, `verification.json`, `runtime-assets.json` and `interactive-launch.json`.

## Asset and scope

`scripts/export_mounted_gun.py` restores the original three-part prefab transforms and separates complete connected body components. All2,850 body polygons are retained, with unchanged source materials/UVs. The source/output hashes, pivot/muzzle coordinates and component classification are in `assets/enemies/mounted-gun/manifest.json`; its adjacent README explains authoring. Upper traversal/recoil are presentation adaptations, not authored clips. The original carriage extends beyond the circular actor body; the visible forward muzzle/pivot remain offset from the unchanged actor-center projectile origin. No projectile or collider redesign is included.

The rejected bandit mapping and pose adapter are removed from active code/staging. Its old renderer source and evidence are preserved in `grounded-integration/retired-renderer`; historical bandit screenshots are not the current result. The rejected skull and questioned rat also have no mappings for these actors.

## Remaining work

Human visual acceptance of mounted gun/wolf and separate Miner01, then the accepted batch commit. All15 identities in the bounded supported opening-floor inventory have models;13 are accepted and these2 await review. This does not establish full native parity.

After acceptance, the proposed next batch is secret-room keeper, blood machine and Brother Bobby, starting with owned-pack candidates together. Other familiar/collectible art decisions, the previously recorded Princess Charger23.3 starting-kit bot and baseline canyon-shadow failures, broader performance/native parity and cross-build save migration remain open.
