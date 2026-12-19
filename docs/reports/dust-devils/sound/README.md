# Player firing cue

Every player shot uses the Dust Devils sound, including expeditions launched from town, Western Mine, GDS and short development. The game loads the same cue at startup for every route. Enemy gunfire still uses the recorded revolver and follows the shooter's position.

Start from town or run `./build/deathward --short-dev --canyon-crossing --seed 42 --fps-cap 60`. Fire while standing still, then strafe while firing. The player shot stays centred. Effects volume, master volume, pause and mute still use the Roughshod mixer.

## Original oscillator

The [reference renderer](../../../../scripts/canyon-shot-reference.mjs) reads the actual player firing call and `tone` function from Dust Devils `ffc1a9f:main.js`. It runs that Web Audio graph in Chromium with an offline audio context at each supported rate. The sawtooth sweeps from 270 to 42 Hz in 110 ms. Gain ramps exponentially from 0.037 to 0.0001. The source invokes the cue once before the projectile loop. Roughshod also emits one cue per trigger.

The former native synthesis followed those curves. At 48 kHz it measured 0.99961 correlation to the browser wave but 17.77% relative RMS error. To preserve the browser oscillator's spectrum and amplitude, the [native loader](../../../../src/audio/AudioSystem.cpp) now reads the two small mono float buffers directly. Using the regular raylib WAV decoder would round them to 16 bits. No browser or Dust Devils installation is required to play.

## Checks

A fresh source render produced [identical bytes](source.txt) at both rates. The [automated test](../../../../tests/canyon_audio_checks.hpp) plays each sound through the real device and captures the stereo signal after Roughshod's limiter. It discards leading device latency and compares each sample of the tone and its silent tail, taking the selected effects gain and limiter into account. A listener position change during playback checks that the cue stays centred. The test silences its output after capturing it.

| Device | Original frames | Peak sample error at 100% | At 35% | Unchanged control cues |
| --- | ---: | ---: | ---: | ---: |
| [Linux, 44.1 kHz](linux.txt) | 4,851 | 0 | 0 | 18 of 18 |
| [Windows, 48 kHz](windows.txt) | 5,280 | 0 | 0 | 18 of 18 |

The [first playback checks](before-padding.txt) caught a lost last frame. The pitch converter needs one frame of lookahead even at unity. The 48 kHz result still lost its last frame with a single additional zero on a device block boundary. The native loader now pads to an even frame count with at least one silent frame. The source files themselves end at 110 ms. We forced a Windows audio rebuild to rule out a stale object. A Windows asset copy also overlapped a test reading the streamed audio. Rebuilds and playback now run in separate steps.

The [all-mode mixer checks](all-modes.txt) cover direct canyon audio, a transition from town into the canyon and a switch to the mine, with a moving listener and off-centre muzzle. The test compares 140 ms of output for each of the 18 other cues between the direct and town routes. A separate Linux comparison against the previous build found identical samples for all 18, including enemy fire, monster attacks, footsteps and impacts. Other device rates resample the 48 kHz render. We have not measured those devices, speaker response or human preference.

## Repeat

```sh
node scripts/canyon-shot-reference.mjs ../test-isaac
cmake --build build --parallel 8 --target deathward deathward_audio_tests deathward_audio_cue_tests
build/deathward_audio_tests --canyon-shot
build/deathward_audio_tests
build/deathward_audio_cue_tests
```

The audio tests need a real playback device. The reference check uses the sibling checkout and Playwright. The two assets are only regenerated with an explicit `--write` after the checkout path. Keep the pinned source and Chromium version with the hashes when regenerating.
