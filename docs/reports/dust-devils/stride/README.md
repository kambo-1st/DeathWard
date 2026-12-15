# Running and dodging across the rivers

[Compare 15 consecutive frames](compare.html) · [Check all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

Open `E:\Roughshod\canyon-transfer\stride` on Windows. The launchers use one game executable and make a private copy of each checkpoint. Press **Esc** to continue.

| Windows | Linux site | What to try |
| --- | --- | --- |
| Play River.cmd | `ford` | On the interior river, walk onto the bridge beside the wagon. Stand still facing along the span and press Space. |
| Play Boundary.cmd | `inlet` | Approach from the waterfall. Hold a movement key and press Space as you step off the boards. |
| Play Shore.cmd | `shore` | Approach the boundary bridge from the opposite bank. Run diagonally or fire sideways while crossing. |
| Play Camp.cmd | `camp` | Touch the entrance fire. |
| Play Fireplaces.cmd | `fires` | Take a hit from a lit fireplace. Extinguish it and return to the same spot. |

On Linux run `python3 scripts/canyon-review.py --root build/stride --site ford` from the repository. Substitute a site from the table. The other checkpoints include the travelling, combat and layout examples in the [Planks review](../planks/README.md). Keep each executable with its matching saves.

## What changed

The [previous survey](../planks/README.md#measurements) moved the models at a fixed speed of 5 along each bridge. It missed the transition from idle into a run and the brief interval when both boots leave the boards. On those airborne frames the renderer dropped the character by the full 0.123 world units of the bridge height.

The [support calculation](../../../../src/render/CanyonFooting.hpp) now starts easing the stance onto the bridge one world unit from the end. A leading boot can still take weight first. The last 0.03 units by the board edge have full toe support. During a dodge the character carries the height of the deck through the air. The [player renderer](../../../../src/render/PlayerModel.cpp) uses the existing dodge state. The animation clips, input, travel, cooldown, collision plane, river generation and [Dust Devils board profile](../planks/source.txt) stay the same.

## Measurements

The [controller check](../../../../tests/canyon_actor_checks.hpp) starts a separate simulation copy for each direction, river and move. It steps the game at 60 Hz with seven input sequences. These cover straight and diagonal runs, sideways fire, slides onto, along and off the span, and a dodge initiated from rest. Sampling ends one unit beyond the opposite bank. The approach is clear of enemies. The test drives simulation inputs directly, so it does not exercise physical keyboard events.

| Measurement across both rivers | [Planks on Linux](baseline.txt) | [Stride on Linux](linux.txt) and [Windows](win.txt) |
| --- | ---: | ---: |
| Poses across 28 crossings | 3,840 | 3,840 |
| Largest missing support height in 12 airborne samples | 0.123 | <0.000001 |
| Largest change in render offset per tick during a run, diagonal or strafe | 0.065044 | 0.045677 |
| Deepest measured penetration of a fitted board | 0.007209 | <0.000003 |
| Largest difference from the expected dodge displacement per sampled tick | <0.000004 | <0.000004 |

The contact check casts rays against the fitted triangles. The airborne check independently measures the lowest vertex of the animated model before the bridge adjustment. The 0.05 running limit excludes the intentional pose change into a slide. On the earlier fixed-speed survey the largest player offset change rose from 0.041979 to 0.045383, still within that limit. The pursuer's fell from 0.033424 to 0.021139.

## Visual evidence

The [capture routine](../../../../tests/canyon_site_checks.hpp) loads the matching saves, starts one unit from the bridge and draws every step through the animation blend. The viewer contains unscaled 192 × 176 crops from 1280 × 800 gameplay. It shows the two running starts and the two standing dodges. The other movements have numerical coverage. The before-and-after view uses Linux. The platform view compares the new Linux and Windows builds.

The [pixel and state check](pixels.txt) found identical [positions and dodge clocks](positions.txt) in all 60 matched samples. In the Linux comparison 32 frames had changes above 12 colour levels. All such pixels were inside the character and shadow crop after excluding the FPS counter. The test does not require identical lighting across graphics drivers. Review the first step, midair pose and touchdown at normal speed before accepting the feel.

## Desktop checks

The [Linux](linux.txt) and [Windows](win.txt) builds each passed 20 tests. Three full campaigns replayed 18 floors and 128 fights on each platform. Floor exits and campaign summaries matched Planks. Both builds reopened all five combat saves. The Windows game and both test programs passed custom Defender scans. The initial Linux compile was interrupted and resumed after the compiler processes exited.

The browser check covered 120 frame pairs at each of 390 and 1290 pixels, the slider, playback and pause. A first attempt to read local image pixels through the browser canvas was rejected by the browser's origin rules. The check used visible screenshots instead. The verifier checks the lossless WebP sheets against the original pixels separately.

The [map audit](atlas-before.txt) records an open issue separate from the character. It samples the same nine river layouts and four sizes as the river travel test, with the bridge room active. Edge gaps are pixels at 1586 × 992. A negative gap means clipping. The numbered export uses the rightmost 310 pixels for its legend. Alpha is 0 for fog, 255 for revealed terrain and −1 for an offscreen point. The existing map framing and room-centred fog miss parts of the boundary span. This build retains that behaviour.

## Reproduce

Use the matching game and tests in a graphical session. Use a separate directory for each build. For the before frames, compile the capture helper and its command dispatch against the renderer at `38fc08b2`, then use that build's existing `ford.save` and `shore.save`. The two baseline controller measurements came from linking the new test against that previous renderer.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/stride.XXXXXXXX)
build/deathward_gds_tests --canyon-ford "$out/sites"
build/deathward_gds_tests --canyon-stride "$out/sites" "$out/new" >"$out/new.log"
ctest --test-dir build -R '^canyon_(river_map|actors|fire_walk|river_stair|river_turn|river_key)$' --output-on-failure
```

Keep the trace beside each image directory with the same name and the extension `.log`. Run `python3 docs/reports/dust-devils/stride/verify.py "$before" "$after" --windows "$windows"` using the respective image directories. Add `--publish` to regenerate the lossless sheets. See [campaign recording and staging](../markers/README.md#generate-matching-saves) for the other playable scenes.
