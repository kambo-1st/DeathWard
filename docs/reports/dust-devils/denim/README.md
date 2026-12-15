# Denim · Player visibility on sandstone and timber

[Compare the 21 views](compare.html) · [Full stair encounter](pursuit.png) · [All ten decisions](../review.html)

On Windows open `E:\Roughshod\canyon-transfer\denim\Play Pursuit.cmd` and press Esc. Follow the player as the outlaw crosses the rail. Use **Play Stair.cmd** to turn without a fight and **Play Camp.cmd** to approach the fire. On Linux run `python3 scripts/canyon-review.py --root build/denim --short-dev --site pursuit`. Replace `--site pursuit` with `--landing` or `--site camp` for the other two scenes.

| West stair | Brim · Linux | Denim · Windows |
| --- | --- | --- |
| ![Dust Devils with the four-room cliff](turn-0-source.webp) | ![Grey coat at the rail](turn-0-before.webp) | ![Teal jacket at the rail](turn-0-win.webp) |

## What changed

The [shader](../../../../src/render/CanyonLight.hpp) applies the hero fabric colour from `frontier.js` at `ffc1a9f`, sRGB `#147a7d`, to the 570 triangles that use the jacket and sleeve swatch on the Synty player. The [renderer](../../../../src/render/Renderer.cpp) removes Brim’s 1.60 light multiplier on the rest of the healthy player. The original Western colours still appear on injury and death. Existing enemy adjustments remain. This is a fixed material change with no new setting, save field or asset. The Western proportions, bones, clothing and animations stay in use.

## What the camera shows

[Linux table](linux.tsv) · [Windows table](win.tsv) · [Pixel and replay checks](checks.txt)

Each entry is a mean absolute difference from the original renderer. Smaller values indicate closer agreement. Body is mean brightness on the character. Gap is the brightness of the seven-pixel surround minus body brightness. Edge measures colour separation from nearby scenery in the middle third of the character’s projected height. The before column uses the previous Linux renderer throughout.

| Sample | Measure | Brim | Denim Linux | Denim Windows |
| --- | --- | ---: | ---: | ---: |
| 8 west stair headings | Body | 4.46 | 2.40 | 2.47 |
| | Gap | 9.41 | 6.14 | 6.37 |
| | Edge | 1.79 | 4.01 | 3.88 |
| 5 campfire positions | Body | 1.51 | 0.56 | 0.54 |
| | Gap | 10.42 | 9.94 | 10.09 |
| | Edge | 2.02 | 4.15 | 4.37 |
| 8 route cameras | Body | 2.50 | 1.85 | 1.89 |
| | Gap | 8.28 | 8.24 | 8.39 |
| | Edge | 3.59 | 5.19 | 5.41 |

The jacket gives the player a distinct colour against the dark stair rail. Body brightness follows Dust Devils more closely across all three groups. The edge colour difference grew in every group, and the Windows route gap moved slightly farther from the reference. The source hero has a wide striped garment and trailing red scarf. The narrower Synty jacket shows more uninterrupted blue. The camp also has different ground, foliage and props. Exact visual matching and human acceptance remain open.

On the [straight stair view](compare.html#turn-0), the original hero against the fitted cliff measures a gap of −1.10. Brim measures +6.62 and Denim measures +5.43 on Linux and +5.64 on Windows. The separate [original route](compare.html#stairs) has a lighter background and a +24.50 gap. Its image is a poor target for judging the same player against the dark fitted wall.

## Checks and limits

The [camera suite](../../../../tests/canyon_camera_checks.hpp) checks the atlas triangles, eight headings and the hurt and death states. On the fixed stair view, 338–582 pixels in the projected torso rectangle had blue more than 20 levels above red. Brim had 65–171. This detects a missing jacket treatment. It cannot certify visibility by itself. All 21 Linux silhouette masks matched the earlier build. Hurt and death frames matched pixel for pixel on Linux. In the actual Windows pursuit frame, all 1,041 changed pixels were inside the player and its immediate surroundings.

The [Linux](linux.txt) and [Windows](win.txt) runs each passed 22 selected suites and four recorded routes covering 24 floors and 171 fights. Seeds 38, 42 and 81 matched Brim on all 803 recorded actor and exit rows per platform. Fire contact, visitor controls, live tuning, export, saved checkpoints and [offline comparison and playtest pages](review.txt) were checked. Both platforms opened 19 private checkpoints, including two layouts. Four more Windows launch checks, including a fresh expedition, brought coverage to all 22 distinct Windows launchers.

The first Linux Brim camera capture and a later Denim repeat each reported a change outside the hat. Pixel (156, 249) went from red 137 to 138 on different headings. The cause remains unknown. The paired test now checks a second plain and painted frame on background disagreement. One entire frame must repeat exactly, both hat regions must reproduce, and the second pair must agree on every background byte. The camera check passed on each platform after this test change. Both final pairs were stable. An isolated run of the same C++ comparison on the recorded variable frame and a fresh Linux pair accepted the transient change. It rejected a persistent background error and a change inside the hat. An initial comparison also read a Windows camera record before it had closed. The finished record was used for all reported results.

Two Windows shell processes exited with status 143. The first interrupted staging during the river tests. Staging succeeded from the completed recordings in a new directory. The second interrupted the launcher check after twelve passes. The orphaned private Tether window was closed and the next six launches were tested separately. The Shore launcher was also checked in its own run. The original Brim builds remain available.

## Reproduce the comparison

Use independent directories for each capture. For the before pictures, build the Brim renderer at `72f4f839` with the added camp capture in the camera test. Omit the new jacket colour assertion for that build. The reference scripts read the pinned Dust Devils source. They place the player at the same offsets from each game's fire, verify intensity 15 and compare floor and foot projection. The stair control uses [Brim’s fitted survey](../brim/README.md).

```sh
build/deathward_gds_tests --cliff-floor-audit "$audit"
build/deathward_gds_tests --canyon-camera "$after"
node scripts/canyon-camera-reference.mjs "$after" ../test-isaac
node scripts/canyon-stair-contrast.mjs "$after" "$audit/views.json" ../test-isaac
python3 scripts/canyon-coat-metrics.py "$after" "$before" "$after"
```

[The measurement script](../../../../scripts/canyon-coat-metrics.py) reads each model's mask at 1280 × 800. The edge value averages CIE76 distances from body pixels to exterior pixels three pixels away horizontally or vertically in sRGB with D65 white. The 84 gallery pictures are lossless 212 × 162 crops beginning at (534, 306). No scale or colour adjustments were made to the captured pixels.
