#!/usr/bin/env python3
"""Prepare the supplied revolver recording for positional game audio.

Requires NumPy when regenerating; the game loads the checked-in PCM WAV.
The original stereo WAV is retained in trailer/ alongside the supplied MP3.
"""
import argparse
import hashlib
import json
from pathlib import Path
import wave

import numpy as np

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", nargs="?", type=Path,
                        default=ROOT / "trailer/Revolver Gun Shot.wav")
    parser.add_argument("--output", type=Path, default=ROOT / "assets/audio")
    args = parser.parse_args()
    with wave.open(str(args.source), "rb") as source:
        if source.getsampwidth() != 2 or source.getnchannels() != 2:
            raise ValueError("Expected the original stereo PCM16 recording")
        rate = source.getframerate()
        stereo = np.frombuffer(source.readframes(source.getnframes()), dtype="<i2")
        stereo = stereo.reshape(-1, 2).astype(np.float64) / 32768
    mono = stereo.mean(axis=1)
    # Preserve 2ms before the first -60dBFS sample. The attack is not faded.
    onset = np.flatnonzero(np.abs(mono) > .001)
    if not len(onset):
        raise ValueError("No audible shot found")
    start = max(0, int(onset[0]) - round(rate * .002))
    # Retain the decay down to -60dBFS RMS, then 50ms of quiet tail.
    block = round(rate * .02)
    envelope = np.sqrt(np.mean(mono[:len(mono)//block*block].reshape(-1, block)**2, axis=1))
    tail = np.flatnonzero(envelope > .001)
    end = min(len(mono), (int(tail[-1]) + 1) * block + round(rate * .05))
    shot = mono[start:end].copy()
    gain = .85 / np.max(np.abs(shot))
    shot *= gain
    # These fades only touch the quiet preroll and the end of the quiet tail.
    attack_edge = min(round(rate * .0005), len(shot))
    tail_edge = min(round(rate * .02), len(shot))
    shot[:attack_edge] *= np.linspace(0, 1, attack_edge)
    shot[-tail_edge:] *= np.linspace(1, 0, tail_edge)
    pcm = np.rint(shot * 32767).astype("<i2")
    args.output.mkdir(parents=True, exist_ok=True)
    output = args.output / "revolver.wav"
    with wave.open(str(output), "wb") as wav:
        wav.setparams((1, 2, rate, len(pcm), "NONE", "not compressed"))
        wav.writeframes(pcm.tobytes())
    sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
    source_path = args.source.resolve()
    source_label = str(source_path.relative_to(ROOT)) if source_path.is_relative_to(ROOT) else str(source_path)
    manifest = {
        "source": source_label,
        "source_sha256": sha(args.source), "source_channels": 2,
        "source_frames": len(mono), "source_duration": len(mono) / rate,
        "file": "revolver.wav", "sha256": sha(output),
        "sample_rate": rate, "channels": 1, "frames": len(pcm),
        "duration": len(pcm) / rate, "source_start_frame": start,
        "source_end_frame": end, "trim_leading_seconds": start / rate,
        "trim_trailing_seconds": (len(mono) - end) / rate,
        "gain": float(gain), "output_peak": float(np.max(np.abs(pcm.astype(float))) / 32768),
        "output_rms": float(np.sqrt(np.mean((pcm.astype(float) / 32768)**2))),
        "processing": ["stereo average to positional mono", "leading silence trimmed with2ms preroll",
                       "tail below -60dBFS RMS trimmed with50ms padding", "constant peak gain; no compression",
                       "0.5ms quiet-preroll fade and20ms quiet-tail fade"],
        "takes": 1, "runtime_pitch_range": [.98, 1.02],
        "rights": "User-supplied recording; original asset rights apply. No license inferred."
    }
    (args.output / "revolver.manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"revolver.wav: {len(pcm)/rate:.3f}s, onset trimmed {start/rate:.3f}s, mono PCM16/{rate}Hz")


if __name__ == "__main__":
    main()
