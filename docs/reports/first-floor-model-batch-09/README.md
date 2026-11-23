# Model batch09: loose health, money and dynamite

**A/A/A selected and integrated, 2026-11-23:** the user chose faceted full/half hearts, the gold token and the single red TNT component. These are now main-game pickup models, including silver 5/10 coin variants, typed-heart palettes, double pickups and deployed player dynamite. See [integration and interactive review](integration/README.md). The user accepted the combined visual handoff ("NIce awesome"); [acceptance is recorded](human-acceptance.json). Included in the requested batches08–09 checkpoint. The candidate material below is the historical selection record.


The user accepted batch08's main-game handoff and requested the next batch ("wwNice next batch!"). Batch08's scoped acceptance is recorded in [its acceptance file](../first-floor-model-batch-08/human-acceptance.json); it is included in this checkpoint. Batch09 provides six visual choices for three existing pickup families. At that candidate checkpoint no batch09 production mapping was enabled; the selected integration above supersedes it.

![Batch09 visual choices](candidates/candidates.png)

| # | Pickup family | A — recommended | B — alternative |
| --- | --- | --- | --- |
| 1 | Loose health | Newly authored faceted full/half-heart meshes, retaining familiar silhouettes | Owned Town pouch with an authored full/half-heart patch |
| 2 | Loose money | Owned poker-token geometry adapted to a gold coin with a value mark | Original Frontier gold nugget |
| 3 | Dynamite | One complete red explosive component from the owned TNT box, with an authored fuse | Three copies of that component tied as a bundle, with cord/fuse; still one inventory charge |

Recommendation: **1A / 2A / 3A**. Hearts communicate healing directly, a numbered coin supports readable values, and a single TNT stick avoids implying three inventory charges. The pouch and nugget offer stronger frontier-prop styling but need especially clear quantity/type cues in gameplay. The bundle is an appearance choice, not a larger blast or additional ammo.

**Heart-source exception:** no literal heart-shaped mesh was found in the retained packs searched. Option1A is clearly labelled custom art, not an imported asset. It replaces the current sphere/cube placeholder only if selected. Option1B uses an actual pack pouch with an added symbol. A text preference question was offered while preparing the independent money/dynamite work; no answer was received before this candidate checkpoint. Both choices remain available rather than treating elapsed time as selection.

[Health full/half details](candidates/hearts-detail.png) · [Money details](candidates/coins-detail.png) · [Dynamite details](candidates/dynamite-detail.png).

## Required integration boundaries after selection

- Health keeps the existing full/half/double healing amounts, typed-health eligibility, appearance/collection timing, collision and once-only admission. The preview shows red full/half examples; existing other health types must retain distinct palette/cues. A pouch would still be collected by walking into it, not equipped or actively used. Keep it visually distinct from the accepted permanent health upgrades and Yum Heart.
- Money keeps current values and reward rules, including supported penny/nickel/dime distinctions, sticky/other existing subtype behavior, shop prices and the counter. The candidate gold coin shows value1; other value/subtype markers are integration work. The nugget must not silently turn every pickup into the same value or change coin terminology/economy.
- Dynamite keeps one/two pickup quantities, existing golden/special distinctions, collection rules and BOGO behavior. Use a consistent selected identity across existing loose/shop/chest and deployed dynamite presentations where applicable. Preserve the current projectile/hazard geometry, fuse, throw/kick/bounce state and damage. The bundle counts as one charge; a double pickup would need two clearly separated charge groups. No remote-detonation action is added.
- Preserve the complete accepted preset, existing controls, normal health, unrestricted staged map Apply and save/retry behavior. No numeric balancing, pool expansion, new tunables or optimization is selected here.

After a choice, integrate the three families together, check actual collection/deployment and save/revisit behavior, then provide one short combined main-game review. Candidate previews do not constitute human integration acceptance.

## Evidence and reproduction

The retained `inspect-export.py` / `inspect-parts.py` inspect complete owned prefabs and connected geometry. `export.py` then builds eight preview meshes: full/half hearts, full/half marked pouches, coin, nugget, single stick and bundle. The source TNT component has72 original faces; both single and bundle candidates verify its original position/UV/material signature before fitting/assembly. The intact pouch and nugget retain original body geometry/materials/UVs. The coin's original geometry/UVs are retained, with explicit replacement gold materials and an authored numeral. Heart meshes, pouch patches, fuses and cords are explicit authored additions.

The C++ preview uses the game loader, font and scene lighting. Six choices render in12 front/side views with finite scale and grounding checks; the heart row shows full and half together. The combined sheet was visually inspected. `candidates/provenance.json`, `choices.json` and `verification.json` record the source/output hashes, exact choices and check scope. These are code/file/preview checks, not final165% gameplay readability or collision acceptance.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-09/candidates/export.py
python3 docs/reports/first-floor-model-batch-09/candidates/run.py
```

Preview GLBs and executables live under `/tmp/deathward-model-batch-09*` and are reproducible from the retained recipes and owned source packs. The production executable, renderer/Game/Simulation source inputs, source packs and accepted preset hashes remain unchanged by batch09. No campaign is written by the preview.

**Next and unfinished:** A/B selections, production integration and the combined human check. Batch08 is accepted but uncommitted. Other unselected procedural visuals and broader first-floor parity remain open; optimization remains deferred.
