| View | Source bright pixels | Native bright pixels | Intersection over union | Centre distance (px) | Mean RGB error in union (/255) |
| --- | ---: | ---: | ---: | ---: | ---: |
| kindle | 13451 | 13406 | 99.0882% | 0.1416 | 1.0947 |
| spark | 15792 | 15811 | 99.0113% | 0.2603 | 1.1348 |
| distant | 1950 | 1913 | 96.9913% | 0.1879 | 2.9429 |

Bright pixels have a red channel above 180. The centre is the mean position of these pixels. The error is the average absolute channel difference across their combined area. The test uses the whole 1280 × 800 frame and excludes the dim edge of the halo from the colour comparison.

* source had 68103 pixels at least two red levels brighter with the start light on.
* roughshod had 45495 pixels at least two red levels brighter with the start light on.
