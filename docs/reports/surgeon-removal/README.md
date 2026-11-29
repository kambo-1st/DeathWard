# Surgeon removal

Requested 2026-11-29 after confirming that the custom Field Surgeon is not an Isaac mechanic. This supersedes the B/A/A model integration and cancels its pending appearance acceptance.

The surgeon no longer generates on any floor. Former service slots become quiet empty rooms; the historical allocation slots and random draws remain so room geometry, connections and other room positions are preserved. Both the 20-coin treatment and 35-coin extra-container trade are disabled, including direct calls and deliberately injected stale service modals. Other shops, health pickups and item effects retain their existing behavior.

Active model loading/drawing, the procedural fallback, service interaction targets/prompts, surgeon minimap marker, service menu and `service-surgeon` smoke fixture are removed. The five selected GLBs and their provenance remain under `assets/npcs/surgeon` as archived art, excluded from native staging rules and web packaging. The old presentation header is preserved in `docs/reports/model-batch-16/archive/SurgeonModel.hpp`, outside compiled game sources.

The old numeric `RoomService` identities and serialized service fields remain reserved. The retained API returns no offers and rejects purchases without changing coins, health, capacity or sold flags. This does not implement cross-build save migration; existing development snapshots still enforce the normal build fingerprint. The old isolated surgeon-review save and executable are retained as historical artifacts.

Validation passes: native build, the updated focused `expedition_services` suite (98 floors across 16 expedition seeds), actual Game keyboard rejection and boss-reward mouse input, and 16 protected asset/settings hashes. The removed smoke scene is rejected by the CLI. The geometry comparison covers eight valid combinations of seeds 4/6/42 and internal floors 0/3/4. All room geometry, connections and roles match after normalizing the intended Service-to-Empty change.

Scenery is not completely identical. Former surgeon rooms enter the existing ordinary breakable-placement pool. Its independent seeded shuffle relocates rocks/barrels on three later-floor witnesses (seed 6/floor 3, seed 42/floors 3 and 4); subsequent collision avoidance also relocates one poop prop. The comparison records 6/8/7 moved props respectively, with identical counts/dimensions and unchanged remaining wall boxes. All three opening-floor witnesses retain their complete wall lists. These changes are recorded explicitly in `verification.json`; the comparison does not claim identical gameplay state or scenery everywhere.

The initial geometry witness attempted a floor beyond one seed's expedition length; the witness now skips invalid floors. No production generation rule was changed to accommodate the comparison.

The user requested this checkpoint on 2026-11-29; it includes the removal, archived art and validation records. Broader Isaac parity, the historical expedition legacy-save fixture and browser/cross-build coverage remain open; optimization remains deferred.
