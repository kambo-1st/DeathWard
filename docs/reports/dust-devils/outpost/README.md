# Hives, hawks and runners

14 December 2026 · [Transfer decisions](../../../dust_devils_transfer.md) · [Ten review steps](../review.html) · [Interactive comparison](compare.html) · [Play instructions](../../../short_development_mode.md#hives-hawks-and-runners)

**Zero new meshes.** The canyon now assigns existing pack models to all 47 direct spawns that previously drew procedural bodies. It also gives the parent-controlled cargo bee the existing bee rig and load. The work changes presentation in the main game. The combat controllers, balance, generation, save format and editor settings are unchanged. The new rig fits, attachment offsets and tints are renderer data. No new player settings were introduced.

## Play it

On this Windows machine, open `%LOCALAPPDATA%\Roughshod\canyon-transfer\outpost` and double-click **Play Canyon.cmd**. It starts `cmake\Release\deathward.exe` with the canyon expedition, seed 42, development tools and a separate `review.save`. The previous build is one directory higher. A minimized test using a private save opened the expedition and exited normally.

On Linux, use `./build/deathward --canyon-expedition --seed 42 --short-dev`. For a live fight, run `python3 scripts/canyon-review.py tether --short-dev` and press **Esc**. The launcher makes a private copy. [All 292 keys](launches.txt) match between platforms.

| Key | What to check in motion |
| --- | --- |
| `tether` | Follow the links as the bird separates from the handler. They overlap in the earlier `falconer` frame. |
| `hive` | Watch the keeper turn with the load beside the spider. |
| `bullrush` | Check whether the buffalo reads clearly against the projectile effects. |
| `snowbound` | Follow the jumping hare back to its shadow. |
| `upheaval` | Compare the rising stone with `slate`. The resting stack blends into nearby scenery. |
| `tilt` | Check the mask at close range. The brush partly covers it in `ivorymask`. |

The [Linux](linux-resume.txt) and [Windows](windows-resume.txt) applications each resumed eight saved fights, four with Game Tuning and four in ordinary play. All original saves stayed unchanged. **Human visual approval remains open**, especially the bird, the resting stone and silhouettes in crowds.

## Coverage

The [before](catalog-before.tsv) and [after](catalog.tsv) audits request each of 225 definitions on a fresh copy of the real expedition. They compare the actual spawned identity, selection, radius, motion, attack and flight properties. Only 47 selections changed. All 219 direct spawns have a model. A rendered fight supplies a stronger test than a successful factory request, so the two counts are separate.

| Sample | Floors | Observations | Procedural before | Procedural now |
| --- | ---: | ---: | ---: | ---: |
| [Seeds 1–64](initial-seeds.tsv) · [roster](initial-roster.tsv) | 385 | 11,330 | 49 | 0 |
| [Seeds 65–128](fresh-seeds.tsv) · [roster](fresh-roster.tsv) | 390 | 11,543 | 45 | 0 |
| [17 selected campaigns](campaigns.txt) · [rendered selections](samples.tsv) | 103 | 4,106 | See the earlier [nine campaigns](../riders/README.md) | 0 |

All 22,873 initial records retained the same seed, floor, room, entity and identity. The two sets of six rail yard traces also matched the earlier survey exactly ([first](initial-tracks.tsv), [second](fresh-tracks.tsv)). The campaigns included 165 distinct identities and 169 [identity and model combinations](cast.tsv), including mid-fight births. This is measured coverage of the sampled states. Other transformations and combinations can still require review.

Six records cannot be requested independently. The returning cart, decoy and two quarry companions already appeared with models in the campaigns. The flying carrier variant uses the existing bumblebee and attachment when spawned by its parent. The linked head controller supplies the neck points. They drive the visible tether and its bounds without a standalone neck actor.

## Visual evidence

[Compare the 20 battle pairs and 48 reference pairs](compare.html). Battle frames use the same commands and combat tick before and after the change. The earlier renderer came from `73a40aaa` with capture hooks. The [save comparison](save-digests.txt) checks every byte of the inner state except the build fingerprint, omitting the outer checksum. [Scene markers](scenes.txt) include the previous 26 views. Each earlier image reconstructs exactly by layering its stored differences over the new frame.

The scale images use the actual Dust Devils renderer from the sibling project, with the same camera, actor location and reference role. A pursuit or ranged reference sets the scale. The models and poses are Roughshod’s. The gallery shares identical donor frames after byte comparison. The [viewer tests](gallery.txt) exercised all 68 pairs at 1280 × 800 and 390 × 844. The [playtest page checks](review-checks.txt) covered the same window sizes, all ten sections, local links, navigation, typed notes and JSON download.

- All 186 measurements passed on [Linux](actors.md) and [Windows](windows-actors.md). The previous 138 rows on each platform remain byte-identical to their prior results.
- Of the 48 additional views, 21 compare upright height and sole position within 0.00005 world units. The other 27 use projected area over eight headings with the existing radius adjustment. Maximum relative area error was under 0.43%. Largest displayed contrast differences were 0.8 on Linux and 1.9 on Windows.
- [Linux](linux-actors.txt) and [Windows](windows-actors.txt) exercised 47 assignments over 3,008 poses. Tests cover visibility, attached gear, tether and lift. Separate checks cover the carrier, pose reuse, shadows, helpers and [particles](linux-graphics.txt).
- The [cliff measurements](cliffs.txt) remain byte-identical to the [earlier comparison](../plants/cliffs.txt). The underlying pixel differences from Dust Devils remain visible in those measurements. The [camp and dust](linux-captures.txt) checks passed and their two numerical traces matched Windows.

Two early captures reused `ochre` and `shale` from existing tests. The capture code and metrics now reject duplicate names. A fresh capture on both platforms used `ochre-runner` and `shale-stack`. All 48 repeated Linux images matched outside the live FPS display. Masks and turn sheets matched exactly. An earlier private test linked a stale renderer object, and the first diagnostic driver lacked an assets directory. Both were rebuilt with matching inputs. Focused checks also caught a missing attachment joint and a wheel contact error. The final runs above include the corrections.

## Wider campaign checks

The [28 Linux tests](linux-suite.txt) and [28 Windows tests](windows-suite.txt) passed. The 17 successful campaigns each recorded and replayed the same 103 floors, 1,253 public room visits and 740 fights per platform. All campaign and actor summaries agree across platforms. The selection includes eight new routes chosen to show specific characters. It is unsuitable for estimating general win rate.

The [separate 41-seed Linux search](wider-runs.tsv) had 10 successful replays, nine player deaths and 22 combat timeouts. It overlaps the selected campaigns. The before and after runs agree for all 41 seeds, including their recorded floors and failure messages.

**Every timed-out room cleared with different inputs.** At the time limit, the diagnostic copies the simulation, tries a selected input pattern, then plays its recorded steps on a second copy of the same state. Both must end in the original room with a living player, no invincibility, zero threats and an open passage. The [22 results](recovery.tsv) took 68,627 additional ticks in total. Seed 9, floor 3, room 5 took the longest at 14,410. The extra time and input choices are specific to this diagnostic. The original controller still times out and the original failures remain recorded. These checks cover individual rooms.

A [Linux continuation test](continuations.tsv) then used each recorded detour once on the original input tape. The normal player controller resumed after that fight. Eleven expeditions finished and passed full replay, covering another 70 floors, 501 fights and 850 visits. Six ended in later defeats. Five reached the test limit in a different fight.

| Seed | Original floor and room | Later floor and room |
| --- | --- | --- |
| 9 | 3 / 5 | 3 / 6 |
| 12 | 4 / 8 | 6 / 6 |
| 26 | 2 / 7 | 3 / 7 |
| 94 | 2 / 6 | 3 / 5 |
| 124 | 2 / 2 | 2 / 6 |

The [follow-up inputs](follow.tsv) cleared all five later fights. Seed 26 also needed a third change in room 8. Each sequence was replayed on an independent copy. In the [five continued campaigns](follow-results.tsv), seeds 12, 94 and 124 passed full replay. Seeds 9 and 26 ended in later defeats.

| Linux test stage | Full replays so far | Defeats so far | Runs stopped by the combat limit |
| --- | ---: | ---: | ---: |
| Original inputs | 10 | 9 | 22 |
| One detour per timeout seed | 21 | 15 | 5 |
| Including the later detours | 24 | 17 | 0 |

All three rows refer to the same 41 seeds. These tests establish that the 28 fights where the bot ran out of time can be cleared from those exact states. The original automated player's results remain unchanged. No difficulty settings, starting items or enemy rules changed. The 14 additional full replays are Linux diagnostics. Keep them separate from the 17 matched cross-platform campaigns. Human difficulty review is open.

## Reproduce

From the repository root with the matching Linux Makefile build, the [catalog script](catalog.sh) links the [factory probe](catalog.cpp) against the test objects. The [recovery script](recover.sh) builds a temporary copy of the test driver with the [diagnostic](recovery.inc) and [selected input patterns](styles.tsv). By default the untouched test path must still produce its original timeout. With `--continue` the diagnostic verifies the same detour against the original result, adds it to the tape once and records the eventual outcome. With `--follow` it reproduces the remaining five runs using the recorded input patterns. The extra ticks, starting and ending health, room and floor of each detour must match. The driver accepts the alternate route only after both copies pass. Neither script edits production sources.

```sh
out=docs/reports/dust-devils/outpost
bash "$out/catalog.sh" | cmp - "$out/catalog.tsv"
bash "$out/recover.sh" | cmp - "$out/recovery.tsv"
bash "$out/recover.sh" --continue | cmp - "$out/continuations.tsv"
bash "$out/recover.sh" --follow | cmp - "$out/follow-results.tsv"
build/deathward_gds_tests --canyon-actors build/recheck-actors
node scripts/canyon-actors-reference.mjs build/recheck-actors ../test-isaac
python3 scripts/canyon-actor-metrics.py build/recheck-actors
```
