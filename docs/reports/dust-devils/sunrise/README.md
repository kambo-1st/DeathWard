# Sunrise · canyon light on soil and props

[Dark ground archive and restoration instructions](DARK_GROUND.md)

15 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Twelve scenes](compare.html) · [Ten-decision playtest](../review.html)

On Windows open `E:\Roughshod\canyon-transfer\sunrise\Play Dust.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/sunrise --short-dev --site dust`. Resume with Esc and walk from the bridge toward the camp. The [dust mask](breeze.png) isolates particle coverage on black. The [Ochre preview](../ochre/breeze.png) shows this save in play with the updated soil. Watch how the ground and distant shrubs fade into the sky. Then try `Play Outlaws.cmd` or `--site outlaw`. Check the moving coat against the dark track.

The [four requested Windows launchers](four.txt) start the same main game with private saves. Use **Play Boundary** for the shore, **Play River** for the interior crossing, **Play Camp** for the lit props and **Play Fireplaces** to check contact damage. The prior [Footfall build](../footfall/README.md) remains available.

## What changed

The ground, instanced Western scenery and individual prop meshes used fixed daylight while adjacent rock faces and characters already followed the player's position in the canyon. These three paths now use the same source sunlight, sky, warm side light, dielectric response and distance fog as the walls. The source is Dust Devils `ffc1a9f`, including `main.js` earth and mesh materials. Roughshod keeps the soil texture, base colours, wagon tracks, bank detail, shadow sampling and gameplay fire lights. The character material, water, map survey, primitive overlays and other game modes keep their own paths. No new tuning fields or gameplay rules were added.

## What remains visible

The [slider](compare.html) uses [44 checked crops](images.txt). All twelve scenes have previous Linux, new Linux and new Windows views. The eight camera views also have the source view. The river and fire scenes use Roughshod layouts. See [Linux camera bounds](linux-camera.md) and [Windows camera bounds](win-camera.md).

[Brightness gaps](contrast.tsv) measure the average brightness in the seven pixels around the silhouette minus the average brightness inside it. Positive values mean the actor is darker than its surroundings. Previously captured player masks match the current Linux masks in all eight views. The [calculation](contrast.py) also covers 16 enemy locations and 20 firelight samples. Blank cells have no earlier matched capture in this run.

| Scene | Dust Devils | Footfall Linux | Sunrise Linux | Sunrise Windows |
| --- | ---: | ---: | ---: | ---: |
| Player on low road | 21.17 | 35.61 | 21.59 | 21.87 |
| Player in scrub | 53.58 | 51.24 | 28.56 | 28.89 |
| Outlaw on track | 32.63 | | −2.30 | −1.99 |
| Outlaw in clearing | 34.17 | | −4.14 | −3.73 |
| Bee on track | 58.74 | | 17.88 | 18.26 |

The low road is closer to the source. In the scrub the player stands out less. The hat is distinct on the track, but the coat blends into the soil. Check actor and soil brightness separately, including the shadow response, before changing either. Repeat the wider [186-view comparison](../lighting/README.md) after addressing visibility. Those earlier counts describe a different lighting setup. Full-scene contrast and visual approval remain open.

## Controlled comparison

The native test draws through the main game's terrain, instanced and individual mesh shaders. The source script runs Dust Devils' earth material, sky, fog and lens with controlled surface colours. For each material, 25 colours, eight normals, five depths, two views and seven positions give 14,000 facets. Each stage measures 28,392,000 RGB channel samples after excluding a three-pixel border. [All chart results](lighting.tsv) are in 8-bit levels.

| Material | Previous Linux mean before grading | New mean before grading on each desktop | Graded mean Linux / Windows | Graded maximum interior / including edges |
| --- | ---: | ---: | ---: | ---: |
| Ground | 62.524 | 0.0275 | 0.131 / 0.177 | 9 / 15 |
| Instanced scenery | 62.524 | 0.0275 | 0.131 / 0.177 | 9 / 15 |
| Individual props | 61.483 | 0.0275 | 0.131 / 0.177 | 9 / 15 |
| Character control | | 0.0268 | 0.139 / 0.189 | 7 / 22 |

The previous Linux baseline used the Footfall shaders from `2798210b`. All 42 scenery charts exceeded the pre-grade limit. The current maximum interior error before grading is one level per channel in every chart. The mean inside each graded chart is below one level. These checks isolate the lighting calculation. The game adds native materials, shadows, geometry and local lights.

To repeat the controlled checks from the repository root with a built graphics test target and an active display, use a fresh output directory for each run.

```bash
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/daylight.XXXXXX)
build/deathward_gds_tests --canyon-daylight "$out"
node scripts/canyon-light-reference.mjs "$out" ../test-isaac
for surface in ground instances props
do
    python3 scripts/canyon-light-metrics.py "$out" --surface "$surface"
done
actor=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/actor.XXXXXX)
build/deathward_gds_tests --canyon-light "$actor"
node scripts/canyon-light-reference.mjs "$actor" ../test-isaac
python3 scripts/canyon-light-metrics.py "$actor"
```

## Verification

* [Linux](linux.txt) and [Windows](win.txt) each passed the same 23 selected canyon tests, 30 fireplace contact cases, 13 launch checks and campaign record and replay on seeds 42, 38 and 81. These cover 18 floors and 128 fights per desktop. [Linux replay](linux-replay.txt) and [Windows replay](win-replay.txt) matched Footfall at 767 actor observations and the floor summaries. [Build hashes and Windows scan](release.txt) identify this release.
* [Linux cliffs](linux-cliffs.md) and [Windows cliffs](win-cliffs.md) include 36 matched views per desktop plus geometry checks. Rock mask overlap exceeded 99.99% throughout. [River map measurements](atlas.txt) include small differences, mostly over water. The survey captures sample an independent ripple clock.
* [Linux game and editor](linux-gds.txt) and [Windows game and editor](win-gds.txt) cover the visitor, short-development and tuning paths. The current package uses the existing controls and export format.

### Test corrections

[Initial failures](initial.txt) included a late Linux window resize and 458 changed pixels with the Windows boar guides disabled. The resize check now waits up to two seconds while processing desktop events and still requires the exact dimensions. The guide comparison now suppresses the changing FPS display during capture, restores development mode afterwards and logs bounds. The original failure lacked pixel locations, so its cause remains unconfirmed. [Linux](linux-guards.txt) and [Windows](win-guards.txt) produced zero changed pixels with guides off at frames 10 and 35. With guides on the changed area covered the boar.

An early chart run set the haze camera before entering the scene camera. The corrected captures preserved pre-grade pixels. The graded results above use the corrected camera and the script now checks each graded mean. Two interrupted Windows processes, the seed 42 replay and a chart run, were repeated to completion.
