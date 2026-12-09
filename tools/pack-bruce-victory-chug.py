#!/usr/bin/env python3
"""Import private victory MIDI stems and the chug recording into runtime assets."""
import argparse
from hashlib import sha256
import io
import json
import math
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import wave
from zipfile import ZipFile

import midi
import seq
from drop_zone_sequence import encode
from level1_audio import ROUTING, build_ton, peak
from level1_housekeeping import sample

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "assets/bruce-victory"
WIN_TEMPO = round(60_000_000 / 152)
WIN_MASTER = 108
VICTORY_TONE_BANK = 5
GUITAR_TL_STEPS = 5
VICTORY_TONE_ADDRESS = 328848
STAGE_TON_ADDR = 336988
VICTORY_TONE_OFFSET = 2112
CYMBAL_LANES = (8, 9, 10, 11)
CYMBAL_PROGRAMS = {7: 1, 9: 2}
CYMBAL_TL = 2
BRUCE_PCM_RATE = 44100 / 2**2.5
CHUG_ADDRESS = 505948
PARTS = {"GTR1": (0,), "GTR2": (1, 2), "BASS": (4,), "DRUMS": (12, 13, 14, 15)}


def digest(data):
    return sha256(data).hexdigest()


def import_jingle(archive, directory):
    reports, source = {}, {}
    with ZipFile(archive) as zip_file:
        for name in PARTS:
            entry, = (entry for entry in zip_file.namelist() if Path(entry).name == name + ".mid")
            file = directory / Path(entry).name
            file.write_bytes(zip_file.read(entry))
            reports[name] = midi.inspect(file)
            fmt, ppqn, tracks = midi.read(file)
            assert fmt == 0 and ppqn == 480 and len(tracks) == 1
            source[name] = tracks[0]
    origin = min(next(t for t, tempo in midi.tempo_map(track) if tempo == 375000)
                 for track in source.values())
    end = reports["GTR1"]["duration_ticks"] - origin
    assert end == 3840
    samples = json.loads((ROOT / "assets/music/level1-custom-report.json").read_text())["samples"]
    tones = {s["role"]: (s["program"], s["root"]) for s in samples}
    stage_tone = (ROOT / "assets/cd/STAGE.TON").read_bytes()
    events, expected = [], []
    used = {}
    for part, channels in PARTS.items():
        track = source[part]
        assert midi.tempo_map(track) == [(0, 500000), (origin, 375000)]
        assert track[-1]["tick"] == origin + end
        assert all(e["status"] in (128, 144, 224, 255) for e in track)
        notes, _, stray, missing = midi.notes(track)
        assert not stray and not missing
        assert all(origin <= a < b <= origin + end for a, b, *_ in notes)
        reports[part]["source_key_range"] = [min(n[3] for n in notes), max(n[3] for n in notes)]
        reports[part]["velocity_range"] = [min(n[4] for n in notes), max(n[4] for n in notes)]
        if part == "DRUMS":
            channels = CYMBAL_LANES + channels
        reports[part]["channels"] = [c+1 for c in channels]
        for c in channels:
            for cc, value in ((32, VICTORY_TONE_BANK if part.startswith("GTR") or c in CYMBAL_LANES else 1),
                              (7, 127), (11, 127), (10, 64)):
                events.append((0, b"", bytes((0xb0+c, cc, value))))
            for event in track:
                if event["status"] == 224 and event["tick"] >= origin:
                    lsb, msb = event["data"]
                    # Native SEQ uses 7-bit bend, and this tone ranges +/-12
                    # semitones versus the source's default +/-2.
                    bend = 64 + round((lsb + 128*msb - 8192) / 768)
                    events.append((event["tick"]-origin, b"", bytes((0xe0+c, bend))))
        occupied = dict.fromkeys(channels, 0)
        for a, b, _, key, velocity in notes:
            a, b = a-origin, b-origin
            role = ROUTING[36 if key == 35 else key] if part == "DRUMS" else (
                "bass" if part == "BASS" else "open_guitar")
            program, root = tones[role]
            output_key = root if part == "DRUMS" else key - 12
            lanes = PARTS[part]
            if part == "DRUMS" and program in CYMBAL_PROGRAMS:
                layer, _ = sample(stage_tone, program)
                frames, = struct.unpack_from(">H", stage_tone, layer+8)
                rate = 44100 * 2**((root-stage_tone[layer+25])/12)
                b = a + math.ceil(frames/rate * 480_000_000/WIN_TEMPO)
                assert b <= end
                program = CYMBAL_PROGRAMS[program]
                lanes = CYMBAL_LANES
            c = next(c for c in lanes if occupied[c] <= a)
            occupied[c] = b
            if part == "DRUMS":
                used[str(key)] = role
            events.append((a, b"", bytes((0xc0+c, program))))
            ext, gate = divmod(b-a, 512)
            events.append((a, b"\x88"*ext, bytes((c | (64 if gate >= 256 else 0),
                                                 output_key, velocity, gate % 256))))
            expected.append((a, b, c, output_key, velocity))
    events.append((end, b"", bytes((0xb4, 32, 1))))
    events.sort(key=lambda item: item[0])
    bank = struct.pack(">HIHHHHHII", 1, 8, 0, 480, 1, 16, 8, end, WIN_TEMPO)
    bank += encode(events) + b"\x83"
    bank += bytes(-len(bank)%4)
    decoded = seq.decode(bank)
    assert sorted(decoded["notes"]) == sorted(expected) and decoded["end"] == end and not decoded["loops"]
    resident = {}
    for role in sorted(set(used.values()) | {"bass", "open_guitar"}):
        program, root = tones[role]
        layer, offset = sample(stage_tone, program)
        frames = struct.unpack_from(">H", stage_tone, layer+8)[0]
        width = 1 if stage_tone[layer+3] & 16 else 2
        resident[role] = dict(program=program, root=root, pcm_address=336988+offset,
                              bytes=frames*width, sha256=digest(stage_tone[offset:offset+frames*width]))
    return bank, dict(tracks=reports, discarded_source_offset=origin, source_bpm=160, bpm=152,
                      tempo_microseconds=WIN_TEMPO, duration_seconds=end*WIN_TEMPO/480_000_000,
                      channel_volume=127, sequence_volume=WIN_MASTER,
                      guitar_tone_bank=VICTORY_TONE_BANK, guitar_tl_steps=GUITAR_TL_STEPS,
                      guitar_transpose=-12, cymbal_tl_steps=CYMBAL_TL, bass_transpose=-12, bass_output_range=[24,37],
                      bytes=len(bank), sha256=digest(bank), resident=resident, drums=used,
                      peak_gated_notes=peak([(a,b) for a,b,*_ in expected]))


def victory_descriptor(stage):
    """Alias the resident PCM with jingle-only instrument gains."""
    mix, velocity, peg, plfo = struct.unpack_from(">4H", stage)
    first_voice, = struct.unpack_from(">H", stage, 8)
    header_size = 8 + 2 * 3
    shift = mix - header_size
    first_alias = first_voice - shift
    data = bytearray(struct.pack(">7H", mix-shift, velocity-shift, peg-shift,
                                 plfo-shift, first_alias, first_alias+36, first_alias+72))
    data.extend(stage[mix:first_voice])
    for program, tl in ((0, GUITAR_TL_STEPS), (7, CYMBAL_TL), (9, CYMBAL_TL)):
        layer, source = sample(stage, program)
        new_layer = len(data)+4
        data.extend(stage[layer-4:layer+32])
        address = STAGE_TON_ADDR+source-VICTORY_TONE_ADDRESS
        assert 0<=address<0x80000
        data[new_layer+3] = (data[new_layer+3] & 0xf0) | (address>>16)
        struct.pack_into(">H", data, new_layer+4, address & 0xffff)
        data[new_layer+15] = tl
    data.extend(bytes(-len(data)%4))
    return bytes(data)


def import_chug(archive):
    import numpy as np
    from scipy.signal import resample_poly

    with ZipFile(archive) as zip_file:
        member, = (name for name in zip_file.namelist() if Path(name).name == "Glug.wav")
        source = zip_file.read(member)
    with wave.open(io.BytesIO(source)) as wav:
        channels, width, rate, frames = (
            wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getnframes())
        assert (channels,width,rate) == (2,1,44100)
        mono = np.frombuffer(wav.readframes(frames), dtype="u1").reshape(-1,2).mean(1)-128
    # Match the Bruce tone's native 30-semitone pitch ratio. The rational
    # approximation controls resampling only, not the Saturn playback rate.
    from fractions import Fraction
    ratio = Fraction(BRUCE_PCM_RATE / rate).limit_denominator(16384)
    resampled = resample_poly(mono, ratio.numerator, ratio.denominator)
    assert max(abs(resampled)) < 127
    gain = 127 / max(abs(resampled))
    pcm = np.rint(resampled * gain).astype("i1")
    tone = build_ton([dict(pcm=pcm.tobytes(), rate=44100, root=90, bits=8,
                           frames=len(pcm), loop=False, tl=0)])
    assert abs(len(pcm)/BRUCE_PCM_RATE - frames/rate) <= 1/BRUCE_PCM_RATE
    assert CHUG_ADDRESS+len(tone) <= 524288
    return tone, dict(source_filename=Path(member).name, source_sha256=digest(source), source_frames=frames, source_rate=rate,
                      source_channels=channels, source_bits=8, trimmed_source_frames=0,
                      pcm_rate=BRUCE_PCM_RATE, pcm_frames=len(pcm),
                      peak=int(max(abs(pcm))), gain=round(gain, 6), rms=round(float(np.sqrt(np.mean(pcm.astype(float)**2))), 3),
                      bytes=len(tone), sha256=digest(tone), address=CHUG_ADDRESS,
                      free=524288-CHUG_ADDRESS-len(tone))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("midi_archive", type=Path)
    parser.add_argument("chug_archive", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory() as directory:
        jingle, jingle_report = import_jingle(args.midi_archive, Path(directory))
    tone, tone_report = import_chug(args.chug_archive)
    OUT.mkdir(exist_ok=True)
    tones = victory_descriptor((ROOT/"assets/cd/STAGE.TON").read_bytes())
    assert len(jingle)<=VICTORY_TONE_OFFSET
    jingle = jingle.ljust(VICTORY_TONE_OFFSET,b"\0")+tones
    jingle_report.update(bytes=len(jingle), sha256=digest(jingle),
                         tone_descriptor_offset=VICTORY_TONE_OFFSET, tone_descriptor_bytes=len(tones),
                         tone_descriptor_address=VICTORY_TONE_ADDRESS)
    (OUT/"YOUWIN.SEQ").write_bytes(jingle)
    (OUT/"CHUG.TON").write_bytes(tone)
    (OUT/"manifest.json").write_text(json.dumps(dict(jingle=jingle_report, chug=tone_report), indent=2)+"\n")
    ticks = math.ceil(tone_report["pcm_frames"]*60/tone_report["pcm_rate"])
    win_ticks = math.ceil(jingle_report["duration_seconds"]*60)
    (ROOT/"src/bruce_victory_audio_data.h").write_text(
        "#ifndef MF_BRUCE_VICTORY_AUDIO_DATA_H\n#define MF_BRUCE_VICTORY_AUDIO_DATA_H\n"
        f"#define MF_YOUWIN_BYTES {len(jingle)}u\n#define MF_YOUWIN_TICKS {win_ticks}u\n#define MF_YOUWIN_VOLUME {WIN_MASTER}\n"
        f"#define MF_YOUWIN_TONE_BANK {VICTORY_TONE_BANK}u\n"
        f"#define MF_YOUWIN_TONE_OFFSET {VICTORY_TONE_OFFSET}u\n"
        f"#define MF_YOUWIN_TONE_BYTES {len(tones)}u\n"
        f"#define MF_CHUG_BYTES {len(tone)}u\n#define MF_CHUG_TICKS {ticks}u\n#endif\n")


if __name__ == "__main__":
    main()
