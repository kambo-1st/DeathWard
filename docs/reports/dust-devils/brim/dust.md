# Brim dust comparison

Rerunning the Linux and Windows captures against Dust Devils at `ffc1a9f` produced identical tables. Each row measures an isolated particle image before tone mapping. A location counts once per view if either renderer lit it. The last three columns of the second table divide those locations by the absolute difference in brightness on a 0–255 scale.

## Chromium with SwiftShader

| View | Clusters | Source pixels | Native pixels | Source brightness | Native brightness | Max centre shift (px) | Peak pixel error | Absolute error / source |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| start | 122 | 1213 | 1213 | 106.420 | 106.694 | 0.0223 | 4 | 1.73% |
| breeze | 122 | 1200 | 1200 | 104.863 | 105.306 | 0.0144 | 1 | 1.77% |
| wrap | 124 | 1266 | 1266 | 108.075 | 108.396 | 0.0144 | 1 | 1.65% |
| shift | 132 | 1328 | 1328 | 116.573 | 116.847 | 0.0182 | 2 | 1.59% |
| cover | 120 | 1193 | 1193 | 104.604 | 104.882 | 0.0223 | 4 | 1.74% |
| width-853 | 121 | 1225 | 1225 | 106.800 | 107.051 | 0.0195 | 1 | 1.59% |
| width-1368 | 123 | 1223 | 1223 | 108.259 | 108.518 | 0.0182 | 1 | 1.63% |
| width-1920 | 123 | 1243 | 1243 | 107.776 | 108.043 | 0.0182 | 1 | 1.67% |

| View | Lit on either side | Lit on one side only | Equal | Off by 1 | Off by more than 1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| start | 1213 | 0 | 747 | 464 | 2 |
| breeze | 1200 | 0 | 727 | 473 | 0 |
| wrap | 1266 | 0 | 810 | 456 | 0 |
| shift | 1328 | 0 | 857 | 470 | 1 |
| cover | 1193 | 0 | 734 | 457 | 2 |
| width-853 | 1225 | 0 | 793 | 432 | 0 |
| width-1368 | 1223 | 0 | 773 | 450 | 0 |
| width-1920 | 1243 | 0 | 785 | 458 | 0 |
| All views | 9891 | 0 | 6226 | 3660 | 5 |

## Chromium with ANGLE and Mesa llvmpipe

The alternate reference fails the same thresholds in all eight views. Its texture coordinates differ from the standard reference by about half a pixel per axis. The [earlier diagnostic](../air/README.md) describes the two reference renderers and how to repeat the checks. The [comparison script](../../../../scripts/canyon-dust-metrics.py) now checks pixel locations as well as total counts. The original tolerances are unchanged.

| View | Clusters | Source pixels | Native pixels | Source brightness | Native brightness | Max centre shift (px) | Peak pixel error | Absolute error / source |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| start | 122 | 1221 | 1213 | 109.294 | 106.694 | 0.2655 | 42 | 31.49% |
| breeze | 122 | 1212 | 1200 | 110.004 | 105.306 | 0.2535 | 40 | 31.47% |
| wrap | 124 | 1278 | 1266 | 111.067 | 108.396 | 0.2634 | 41 | 31.71% |
| shift | 132 | 1326 | 1328 | 120.871 | 116.847 | 0.2643 | 46 | 32.06% |
| cover | 120 | 1201 | 1193 | 107.553 | 104.882 | 0.2655 | 42 | 31.57% |
| width-853 | 121 | 1230 | 1225 | 109.624 | 107.051 | 0.2528 | 40 | 31.38% |
| width-1368 | 123 | 1225 | 1223 | 110.671 | 108.518 | 0.2650 | 41 | 33.79% |
| width-1920 | 123 | 1232 | 1243 | 110.804 | 108.043 | 0.2643 | 41 | 33.31% |

| View | Lit on either side | Lit on one side only | Equal | Off by 1 | Off by more than 1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| start | 1242 | 50 | 160 | 174 | 908 |
| breeze | 1227 | 42 | 142 | 171 | 914 |
| wrap | 1289 | 34 | 172 | 183 | 934 |
| shift | 1350 | 46 | 164 | 182 | 1004 |
| cover | 1222 | 50 | 157 | 170 | 895 |
| width-853 | 1243 | 31 | 161 | 194 | 888 |
| width-1368 | 1247 | 46 | 160 | 166 | 921 |
| width-1920 | 1258 | 41 | 178 | 160 | 920 |
| All views | 10078 | 340 | 1294 | 1400 | 7384 |
