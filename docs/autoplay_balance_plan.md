# Roughshod autoplay and balance experiments

## M01 · Canyon population, 28 December 2026

Fresh canyon launches from the campaign board use the GDS movement and shooting settings. The hub retains campaign routes, pacing and encounters. Explicit and remembered presets take priority. The exhibition still uses four copies and the standalone canyon default remains one copy. See [map tuning and saving changes](short_development_mode.md#map-tuning-without-restarting).

The pilot used the main Linux game in headless mode, one floor per attempt, with regular player stats and the standard development canyon. It used 110% room scale, 26% connection length and nine rooms. Extra plateaus, high bridges and open vistas were off. Current M01 launchers enable all three by default. The room generator differs from the original exhibition map. Test the final campaign layouts again before selecting a default.

| Ordinary enemy copies | Beginner clears | Average clears | Expert clears | Total clears | Deaths | Room timeouts | Reached boss |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1× | 15 | 20 | 20 | 55/60 | 5 | 0 | 57 |
| 2× | 9 | 15 | 18 | 42/60 | 18 | 0 | 43 |
| 3× | 8 | 10 | 16 | 34/60 | 26 | 0 | 34 |
| 4× | 5 | 7 | 7 | 19/60 | 31 | 10 | 19 |

Each profile played seeds 42, 72, 715, 4, 20, 7, 33, 34, 35, 9 and 101 through 110 with behavior seed 1 and balanced risk. The 1×/2× and 3×/4× trials matched layouts and player starts in every pair. A further 1×/3× comparison on all 20 maps checked the two batches against each other. The 40 repeated average-profile results agreed and are excluded from the totals. All 140 pairs passed technical validation. The first batch resumed with four completed pairs after a worker priority change.

Try **2×** first. On seed 72 the average bot cleared at 1× and 2× and died at 3× and 4×. All profiles are synthetic. At 4× the 120-second bot limit interrupted combat on seeds 7, 9, 33, 34 and 42. Inspect the traces before attributing these timeouts to enemy health or changing any combat stat.

- Open `F:\Roughshod\tuning\M01\Density.html` for the interactive breakdown and `F:\Roughshod\tuning\M01\Live rendering.html` for the one-session render check. The restored frame matched the original outside the FPS counter.
- `F:\Roughshod\tuning\M01\Checks\Runs.zip` contains the three experiments, manifests, per-room records and raw inputs. The launchers in the parent M01 directory use independent saves.
- To repeat the pilot with the original terrain switches, run `/home/kambo/workspace/DeathWard/build/deathward --headless --experiment /mnt/f/Roughshod/tuning/M01/Checks/Terrain-defaults/Previous/Presets/Compare-1-2.json --workers 4 --cpu-percent 95 --output /mnt/f/Roughshod/tuning/M01/repeats`. Substitute `Compare-3-4.json` or `Compare-1-3.json` for the other comparisons.

**Status — later-floor combat, 19 December 2026.** A01 and the headless runner are playable. A02 and A03 cover ordinary open and locked trails, canoes, visible free pickups, first-floor walk-up shops, inventory dynamite, three active items, treasure choices, boss rewards and a real floor transition. A04 and A05 support resuming paired experiments and browsing the recorded inputs for each attempt. Linux can distribute pairs across up to four local processes. Windows runs one at a time. A06 can play a selected number of floors or continue through the expedition. The [first multi-floor checks](autoplay/floors/README.md) include two four-floor victory fixtures. The [combat update](autoplay/targeting/README.md) covers moving targets, fleeing spawners, closed hatches, supplied bombs, exposed armor and overlapping door prompts. Reliable full expeditions with ordinary stats and human calibration remain open.

## Next steps

**Human calibration deferred by the user on 19 December 2026.** Revisit voluntary local play recordings when the user has time. Until then, label Beginner, Average and Expert as synthetic. Their win rates cannot establish human difficulty. Headless development can continue independently.

**Completed — upgrade decisions and broader testing, 19 December 2026.** The [200-world report](autoplay/reward-choice/README.md) covers 1,200 attempts. The scored policy cleared 530 of 600 against 528 for the first offer. Both recorded 51 deaths. The difference is too small to justify balance changes. All 600 pairs passed validation. Open `E:\Roughshod\canyon-transfer\autoplay\strategy\Open Report.cmd` for the interactive report.

**Completed — original issue rerun.** The [66 attempts on all 11 affected seeds](autoplay/floors/rerun.csv) ended in 56 clears and 10 defeats. All 22 route stalls and 18 timeouts resolved. Keep the 200-world study above as historical evidence.

**Try it now.** Run `./build/deathward --headless --autoplay-floors 2 --seed 6`. Use `--autoplay-floors all` for the whole expedition. The same option works with `--short-dev --canyon-expedition`. On Windows start `E:\Roughshod\canyon-transfer\autoplay\floors\Run Two Floors Headless.cmd` or `Watch Two Floors.cmd`. Both versions support an optional `floors` field in a paired experiment.

**Completed — four later combat timeouts.** Both ordinary worlds 42 and 715 reached floor 3. Both seed 7 reward policies finished floor 2. Compare the [original sample](autoplay/floors/ordinary.csv) and [matched encounters](autoplay/targeting/encounters.csv). The Windows shortcuts for this revision are in `E:\Roughshod\canyon-transfer\autoplay\targeting`.

**Recommended next step.** Review survival in armored boss rooms and contact damage during supply runs. Compare tactics with identical game settings before expanding the population study. A faster defeat counts against the player. Keep boss fixtures with boosted stats separate from ordinary runs.

## Isolating reward decisions

The [experiment](autoplay/reward-choice/experiment.json) and its [two-offer preset](autoplay/reward-choice/choices.json) are ready to run together from the repository root. This is a separate experiment preset. Ordinary gameplay still uses its existing treasure format.

```sh
results=$(mktemp -d build/reward-trials-XXXXXXXX)
nice -n 12 ./build/deathward --headless --experiment docs/autoplay/reward-choice/experiment.json --workers 4 --cpu-percent 90 --output "$results"
python3 scripts/autoplay-reward-audit.py "$results"/experiment-*
```

Each worker has its own CPU budget. The example uses up to 3.6 cores. For lighter background use choose `--workers 1 --cpu-percent 35`. Windows supports one worker. The audit uses only the Python standard library. The native HTML report, CSV tables and replay browser work without Python.

- Use experiment version 2 with `"comparison": "reward_choice"` for this test. Both preset files must have identical JSON values and use the two-offer menu. The runner forces `adaptive_rewards` off for A and on for B while sharing shopping, risk, travel and active item behavior. Per-attempt player files record the effective choices. Version 1 continues to compare tuning presets using one shared player profile.
- Both sides independently play the actual game with WASD, cursor, firing and action inputs. The result records the revealed items, room, controls, health, tick and menu key before the grant. The runner verifies the starting map, population, health and player, all trace lines before the first different choice, and the controls and offers on that tick. When both choose the same items the entire traces must match. A discrepancy invalidates the pair. The audit also checks the item grants and room tick totals.
- The fixed sample contains 200 distinct seeds drawn without replacement from 10,000,000 through 98,999,999 with Python `random.Random(20261219).sample(range(10000000, 99000000), 200)`. It excludes the earlier pilot and canoe survey. Beginner, Average and Expert use balanced risk and behavior seed 1. This gives 600 pairs or 1,200 attempts. The population remains synthetic. Repeated profiles on one layout share that world and do not provide independent layout samples.
- The main result counts every start, including deaths before a choice. The report also separates pairs that reached a menu and pairs that disagreed. Filter by **Different upgrade**, **One side finished** or **Blocked, timeout or error**. `split_tick` and `split_room` identify the first different menu input. `end_room` is the last room on the measured floor, including on descent.
- In the audit directory, `worlds.csv` ranks layouts by deaths and lists issues separately. `issues.csv` records each incomplete run's pair, side, final room, dominant bot goal, shots, damage dealt and distinct positions over up to the last 900 ticks. These are replay leads. An enemy visible to the bot can still be behind cover. `audit.json` reports B minus A completion rates with exploratory 95% intervals from 2,000 resamples of whole worlds. The separate disagreement subset describes the runs where scoring changed the action. Early deaths and time limits can distort average damage and duration.

## Canoes, active items and upgrade choices

The current Windows shortcuts are in `E:\Roughshod\canyon-transfer\autoplay`. Each new attempt uses an isolated save.

| Shortcut | What to watch for |
|---|---|
| **Run Canoe Headless.cmd** | Seed 715 at low priority, targeting 35% of one core. Read `canoe-results\batch-*\summary.csv`. |
| **Watch Canoe.cmd** | Live play on the same setup. Press **G** to take over. |
| **Replay Active Items.cmd** | World 715 heals at tick 5,803 (97 seconds) on A. Press **Tab** to restart with the shield on B at tick 4,265 (71 seconds). Both runs include the canoe. |
| **Replay Reward Choice.cmd** | World 7, side B. The bot chooses the second revealed upgrade at tick 593 (10 seconds). |
| **Browse Canoe Trials.cmd** / **Open Canoe Report.cmd** | Inspect recordings or the offline report for the 60-attempt survey. |

The new shortcuts use `barricades\cmake\Release\deathward-autoplay-abilities.exe` under the transfer folder. The standard comparison shortcuts also use this build. Archived demonstrations keep their original executables.

**Travel.** The player can inspect a visible bridge, remember a boat and learn its destination at the boarding prompt. The route search can link known landings through cleared rooms. The bot walks to the bank with WASD, presses E when boarding is available, releases controls for the crossing and resumes at the landing. The game enforces combat seals, locks and travel. No destination is assigned by the controller.

**Active items.** The bot uses the configured active key (C, X or Z) when the item is ready. It heals missing red health in a fight. Outside combat it looks for free healing first and tries to avoid wasting a charge. It shields against imminent danger or a visible boss in firing range and waits through existing protection. With an equipped IV Bag it may trade health once per shop visit when one or two coins short of a useful upgrade. It must retain at least four red half-hearts and have no rotten or bone hearts. It does not seek out machines to acquire the bag or use unidentified pills.

**Upgrades.** In a two-offer menu the bot resolves each revealed item against a copy of the current inventory, including normal and sixth shots. It weighs damage, cadence, pellet count, aim assistance, interactions and health costs. It uses the ordinary 1 or 2 action and chooses 1 on ties. The weights are heuristics. A lone pedestal still requires walking into the item.

**Recording.** The batch summary and paired results count completed `crossings`, successful `active_uses` and accepted `second_choices`. The report shows averages. Each tick records the active button as `active_key`, the resulting `active_item` number and `active_charge`, and the one-based `canoe` route while aboard (zero otherwise). Check `reward_key` for the menu action (0, 1 or 2) and `reward_item` for the recorded grant. Older traces still load. Resume a batch using the build that created it.

### Survey and checks, 19 December 2026

Ten worlds (7, 42, 715, 72, 105, 109, 8, 41, 29 and 100) ran with three synthetic players, balanced risk and behavior seed 1. Both sides used the new controller.

| Treasure setting | Beginner clears | Average clears | Expert clears | Deaths | Crossings | Active uses | Second choices |
|---|---:|---:|---:|---:|---:|---:|---:|
| A, ordinary pedestal | 6/10 | 9/10 | 10/10 | 5 | 23 | 3 | 0 |
| B, two revealed offers | 7/10 | 10/10 | 10/10 | 3 | 23 | 0 | 9 |

All 60 traces and 444 room records reconciled. No stalls, timeouts or technical failures occurred. All 46 trips had neutral controls aboard. The treasure setting changes the available rewards, so the two extra clears on B cannot be attributed to smarter choices alone. The three activations in this survey provide little evidence for item balance. The IV Bag has a separate controlled check. A separate 16-world Expert check recorded nine trips on automatic and fourteen on preferred routing.

Eight display-free tests and two graphical tests passed on Linux. The graphical checks used a separate virtual display. The earlier walking and economy tests now explicitly select trails only or the old stock ranking where needed. An older recording of world 105 replayed through tick 9,632. Windows passed the ability and profile checks and verified both Linux world 715 recordings through tick 9,196 and world 7 B through tick 12,421. The actual Windows headless shortcut cleared 715 in 9,196 ticks with one crossing and one activation. Windows graphical launch commands were checked by echoing them. Visual replay was inspected on Linux.

Evidence and screenshots are in `E:\Roughshod\canyon-transfer\checks\autoplay\ferry-items`. See `boat.png`, `landing.png`, `survey-verified.log`, `tests.log`, `controls.log` and `windows.log`. The report is `E:\Roughshod\canyon-transfer\autoplay\ferry-items\survey\experiment-1797705819996171578\report.html`.

## Compare two Game Tuning exports

The Windows folder is `E:\Roughshod\canyon-transfer\autoplay`.

1. Use **Run Comparison.cmd** for the short test. It starts twelve headless first-floor attempts at low priority, targeting 35% of one core. No game window, speaker output, keyboard capture or system mouse movement is needed.
2. Use **Open Latest Comparison.cmd** to view the newest finished report. The reports are under `comparison-results\experiment-*\report.html`. If a batch is still running, the previous completed report will open. The `headless-*.log` in the same results directory tracks progress.
3. To test your own settings, copy two Game Tuning exports to `comparison` and edit the `baseline` and `candidate` filenames in `comparison\experiment.json`. The supplied A and B files compare the ordinary opening setup and a 10% reduction in ordinary enemy health. The launcher leaves the current game and personal saves alone.
4. **Run 240 Attempts.cmd** reads a separate `comparison\pilot.json` with 20 worlds, two behavior seeds, three profiles and two presets. Change its filenames too if you renamed the exports. Repeat behavior seeds have no effect on a fully deterministic player such as the default Expert.
5. **Browse Latest Comparison.cmd** opens the latest finished comparison for playback. **Browse Fixed Pilot.cmd** and **Open Fixed Pilot Report.cmd** open the same archived 240-attempt rerun. Use **Replay 105 Before.cmd** and **Replay 105 After.cmd** for the original stall and the corrected route. **Browse Pilot.cmd** preserves access to the first pilot.

### Linux or a new Windows workspace

The following commands use the native game executable. Use a new directory for setup. Optional `--overrides FILE` and `--balance-preset FILE` arguments on the first command select the initial setup. The game resolves the inputs, saves A and derives B by multiplying ordinary enemy health by 0.9, subject to the existing 5% minimum.

```sh
./build/deathward --headless --init-experiment build/test-balance
./build/deathward --headless --experiment build/test-balance/experiment.json --output build/autoplay --cpu-percent 35
```

The file is editable before each experiment. Input paths are relative to its directory. Each player can be a built-in name or a profile JSON path. Use unique player names. The experiment sets the same risk for everyone and runs the full cross product of players, distinct unsigned world seeds and distinct unsigned behavior seeds.

```json
{
  "version": 1,
  "baseline": "A.json",
  "candidate": "B.json",
  "worlds": [42, 72],
  "behavior_seeds": [1],
  "players": ["beginner", "average", "expert"],
  "risk": "balanced"
}
```

For the larger experiment, copy [autoplay_pilot.json](autoplay_pilot.json) next to both input files and pass it to `--experiment`. Linux accepts `--workers 1` through `--workers 4`. CPU percentage is per worker and the default is one worker. Each worker owns complete A/B pairs. Scheduling does not select seeds.

### Recover an interrupted comparison

Run the same command or launcher again. The runner looks under the selected output directory for the newest unfinished batch with the same game build, plan path and settings. After a successful batch it creates a fresh directory. A second writer is rejected while a batch is running. You can change worker count or CPU limit between launches.

To select an exact batch, use its directory in place of `DIR` below. Explicit recovery uses the frozen exports and profiles. A different game build or changes to the frozen inputs prevent resuming. Keep the executable that produced the batch if you intend to resume after rebuilding.

```sh
./build/deathward --headless --resume-experiment DIR --cpu-percent 35
```

The runner checks each `pair-N/complete.json` against the job, result, input traces and player files. It keeps verified pairs and reruns both sides of any incomplete or damaged pair. The old files go under `recovery-*/` with the continuation settings. A new report appears only after the combined results are ready. Earlier batches without checkpoints can still be browsed if they contain the supported input format.

### Watch recorded attempts

```sh
./build/deathward --replay DIR
./build/deathward --replay DIR --pair 85 --side A
./build/deathward --headless --replay DIR --pair 85 --side B --cpu-percent 35
```

Choose a pair with the arrow keys or mouse wheel. **F** filters to different outcomes. Select **A** or **B** and press **Enter**, or click the outcome. Playback is silent at 1280 × 800. The overlay displays the input, goal and tick.

| Key during playback | Action |
|---|---|
| Space | Pause or resume |
| Right | Step one tick while paused, otherwise skip five seconds |
| Left | Rebuild from the start to five seconds earlier and pause |
| Up / Down | Select 1×, 2×, 4× or 8× |
| Tab / R | Start the opposite side or restart this side |
| Esc | Return to the list, then exit from the list |

Playback feeds the saved WASD, cursor, firing and action inputs through the regular game simulation at 60 ticks per second in a temporary session. It checks room, position, health, inventory, shots and damage as it goes, plus death or descent. Historical builds are flagged and the first mismatch stops playback. A matching run establishes agreement on these recorded fields only. Headless verification uses the same checks without opening a window. An unrecognized or truncated input format fails explicitly.

### Reading the results

- **report.html** works locally with JavaScript enabled, without a server or network requests. Inspect the proposed settings changes first. Filter by profile, world or result. Look for cases where only one side finished. The bootstrap resamples whole worlds with replacement 2,000 times per player and reports percentile intervals for B minus A in completion percentage points. Treat these as exploratory, especially with few or nearly identical worlds.
- **pairs.csv** contains the two outcomes, boss reach, health, spending, firing, time and relative paths to input traces. Tick counts use 60 Hz. **rooms.csv** counts entries including revisits. A transition tick belongs to the room it started in. Damage and healing use separate per-tick decreases and increases in half-hearts. A gain and loss within a single tick can cancel.
- **pair-N/result.json** contains the starting enemies, maximum HP, run outcomes and room totals. The comparison checks room geometry, passages, selected collision bodies, terrain heights, rivers, trails, initial enemy identities and positions, queued spawns, player position, health and resources. These checks happen outside the controller. They do not prove equality of every hidden pickup, terrain decoration or later spawn. A changed map or population is flagged. It can be deliberate in a generation experiment.
- **manifest.json** stores the build, content and mechanics identifiers and the settings changes. The batch also saves both resolved presets, profile files and a new `experiment.json`. Pass this saved experiment to the same executable to repeat it. For an identical control, set both input filenames to the same export. Every matching control must also reproduce its input and state trace byte for byte. A validation or technical failure produces a nonzero exit and is flagged in the report. Death, blocked navigation and timeout are gameplay outcomes.
- To try the current controller in a fresh session, substitute the world seed, exported profile and preset from the report. This makes new decisions and allows manual takeover. Use `--replay` above to inspect the recorded decisions.

```sh
./build/deathward --short-dev --canyon-expedition --autoplay-floor --seed 42 --autoplay-profile PATH_TO_PLAYER.json --overrides PATH_TO_A.json
```

### Earlier comparison checks before canoe routing, 19 December 2026

**Rerun after route repair — keep the default.** Each preset finished 109 of 120 attempts with zero stalls or timeouts. Only two outcomes differed between presets, one in each direction. The 90% candidate changed the initial HP list in all 120 pairs. The measured layout, population and starting player checks matched throughout. Shots fired changed in 16 pairs, combat duration in 15, and health lost in six. There is little evidence here for an across-the-board difficulty reduction. All players are synthetic, worlds were chosen for testing and the default Expert repeats deterministically. Treat the 20 worlds as the sampling units.

| Player, balanced risk | A finished | B finished | B minus A in points | Exploratory 95% interval | A / B deaths | A / B stalls |
|---|---:|---:|---:|---:|---:|---:|
| Beginner | 31/40 | 30/40 | −2.5 | −7.5 to 0 | 9 / 10 | 0 / 0 |
| Average | 38/40 | 39/40 | +2.5 | 0 to +7.5 | 2 / 1 | 0 / 0 |
| Expert | 40/40 | 40/40 | 0 | 0 to 0 | 0 / 0 | 0 / 0 |

Open `E:\Roughshod\canyon-transfer\autoplay\navigation-results\experiment-1797703421706013307\report.html` for the rerun. Filter by “One side finished” to find pair 14 (715, Average, behavior 1) and pair 112 (109, Beginner, behavior 77). In pair 112 the visible target count differed at tick 4,141 in room 6. Beginner cleared the floor on A and died in that room on B.

In pair 85 (105, Beginner, behavior 1), the bot used to alternate opposite movement inputs in room 5. Its nearest route node switched sides at a corner. After one second without progress, the controller now samples a full key hold as seven small collision steps and penalizes moves that lose the path to the next corner. Actual movement still uses normal WASD. Both attempts now descend at tick 9,632. Relative to the original pilot, 43 of 240 durations changed. Only the two former stalls changed outcome.

The rerun was interrupted during pair 2. A concurrent writer was rejected. Automatic recovery kept the first pair with its original receipt timestamp and ran the remaining 119 on four Linux workers. All 120 pairs and 1,592 room records reconciled. The report passed filtering and narrow-screen checks. The final executable also replayed 47 rerun attempts, including every changed duration, and six original attempts through the recorded ending. Evidence is under `E:\Roughshod\canyon-transfer\checks\autoplay\route105`. The 240 attempts preceded a replay-window input fix, so the browser flags that archive as a different build.

All seven Linux autoplay tests passed. A first graphical test lost its virtual display. The isolated rerun passed, and separate replay checks caught Esc falling through to exit. The corrected browser filtered to pairs 14 and 112, played pair 14, paused at tick 25, stepped to tick 26, switched to B and returned to the list. See `browser.png`, `paused.png`, `step.png`, `side-b.png` and `back.png` in the evidence directory. Windows passed headless creation, resume, playback of both seed 105 shortcuts and playback of both seed 715 outcomes. The Windows shortcuts were checked with launch commands echoed. Interactive testing used Linux only.

**Original pilot history.** The original report remains at `E:\Roughshod\canyon-transfer\autoplay\pilot-results\experiment-1797701390204968802\report.html`. Each preset finished 108 of 120 attempts, with one stall at tick 4,322 on seed 105.

The Linux process was interrupted after 69 complete pairs. A second run repeated the last nine worlds on the same build with identical input files. Its 54 pairs included three overlaps with byte-identical profiles and traces on both sides. A one-off recovery kept each complete pair once and regenerated the combined report with the game's report writer. See `recovery.json` beside the report. This recovery is manual. All 120 distinct pairs and 1,586 room records reconciled. The archive uses four workers at 78% per worker for the first run and 79% for the continuation. Validation logs and the report screenshot are under `E:\Roughshod\canyon-transfer\checks\autoplay\ab`.

The short Windows test is at `E:\Roughshod\canyon-transfer\autoplay\comparison-results\experiment-17977012168774572\report.html`. With risk held at balanced, Beginner died on both worlds. Average and Expert finished both. Reducing ordinary enemy health to 90% changed starting HP without changing any of those six outcomes. On seed 42, enemies with 32 and 28.8 internal HP both need three ordinary 11.2-damage hits. Other damage sources or upgrades can change that result.

**Watch a difference** with `Watch 715 A.cmd` and `Watch 715 B.cmd` in the same autoplay folder. Both use a frozen Average profile, behavior seed 1 and balanced risk. On both platforms A died at the boss and B descended. On Linux the first input difference appeared in room 6 at tick 10,254. The controller saw two targets on A and one on B. In a separate Windows sensitivity check at 65% HP, Beginner on world 42 changed from death to success for behavior seed 1 and cleared both for behavior seed 77. These examples do not establish an appropriate difficulty for human players.

All seven Linux autoplay tests passed, including an identical-export control, a one-field health change, invalid plan rejection, room counters and the isolated graphical keyboard and mouse replay. A separate custom player and ten-room input flagged the changed layout. The Windows comparison, seed 715 and 65% sensitivity cases ran headless. Fourteen corresponding Windows and Linux attempts matched on all 135,197 recorded gameplay inputs and outcomes. Only 48 vertical coordinates differed, each by less than 0.00001 units. The offline report passed browser checks for filtering and narrow screens. The two visible 715 shortcuts have not been playtested.

## Compare simulated players

On Windows, open `E:\Roughshod\canyon-transfer\autoplay\Run Profiles.cmd`. The launcher runs three separate attempts on seed 42, one after another, at low priority with a target of 35% of one core. Read `profile-results\batch-*\comparison.csv` for the totals and `summary.csv` for the individual attempts. The separate `Watch Beginner.cmd`, `Watch Average.cmd` and `Watch Expert.cmd` launchers let you watch or take over. Each starts a new session.

| Profile | Combat decisions | Initial delay | Aim spread | Space delay | Dodge attempts | Default risk |
|---|---:|---:|---:|---:|---:|---|
| Beginner | every 19 ticks | 12 ticks | ±35% | 5 ticks | 55% | Bold |
| Average | every 12 ticks | 5 ticks | ±16% | 2 ticks | 85% | Balanced |
| Expert | every 7 ticks | 0 ticks | 0% | 0 ticks | 100% | Cautious |

These are starting assumptions for experiments. There are 60 simulation ticks per second. The initial delay is the extra time beyond the shared seven-tick movement interval when a fight starts. Aim spread offsets the virtual cursor sideways by a uniformly sampled fraction of target distance before normal mouse picking and aim assistance. The dodge probability applies when the controller chooses a dodge. The Space delay starts at that decision. Actual dodges still require a ready cooldown. Risk controls the preferred distance, how far ahead the bot considers incoming danger and its dodge threshold. Travel, shopping, inventory limits, player stats, enemy behavior and the game RNG are shared. Expert preserves the earlier controller as a control.

For a comparison that varies skill while keeping risk constant, run the following command from the repository root.

```sh
./build/deathward --headless --autoplay-floor --seed 42 --runs 3 --autoplay-profile all --autoplay-risk balanced --behavior-seed 1 --cpu-percent 35 --output build/autoplay
```

This plays nine attempts across world seeds 42–44. Each profile gets a fresh campaign. A profile never receives the world seed. The behavior seed initializes separate streams for cursor spread and dodge attempts. Change it to sample other players on the same layout. In fixed encounter mode the runner increments the behavior seed for each new segment within a campaign. Expert has no random aim or missed dodges by default.

Each `profile_file` in the summary points to an editable JSON file beside its trace, relative to the batch folder. Copy that file and pass the copy to `--autoplay-profile FILE` for a new run. Use `--overrides FILE` separately to repeat a game balance setup. Explicit behavior seed and risk options override the profile file. The visible game accepts the same profile settings in short development, including when you start the pilot with Ctrl+G after launch.

```sh
./build/deathward --short-dev --canyon-expedition --autoplay-floor --seed 42 --autoplay-profile average --behavior-seed 1
```

Exported player profiles have twelve fields with `version` set to 3. Experiment plans have a separate version. Use 1–20 letters, digits, underscores or hyphens for `name`. Set `combat_ticks` from 1 to 60, `dodge_delay_ticks` from 0 to one less than the decision interval and both `aim_spread_percent` and `dodge_percent` from 0 to 100. Only aim spread can be fractional. Use `bold`, `balanced` or `cautious` for `risk` and an unsigned integer for `behavior_seed`.

Original eight-field profiles load with the following defaults. Version 2 profiles retain their combined setting by copying `adaptive_rewards` into `adaptive_shop`. Edit a newly exported copy to change them independently.

| Field | Default | Alternatives |
|---|---|---|
| `canoes` | `"auto"` ranks routes by number of legs, then approach distance | `"prefer"` favors a canoe at equal leg count. `"off"` travels on foot. |
| `use_active` | `true` | `false` disables deliberate active item use. |
| `adaptive_rewards` | `true` | `false` chooses the first offer in numbered reward menus. |
| `adaptive_shop` | `true` | `false` restores generic shop upgrade ranking. |

The comparison reports totals, including deaths and unsuccessful attempts. In encounter mode each segment counts as one attempt. Combat seconds exclude travel and shopping. Health lost sums decreases in total half-hearts between successive ticks, so healing on a later tick never hides an earlier hit. Simultaneous gains and losses can offset one another. The dodge column counts Space inputs. A skill label has no measured relationship to human difficulty yet.

### Profile checks, 19 December 2026

The Linux pilot used world seeds 42, 72, 715, 4, 20, 7 and 33–36 with behavior seed 1. Each player started a fresh first floor on each seed with the same gameplay settings and its own default risk. No attempt stalled or timed out. The table counts only completed trial records. An interrupted batch of seeds 33–36 was set aside and repeated in full.

| Synthetic player | Floors completed | Deaths | Half-hearts lost across all starts | Space inputs |
|---|---:|---:|---:|---:|
| Beginner | 7/10 | 3 | 39 | 29 |
| Average | 8/10 | 2 | 29 | 55 |
| Expert | 10/10 | 0 | 10 | 102 |

These are smoke tests. Risk varies with skill, one behavior seed samples little variation and earlier trials informed several layout choices. All three profiles cleared seeds 33–36. Use a fixed risk and multiple behavior seeds for balance comparisons.

All six Linux autoplay tests passed, including profile export, unchanged simulation state before input, separate aim and dodge streams, delayed Space, navigation, economy and floor progression. Raylib replayed 1,182 ticks of Average input on seed 42 and 725 ticks of Expert input on seed 72 through the normal keyboard and mouse controls. Expert matched all earlier trace fields on seeds 42, 72, 715, 4 and 20.

On seed 42, reloading Beginner's JSON at a different CPU limit repeated the trace byte for byte. Behavior seed 77 changed its inputs. Setting all three profiles to balanced risk reproduced Average exactly and changed the other two traces. Neither change altered the gameplay overrides.

The Windows profile and route checks passed. The native headless process showed no main window in 318 samples on seed 72. On seeds 42 and 72, Linux and Windows agreed on inputs and gameplay outcomes across 55,706 ticks. The only recorded tick differences were 18 vertical positions within 0.0000005 units.

Local evidence is in `E:\Roughshod\canyon-transfer\checks\autoplay\profiles`. Start with `pilot.csv` for the 30 Linux attempts and relative paths to their profiles and traces. See `trials.log`, `tests.log`, `replay-detail.log`, `without-console.log` and `cross-platform.log` for checks. The tested Windows launcher wrote `E:\Roughshod\canyon-transfer\autoplay\profile-results\batch-17977002651257102\comparison.csv`.

## Play a whole floor

On Windows the local handoff under `E:\Roughshod\canyon-transfer\autoplay` includes the following files.

| File | Purpose |
|---|---|
| `Run Economy.cmd` | Run the earlier single-player economy checkpoint at low priority. Read `economy-results\batch-*\summary.csv` afterward. |
| `Watch Economy.cmd` | Watch the same seed and settings in a fresh short-development session. |
| `Run Floor.cmd`, `Watch Floor.cmd`, `One key.json` | Earlier floor prototype with a Game Tuning export that enables the legacy lock policy. These launchers predate deliberate shopping and dynamite use. |

The economy launchers use seed 42 with ordinary settings. The following commands from the repository root use seed 715 to demonstrate the current controller's canoe route. Each run gets a separate campaign.

```sh
./build/deathward --headless --autoplay-floor --seed 715 --cpu-percent 35 --output build/autoplay
./build/deathward --short-dev --canyon-expedition --seed 715 --autoplay-floor
```

In a short-development canyon expedition, **Ctrl+G** starts a floor attempt and **G** takes over. The original **G** start and `--autoplay` still stop at the next encounter clear. A floor attempt keeps inventory and health between fights and ends on the first successful descent, death, unsupported interaction, blocked route or timeout. The visible game remains playable after handoff. The first generation of Windows launchers (`Play Stairs.cmd`, `Watch 715.cmd` and `Run Headless.cmd`) remains pinned to earlier builds.

**How it plays.** The player walks into visible, free hearts and keys in cleared rooms. A copy of the ordinary health snapshot tests whether the heart can help. Contact and appearance timing stay in the simulation. The player approaches locked trails only when the current keys cover the live price or a golden key is active. It presses E through the same interaction input that handles normal door payment. The game itself can start a short approach when a door opens. The bot never supplies a click path or a target door ID.

The bot approaches the edge of a solid pedestal, collects the upgrade by contact and lets its stats update normally. In the alternate two-choice menu it scores both offers by default. The bot prioritizes the boss reward and then the exit over unseen trails. It can finish without visiting every room. Optional pickups behind obstacles can be missed. If a local pickup stalls for three seconds, the bot skips it for the rest of that visit. The 120-second simulation timeout restarts at each encounter clear.

## Coins, shopping and dynamite

The controller runs the same policy in visible and headless play. It has no seed-specific decisions. In a cleared room it walks toward useful pickups on screen, including ordinary coins, money piles and dynamite. A pickup that moves behind the minimap during the approach retains its last observed position. An optional detour must reduce the distance to the target to count as progress.

At the shop the bot walks toward the wagon, checks visible prices and steers around unselected purchases and the donation machine. Purchases happen through ordinary contact. At three half-hearts or less it favors healing. Otherwise it prefers a power-up, then useful health, missing keys or dynamite, a battery for an undercharged active item, or a grab bag. It skips unidentified pills and cards and cannot inspect a bag's contents. It remembers unaffordable stock for a return through known, cleared rooms. On arrival it checks current prices and eligibility again. A map rebuild or tuning change clears the memory.

In combat it looks for a cluster or a nearby boss. It attempts one ordinary charge per fight when a clear walking lane, current pace and fuse leave room to escape the blast. The bot taps Q once, suppresses shooting on that tick, then moves away with WASD. A live charge takes priority even when a fight ends. The bot does not deliberately use supplied bombs, the Braid variant, demolition or secret entrance bombing. It does not automate the legacy shop menu. Passing enemies or a blocked retreat can still make a placement fail.

The summary adds `coins_found`, `coins_spent`, `wallet`, `purchases`, `dynamite_found`, `dynamite_placed` and `dynamite_left`. The two inventory gain columns include gains from purchases. Coin spending is the change in the game's spending counter, including any losses outside the shop. Purchases count sold stock, including zero-price stock. The input trace records the placement press, wallet, inventory, pickup and spending deltas, sold count and targeted price. A spent coin without a sale or a sale without a purchase goal is worth inspecting. Keep traces with their corresponding build because collecting more pickups can change which trail is closest.

## Run in the background

Use the native game executable. On Linux, from the repository root, this command plays seed 715 without needing a display server.

```sh
nice -n 10 ./build/deathward --headless --seed 715 --encounters 8 --cpu-percent 35 --output build/autoplay
```

In PowerShell use the same options with the built executable, for example `.\deathward.exe --headless --seed 715 --encounters 8 --cpu-percent 35 --output E:\Roughshod\autoplay`. The original encounter launchers `Run Headless.cmd` and `Watch 715.cmd` remain available in the Windows folder. Use the canoe launchers above for the current full-floor controller.

The [headless runner](../src/autoplay/Headless.cpp) starts before window creation, audio, the editor and desktop input. It uses a virtual 1280 × 800 viewport, the normal camera and 60 Hz simulation. It generates WASD, cursor coordinates, held right mouse, Space, E and Q internally. You can type or use the real mouse in another application. The game still needs its packaged gameplay assets and native runtime libraries.

| Option | Default | Meaning |
|---|---|---|
| `--seed` | 72 | First world seed |
| `--runs` | 1 | Consecutive seeds, each with a fresh isolated campaign |
| `--encounters` | 1 | Maximum attempts per seed. Continue after a clear with the same health and world state. Stop on death, an interaction, exhausted routes, a stall or a timeout. |
| `--autoplay-floor` | Off | One continuous floor attempt per seed. Use `--runs` for batches. Leave out `--encounters` in this mode. |
| `--autoplay-floors` | Off | Play 1–8 floors or `all` in one attempt. A run ends on the requested descent, a real victory, death or a reported stop. |
| `--cpu-percent` | 35 | Target percentage of one core. The worker sleeps between chunks of work. Loading can briefly use more. Set 100 for unthrottled tests. |
| `--output` | User data directory under `autoplay` | Parent of a fresh `batch-*` directory. The headless runner rejects `--save`. |
| `--overrides`, `--balance-preset` | Short-development defaults | Use the game's existing file formats. Game Tuning can open the exported settings. |

Open `summary.csv` in the batch directory. Each continuous attempt occupies one row, even across several floors. The displayed end room after a successful descent is the entrance to the new floor. `health_gained` includes gains from upgrades. `keys_found` counts newly gained keys including a golden key. The trace adds E, the menu shortcut, key inventory, golden-key status, upgrade count and floor. Each row gives the start and end room, ticks, shots, damage dealt, remaining half-hearts, outcome, relative trace path and build identifier. The runner flushes each row as the encounter ends. `overrides.json` contains the resolved settings. Keep the trace and settings together to investigate a run. Reuse the same seed and `--overrides` file for a repeat. Each trial writes a normal isolated campaign and full input logs, so start with small batches. A zero exit code means the batch ran, even if a player died or got stuck.

## Navigation after the room 1 and 7 loop

In the first stairs test on seed 715, alternating between rooms 1 and 7 took 176 ticks per crossing. Both rooms were familiar and the player kept picking the closest door. The adapter now looks for visible open exits to unexplored or uncleared sites. It asks the atlas for legal paths through known cleared rooms to reach those exits. The controller prefers fewer crossings and uses distance to break ties. Each room change refreshes the options. Backtracking out of a dead end is intentional. When no such route remains it reports `No open route`. This does not imply the floor is complete.

Run `ctest --test-dir build -R '^canyon_autoplay_(route|economy|headless|floor)$' --output-on-failure` for the display-free checks. The separate `canyon_autoplay` test requires graphics and exercises input replay, control handoff, tuning changes and a floor rebuild.

### Earlier economy validation on 19 December 2026

These results predate canoe travel and adaptive shopping. Set `canoes` to `"off"` and `adaptive_shop` to `false` for the old walking and stock policies. Use the archived build for exact historical playback.

The production Linux batch reached floor 2 on **27 of 27 attempts** across 20 distinct seeds. It covered 142 encounter clears, 386 coins gained, 75 spent, 10 purchases, 22 sticks gained and 61 placed. The seven additional attempts on seeds 42 and 715 exercised price, shop level, fuse, layout, lock and reward overrides. All ten sales matched the bot's chosen price on the transaction tick. The batch includes regression cases and repeated seeds, so the results tell us whether the bot can use these mechanics. Difficulty still needs human calibration.

| Case | Result |
|---|---|
| 42, normal start | Approached the wagon to see stock, paid 7 from a wallet of 19 and finished with 13 coins. The initial prototype turned back at the room entrance before seeing any tags. |
| 715, normal start | Left the shop with 7 coins, returned with 18 and spent 15 on the upgrade. With the price raised to 30 the bot spent nothing. The second visit follows a change in purchasing power. |
| 42, level 4 shop | Made two purchases for 15 and 2. |
| 42, fuse at 25% | Placed no charges. The standard fuse run placed three. |
| 4 and 20 | The first attempt oscillated at a coin near the screen edge on 4 and beside a key on 20. Both reached floor 2 after adding pickup memory and measuring progress toward the target. |
| 72, graphical replay | The coin detour changed the first fight from room 5 to room 3. The 725-tick replay matched player position, health, room, wallet and dynamite on every tick, including Q on tick 506. |

Across 61 placements there was outgoing damage on 58 nominal detonation ticks and no recorded health loss on those ticks. These tick correlations do not establish which attack caused damage. The separate economy check follows a real charge from its placement at the player's feet to a damaging explosion and checks that the player escaped.

Native Windows and Linux builds agreed on all recorded inputs, inventory, sales, damage and outcomes for seeds 42, 72 and 715 over **36,656 ticks**. Nine recorded player heights differed by at most 0.00000048 world units. The Linux tests passed the four display-free checks and the separate graphical replay on a virtual display. The Windows route and economy checks passed. The two Windows game runs and two checks sampled 482 times showed no main window.

All ten additional native Linux tests passed, covering placement and tuning of dynamite, bomb and coin rewards, shop hearts, collectibles, stock, keys, grab bags and batteries.

The Windows background launcher produced `E:\Roughshod\canyon-transfer\autoplay\economy-results\batch-17976993927466272\summary.csv`. The detailed evidence is under `E:\Roughshod\canyon-transfer\checks\autoplay\economy` in `outcomes.log`, `production.log`, `blast-audit.log`, `tests.log`, `replay-detail.log`, `native-regression.log` and `without-console.log`. The `batch-folder.txt` file identifies the directory with all the Linux runs.

### Earlier first-floor validation before the economy changes

The Linux batch reached floor 2 in 17 of 17 trials across 75 encounter clears. It covered default seeds 1–10, 72, 317 and 715, a wider 11-room layout on 715 without a river, and three reward and lock settings on 42. The sample includes repeated seeds and was selected to test interactions. It cannot estimate a human win rate.

| Case | Observed behavior |
|---|---|
| 715, quiet dead end | With the starting key removed in the test fixture, the bot returned from room 7 to 1 once and continued to a fight. The ordinary generated floor took the route 1 → 2 → 6 → 9 and descended. |
| 42, locked treasure | The bot pressed E, spent one key and collected the upgrade. With a five-key price it kept the key, skipped the lock and still descended. The separate two-choice test selected the first reward. |
| Half-heart timing | The bot ignored full-health surplus and paid shop hearts, then collected a free half-heart after the game's appearance delay. |
| 7, moving target and blocked approach | The bot steadied its aim at a safe distance from the last enemy and recovered from a blocked approach using local movement keys. It finished in 8,563 ticks. |

After the final Ctrl+G shortcut change, all four Linux autoplay checks and the four health, key and door regressions passed. The graphical control test ran on a separate virtual X display. Native Windows and Linux runs on seeds 7, 42 (one key) and 715 agreed on every recorded input, room, health, damage and outcome over 28,051 ticks. Only the player's height differed, by at most 0.00000047 world units on three ticks. Build identifiers include the platform and compiler.

The first Windows route test failed to read a mechanics file while the build was refreshing its assets. After the build finished, the file matched the repository checksum and the route suite passed. A separate hidden-console probe reported one transient window handle. Rerunning with the parent's console, as used by the background launcher, reported zero game window handles across 291 samples of the two runs and the route suite.

Local evidence is under `E:\Roughshod\canyon-transfer\checks\autoplay\floor` in `final-linux.log`, `refresh-checks.log`, `check-systems.log`, `without-console.log` and `cross-platform.log`. The tested Windows launcher wrote `E:\Roughshod\canyon-transfer\autoplay\floor-results\batch-17976981191585439\summary.csv`.

### Earlier encounter-only checks on 19 December 2026

- The stairs recording showed room 4 → 1 → 7 → 1 → 7, repeating until manual takeover. A windowless check from the equivalent Linux stairs fixture reached 4 → 1 → 7 → 1 → 5 → 6, cleared 6 and continued to 9.
- A fresh seed 715 started in room 1, visited 7 once and continued through 1 → 5 → 3 → 4 → 1 → 2 → 6 → 9 → 6 → 2 → 8. The player cleared six fights and reported no open route. This is a navigation check. It did not collect the boss reward or descend.
- Linux and Windows headless traces on seeds 72, 73 and 715 agreed on inputs, damage, health and outcomes over 18,608 ticks. The maximum difference in recorded player height was 0.00000048 world units on 715. Windows produced identical 715 traces with 35% and 75% CPU targets. The Windows launcher result is in `E:\Roughshod\canyon-transfer\autoplay\results\batch-17976964104630175\summary.csv`.
- Linux ran with display variables unset. A system call trace of seeds 72–74 found no graphics, audio or input device opens, socket connections or additional worker threads. Windows process sampling detected no main window. An exported profile reloaded with equal resolved settings.
- The separate graphical control test passed including recording, manual takeover, range changes, a same-seed floor rebuild and all 2,657 ticks of seed 72 replayed with keyboard and mouse events. Two legacy input checks (`--keyboard-only` and `--flight-only`) still fail on minimap and flying-body selection. Both assertions also failed when retested with the earlier Game.cpp input implementation adapted to the current method signatures. These broader checks remain open.

## Try A01

From the repository root on Linux, run `./build/deathward --short-dev --canyon-expedition --seed 72 --autoplay`. On Windows use the matching `deathward.exe` with the same arguments. A command-line autoplay launch gets a fresh short-development session unless you explicitly supply `--save PATH`. Use a separate copy of a checkpoint for experiments. A resumed expedition starts paused. Press Esc to resume.

| Key | Action during play |
|---|---|
| G | Start or take back control. A movement, combat or interaction command also takes over. |
| 1 | Freeze or resume the bot and simulation. Esc still opens the regular game menu. |
| 2 | Advance one decision interval and freeze again. Travel uses seven ticks. Combat uses the chosen profile. |
| 3 | Toggle the decision panel and virtual aiming reticle. |
| 4 | Start or stop recording manual play while the bot is off. |

The [controller](../src/autoplay/Controller.cpp) chooses an open trail, keeps distance from threats and steadies its aim when safe. The [adapter](../src/autoplay/Session.cpp) uses native paths as waypoints and converts decisions to [WASD, a screen cursor, right mouse and Space](../src/core/PlayerControls.hpp). The game resolves camera-relative movement, mouse rays, HUD blocking and shooting through the ordinary input code. Autoplay never sends click-to-walk, passage, teleport or world-space firing commands. It leaves the desktop pointer alone.

In single-encounter mode it stops at the first encounter clear, death, blocked route, required interaction or time limit. Press G to try another encounter. Game Tuning changes invalidate the current decision and start a new measurement segment. A rebuilt floor drops the previous route. The CSV beside the save in `autoplay/` records inputs, observed counts, player position, health, shots, net health loss per tick, damage dealt and the stop reason. Use manual recordings for WASD and right mouse only. They do not capture every other control or menu action.

A01 checks viewport bounds, the minimap, shot clearance and game picking. It does not model every visual obstruction or human reaction. The seven-tick decision interval is provisional. The bot can still stall on local obstacles or bosses with special objectives.

The first useful question is whether changing ordinary enemy health makes the opening floor more survivable, which encounters account for the difference and how the effect varies with player skill. Every finding should lead back to a run we can watch.

## What we are building

One local C++ controller plays the real expedition through ordinary controls. Watch it in short development, pause it, take over, or run the same controller without graphics. No LLM, training service, network or GPU inference is required.

I interpret MAS as a population of simulated players. Each agent plays its own single-player expedition. Separate **skill** (reaction delay, accuracy, attention and timing errors) from **style** (risk, exploration, spending and saving resources). Vary them independently so we can tell whether a change penalizes slow reactions or a particular strategy. The game continues to control the enemies.

Start with generated canyon expeditions. Hub automation, story conversations and automatic changes to shipping balance are outside the first delivery.

## Adaptability is required from A01

The same player profile must work across changing levels and game builds. Keep three small boundaries in C++ from the first playable fight.

1. **Game observations.** One adapter translates the current game into visible cues, remembered places and available actions with their targets and visible costs. It owns the mapping from Roughshod data to player knowledge.
2. **Player decisions.** The controller receives observations, memory, a profile and its own random stream. It chooses intentions such as approaching an exit or dodging a visible projectile. Keep this code independent of `Game`, `Simulation`, the renderer, seed values, room numbers, model names and individual enemy IDs.
3. **Game commands.** One adapter translates intentions into the current player controls. Recheck that the target still exists and the action is legal before issuing it. Both visible and batch play use these same adapters.

| What changes | Expected response |
|---|---|
| Room shapes, counts, elevations, bridges or exit positions | Discover connections as they become visible. Discard paths and stale targets on a floor rebuild, even if the seed and room numbers stay the same. Replan locally when a known passage changes. |
| Player speed, range, weapon cadence or upgrades | Refresh player-observable capabilities during play. Estimate unfamiliar behavior from observed results. Keep balance values in the game's existing systems. |
| A reskinned enemy or a new enemy using familiar attacks | React to visible movement, windups and projectiles. A new combination of familiar cues should require no change to the decision code. |
| Camera, HUD or control changes | Update the affected adapter and check it against the playable game. Avoid screen coordinates and asset names in decision rules. |
| A new mechanic, such as a ferry that charges a fare | Expose the visible offer, destination information and cost. Reuse existing travel and spending decisions where possible. Add a new decision only when the mechanic needs one. |

If an unfamiliar interaction is optional, record the gap and continue with known actions. If it blocks progress, end with an unsupported-mechanic result and a replay. Flag affected trials in the report, including wins, so missing bot support cannot silently skew balance conclusions.

**Regression check for each gameplay change.** Run a small group of known cases plus previously unseen generated layouts with the same controller. Include a live tuning change, a same-seed rebuild and a changed appearance with identical cues. Verify that old inputs are released, new paths are discovered and equivalent observations yield equivalent decisions given the same memory and behavior seed. Track stalls, unsupported interactions and rejected commands separately from combat outcomes.

**Keep comparisons reproducible.** Record the game build, content, observation and command formats, controller version and profile for each trial. A mid-run tuning change or rebuild starts a new measurement segment and disqualifies that run from fixed-preset comparisons. When the game changes, rerun the baseline alongside the candidate. Keep older results labeled by version and report incompatible replays explicitly.

## What the repository already gives us

| Existing code | How to use it |
|---|---|
| [Player commands](../src/combat/Simulation.hpp), [Game](../src/core/Game.cpp) and [simulation](../src/combat/Simulation.cpp) | Keep the 60 Hz game clock, normal damage, aim, movement, cooldowns and transitions. Some menu actions and floor changes live above `Simulation::step`. Share their handling between visible and batch play. |
| [Atlas](../src/core/CanyonMap.hpp), [navigation](../src/combat/Navigation.cpp), [crossings](../src/world/CanyonCrossing.hpp) and [canoes](../src/combat/CanoeTravel.cpp) | Reuse discovery, routing, collision, one-way and boarding rules. The atlas already routes through known cleared rooms. Choosing which unknown exit to try is a new decision. |
| [Canyon completion](../tests/canyon_completion_checks.hpp), [combat](../tests/canyon_test_combat.hpp) and [routing tests](../tests/canyon_test_route.hpp) | Reuse fixtures, replay ideas and navigation regression cases. These tests can inspect the graph, simulate alternative futures and retry a fight on copies. One opening has a fixed route. Keep them as feasibility checks. |
| [Pacing trials](../scripts/measure-expedition-pacing.cpp) | Useful timing breakdown. The controller enables invulnerability, so its completion rates cannot measure difficulty. |
| [Tuning exports](../src/overrides/OverrideProfile.hpp), [run summaries](../src/world/Campaign.hpp) and [damage handling](../src/combat/Enemies.cpp) | Load actual Game Tuning exports. Extend measurement at the point where damage resolves. Keep attempted damage, actual health lost, healing and spending distinct. |

## Rules for credible play

1. **Observe.** Give the controller a read-only, filtered view of the player, visible threats, telegraphs, obstacles, loot, available interactions, menus and remembered discoveries. Keep the seed, hidden rooms, enemy intentions, internal timers, future loot and RNG state outside the controller. Use camera bounds, elevation and visibility rules. Check against real game views. World data alone does not establish that a human could see a cue.
2. **Choose a goal.** Use a small state machine for exploration, combat, recovery, shopping, rewards and descent. Within each state, score available actions by danger, distance, resources, expected benefit and style. Keep a goal until meaningful new evidence justifies switching.
3. **Navigate.** Build a graph incrementally from observed exits and known connections. Track elevation and direction so a bridge and the trail below remain separate. Use shortest paths through known areas, then approach an unexplored exit. A visible canoe may lead somewhere unknown. Replan when gates close, keys are spent, obstacles break or terrain is regenerated. Detect loops and lack of progress, try another approach, then record the blockage.
4. **Fight.** Score standing still, eight camera-relative movement directions, firing and legal dodges. Estimate short-term danger from observed projectile motion, enemy approach, cover, fire, escape space and visible windups. Use current weapon range and cadence. No future simulation, enemy AI state or retries. Later add special behaviors for visible weak points, shields and supplied explosives.
5. **Act.** Simulate WASD movement, mouse aiming, right-button fire, Space for dodge, E to interact and Q for dynamite. Maintain held buttons and single presses. Use ordinary interactions at doors, rewards, shops and exits. No direct state edits, debug travel, free items or invulnerability. Separate any future bot random stream from the game's. Decision delays use simulated time, independent of rendering speed.

## Running and reviewing a player

- **Watch** runs inside the existing short-development expedition. Start with a toggle, pause, single decision step and handoff. Offer the same optional local recording during manual play so we can compare the first bot with real play early. Flag any run with manual intervention and exclude it from unattended comparisons.
- **Batch** runs the same C++ controller and gameplay code without drawing or sound. Advance fixed ticks as quickly as the CPU allows. Check correctness with one worker first, then use a bounded pool of independent local processes. Assign seeds by trial ID so scheduling cannot change the results.
- **Compare** keeps the player profile separate from the game's override file. Save editable skill and style settings, a list of world seeds, repeat count, preset paths and limits in a versioned experiment file. Export CSV summaries and a local HTML report. Drill down from a suspicious room to the exact replay, including the bot's last goal and the threats it perceived.

## Playable deliveries

| Step | What you can try | Evidence before moving on |
|---|---|---|
| **A01 — Watch one fight** | Toggle Autoplay in short development at the current expedition entrance. Watch it pick a visible route, enter a hostile room, move, fire and dodge. Stop on clear or death. Show the current goal and reason in an optional overlay. Take control immediately. | Try the stairs checkpoint, fresh seeds 42 and 72 and an unseen layout. Apply a weapon change and rebuild the same seed at another room size without restarting. Verify adaptation, handoff and unchanged manual play. Record observations, actions, hits and outcome. |
| **A02 — Explore changing layouts** | Let it explore beyond the first fight, collect health and keys, backtrack and find the boss route. Change room count, size, river and population in Game Tuning and repeat. | Test overlapping decks, stairs, one-way drops, sealed exits, locked passages, broken cover and a canoe to an unseen landing. Changing hidden contents must leave decisions identical until the change becomes observable. Save a trace for every navigation failure. |
| **A03 — Finish a real floor** | Watch it choose upgrades, spend coins, use items and dynamite, fight the boss, take the reward and descend. | Replay both a win and a death from normal starts. Check menu pauses, reward collection and the next floor. Report unsupported encounters and stalls separately. A bot need not win every run. |
| **A04 — Run the same player in bulk** | Run an unattended local batch and open any selected run in the main game. | Share start settings, input processing, camera-based perception, transitions and fixed ticks. Compare visible and headless observations, commands and gameplay state at checkpoints on the same build. Check different render rates and worker counts. Measure throughput before promising batch sizes. |
| **A05 — Compare player populations** | Pick two exported presets, recurring and unseen seeds, player profiles and repeats. Inspect a local report with links to representative replays. | An identical-preset control must reproduce outcomes. A deliberate single-setting change must appear in the intended mechanics. Publish all failures and uncertainty per profile, including seeds where the result reverses. |
| **A06 — Extend and calibrate** | Run entire expeditions with persistent builds, later bosses and new mechanics. Compare the profiles with voluntary local human play traces. | Compare room time, damage, aim, dodge timing, resource use and paths on held-out runs. Label uncalibrated profiles as synthetic. Recheck after changes to visibility, controls, terrain or enemies. |

## First balance experiment

- **A** uses the current exported settings. **B** changes only Ordinary enemy health to 90% of its baseline. This is a proposed sensitivity test. Keep both files separate from the user's defaults.
- Start with 20 floor seeds × 3 skill profiles × 2 behavior seeds × 2 presets = **240 attempts**. Hold style constant for this comparison. Pair the same world, starting state and behavior seed across A and B. Freeze the controller version. Check initial layout and population equality for this combat-only edit. Let decisions diverge naturally after the change.
- Count clears, deaths, timeouts, navigation stalls, unsupported mechanics and technical failures against all starts. For each room report entries, damage per entry in half-hearts, deaths per entry, combat time, travel time and resources. Show how many players reached the boss alongside boss results. Keep early deaths visible when comparing clear times.
- Report paired differences by skill, sample counts and uncertainty grouped by world seed. Treat the first batch as a pilot. Expand across unseen layouts before drawing conclusions. A concentration of navigation failures calls for a replay and diagnosis before adjusting combat.
- Store build and content identifiers, resolved preset, world and behavior seeds, camera settings, controller profile, tick-stamped commands, menu choices and state checks. Replay from the original start and flag the first divergence. Keep compact results for every trial, detailed traces for selected cases and failures, and no routine video captures. Use isolated saves and a configurable output directory on E: where available.

**First review decision.** Watch A01 with the overlay off, then turn it on to explain a bad decision. Judge whether the agent reacts to the same things a player could see and makes plausible mistakes. That is the earliest point to correct the player model before scaling it up.
