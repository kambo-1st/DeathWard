# Batch16 B/A/A — surgeon service integration

**Superseded by removal, 2026-11-29.** The user requested removing the non-Isaac surgeon service. This integration, its review save and passing checks are historical. No further surgeon appearance acceptance is required. Its active rendering, menus, trades and generation are removed; see [current removal status](../../surgeon-removal/README.md).

The selected Western Businessman, Frontier field table and compact Town suitcase01 now replace the existing procedural Field Surgeon presentation. The owned bottle and cup complete the selected counter dressing. All five installed GLBs retain their candidate bytes; original pack bodies, faces and atlases remain. The cream/teal case badge is an explicit authored role cue. See [asset provenance and regeneration](../../../../assets/npcs/surgeon/README.md).

The service first becomes eligible on the **fourth displayed floor**, internal index 3. Earlier candidate notes that said “floor 3+” used the internal index; they did not describe a changed unlock rule. No surgeon is added to the opening floor.

## Presentation

The standing character uses the existing Idle clip and conversation pose driven by saved run duration. Feet remain grounded; the case, bottle and cup rest on the fitted table's actual top. Meshes and badge participate in the ordinary light and shadow passes. The previous procedural service remains an asset-load fallback.

The whole station now faces toward the room centre, or the entry when the objective is centred. This is a deterministic presentation transform around the **unchanged service objective**. The first fixed-facing screenshot exposed a table hidden behind a foreground cliff; those diagnostic views are retained as `fixed-facing-scene.png` and `fixed-facing-detail.png`. Final views use the interior-facing layout. Availability, navigation/collision, interaction ranges, offer text, prices, healing, capacity and saved service flags are unchanged.

## Interactive handoff

The review uses the ordinary main executable and a fresh isolated campaign snapshot at a naturally generated surgeon site: **seed 42, displayed floor 4, displayed room 8**. A separate preparation harness uses existing debug travel/clear commands to skip the preceding floors; it does not alter production generation or add a new game mode/CLI flag.

The saved review opens paused with the complete user preset, 165% zoom, 250% vegetation and visual helpers OFF. Its visible notice labels **3/6 half-heart health and 55 test coins**, allowing both existing offers to be exercised. No items or god mode are granted. Other progress/resources come from the debug floor traversal, so this is an appearance/interaction handoff rather than a balance playthrough.

Resume, walk to the surgeon, then press **E** or click the station. Treatment costs 20 coins and restores up to three red hearts without adding capacity; tonic costs 35 coins and adds one filled red-heart container. Each offer remains usable once per floor. Close the menu to inspect the character/table/case. Ordinary death retry still returns to the opening floor with the same seed; it does not silently restore test currency or the later-floor review location.

The exact launch arguments, isolated save and executable hash are recorded in `interactive-launch.json`. The original campaign and exported preset are untouched. To prepare another untouched review after using the services, run `run-review.py --prepare` with a new save path, then launch `build/deathward --mute --save <that-path>`.

## Validation

The final results are recorded in [verification.json](verification.json), the native build log, focused service CTest log and actual Game/Renderer logs:

- All five installed and build-staged model hashes match the selected candidates. Twenty-seven protected source/asset/settings inputs and the preserved previous executable are checked.
- The actual main-game renderer loads the models, leaves serialized gameplay unchanged and produces identical state to an undrawn copy over 120 movement steps.
- A real mouse click navigates to the generated surgeon and opens the existing service menu. Both purchases produce their original health/capacity/currency effects, refuse repeat purchases and retain sold flags on revisit and same-build reload.
- The larger tabletop is checked against generated blocking scenery. Staged Apply works at 75% and 150% room size with the player/resources retained; the station follows the generated room orientation. Normal death retry keeps the seed and restores ordinary starting health on floor 1.
- A separate process reloads and renders the prepared snapshot exactly. This establishes same-build resume only. Development snapshots still use the existing build fingerprint; cross-build migration is not changed.
- `expedition_services` passes its original purchase, availability and multi-floor reachability checks. Its sources and service mechanics are unchanged. The unrelated historical expedition legacy-save fixture is not repaired or counted as passing here.

The first review harness assumed a fixed front approach that happened to be blocked in the generated room. It now selects an existing walkable approach. A compile-time call to a private navigation helper was removed from the harness because debug travel already resets that path. Neither change alters production navigation. The initial native build was interrupted and completed by the recorded resumed build; the final build includes the visual orientation correction.

Reproduce from the repository root:

```sh
cmake --build build --target deathward deathward_expedition_economy_tests -j 3
ctest --test-dir build -R '^expedition_services$' --output-on-failure
python3 docs/reports/model-batch-16/integration/run-review.py
python3 docs/reports/model-batch-16/integration/run-review.py --prepare /tmp/new-surgeon-review/campaign.save
python3 docs/reports/model-batch-16/integration/run-review.py --resume /tmp/new-surgeon-review/campaign.save
python3 docs/reports/model-batch-16/integration/verify.py
```

The surgeon-specific appearance review is cancelled by the subsequent removal request. Native browser/performance coverage, cross-build saves, other unselected visual families and full native parity remain open; optimization remains deferred. Web packaging includes the new model files, but no browser build or runtime acceptance is claimed.
