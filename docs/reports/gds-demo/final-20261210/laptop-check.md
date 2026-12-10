# Laptop check for the GDS packages

The user identified ThinkPad T14 Gen 2 and ThinkPad T470. Exact GPU, RAM and OS
configurations remain unknown. Neither laptop has been measured here. The checked
host is a Ryzen 5 5600X / RTX 4070 Ti SUPER desktop; successful desktop checks do
not establish laptop performance.

Use the T14 Gen 2 as the primary candidate. Test the T470 first because its common
Intel HD 520/620 configurations are the greater risk. This is a hardware-based
assessment, not a measured game benchmark. Lenovo specifications:

- [T470](https://psref.lenovo.com/syspool/Sys/PDF/ThinkPad/ThinkPad_T470/ThinkPad_T470_Spec.PDF)
- [T14 Gen 2 Intel](https://psref.lenovo.com/syspool/Sys/PDF/ThinkPad/ThinkPad_T14_Gen_2_Intel/ThinkPad_T14_Gen_2_Intel_Spec.html)
- [T14 Gen 2 AMD](https://psref.lenovo.com/syspool/Sys/PDF/ThinkPad/ThinkPad_T14_Gen_2_AMD/ThinkPad_T14_Gen_2_AMD_Spec.html)

1. Plug in power, close other heavy applications and extract the complete final ZIP locally.
2. Test the actual screen resolution. Borderless fullscreen renders at the desktop
   size. For the weaker machine, start at 1280 x 720 by setting that display
   resolution or using Toggle Fullscreen and resizing the window. Minimum window
   size is 1024 x 640. Avoid starting with a 4K desktop.
3. Play the densest fight for several minutes: sustained shooting, enemies,
   explosions and dodge. Also check boss, pickups, sound and control response.
   Repeat after the laptop has warmed up. A smooth title screen is insufficient.
4. If needed, back up the extracted package's game/assets/gds/visual.cfg and copy
   visual-low-spec.cfg from this report over it, then relaunch. It selects 100%
   vegetation and ground detail OFF. River stays OFF, helpers stay OFF and shot
   size stays 35%, as in the accepted demo. Combat, counts, speed, aim and dodge
   do not change. visual-accepted.cfg restores the packaged 250%/detail-ON setup.
   This profile is an optional presentation fallback, not an FPS guarantee. It
   changes the local package checksum; retain the untouched ZIP as the baseline.
5. If the T470 remains unsuitable for play, use it for the trailer only after
   checking smooth video/audio playback; keep gameplay on the better machine.

The GDS HUD hides the FPS counter. No new counter, quality menu, combat adjustment
or broad optimization was introduced during final packaging. Record OS, GPU,
resolution, chosen profile, observed stalls and control response for each laptop.
