# Medicine case, rope and skull in ordinary gameplay

Selected **P-A/W-A/C-A** with **“A/A/A”**. Main-game consumers are enabled; the user accepted the main-game review ("nice, look goo, next please!") and selected continuation. This checkpoint includes the accepted trio. The earlier gun/Miner01 review remains separately pending, and batch02 is committed as84afa24d.

## Short review

The supplied main game opens paused in seed2/displayed room1, with three full red hearts and the complete165% baseline preset. This CLI fixture supplies three labelled test pickups; it grants no item/stat/currency before acquisition.

- Walk over the **medicine case**: Mom's Coin Purse still produces four pills. Pill behavior and the existing use key remain unchanged.
- Pick up the **rope**: Whip Worm still adds0.5 Shot Speed. Range and firing cadence stay independent. Use the existing trinket-drop control (U in the supplied preset), move away, then collect it again.
- Pick up the **cattle-skull relic**: Cricket's Head keeps its existing damage and bullet-size bonus.

Retry restores the fixture at normal health. Map edits remain staged until Apply; Apply resets test floor pickups and retains the owned build/health. No resize restriction is added. The ordinary game gets these models through existing producers and never receives the review's extra pickups.

```sh
./build/deathward --expedition --seed 2 --review-collectible-models --mute --balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json --save /home/kambo/.local/share/deathward/reviews/first-floor-model-batch-03/campaign.save
```

An existing live save resumes. `interactive-launch.json` records the exact fresh paused handoff command and binary hash. The preparation harness refuses to overwrite an existing save.

## Implementation

`CollectibleModels.hpp` resolves only three exact package/kind/id identities. The renderer shares this lookup between treasure pedestals, ordinary and upgraded shops, spawned machine/chest/beggar collectibles, and trinket actors. Unselected items retain their displays; model-load failure retains existing primitives. Models participate in the same scene lighting and shadow-depth passes. Existing saved collection/appearance clocks control the rope's descent, shrink/fade and disappearance.

The case retains its complete original body/lid and has a small authored red/cream pill badge. The complete source rope is tilted48 degrees and darkened per draw to remain visible against sand. The skull retains its original horns/face. Centered fitting preserves existing item anchors; original pickup reach, pedestal collision, prices, item rules, source values, controls and tuning remain authoritative. No new Simulation state, schema or balance knob was introduced.

The editable exporter is `scripts/export_collectible_models.py`; source/output hashes and transformations are in `assets/pickups/collectible-models/manifest.json`. All three assets are included in native staging and web preload declarations. Web execution/performance was not tested.

[Main-game fixture](entry.png) · [case](detail-0.png) · [rope](detail-1.png) · [skull](detail-2.png) · [four pills](case-pills.png) · [treasure pedestal](skull-pedestal.png) · [ordinary shop](case-shop.png) · [upgraded shop](case-upgraded-shop.png) · [dropped rope](rope-drop.png).

## Verification and limits

- Native build and actual Game/Renderer harness pass. The three staged Renderer/GameTuning/main translation units also compile against index-only headers, independently of pending batch01 (`staged-compile.log`). Three detailed lit model views and the live165% fixture were inspected. All selected models fit their expected visual bounds; unselected IDs remain unmapped.
- 240 idle Simulation steps match an undrawn clone exactly, including serialized state/RNG and presets; every captured render checks that drawing leaves state unchanged.
- Real click/contact pickups preserve four-pill production, independent Shot Speed/drop/recollect, original converted damage curve and once-only acquisition. Exact same-build item state resumes; Retry and staged Apply retain their established boundaries.
- Real treasure, ordinary-shop and upgraded-shop consumers retain collection, exact price and four-pill rules. These producer checks use the existing explicit item pool/level controls to expose the branches; they do not certify native random selection frequency. The user's handoff keeps its original complete preset.
- `cricket_head_treasure` and `coin_purse_pill_delivery` CTests pass. `whip_worm_trinket` passes native supplied arithmetic, actual attacks/swap/drop/recollect, three sizes, natural producer/capacity and lifecycle, then fails the old hardcoded content fingerprint112a252173ba98d0.331 inspected test/core/data inputs match HEAD84afa24d; the historical assertion is unchanged (`whip-baseline-inputs.json`). This is not an all-green suite claim.

Reproduce the actual Game check after building:

```sh
python3 docs/reports/first-floor-model-batch-03/integration/run-review.py
```

## Next and unfinished

Next: Mom's Eye and the two helper-fly visual paths, starting with candidate previews. Earlier gun/Miner01 acceptance and batch01 commit remain separate. Mom's Eye's onion fallback, other collectible consistency and helper-fly art, the old Whip content-hash/Bobby seed-witness/Princess Charger/canyon-shadow failures, broader performance/web/native parity and cross-build save migration remain open. This delivery does not implement unrelated comparison differences.
