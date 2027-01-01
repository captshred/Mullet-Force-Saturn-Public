#!/usr/bin/env python3
"""Convert the owner-supplied WAV archive to signed Saturn PCM8."""
import argparse
from hashlib import sha256
import io
import json
from math import log10
from pathlib import Path
import struct
import wave
import zipfile

from level1_audio import build_ton
from level1_housekeeping import sample

ROOT = Path(__file__).resolve().parents[1]
RATE = 11025
ADDRESS = 478776
NAMES = ("bimbo2.wav", "dweeb.wav", "Hank.wav", "Vic.wav")
BRUCE_HURT_PROGRAM = 2
BRUCE_HURT_RATE = 7796
ACTIVE_GATE_DB = -25
PCM8_PEAK_LIMIT = 127
DANCE_FLOOR_GAIN = .85


def active_rms(samples, rate):
    """RMS of samples in ~20 ms blocks within 25 dB of peak block RMS."""
    import numpy as np

    blocks = np.array_split(samples, max(1, round(len(samples) / (rate * .020))))
    power = [np.mean(block ** 2) for block in blocks]
    gate = max(power) * 10 ** (ACTIVE_GATE_DB / 10)
    active = np.concatenate([block for block, mean in zip(blocks, power) if mean >= gate])
    return float(np.sqrt(np.mean(active ** 2)))


def bruce_hurt_reference():
    import numpy as np

    bank = (ROOT / "assets/bruce-sfx/BSFX.TON").read_bytes()
    layer, offset = sample(bank, BRUCE_HURT_PROGRAM)
    frames = struct.unpack_from(">H", bank, layer + 8)[0]
    assert bank[layer + 3] & 0xf0 == 0x10 and bank[layer + 15] == 0
    pcm = np.frombuffer(bank[offset:offset + frames], dtype="i1").astype(float)
    return active_rms(pcm, BRUCE_HURT_RATE)


def digest(data):
    return sha256(data).hexdigest()


def convert(source, target_rms):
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
    peak = abs(pcm).max()
    old_rms = active_rms(np.rint(pcm * 56 / peak), RATE)
    gain = min(target_rms / active_rms(pcm, RATE), PCM8_PEAK_LIMIT / peak)
    quantized = np.rint(pcm * gain)
    assert abs(quantized).max() <= PCM8_PEAK_LIMIT
    approved_rms = active_rms(quantized, RATE)
    quantized = np.rint(quantized * DANCE_FLOOR_GAIN)
    new_rms = active_rms(quantized, RATE)
    pcm = quantized.astype("i1").tobytes()
    info = dict(source_sha256=digest(source), source_frames=frames, source_channels=channels,
                source_bits=8, source_rate=rate, trim_start=first, trim_end=frames-end,
                pcm_sha256=digest(pcm), pcm_frames=len(pcm), pcm_channels=1,
                pcm_bits=8, pcm_rate=RATE, peak=int(abs(quantized).max()),
                previous_active_rms=round(old_rms, 4), approved_active_rms=round(approved_rms, 4),
                active_rms=round(new_rms, 4), gain_multiplier=DANCE_FLOOR_GAIN,
                relative_to_approved_db=round(20 * log10(new_rms / approved_rms), 3),
                relative_to_bruce_db=round(20 * log10(new_rms / target_rms), 3))
    return pcm, info


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    args = parser.parse_args()
    target_rms = bruce_hurt_reference()
    out = ROOT / "assets/arcade-death-vocals"
    size, ticks = pack(args.archive, out, NAMES[:2], target_rms, "DEATHVOX.TON", "manifest.json", "arcade")
    casino, extra = pack(args.archive, out, NAMES[2:], target_rms, "CASVOX.TON", "casino.json", "casino")
    assert size <= 27004 and casino + 6492 <= 27004
    ticks.extend(extra)
    (ROOT / "src/arcade_death_vocal_data.h").write_text(
        "#ifndef MF_ARCADE_DEATH_VOCAL_DATA_H\n#define MF_ARCADE_DEATH_VOCAL_DATA_H\n"
        f"#define MF_DEATH_VOCAL_BYTES {size}u\n#define MF_CASINO_VOCAL_BYTES {casino}u\n"
        "#define MF_DEATH_VOCAL_TICKS {" + ",".join(map(str, ticks)) + "}\n#endif\n")


def pack(archive_path, out, names, target_rms, filename, manifest, area):
    samples, report = [], []
    with zipfile.ZipFile(archive_path) as archive:
        for name in names:
            if name == "dweeb.wav":
                # Preserve Eugene from the published bank without a private WAV.
                info = json.loads((out / "manifest.json").read_text())["samples"][1]
                start = info["offset"]
                pcm = (out / "DEATHVOX.TON").read_bytes()[start:start+info["pcm_frames"]]
                assert digest(pcm) == info["pcm_sha256"]
            else:
                member, = (item for item in archive.namelist() if Path(item).name == name)
                pcm, info = convert(archive.read(member), target_rms)
            samples.append(dict(pcm=pcm, frames=len(pcm), rate=RATE, root=60,
                                bits=8, loop=False, tl=0))
            report.append(dict(info, name=name))
    tone = build_ton(samples)
    for i, (sample, info) in enumerate(zip(samples, report)):
        next_offset = samples[i+1]["tone_offset"] if i+1 < len(samples) else len(tone)
        info.update(offset=sample["tone_offset"], allocated_bytes=next_offset-sample["tone_offset"])
    assert ADDRESS + len(tone) <= 0x80000
    out.mkdir(exist_ok=True)
    (out / filename).write_bytes(tone)
    (out / manifest).write_text(json.dumps(dict(address=ADDRESS, bytes=len(tone),
        sha256=digest(tone), residency=area, shared_tone_bank=2,
        rms_reference=dict(bank="BSFX.TON", program=BRUCE_HURT_PROGRAM, rate=BRUCE_HURT_RATE,
                           block_ms=20, relative_gate_db=ACTIVE_GATE_DB,
                           active_rms=round(target_rms, 4)), samples=report), indent=2) + "\n")
    ticks = [(s["frames"]*60 + RATE-1)//RATE for s in samples]
    return len(tone), ticks


if __name__ == "__main__":
    main()
