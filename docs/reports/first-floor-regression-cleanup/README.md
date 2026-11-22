# Selected regression cleanup

The accepted Cancer/Yum/Whip fixture fixes and ordinary-game playtest are committed as **`be105671`**. The user selected the remaining Brother Bobby, Princess Charger and canyon-shadow investigations. All three failures are reproduced and resolved by correcting test assumptions; production code, models, controls, balance, preset and save format are unchanged.

## Findings and repairs

| Check | Reproduced failure | Correction and result |
| --- | --- | --- |
| Brother Bobby | The old seed4 assertion expected item8. The current seven-item mixed treasure pool selects Halo10 for that seed. | Find an ordinary Bobby offering within a bounded 64-seed search, without forcing its pool. Seed6/displayed room8 supplies Bobby. Real collection, copies/removal, revisit/Apply/floor ownership, native comparisons, cadence at30/60/120Hz, damage/wall collision and persistence all pass. |
| Princess Charger23.3 | The bot circled the room center and aimed at the armored body. After60s the enemy still had59.2HP while the player retained all6 half-hearts. | For tail-armored actors only, move behind the enemy and aim at its configured tail. The same real input/projectile path kills Princess in1.78333s with all6 half-hearts. No god mode, bombs, item grants, forced damage, enemy freezing, HP reduction or timing-limit extension. All five variant trials and subsequent weak-point/champion/lifecycle/natural-reachability checks pass. |
| Canyon shadows | CPU rays used the gameplay heightfield while the GPU renders displaced visual cliffs. The old1866 expectation matched95/228. | Raycast the actual `CanyonAppearance` triangles already used to build the rendered terrain. Keep the original sample spacing, brightness tests and >80% shadow/>85% open-sky thresholds. Seed1866 matches110/125 shadows and1700/1764 open samples; seed69175541 matches82/84 and889/917. Remaining lighting tests also pass. |

The Charger trial retains the historical direct-Simulation24-damage fixture. It verifies that fixture's kill path, not current main-game11.2-damage pressure or full native actor acceptance. The independent existing head/side blocking and exposed-tail assertions remain intact. Bobby's search fails if no ordinary offering appears in64 seeds; it does not substitute a test-only pool or grant the item directly.

The initial canyon geometry suite also passes. The lighting test additionally passes shared mesh/primitive shadows, animation/cache invalidation, mine274/274, camera-fade invariance, theme switching/reload, exact ground-detail restoration and94/96 visible road samples. These results do not certify every canyon seed or broad rendering performance.

## Evidence and reproduction

- [Initial core failures and passing canyon geometry](before.log)
- [Initial lighting failure](lighting-before.log)
- [Natural treasure probe](bobby-probe.log) and [bot-policy comparison](charger-probe.log)
- [Core build](core-build.log), [two passing CTests](core-after.log), [complete test output](core-details.log)
- [Lighting build](lighting-build.log), [complete passing lighting output](lighting-visual-oracle.log)
- [Seed1866 capture](canyon-shadow-1866.png), [seed69175541 capture](canyon-shadow-69175541.png)
- [Verification and final test hashes](verification.json)

```sh
cmake --build build --target deathward_brother_bobby_tests deathward_charger_tests deathward_mission_lighting_tests -j 6
ctest --test-dir build --output-on-failure -R '^(brother_bobby|charger_variants)$' -j 2
./build/deathward_mission_lighting_tests
```

`mission_lighting` is an existing standalone graphics executable, not a registered CTest. Diagnostic probes can be reproduced with `python3 docs/reports/first-floor-regression-cleanup/probe-core.py docs/reports/first-floor-regression-cleanup/bobby-probe.cpp` (or `charger-probe.cpp`); they build only into a temporary directory.

The accepted ordinary playtest remains valid; no gameplay change needs a replacement review. These new test corrections and this report are included in the requested checkpoint. The user selected a native first-floor performance baseline with the accepted preset and a crowded encounter next. Broader browser/performance checks, cross-build migration and full native parity remain unfinished; unrelated comparison mechanics stay unselected.
