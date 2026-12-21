# Autoplay across floors

## Rechecking the original failures

The [earlier audit](../reward-choice/README.md) found 40 incomplete attempts on 11 of 200 worlds. The [regression plan](affected.json) includes **every affected world**, all three synthetic profiles and both reward strategies with the original exported settings. The [66-row comparison](rerun.csv) maps new pair numbers to the old ones. Identical world, profile and behavior seeds give a reproducible start. Changed movement and aim can change the subsequent fight.

| Prior outcome | Attempts | Now cleared | Now defeated | Still incomplete |
|---|---:|---:|---:|---:|
| Route stalled | 22 | 20 | 2 | 0 |
| Time limit | 18 | 16 | 2 | 0 |
| Floor completed | 19 | 18 | 1 | 0 |
| Defeated | 7 | 2 | 5 | 0 |
| Total | 66 | 56 | 10 | 0 |

All 33 pairs matched through their first different reward choice. This deliberately selected sample tests known failures. It cannot establish a general win rate or support a difficulty change.

- The bot joins walking routes at the near stair landing when the direct path fails. A local search tests short WASD holds on level ground with the same body collision. It avoids automatic purchases when following a trail out of a shop. If a far waypoint still lies outside the next room, the bot checks for a walkable step beyond it. This corrected a later regression on 43046510.
- For a blocked reward the bot looks for a legal approach within E range and sight. On world 72300275 a canoe left the player across a narrow river bank. The existing half-unit room grid found a walkable path when coarse approaches failed. Using that grid first also changed an unrelated exit on 60037289, so it remains a fallback.
- The firing check includes the current projectile radius. After three seconds without a hit, the bot can look for a clear lane around cover. It changes angle after prolonged misses, waits for an armored hatch to open and treats invulnerable stone shooters as hazards. The game still resolves actual mouse aim, projectile movement and hits.
- Walking and shopping time no longer reduce the next fight's 120-second limit. Defeats, failures and timeouts remain separate in the results.

Run the regression from the repository root with a local Linux build.

```sh
results=$(mktemp -d build/autoplay-regression-XXXXXXXX)
nice -n 12 ./build/deathward --headless --experiment docs/autoplay/floors/affected.json --workers 4 --cpu-percent 80 --output "$results"
python3 scripts/autoplay-reward-audit.py "$results"/experiment-*
```

## Playing more than one floor

Start an ordinary two-floor run in the background, continue until the end of an expedition, or watch the bot in short development. The first two commands use the native 60 Hz simulation without creating a game window or moving the desktop cursor.

```sh
./build/deathward --headless --seed 6 --autoplay-floors 2 --cpu-percent 35
./build/deathward --headless --seed 6 --autoplay-floors all --cpu-percent 35
./build/deathward --short-dev --canyon-expedition --seed 6 --autoplay-floors 2
```

On Windows open `E:\Roughshod\canyon-transfer\autoplay\floors\`. The launchers point to `E:\Roughshod\canyon-transfer\barricades\cmake\Release\deathward-autoplay-floors.exe`. The previous shortcuts still use their original executables.

| Launcher | Purpose |
|---|---|
| Run Two Floors Headless.cmd | Ordinary seed 6 at low priority, targeting 35% of a core. Find the log and CSV files in `runs`. |
| Watch Two Floors.cmd | Same seed in the live game. G takes over, 1 pauses, 2 steps one decision and 3 hides the overlay. |
| Run Full Expedition Headless.cmd, Watch Full Expedition.cmd | Start ordinary seed 6 and continue until death, victory or a reported stop. |
| Run Victory Test Headless.cmd, Watch Victory Test.cmd | Explicitly boosted seed 37 for testing all four exits. |
| Replay Victory Test.cmd | Replay the saved headless victory in the original 1280 × 800 viewport. |
| Browse Affected Seeds.cmd | Open the 33 recorded pairs. The shop exit, clear shot and river bank also have individual replay shortcuts. |
| Open Affected Seeds Report.cmd, Open Victory Test Report.cmd | Open the corresponding local HTML comparison. |

The old single-encounter switch and `--autoplay-floor` retain their scopes. Use `--autoplay-floors N` with 1–8 or `all`. The target is capped by the generated expedition length. The same player keeps driving via WASD, cursor, right mouse and ordinary action inputs. Each exit requires a real E interaction. Only the game's successful transition counts. Each new floor discards routes, known shops, canoe destinations and held controls. The simulation owns health changes, items, finite keys, money, dynamite, active charge and golden-key expiry. The bot keeps its selected profile, random streams, accumulated measurements and continuous trace. A live viewport can change what the bot sees. Use a recorded replay for exact inspection.

### Reading a batch

- The headless summary has one row per attempt with `floor_target`, `floors_completed` and `expedition_floors`. A successful bounded run stops at the next entrance. For example, seed 6 stops on floor 3 after clearing two floors. The last recorded input is still on floor 2. `comparison.csv` counts all completed floors, including those before a later defeat. Only the final exit counts as an expedition victory.
- Add `"floors": 2` or `"floors": "all"` at the top level of a v1 preset comparison or v2 reward experiment. Omission selects one floor. The frozen experiment preserves the scope for resume. `pairs.csv` reports the last floor actually played, the number cleared and the floor of a different reward decision. The start comparison measures the opening state. Later builds can diverge.
- `rooms.csv` distinguishes a room by floor and number. Each tick belongs to the room in which it started. The last E press belongs to the departing floor. Replay checks the recorded floor before issuing input, the transition, subsequent inventory and the final outcome.

### What passed

The ordinary expert on seed 6 cleared two floors in 24,296 ticks and died in room 2 of floor 3 if allowed to continue. Across [eight ordinary expert expeditions](ordinary.csv), six ended in combat deaths and two hit the 120-second fight limit on floor 2. Seed 42 in room 5 and 715 in room 2 still dealt damage in the final 15 seconds. A separate two-offer run on seed 7 reached floor 2 room 5 and timed out on both sides with no hits in the final 15 seconds. Those later encounters need further work. None of the eight ordinary attempts won the expedition.

The [transition preset](transitions.json) is a test fixture with 14 damage, 5 shots per second, 1.8 shot speed and half the regular enemy health. It changes no defaults. The [full-expedition control](comparison.json) uses the fixture on both sides. Seeds 37 and 26 each finished four floors with identical paired inputs in 41,689 and 41,709 ticks respectively. Use this to verify the final exit and replay, and keep it separate from balance measurements.

```sh
./build/deathward --headless --experiment docs/autoplay/floors/comparison.json --output build/autoplay-victory
ctest --test-dir build -R '^canyon_autoplay_' --output-on-failure
```

Linux passed eight display-free tests and the graphical control test on a private display. Windows passed the route, economy, abilities and profile checks and opened no sampled game windows during headless runs. Independent Linux and Windows runs matched all recorded control fields, health and inventory for the first 24,296 ticks of seed 6 and the entire 41,689-tick seed 37 victory. Windows also replayed Linux recordings of that victory and the original shot and shop cases.

Local results live in `E:\Roughshod\canyon-transfer\autoplay\floors` under `recheck`, `ordinary`, `reward-test` and `comparison`. Build logs, tests and the live overlay capture are under `E:\Roughshod\canyon-transfer\checks\autoplay\floors`. Human calibration remains deferred.
