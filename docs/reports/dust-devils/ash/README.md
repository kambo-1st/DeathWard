# Fire and bone in the canyon

[Compare the seven encounters, two poses and sixteen scale views](compare.html) · [Transfer plan](../../../dust_devils_transfer.md) · [Previous review](../cargo/README.md)

**14 December 2026.** This is a playable review in the main game. The two masked throwers, burning pursuers, five brood variants and summoned bees keep their existing attacks, speed, hit geometry, transformation timing and rewards. The new appearances still need visual approval.

## Play a fight

Start on Linux with

```sh
python3 scripts/canyon-review.py blaze
```

On Windows with the local transfer build, run the same script with `py -3` from the repository. The local Windows build and encounter saves live under `%LOCALAPPDATA%\Roughshod\canyon-transfer`. For a direct PowerShell launch from that build, use

```powershell
$root = Join-Path $env:LOCALAPPDATA 'Roughshod\canyon-transfer'
$session = New-Item -ItemType Directory -Path (Join-Path $root ([guid]::NewGuid().ToString()))
$save = Join-Path $session.FullName 'campaign.save'
Copy-Item (Join-Path $root 'canyon-play-5\floor-2-blaze.save') $save -ErrorAction Stop
& (Join-Path $root 'cmake\Release\deathward.exe') --canyon-expedition --save $save
```

Press **Esc** on the [pause screen](paused.png). The [launcher](../../../../scripts/canyon-review.py) copies the chosen save into its own session. Replace `blaze` with any name in the table. Use `--short-dev` for Game Tuning, `--mute` for silence or `--list` to see all 47 local checkpoints.

| Name | Seed | Floor | Room | Tick in comparison | Where to look |
| --- | ---: | ---: | ---: | ---: | --- |
| [blaze](blaze.png) | 5 | 2 | 2 | 58 | Two burning pursuers approach from the right. |
| [embers](embers.png) | 5 | 2 | 2 | 112 | Look just above and left of the player. The first pursuer has lost its head and its fire. |
| [burst](burst.png) | 5 | 4 | 6 | 90 | The dark mask near the bridge belongs to the three-shot thrower. |
| [dust](dust.png) | 5 | 5 | 8 | 80 | Two pursuers overlap by the cliff. Check whether their coats read in motion. |
| [throw](throw.png) | 10 | 3 | 2 | 838 | The single-shot thrower starts near the lower right edge. The camera crops part of the body. |
| [ink](ink.png) | 42 | 4 | 12 | 356 | Watch the violet swarm above the crates on the left. |
| [swarm](swarm.png) | 42 | 4 | 12 | 1260 | Smoke and explosions hide part of the swarm. |

For a fresh run, use `./build/deathward --canyon-expedition --seed 5 --short-dev`. The current Game Tuning window handles settings and export. The visual changes add no new gameplay settings.

## What to judge

* **Throwing gesture.** The two [Western Frontier suits](../../../../assets/enemies/western/README.md) wear the existing cattle skull attached to the neck. A [bone from the Western pack](../../../../assets/props/actor-models/README.md) follows the raised right hand during windup and disappears on release. The standing and raised poses in the gallery use a controlled camera. The two [first windups](throw.txt) occur in real campaign fights. The aim guide is hidden by default. Both throwers produced zero guide pixels with helpers off and 349 each with helpers on in the test view.
* **Flames and transformations.** The existing Black Creek campfire flame and ember particles follow the moving collar. The transformed actor uses the matching cropped coat and stops emitting fire. The five brood variants share two coats and use different tints. They lose the old procedural head ornaments. Check that the variants are distinct enough during a fight.
* **Summons.** The eight colours use Roughshod’s [animated Polyperfect bumblebee](../../../../assets/animals/README.md). The existing Western packs lack a corresponding animated insect. Only two of these variants occurred in these seven expeditions. The other six have controlled pose and size checks.

## Coverage

The [count by identity](cast.tsv) and [individual observations](samples.tsv) match on Linux and Windows. Each enemy ID and form counts once per fight, including spawned children and boss parts. The seven seeds cover 41 floors, 497 visits and 294 fights.

| Change from the previous review | Observations |
| --- | ---: |
| Single and triple throwers | 19 + 6 |
| Burning pursuers and their transformed bodies | 14 + 9 |
| Five brood variants | 11 |
| Ordinary and violet summons | 18 + 8 |
| **Changed appearances** | **85** |
| Existing campfires newly counted by the audit | 7 |

The count with ready models rose from 1,252 to **1,344 of 1,599**. Seven ordinary fires already used a separate environment renderer. Three other fires rode rail carts and still use the procedural path. The remaining 255 observations span 69 identities, led by 13 splitting bodies, 11 returning bodies and 10 clots. These figures describe the observed routes only.

[Linux](linux-replays.txt) and [Windows](windows-replays.txt) campaign summaries match the earlier cargo run byte for byte on each platform. The audit checks model readiness separately from the rendered screenshots. It cannot establish that an actor was visible at every instant.

## Matched views and limits

The [source capture script](../../../../scripts/canyon-actors-reference.mjs) uses Dust Devils at `ffc1a9f`. The gallery reuses identical reference images for each role. The combat slider compares the previous and current Roughshod builds at matched inputs and ticks. Only the scale pairs compare against Dust Devils.

* Both masked actors match the ranged reference height of 2.31468335 within 0.00001 world units. Their eight-view projected areas are 60.71% and 63.03% of that reference. The slimmer silhouettes retain Roughshod proportions. The pursuers measure 2.01293 high and occupy 71.18% or 81.07% of the ordinary reference area.
* The summoned bees use projected area scaled by squared radius. The measured areas are 99.96%, 169.25%, 81.04% and 144.09% for targets of 100%, 169%, 81% and 144%. The sixteen new sunlit contrast measurements differ by at most 2.1/255 on Linux and 1.6/255 on Windows at the reported precision. Shadow, crowd and smoke readability still need review.
* The full tables cover 47 views on [Linux](linux-metrics.md) and [Windows](windows-metrics.md). [All 31 earlier views](previous-actors.txt) matched their pre-change colour captures outside the FPS counter, masks and turn comparisons on each platform. In [26 gameplay frames](desktop-pixels.txt) the largest mean absolute RGB difference between desktops was 0.307728/255. Individual pixels differ more.
* The [cliff regression](cliffs.txt) repeated 18 matched views and 11 geometry comparisons. Minimum rock-mask overlap was 99.990568%. Maximum vertex distance was 0.00001666 world units. [Inspect the cliff comparison](../cliffs/compare.html).

## Verification

The complete reruns passed [57 selected Linux tests](linux-final.txt) and [47 selected Windows tests](windows-final.txt). These focused suites do not include the [known road and river failures](../critters/baseline.txt) or the [earlier expedition failures](../expedition/baseline.txt).

* The [actor checks](../../../../tests/canyon_actor_checks.hpp) exercise 912 additional poses including raised hands, release, fire attachment, transformation and visibility bounds. [Linux results](linux-actors.txt) · [Windows results](windows-actors.txt) · [Particle renders](particles.txt) · [Pose cache](pose-cache.txt).
* All nine selected saves opened in the actual game and retained their bytes on [Linux](linux-resume.txt) and [Windows](windows-resume.txt). The [launcher test](launcher.txt) checked fresh copies, invalid names and a boss with Game Tuning. The [snapshot schema](schema.txt) remains at 236 records and 2,457 fields. The [gallery check](gallery.txt) opened and decoded all 25 pairs.
* The initial desktop suites both failed the old particle test. [The same assertion failed on the pre-transfer core](impact.txt). The test stopped at tick 21 while the shot reached the wall at tick 38. It also omitted one random draw used by the existing flight model. The corrected test independently accounts for the draw and checks that one outward wood burst occurs at contact. No production timing or random stream changed.
* A temporary preview executable linked a stale map object after the renderer layout changed and crashed. Recompiling the dependent objects fixed the preview. After two commands were interrupted, the final three Linux application resumes ran separately and the native cliff capture ran again from the start. Across [49 native files](cliff-repeat.txt), the only change was one colour channel by one level in a single pixel in the east view of seed 255. Both runs gave the same reported cliff measurements.

## Reproduce

Use the repository root and an already configured Linux build. The reference capture expects the adjacent Dust Devils checkout with Playwright available. Review saves are generated outputs. Run in a fresh build directory or preserve existing review captures first.

```bash
cmake --build build --parallel 6 --target deathward deathward_gds_tests deathward_particle_tests
build/deathward_gds_tests --canyon-actors build/ash-cast &&
node scripts/canyon-actors-reference.mjs build/ash-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/ash-cast
for seed in 5 10 42 13 3 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
python3 scripts/canyon-cast-audit.py build/ash-audit build/canyon-play-{5,10,42,13,3,2,879}.log
python3 scripts/canyon-review.py --list
```
