# Lanterns and stone spiders

[Compare the fights and sizes](compare.html) · [Transfer decisions](../../../dust_devils_transfer.md) · [Earlier cast review](../ash/README.md)

## Play a fight

Run this from the repository root with the matching Linux build.

```sh
python3 scripts/canyon-review.py lamp --short-dev
```

Press **Esc**. Look just above and to the right of the player. A stone lights up at the caller's collar and a red beam follows. The beam fires three recorded ticks after this checkpoint. Try `return` next for a close view of the cart or `spurs` to see the spider's warning. Each launch copies the starting save to a private directory. Use **Game Tuning → View** to enable the optional guides. The existing experiment export includes that switch. This change adds no gameplay settings.

On Windows, run from the project with Python 3 and the matching local Windows build.

```powershell
py -3 scripts/canyon-review.py lamp --short-dev --root "$env:LOCALAPPDATA\Roughshod\canyon-transfer"
```

Use `--list` for the [full keys](launches.txt). The table shows the name accepted by the launcher, the displayed floor and room, and the moment in the recorded fight. [All 12 pairs](scenes.txt) use an actual campaign with the same input sequence in both builds. A before picture shows the earlier Roughshod appearance. Only the scale pairs use Dust Devils as the other image.

| Launch name | Seed | Floor | Room | Tick | What to look for |
| --- | ---: | ---: | ---: | ---: | --- |
| [lamp](lamp.png) | 5 | 4 | 8 | 550 | Just above and to the right of the player, a bright stone marks the direction of the incoming beam. Resume to see it fire. |
| [beam](beam.png) | 5 | 4 | 8 | 553 | The same caller three ticks later. The warning stone has disappeared. The red beam can hurt the player. |
| [signal](signal.png) | 10 | 5 | 6 | 1651 | The amber caller, above the player, is about to send out its cart. Look for the flash as it commits to one direction. |
| [outbound](outbound.png) | 10 | 5 | 6 | 583 | The cart crossing the tracks on the left is five frames into a throw. Compare it with the closer view of another throw on its way back. |
| [return](return.png) | 10 | 5 | 6 | 117 | The cart below and to the left of the player is returning to its owner. This is a different throw from Outbound. |
| [husk](husk.png) | 5 | 4 | 2 | 81 | A parent carrying two clay pots moves in from the left. The pots stay with the insect until it splits. |
| [tar](tar.png) | 10 | 4 | 5 | 93 | Look to the left of the player. The purple parent leaves a trail and the player is flashing from damage. |
| [hatch](hatch.png) | 10 | 4 | 5 | 910 | The smaller shooter near the bridge is flashing white. Watch for its diagonal volley and the dark patches on the ground. |
| [pitch](pitch.png) | 5 | 3 | 6 | 452 | A diagonal shooter above the player lights the stones on its back. The ground guides are optional. |
| [spurs](spurs.png) | 5 | 3 | 8 | 1010 | Watch the red spider on the lower right. Four bright stones show the firing axes as it moves. |
| [stride](stride.png) | 5 | 3 | 8 | 33 | The green spider on the left floats over its shadow. The existing controller keeps its body above the ground. |
| [shale](shale.png) | 5 | 3 | 8 | 100 | The pale stone disguises the red spider on the upper left. It has already emerged in this view. |

## What changed

* The signal callers use the cropped Western coat with the [original lantern](../../../../assets/props/actor-models/README.md) at the moving neck joint. Their single, double and four-way attacks show bright stones on the committed lanes. The stones disappear when the beams fire. A quarry cart with a lantern travels on the returning attack's own position and heading. The two cart pictures show different throws in the same encounter.
* A splitting insect carries two Western clay pots. The pots follow the moving back during the slide. The existing controller owns the split and the arrival of the smaller enemies.
* A rock spider starts under an angular stone. On emergence the same stone rides on its back. Coal has a warmer tint. The green hovering spider keeps its controller's 0.8-unit lift. The [existing animated animal rigs](../../../../assets/animals/README.md) are Polyperfect. The Western packs have no matching rigged insects.
* Five shooters now show their launch directions with stones on their backs. Their number and angle come from the active [behavior graphs](../../../../assets/mechanics/behaviors.mechanics). In particular, the eight-way volley stays aligned with the room. One four-way shot bends after launch. The markers light up during windup. The damaging beams and projectiles remain visible with helpers off.

## Coverage

[Counts](cast.tsv) · [Per-fight identities](samples.tsv) · [Comparison](replay-checks.txt) · [Linux replays](linux-replays.txt) · [Windows replays](windows-replays.txt)

Each entity and transformation counts once per fight. The seven sampled campaigns cover 41 floors, 497 visits and 294 fights. Models were ready for **1,430 of 1,599 observations** on each desktop. The 86 additions comprise 25 splitting creatures and their offspring, 23 signal callers and returning carts, 16 directional shooters and 22 other spiders. The remaining 169 observations span 52 procedural identities. Of those, 31 are armoured pursuers and their linked parts. These counts describe the samples. They cannot establish roster coverage or prove that a model was visible at every instant.

## Size and readability

[Linux measurements](linux-metrics.md) · [Windows measurements](windows-metrics.md) · [Desktop comparison](images.txt)

The [capture](../../../../scripts/canyon-actors-reference.mjs) executes the actual Dust Devils source at `ffc1a9f`. Each new comparison uses seed 42, player at (0, 11) and enemy at (3, 8) relative to the crossing. The reference supplies a pursuer or ranged role. Roughshod keeps the native rigs and proportions. Within each role all source captures were byte-identical, so the gallery stores one source image per role. The [metrics](../../../../scripts/canyon-actor-metrics.py) check each view separately, including the floor and projected foot position.

All five lantern views use the original ranged height of 2.31468 units. The standing callers occupy about 63% of the reference area, while the much wider cart occupies about 259%. The cart's existing radius is 1.3. The 13 animal views fit the average silhouette area over eight angles, with the larger ring shooter scaled by the square of its relative radius. The bright sand check measures absolute difference in mean luminance between a body and its seven-pixel surroundings. It does not measure pose readability during motion or in deep shade. The 18 new samples came within 3 levels of source contrast on the 255-point scale on both desktops. The earlier 47 silhouette masks and eight-angle captures were unchanged on Linux. Comparing the 12 campaign and 18 controlled colour images between desktops, the largest mean absolute RGB difference was 0.217 out of 255. Local pixel differences were larger.

**Visual review remains open.** Check the cart against dark ground, the difference between callers before windup, the floating green spider, the colour of the coal and the legibility of the four diagonal shots. The new silhouettes and material treatments are Roughshod adaptations. The 65 controlled camera views do not prove a visual match throughout the game.

## Regression checks

* [The first Linux failures](first-checks.txt) also occur on [the pre-transfer commit](baseline.txt) `e20c8aa9`. Three historical test players let targets wander beyond their reach or circled until their shots missed. They now approach to 3.6 units and stop to aim. The tests still require a live player, no invulnerability and a defeated enemy with the fixture's starting weapon. This is separate from the [main campaign replays](replay-checks.txt).
* The fourth check found a real collision bug. An earlier edit in `6e8b7437` tied a rock spider’s height to an unrelated creature controller. Restoring the [original height calculation](../../../../src/combat/Charging.cpp) changes where a projectile can hit a bouncing rock, including outside the canyon. The [test](../../../../tests/rock_spider_tests.cpp) fires at the body and underneath it at two heights. The lower body can take damage. The high bounce remains intangible. The existing hit radius, movement, damage and immunity threshold stay the same.
* The first attack captures showed lines on the ground with helpers off. The first sketch also followed the old rotating ring instead of the active fixed volley. The current model reads the shot pattern directly from the behavior graph. The final [Linux](linux-actors.txt) and [Windows](windows-actors.txt) guide checks use real rendered pixels, both settings and all five variants. For each of 18 actors, 48 samples check placement, visibility bounds, status changes, attachments and attack directions where applicable. These samples include a buried disguise caught during development. Its resting height now uses the stone mesh bounds.
* The [initial contrast comparison](contrast.txt) caught drift after changes to the surrounding plants and rocks. For example, the orbiting bee model was unchanged but a rock had moved directly behind one wing. The updated material response is limited to the canyon and applied before haze. The reference tests retain their earlier tolerances. An intermediate Windows check missed the existing ground insect threshold by 0.058 on the 255-point scale. Its material now uses the same adjustment as the smaller summons. The final contrast measured 35.3 on Linux and 35.5 on Windows against 34.2 in the source. The old reference captures are historical.
* Several build shells disconnected. The first Windows game launch [crashed during startup](first-launch.txt) with a heap error after logging an invalid shader handle. The Windows object containing the renderer in `main.cpp` was older than the changed renderer layout. The application and its dependent translation units were rebuilt. Check the [actual application resumes](windows-resume.txt) separately from the isolated renderer tests. In a separate build directory, reconfigure and rebuild the full game and tests together before generating new checkpoints.

Both desktop builds passed the 27 selected tests. Seven recorded campaign summaries on each platform matched the previous plant review byte for byte. The original source frames were reused for the unchanged cliff views. The 18 cliff masks retained at least 99.990568% overlap with Dust Devils. The full cliff measurement table matched the previous review. All 61 saves per platform carry the corresponding build identifier. Seven real game launches per desktop verified resume and preserved the original snapshots. The full repository test suite was outside this run.

[Build and save identifiers](builds.txt) · [Visibility checks](visibility.txt) · [Linux suite](linux-suite.txt) · [Windows suite](windows-suite.txt) · [Linux application resumes](linux-resume.txt) · [Cliff measurements](cliffs.txt) · [Gallery controls](gallery.txt)

## Reproduce

Run these commands from the repository root with a configured Linux desktop toolchain. The comparison needs the adjacent Dust Devils checkout, its Three.js and Playwright dependencies and local Chromium. Native captures need a graphics context. Use a fresh build directory or preserve earlier saves with their own executable. The build identifier changes when production source changes.

```bash
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-actors build/dawn-cast &&
node scripts/canyon-actors-reference.mjs build/dawn-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/dawn-cast
for seed in 5 10 42 13 3 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
python3 scripts/canyon-cast-audit.py build/canyon-play-audit build/canyon-play-{5,10,42,13,3,2,879}.log
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-review.py --list
```

The two local sets include checkpoint images and saves from seeds 5, 10, 42 and 879. The other three seeds supplied replay logs only. Running the command above with output directories on all seven seeds also captures their fights. A full key such as `5-4-lamp` disambiguates a repeated name. The screenshots in this report preserve the comparison even when the previous build is unavailable.
