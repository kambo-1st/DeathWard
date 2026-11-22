# Accepted models: regression cleanup and ordinary floor review

Model checkpoint **`a12b0f1b`** contains the accepted final six collectible models and the earlier mounted gun, Cape buffalo and seated Miner01. All 23 bounded collectible/trinket displays and all 15 bounded combat identities have scoped appearance acceptance. That count does not establish full native first-floor parity.

## Three repaired test fixtures

The user selected continuation after the model commit. `yum_heart`, `cancer_trinket` and `whip_worm_trinket` failed before the test changes and now all pass. See [before](before.log), [build](build.log) and [after](after.log).

| Suite | Cause | Correction |
| --- | --- | --- |
| Yum Heart | A current save was relabelled as format7 after removing some later fields, but still included format15's trailing live-expedition field | Load a fixed format7 fixture; assert preserved inventory/statistics/money and absent active/trinket/donation/snapshot fields |
| Cancer | A current save minus its trinket line was relabelled as format8, retaining incompatible donation and snapshot fields | Load fixed format8 and format9 fixtures, checking exact active charge and separate Cancer ownership |
| Whip Worm | The test required an obsolete whole-catalog fingerprint from the Screw/Full Fly checkpoint | Verify each supported old preset migrates to the current catalog; independently require an unrelated catalog to be rejected |

The frozen synthetic fixtures are under `tests/fixtures/`, with their historical source provenance and LF byte requirements. They are not generated from the current serializer. Invalid-charge and invalid-trinket-namespace tests now assert the specific validation error, preventing unrelated malformed-format errors from satisfying them. Their corrupt copies retain the actual current version and use binary writes for stable checksums.

No production code, save reader/writer, item rules, balance values or player presets changed. These fixes correct regression evidence; they do not add cross-build live-expedition migration.

```sh
cmake --build build --target deathward_yum_heart_tests deathward_cancer_tests deathward_whip_worm_tests -j 6
ctest --test-dir build --output-on-failure -R '^(yum_heart|cancer_trinket|whip_worm_trinket)$' -j 3
```

## Ordinary main-game check

The accepted review uses seed2 with the complete accepted 165% preset, ordinary generation and normal three-heart health. It has no model-review flags, test pickups, test enemies, pre-owned items or extra money. Standard starting dynamite remains three.

`prepare-normal.cpp` prepared a fresh paused save, captured the ordinary entry, verified rendering does not mutate gameplay and checked an exact same-build resume. All preparation checks passed for seed2 with nine rooms; see [prepare.log](prepare.log) and [ordinary-entry.png](ordinary-entry.png). It refuses to overwrite an existing save. This verifies preparation, not a completed floor walkthrough. The interactive game was launched separately; [interactive-launch.json](interactive-launch.json) records its command, initial process check and binary/save hashes.

```sh
python3 docs/reports/first-floor-model-validation/prepare-normal.py /home/kambo/.local/share/deathward/reviews/first-floor-model-validation/campaign.save
./build/deathward --expedition --seed 2 --mute --save /home/kambo/.local/share/deathward/reviews/first-floor-model-validation/campaign.save
```

For a fresh save without the preparation step, also pass `--balance-preset docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json`.

Resume with Escape and play the first floor normally: clear rooms, obtain its treasure, visit the shop with earned coins, defeat the boss and descend. Check that the accepted models remain readable during actual encounters and pickups. The prepared review is separate from previous playtest saves and user presets.

The user accepted the ordinary main-game playtest with "it works good!"; see [human-acceptance.json](human-acceptance.json). This records scoped playtest acceptance; individual treasure/shop/boss/descent completion was not separately reported or independently recorded. The three passing test repairs and this validation report are included in the user-requested checkpoint. The user selected the three remaining regression investigations next. Recorded Bobby natural-seed, Charger23.3 starting-kit and canyon-shadow regressions, broader browser/performance checks, cross-build migration and full native parity remain open. No unrelated comparison difference is enabled by this continuation.
