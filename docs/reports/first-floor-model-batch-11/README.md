# Batch11 — rocks, sacrifice spikes and yellow plates

Accepted batch10 is committed as **`51fe66a1`** (medicine flasks, Temperance and explicit retention of existing poop/remnants). The user selected **A/A/A** on2026-11-29. The angular rock, iron spike bed and yellow metal plate are now integrated in the main game, with seven runtime meshes including the gold ore cue and spent/debris states. Build, five focused suites and actual Game/Renderer/save checks pass. The natural seed2/displayed room5 review is launched at normal health and165% zoom. The user accepted the combined appearance review and requested this checkpoint on2026-11-29 ("coool, commit!"); see [human acceptance](human-acceptance.json). See [integration and review controls](integration/README.md) and [selection](selection.json).

The original candidate sheet below is retained as decision evidence.

![Six choices](candidates/candidates.png)

| # | Existing role | A | B |
| --- | --- | --- | --- |
| 1 | Destructible rock | Complete Town Rock01, angular and layered | Complete Frontier QuarryRocks01 cluster |
| 2 | Sacrifice spikes | Corrugated iron bed, adapted metal fence tips and timber rim | Timber bed with adapted wooden fence tips |
| 3 | Yellow pressure plate | Corrugated metal surface painted yellow | Timber surface with yellow edge bands |

**Selected A/A/A.** The angular rock reads as one solid obstacle, the lighter iron tips separate clearly from their base, and the full yellow surface gives the pressure plate the strongest colour cue. Both rock choices have low, separate owned-rock debris. Both trap/plate choices include lowered states. Retaining the current presentation is also possible for any row.

[Rock/debris front and side views](candidates/rocks-detail.png) · [Spike raised/spent views](candidates/spikes-detail.png) · [Plate raised/depressed views](candidates/plates-detail.png) · [Original pack inspection](candidates/inspection.png).

## What comes from the packs

Twelve complete source prefabs were exported and inspected: four Town rocks, three Frontier rock groups, two pike fences, the corrugated quarry iron panel and two quarry plank assemblies. Source placement transforms, original materials/UVs and complete instance parts are retained in the inspection exports. See [inspection provenance](candidates/inspection-provenance.json).

- **Rocks:** A retains all210 source body faces; B retains all250. Their debris uses complete74/68-face RockSmall01/02 groups. The illustrative intact size is2×2×1.35; axis fitting is explicit, not a claim that each source model originally had these proportions. Debris spans1.4×1.4 and is only.08 high. Real room-specific actor bounds remain authoritative for eventual integration.
- **Spikes:** these are **assembled adaptations, not existing pack spike-trap prefabs**. The iron option uses the whole268-face iron panel. Timber beds/rims use complete52-face board components from QuarryPlanks03. Each point comes from the upper.75 of a complete48-face stake component in PikeFence01: coincident vertices are welded for cutting, the bottom is trimmed and capped, then the tip is fitted/repeated. Iron tips receive a replacement metal material; wooden tips retain their original material. These edits are recorded openly. Both candidates retain the current2.3-wide illustration, with tips at.22+.58 raised and.22+.06 spent. These are visual states, not new trap rules.
- **Plates:** A uses the complete corrugated panel with replacement yellow/dim state paint. B assembles complete board components, preserving their original wood, with authored yellow edge bands. **Recessed bases, paint/bands and corner fasteners are authored additions.** The1.5-wide examples are illustrative; integration must derive the footprint from `secretCellSize`. The depressed surface remains visible above its base and is lower/dimmer than the raised surface. Both choices retain a positional state cue as well as colour.

The original pack GLBs/manifests are never overwritten. [Editable export recipe](candidates/export.py), [component face audit](candidates/component-inspection.json) and [output provenance](candidates/provenance.json) identify complete bodies, extracted parts and authored edits separately. Nothing from an external image generator is used.

## Boundaries for selected integration

1. **Rocks:** fit the selected body/debris to each existing `CrackedRock` actor's bounds, including ordinary/shop/secret source layouts and variable room scales. Keep solid collision, projectile obstruction, bomb destruction, rewards, saved state and nonblocking remnants. Preserve the existing crack cue. If shared rendering covers `OreSeam`, retain its distinct gold cue and rules; do not silently replace cache walls/gates, pots, TNT, barrels or retained poop.
2. **Sacrifice spikes:** keep contact radius, health cost, enabled/disabled state, available offerings, rewards and saved use state. The visual bed must not create extra path blocking or imply a newly damaging area. Preserve the raised/retracted cue; current webs and surrounding actors are outside this batch.
3. **Yellow plates:** keep room-scaled contact detection, press lifecycle, deterministic outcomes, room locks, placement, one-use behavior and saving. Preserve absent/idle/pressed distinctions. A candidate does not authorize more source outcomes or broader native parity.
4. Keep the full accepted165% preset, speed/shooting/damage values, universal dodge, eight-direction controls and unrestricted staged Apply. Do not alter the accepted main-game review or old campaigns to show these candidates. Optimization remains deferred.

The selected bodies now use the shared lighting/shadow passes and rock occlusion. Interaction/state checks pass; the combined main-game appearance review is now accepted and included in the requested checkpoint.

## Candidate checks and reproduction

The production model loader and lighting render24 views: six choices × two states × two angles. Ground contact, illustrative maximum footprint/height, and low spent/debris bounds pass. Source and output hashes, complete rock/panel face counts and exact board-component face counts are recorded. At candidate time, production source/executable and original packs/settings were unchanged. Integration subsequently changes presentation and the executable; the source packs, gameplay rules and preset remain unchanged. These historical checks establish candidate geometry/presentation only. Current integration evidence is in [the integration report](integration/README.md); scoped appearance acceptance is recorded separately.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-11/candidates/inspect-export.py
python3 docs/reports/first-floor-model-batch-11/candidates/inspect.py
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-11/candidates/inspect-components.py
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-11/candidates/export.py
python3 docs/reports/first-floor-model-batch-11/candidates/run.py
python3 docs/reports/first-floor-model-batch-11/candidates/verify.py
```

Temporary meshes go only to `/tmp/deathward-model-batch-11-research` and `/tmp/deathward-model-batch-11`. Reproduction scripts and inspected images are retained here. See [verification](candidates/verification.json).

**Accepted checkpoint:** the selected batch11 visuals and retained verification are included in the user-requested commit. Other unselected procedural families, browser coverage, full native first-floor parity and cross-build saves remain open. No optimization is included.
