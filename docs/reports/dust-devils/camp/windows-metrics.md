| View | Source bright pixels | Native bright pixels | Intersection over union | Centre distance (px) | Mean RGB error in union (/255) |
| --- | ---: | ---: | ---: | ---: | ---: |
| kindle | 13451 | 13399 | 99.0363% | 0.1582 | 1.1689 |
| spark | 15792 | 15811 | 99.0113% | 0.2603 | 1.2029 |
| distant | 1950 | 1912 | 96.9403% | 0.2010 | 3.0933 |

Bright pixels have a red channel above 180. The centre is the mean position of these pixels. The error is the average absolute channel difference across their combined area. The test uses the whole 1280 × 800 frame and excludes the dim edge of the halo from the colour comparison.

* source had 68103 pixels at least two red levels brighter with the start light on.
* roughshod had 45498 pixels at least two red levels brighter with the start light on.
