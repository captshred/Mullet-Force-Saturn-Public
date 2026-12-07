#!/usr/bin/env python3
"""Convert the owner-supplied WAV archive to signed Saturn PCM8."""
import argparse
from hashlib import sha256
import io
import json
from pathlib import Path
import wave
import zipfile

from level1_audio import build_ton

ROOT = Path(__file__).resolve().parents[1]
RATE = 11025
ADDRESS = 505948
NAMES = ("bimbo.wav", "dweeb.wav")


def digest(data):
    return sha256(data).hexdigest()


def convert(source):
    import numpy as np
    from scipy.signal import resample_poly

    with wave.open(io.BytesIO(source)) as wav:
        channels, width, rate, frames = (
            wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getnframes())
        assert (channels, width, rate) == (2, 1, 44100)
        stereo = np.frombuffer(wav.readframes(frames), dtype=np.uint8)
    mono = stereo.reshape(-1, 2).mean(axis=1) - 128
    audible = np.flatnonzero(abs(mono) >= 3)
    first = max(0, int(audible[0]) - 88)
    end = min(frames, int(audible[-1]) + 89)
    pcm = resample_poly(mono[first:end], 1, 4)
    pcm -= pcm.mean()
    pcm[:16] *= np.linspace(0, 1, 16)
    pcm[-64:] *= np.linspace(1, 0, 64)
    pcm = np.rint(pcm * 56 / abs(pcm).max()).astype("i1").tobytes()
    info = dict(source_sha256=digest(source), source_frames=frames, source_channels=channels,
                source_bits=8, source_rate=rate, trim_start=first, trim_end=frames-end,
                pcm_sha256=digest(pcm), pcm_frames=len(pcm), pcm_channels=1,
                pcm_bits=8, pcm_rate=RATE, peak=max(abs(x if x < 128 else x-256) for x in pcm))
    return pcm, info


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    samples, report = [], []
    with zipfile.ZipFile(args.archive) as archive:
        for name in NAMES:
            member, = (item for item in archive.namelist() if Path(item).name == name)
            pcm, info = convert(archive.read(member))
            samples.append(dict(pcm=pcm, frames=len(pcm), rate=RATE, root=60,
                                bits=8, loop=False, tl=0))
            report.append(dict(name=name, **info))
    tone = build_ton(samples)
    for i, (sample, info) in enumerate(zip(samples, report)):
        next_offset = samples[i+1]["tone_offset"] if i+1 < len(samples) else len(tone)
        info.update(offset=sample["tone_offset"], allocated_bytes=next_offset-sample["tone_offset"])
    assert ADDRESS + len(tone) <= 0x80000
    out = ROOT / "assets/arcade-death-vocals"
    out.mkdir(exist_ok=True)
    (out / "DEATHVOX.TON").write_bytes(tone)
    (out / "manifest.json").write_text(json.dumps(dict(address=ADDRESS, bytes=len(tone),
        sha256=digest(tone), free=0x80000-ADDRESS-len(tone), samples=report), indent=2) + "\n")
    ticks = [(s["frames"]*60 + RATE-1)//RATE for s in samples]
    (ROOT / "src/arcade_death_vocal_data.h").write_text(
        "#ifndef MF_ARCADE_DEATH_VOCAL_DATA_H\n#define MF_ARCADE_DEATH_VOCAL_DATA_H\n"
        f"#define MF_DEATH_VOCAL_BYTES {len(tone)}u\n"
        "#define MF_DEATH_VOCAL_TICKS {" + ",".join(map(str, ticks)) + "}\n#endif\n")


if __name__ == "__main__":
    main()
