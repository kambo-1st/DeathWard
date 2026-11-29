# Recorded revolver integration

The user supplied `trailer/Revolver Gun Shot.mp3`. Its download metadata points to the retained archive containing an identical MP3 and the original stereo PCM WAV. The WAV is copied to `trailer/Revolver Gun Shot.wav` without altering the source; `source.json` records both hashes and the archive hash. Other trailer music and the user's `OLD` rearrangement remain untouched.

`assets/audio/revolver.wav` is now used by player and ordinary enemy gun-shot cues. The single supplied take is downmixed for camera-relative positioning. The editable `scripts/import_revolver_audio.py` removes0.229seconds of initial silence, retains the natural report and decay down to-60dBFS RMS with50ms padding, and applies constant gain to a0.85 peak. The resulting mono PCM16/44.1kHz asset lasts1.241seconds. Its signal exceeds0.01 within3.95ms. Only quiet preroll/tail edges are faded; there is no compression, new reverb or synthetic second shot. Playback uses subtle0.98–1.02 pitch variation. These are variations of one take, not three independently recorded shots.

Existing shot gain, cooldown, priority,32-voice limit, spatial positioning, limiter and live Effects/Master controls remain. Music, ambience, monster attacks and impacts are unchanged. `--mute` still skips device initialization. Existing native staging and browser preloading discover the new WAV automatically; no browser build is claimed.

Validation:

- Native game/audio targets build; the audio-presentation CTest passes.
- Source, runtime and staged hashes match. A second import reproduces the WAV and manifest byte-for-byte. The original WAV/MP3 and233 protected gameplay, mechanics, balance and user preference files retain their hashes.
- The real-device suite passes PCM output, camera-relative stereo, bounded mixing, pause/mute/travel, ambience/music and device cleanup with the new recording. Its measured mixed peak is0.353856.
- An actual Game/AudioSystem check fires normally for360 ticks:12 volleys emit12 root shot cues, and saved simulation state matches a silent control exactly. Thirty additional audio-only rapid-fire cues overlap with at most16 voices; measured peak is0.485585, below the existing0.95 limiter ceiling. This stress phase does not change game stats or firing cadence.
- Pause/mute release the longer recorded tails. Same-build shooting saves and a fresh-process exact resume pass. The pre-audio executable is preserved outside Git.

The test meter suppresses speaker output after observing PCM. These checks establish software playback/mixing. The user subsequently accepted the handoff ("ok, itrs allright... Continue"); see [scoped acceptance](../human-acceptance.json). A fresh normal seed2 main-game review was launched paused **with sound enabled**, full165% preset, normal6/6 health and the preceding visual review's saved shot-size preference. Its isolated save, launch arguments, PID and executable hash are in `interactive-launch.json`. Startup loaded the recording and initialized the audio device successfully; the process subsequently closed with clean audio/window cleanup. The save is retained for another review. Press Esc to resume, then fire normally. Pause → Effects/Master tunes the mix; those audio preferences persist beside this campaign.

Trailer editing/capture, browser/native-Windows checks and cross-build saves remain open. Optimization is still deferred. The prior legacy expedition save fixture remains a separate recorded issue. The accepted shooting presentation/audio work is included in this checkpoint.

Reproduction:

```sh
python3 scripts/import_revolver_audio.py
cmake --build build --target deathward deathward_audio_tests deathward_audio_cue_tests -j 4
ctest --test-dir build -R '^audio_presentation$' --output-on-failure
build/deathward_audio_tests
python3 docs/reports/trailer-shooting/audio/run-review.py
```
