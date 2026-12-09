#!/usr/bin/env python3
"""Import the supplied Dance Party contact recording into the native TON layout."""
import argparse
from fractions import Fraction
from hashlib import sha256
import json
import math
from pathlib import Path
import subprocess

import numpy as np
from scipy.signal import resample_poly

from level1_audio import build_ton

ROOT = Path(__file__).resolve().parents[1]
RATE = 48000
ADDRESS = 513624
TAIL = 0x80000 - ADDRESS


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    decoded = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(args.source),
                                       "-f", "f32le", "-acodec", "pcm_f32le", "-"])
    stereo = np.frombuffer(decoded, "<f4").reshape(-1, 2).astype(float)
    mono = stereo.mean(axis=1)
    content = np.flatnonzero(np.abs(mono) >= 0.0002)
    start, stop = max(0, int(content[0])-96), min(len(mono), int(content[-1])+97)
    trimmed = mono[start:stop]
    dc = float(trimmed.mean())
    report = dict(source_sha256=sha256(args.source.read_bytes()).hexdigest(), rate=RATE,
                  channels=2, frames=len(stereo), source_duration=len(stereo)/RATE,
                  source_peaks=np.max(np.abs(stereo), axis=0).tolist(),
                  source_mono_peak=float(np.max(np.abs(mono))),
                  trim_threshold=0.0002, trim_guard_frames=96,
                  kept_frames=[start, stop], duration=len(trimmed)/RATE,
                  removed_dc=dc, address=ADDRESS, prior_tail=TAIL, candidates={})
    chosen = None
    for rate in (22050, 11025):
        ratio = Fraction(rate, RATE)
        filtered = resample_poly(trimmed-dc, ratio.numerator, ratio.denominator)
        peak = float(np.max(np.abs(filtered)))
        gain = 127 / peak
        pcm = np.rint(filtered*gain)
        assert np.max(np.abs(pcm)) == 127
        voice = dict(pcm=pcm.astype("i1").tobytes(), rate=rate, root=60, bits=8,
                     frames=len(pcm), loop=False, tl=0)
        tone = build_ton([voice])
        report["candidates"][rate] = dict(samples=len(pcm), pcm_bytes=len(pcm),
            source_peak=peak, normalization_gain=gain, final_peak=int(np.max(np.abs(pcm))),
            min=int(pcm.min()), max=int(pcm.max()), header=voice["tone_offset"], guard=4,
            padding=len(tone)-voice["tone_offset"]-len(pcm)-4, allocation=len(tone),
            headroom=TAIL-len(tone), playback_seconds=len(pcm)/rate)
        if chosen is None and len(tone)<=TAIL:
            chosen = rate, tone, len(pcm)
    if chosen is None:
        raise SystemExit(json.dumps(report, indent=2))
    rate, tone, frames = chosen
    report.update(selected_rate=rate, sha256=sha256(tone).hexdigest())
    (ROOT / "assets/arcade-dance-floor/BALLHIT.TON").write_bytes(tone)
    (ROOT / "docs/arcade-dance-party-phase5a4/audio.json").write_text(json.dumps(report, indent=2)+"\n")
    (ROOT / "src/beach_contact_data.h").write_text(
        "#ifndef MF_BEACH_CONTACT_DATA_H\n#define MF_BEACH_CONTACT_DATA_H\n"
        f"#define MF_BALL_HIT_TONE_BYTES {len(tone)}u\n"
        f"#define MF_BALL_HIT_TICKS {math.ceil(frames*60/rate)}u\n"
        "#endif\n")


if __name__ == "__main__":
    main()
