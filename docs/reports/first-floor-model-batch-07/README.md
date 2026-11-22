# Final six collectible model choices

The user selected continuation after accepting batch06, committed as `d176e892`. This is the second of the requested two deliveries (seven + six). **All A selected and integrated. All 23 bounded collectible/trinket displays now use owned models; the final six are scoped human-accepted and included in the requested checkpoint.** See [main-game integration and playtest](integration/README.md). The candidate sheets below preserve the selection record.

## Candidate choices

[Items 1–3: bulb, ward and hardware](candidates/relics-candidates.png) · [Items 4–6: charms](candidates/charms-candidates.png)

| # | Existing item | A — recommended | B — alternative |
| --- | --- | --- | --- |
| 1 | Sad Onion, collectible 1 | Vegetable bulb | Red bulb |
| 2 | Book of Shadows, collectible 58 | Ward scroll | Ward card deck |
| 3 | Screw, collectible 255 | Hardware bolt | Iron collar |
| 4 | Wire Coat Hanger, collectible 32 | Stirrup charm | Looped cord |
| 5 | Squeezy, collectible 196 | Rabbit figurine | Soft fur roll |
| 6 | Cancer, trinket 39 | Crab charm | Zodiac token |

Selection order is fixed in [choices.json](candidates/choices.json). The user explicitly selected **all A**. This selects appearances only; gameplay remains unchanged.

These are themed substitutions built from actual owned assets. The packs do not provide verified standalone onion, spellbook, screw or coat-hanger prefabs. The bulb comes from a vegetable crate; the scroll is a rolled map; the deck is a card stack. The bolt assembles two original machine parts. The stirrup comes from the original saddle. Neither the rabbit nor the crab introduces an animal actor: each is a static figurine for its existing item. Existing names, effects, prices and pool membership stay intact.

The sheets show the mesh bases. Small leaf/tear, ward, soul-heart or zodiac cues, where needed, and final gameplay fitting follow selection. If neither alternative fits an item, retain its current recognizable authored visual until a replacement is explicitly chosen.

Front/side detail sheets: [bulbs](candidates/onion-detail.png), [wards](candidates/book-detail.png), [hardware](candidates/screw-detail.png), [hanging charms](candidates/hanger-detail.png), [soft charms](candidates/squeezy-detail.png), [Cancer](candidates/cancer-detail.png).

## Provenance and reproduction

`candidates/export.py` rebuilds all inspection inputs and exports 12 candidates from the repository's Town, Frontier, white-rabbit and crab assets. It does not depend on retained research files in `/tmp`. [static-provenance.json](candidates/static-provenance.json) records exact source paths, prefab identities, source/output SHA-256 values and transformations.

- Four single-component exports preserve complete connected parts: two produce bulbs, one machine collar and one saddle stirrup. The bolt assembly preserves two further complete machine components, fitted together explicitly. Per-face position/UV/material signatures are checked before and after extraction. No source mesh is edited.
- Five exports preserve complete original prefabs: map, card pile, hanging rope, fur roll and poker chip.
- Two animal derivatives bake the original rest pose without animation or gameplay logic. Their original materials/UVs and face counts are retained (rabbit 630, crab 1,470).
- The C++ preview uses the game's static loader, lighting and font. Twelve loads and 24 lit front/side views pass finite fitting and ground-bound checks. These preview sizes are not final pickup sizes.

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-07/candidates/export.py
python3 docs/reports/first-floor-model-batch-07/candidates/run.py
python3 docs/reports/first-floor-model-batch-07/candidates/verify.py
```

Generated GLBs are in `/tmp/deathward-model-batch-07`; the scripts, provenance and rendered sheets are retained here. [verification.json](candidates/verification.json) records checks against the unchanged repository sources and the remaining six-item audit. No main-game build or gameplay test is claimed for this preview-only delivery.

## After selection

1. Integrate all six selected visuals through their shared collectible/trinket rendering paths, including supported treasure, shop, boss reward, spawned pickup and active-drop displays. Preserve the complete accepted 165% preset and controls.
2. Check existing Tears/Shot Speed changes, Book protection and charge/drop behavior, Squeezy soul-heart requests, and held Cancer/drop/swap behavior. Model changes must not alter these mechanics or their source values.
3. Run the relevant build, existing suites and actual Game/Renderer checks, including save/resume, retry and staged Apply. Open one short combined main-game review at normal health with labelled test pickups.
4. Record human appearance/interaction acceptance and commit the selected delivery.

The six choices and integration are complete. Human main-game appearance acceptance is recorded in `human-acceptance.json`; this batch is included in the requested checkpoint. The separately confirmed mounted gun/Miner01 and previously accepted Cape buffalo join this checkpoint. Previously recorded Yum legacy-save, Whip/Bobby/Charger/canyon regression gaps, broader performance/web work, cross-build migration and full native first-floor parity are not resolved by model previews.
