#!/usr/bin/env python3
"""Convert the private UltraBox MIDI export with the approved Drop Zone bank."""
import argparse
from collections import Counter
from fractions import Fraction
from hashlib import sha256
import json
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from drop_zone_sequence import encode, packets
import midi
import seq

PPQN = 96
TEMPO = 214286  # Integer microseconds per quarter, exactly as exported.
BAR = 8 * PPQN
LOOP = 2 * BAR
END = 26 * BAR
MELODIC = {0: 0, 1: 1, 2: 2, 3: 0}
# MIDI key -> (TON program, root). Routes follow UltraBox slot order.
DRUMS = {41: (3, 36), 40: (4, 38), 46: (6, 46), 54: (7, 49),
         48: (11, 47), 45: (12, 43)}
SLOTS = {1: 41, 2: 45, 3: 48, 4: 40, 8: 46, 11: 54}
TON = ROOT / "assets/cd/STAGE.TON"


def track_audit(project, notes):
    assert (project["beatsPerMinute"], project["beatsPerBar"], project["ticksPerBeat"],
            project["introBars"], project["loopBars"]) == (280, 8, 12, 2, 24)
    counts = []
    for index, track in enumerate(project["channels"]):
        assert len(track["sequence"]) == 26
        channel = index if index < 4 else 9
        source = Counter()
        for bar, pattern in enumerate(track["sequence"]):
            if not pattern:
                continue
            for note in track["patterns"][pattern - 1]["notes"]:
                start, end = (bar * BAR + point["tick"] * 8
                              for point in (note["points"][0], note["points"][-1]))
                for key in note["pitches"]:
                    source[start, end, SLOTS[key] if channel == 9 else key + 12] += 1
        exported = Counter((a, b, key) for a, b, c, key, _ in notes if c == channel)
        assert sum(source.values()) == sum(exported.values())
        assert Counter((a, b) for a, b, _ in source.elements()) == Counter(
            (a, b) for a, b, _ in exported.elements())
        differences = sum((source - exported).values())
        assert differences == (2, 0, 0, 13, 0)[index]
        counts.append({"notes": sum(source.values()), "midi_keys_shifted_by_bends": differences})
    assert len(counts) == 5
    return counts


def peak(notes, release=0):
    # Include the actual transition into the second pass in the audit.
    edges = []
    for offset in (0, END - LOOP):
        for start, end, *_ in notes:
            if offset and start < LOOP:
                continue
            edges.extend(((start + offset, 1), (end + offset + release, -1)))
    live = maximum = 0
    for _, change in sorted(edges):
        live += change
        maximum = max(live, maximum)
    return maximum


def convert(midi_file, project):
    _, ppqn, tracks = midi.read(midi_file)
    events = midi.merged(tracks)
    notes, overlaps, stray, unclosed = midi.notes(events)
    assert ppqn == PPQN and midi.tempo_map(events) == [(0, TEMPO)]
    assert max(e["tick"] for e in events) == END
    assert [(e["tick"], e["data"][:2]) for e in events if e.get("meta") == 0x58] == [(0, bytes((8, 2)))]
    assert not (overlaps or stray or unclosed)
    assert all(not start < LOOP < end for start, end, *_ in notes)
    tracks_report = track_audit(project, notes)
    assert {e["data"][1] for e in events if e["status"] & 0xf0 == 0xb0
            and e["data"][0] == 6} == {24}
    tones = {sample["program"]: sample for sample in json.loads(
        (ROOT / "assets/music/level1-custom-report.json").read_text())["samples"]}
    routes = {key: index + 4 for index, key in enumerate(DRUMS)}
    programs = MELODIC | {routes[key]: program for key, (program, _) in DRUMS.items()}
    for key, (program, root) in DRUMS.items():
        assert root == tones[program]["root"]
    gates = {(a, c, key): (b - a, velocity) for a, b, c, key, velocity in notes}
    bends = dict.fromkeys(MELODIC, 64)
    bend_errors = []
    source_bends = dict.fromkeys(MELODIC, Fraction(0))
    sounding_keys = Counter()
    payloads = [[], []]
    expected = []
    for e in events:
        tick, status, data = e["tick"], e["status"], e["data"]
        kind, channel = status & 0xf0, status & 15
        if tick >= END:
            continue
        part = int(tick >= LOOP)
        if kind == 0xe0 and channel in MELODIC:
            # Source +/-24 semitones, production TON +/-12, native bend 7 bits.
            source = (data[0] + 128 * data[1] - 8192) * Fraction(24, 8192)
            source_bends[channel] = source
            value = 64 + round(source * Fraction(64, 12))
            assert 0 <= value <= 127, (tick, channel, source)
            bend_errors.append(abs(source - (value - 64) * Fraction(12, 64)))
            if value != bends[channel]:
                bends[channel] = value
                payloads[part].append((tick, b"", bytes((status, value))))
        if kind == 0x90 and data[1]:
            key = data[0]
            gate, velocity = gates[tick, channel, key]
            destination, pitch = channel, key
            if channel == 9:
                destination, pitch = routes[key], DRUMS[key][1]
            else:
                sounding_keys[tick, channel, key + round(source_bends[channel])] += 1
            assert destination in programs
            extension, gate_low = divmod(gate, 512)
            opcode = destination | (0x40 if gate_low >= 256 else 0)
            payloads[part].append((tick, b"\x88" * extension,
                                   bytes((opcode, pitch, velocity, gate_low % 256))))
            expected.append((tick, tick + gate, destination, pitch, velocity))

    json_keys = Counter()
    for channel, track in enumerate(project["channels"][:4]):
        for bar, pattern in enumerate(track["sequence"]):
            if not pattern:
                continue
            for note in track["patterns"][pattern - 1]["notes"]:
                first = note["points"][0]
                for key in note["pitches"]:
                    json_keys[bar * BAR + first["tick"] * 8, channel,
                              key + 12 + first["pitchBend"]] += 1
    assert sounding_keys == json_keys

    initial_bends = dict.fromkeys(MELODIC, 64)
    for _, _, packet in payloads[0]:
        if packet[0] & 0xf0 == 0xe0:
            initial_bends[packet[0] & 15] = packet[1]

    def setup(tick, bend_state):
        for lane, program in programs.items():
            pan = 80 if lane == 3 else 64
            for cc, value in ((32, 1), (7, 127), (11, 127), (10, pan)):
                yield tick, b"", bytes((0xb0 | lane, cc, value))
            yield tick, b"", bytes((0xc0 | lane, program))
            yield tick, b"", bytes((0xe0 | lane, bend_state.get(lane, 64)))

    score = [*setup(0, {}), *payloads[0], (LOOP, b"", b"\x82"),
             *setup(LOOP, initial_bends), *payloads[1], (END, b"", b"\x82")]
    result = (struct.pack(">HI2xHHHHIIII", 1, 8, PPQN, 2, 24, 16,
                          LOOP, TEMPO, END - LOOP, TEMPO) + encode(score) + b"\x83")
    result += bytes(-len(result) % 4)
    decoded = seq.decode(result)
    assert decoded["notes"] == expected
    assert decoded["loops"] == [LOOP, END] and decoded["end"] == END
    assert decoded["tempos"] == [(LOOP, TEMPO), (END - LOOP, TEMPO)]
    assert decoded["tempo_loop_offset"] == 16
    actual_programs = {}
    validated = Counter()
    for _, _, packet in packets(result[32:]):
        opcode = packet[0]
        if opcode & 0xf0 == 0xc0:
            actual_programs[opcode & 15] = packet[1]
        if opcode < 0x80:
            assert actual_programs[opcode & 15] == programs[opcode & 15]
            validated[actual_programs[opcode & 15]] += 1
    assert sum(validated.values()) == len(notes)
    assert validated == Counter(programs[c] for _, _, c, _, _ in expected)
    release_peak = peak(expected, Fraction(50000 * PPQN, TEMPO))
    assert release_peak <= 24
    report = dict(measures=26, meter="8/4", target_bpm=280,
                  encoded_bpm=60_000_000 / TEMPO, ppqn=PPQN,
                  loop_start_tick=LOOP, loop_end_tick=END, tracks=tracks_report,
                  velocity_histogram=dict(Counter(v for *_, v in notes)),
                  program_note_counts=dict(validated),
                  drum_routes={key: dict(program=program, root=root,
                                         hits=sum(c == 9 and k == key for _, _, c, k, _ in notes))
                               for key, (program, root) in DRUMS.items()},
                  max_bend_error_cents=float(max(bend_errors) * 100),
                  max_held_voices=peak(expected), peak_with_50ms_release=release_peak,
                  sequence_bytes=len(result), sequence_sha256=sha256(result).hexdigest(),
                  tone_bytes=TON.stat().st_size, tone_sha256=sha256(TON.read_bytes()).hexdigest(),
                  source_lead_expression_events=sum(e["status"] == 0xb3 and e["data"][0] == 11
                                                    for e in events),
                  incremental_pcm_bytes=0,
                  arcade_sequence_bytes=(ROOT / "assets/mega-arcade/ARCADE.SEQ").stat().st_size)
    return result, report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("midi", type=Path)
    parser.add_argument("project", type=Path)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    bank, report = convert(args.midi, json.loads(args.project.read_text()))
    args.directory.mkdir(parents=True, exist_ok=True)
    (args.directory / "DANCE.SEQ").write_bytes(bank)
    (args.directory / "validation.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
