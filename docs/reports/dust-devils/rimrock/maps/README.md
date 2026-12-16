# Rimrock map comparison

16 December 2026 · [Playtest](../acceptance.md) · [Plan](../../../../dust_devils_transfer.md) · [Minimap measurements](mini.tsv) · [Selected trails](paths.tsv)

**The desktop Chrome comparison fails the minimap check.** Earlier runs used the software browser. Matching that browser did not predict the output of Chrome with GPU rasterization. Both comparisons use the existing Rimrock executable and the Dust Devils SVG and CSS at `ffc1a9f`. The shipped game is unchanged.

## Same scene, different browser settings

| Windows capture | Seed 879, width 701 | Seed 83, width 640 | Full map at 640 × 480 |
| --- | --- | --- | --- |
| Chrome, GPU | ![GPU sand](879-15-150-upper-701-sand-gpu.png) | ![GPU dark](83-14-111-upper-640-dark-gpu.png) | [Northwest return](trail-gpu.png) |
| Chrome, CPU | ![CPU sand](879-15-150-upper-701-sand-cpu.png) | ![CPU dark](83-14-111-upper-640-dark-cpu.png) | [Northwest return](trail-cpu.png) |
| Chromium, software | ![Software sand](879-15-150-upper-701-sand-swift.png) | ![Software dark](83-14-111-upper-640-dark-swift.png) | [Northwest return](trail-swift.png) |
| Roughshod | ![Game sand](879-15-150-upper-701-sand-native.png) | ![Game dark](83-14-111-upper-640-dark-native.png) | [Northwest return](trail-native.png) |

Windows Chrome 158.0.8127.108 reported the same RTX 4070 Ti SUPER, ANGLE D3D11 renderer and enabled compositing in both runs. Switching only GPU rasterization off changed the number of failed minimap samples from 88 to zero on the same 192 Windows crops. On the northwest return above, the combined trail and shadow overlap changed from 60.92% to 84.40%. The older Chromium setup measured 90.73% on that route. Browser rasterization explains a substantial part of the gap. It does not account for every difference.

The GPU reference has sharper, brighter small dashes on the dark background. In the full map, follow the short trail between the white ring and the gold star. At this size the bright parts alone overlap by 91.86%. The combined figure is sensitive to faint shadow pixels. Neither measure scores the whole map, the fog, the lettering or the choice of objectives.

## Results

| Measure | Chrome with GPU rasterization | Software Chromium |
| --- | ---: | ---: |
| Minimap failures on each platform | 155 / 384 | 0 / 384 |
| Mean minimap overlap | 92.77% | 98.08% |
| Lowest minimap overlap | 75.34% | 94.35% |
| Mean trail overlap, including shadow | 86.13% | 97.58% |
| Lowest trail overlap, including shadow | 60.76% | 88.31% |
| Lowest bright trail overlap | 88.62% | 96.78% |

Across both platforms, the six selected routes at ten window sizes produced 120 pairs per browser. The maximum difference between projected route coordinates stayed below 0.0001 map pixels. At widths of at least 1280, the lowest combined trail overlap was 82.13% against Chrome with GPU rasterization. The lowest value overall came from the Linux return at 640 × 480. The Windows example above shows the same trip.

The minimap test counts pixels that differ from the flat background by more than 12 in any channel. A crop passes when overlap exceeds 90%, mean absolute channel error over the drawn area is below 8 and mean error across the crop is below 0.8 on a 0–255 scale. Overlap is the intersection divided by the union. The trail comparison uses the change between selected and unselected frames, excludes marker outlines and applies the same 12-level threshold. The 40 native canyon tests run separately from these browser comparisons.

## Reproduce

Use the native test commands in the [Sepia report](../../sepia/README.md) with a fresh folder per platform, browser and set. Run the [atlas reference](../../../../../scripts/canyon-atlas-reference.mjs) with the mode first, followed by any size and perimeter options. Append `--chrome` for the installed Windows Chrome with GPU rasterization or `--chrome --cpu-raster` for the control. Use Windows Node and the Dust Devils checkout with Playwright installed for both. The software comparison uses Linux Node and the default bundled Chromium. Log names in the tables are `gpu`, `cpu` and `swift` respectively.

Run the existing [minimap](../../../../../scripts/canyon-atlas-metrics.py) and [trail](../../../../../scripts/canyon-route-metrics.py) checks without changing thresholds. Both native platforms were captured on the same machine. The CPU control covers only the Windows range and northwest routes at five sizes. Interrupted browser captures of the extra central routes were repeated for both platforms. All sets were checked for completeness.
