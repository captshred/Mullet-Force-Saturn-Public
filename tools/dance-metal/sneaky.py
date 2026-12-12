#!/usr/bin/env python3
"""Rebuild the stairwell score from the owner's private UltraBox SMF."""
import argparse
from collections import Counter
from fractions import Fraction
from hashlib import sha256
from pathlib import Path
import struct

import phase1d
import phase1e
from convert import DRUMS, ROOT, TON, encode, midi, seq

OUTPUT = ROOT / "tools/sneaky-preview/SNEAKY.SEQ"
END, TEMPO = 12288, 428571
LANES = {1: 3, 2: 2}
DRUM_LANES = {41: 4, 40: 5, 46: 6}


def convert(path):
    assert sha256(path.read_bytes()).hexdigest() == "3a2de92379a7b6eee2763fdb2a0a5e9de91b1b5d4e31ade44077802d9dbab18d"
    fmt, ppqn, tracks = midi.read(path)
    events = midi.merged(tracks)
    assert (fmt, ppqn, len(tracks)) == (1, 96, 5)
    assert midi.tempo_map(events) == [(0, TEMPO)]
    assert [(e["tick"], e["data"]) for e in events if e.get("meta") == 6] == [
        (0, b"Loop Start"), (END, b"Loop End")]
    notes, overlap, stray, dangling = midi.notes(events)
    assert not (overlap or stray or dangling)
    assert Counter(n[2] for n in notes) == {1: 94, 2: 166, 9: 325}
    gates = {(a, c, k): b-a for a, b, c, k, _ in notes}
    packets = []
    programs = {lane: phase1d.DANCE_LANES[lane] for lane in (3, 2, 4, 5, 6)}
    for lane, program in programs.items():
        # Phase 1B's dual-layer lead and the standard resident stage bank.
        for cc, value in ((32, 7 if lane == 3 else 1), (7, 127), (11, 127), (10, 64)):
            packets.append((0, b"", bytes((0xb0 | lane, cc, value))))
        packets.append((0, b"", bytes((0xc0 | lane, program))))
    packets.append((0, b"", b"\x82"))
    bends = {1: 64, 2: 64}
    for lane in programs:
        packets.append((0, b"", bytes((0xe0 | lane, 64))))
    expected = []
    for e in events:
        tick, status, data = e["tick"], e["status"], e["data"]
        kind, channel = status & 240, status & 15
        if kind == 224:
            # UltraBox RPN +/-24 to resident +/-12 bend range.
            raw = data[0] + 128*data[1] - 8192
            value = 64 + round(Fraction(raw, 64))
            assert 0 <= value < 128
            if bends[channel] != value:
                packets.append((tick, b"", bytes((0xe0 | LANES[channel], value))))
                bends[channel] = value
        if kind != 144 or not data[1]:
            continue
        key, velocity = data
        gate = gates[tick, channel, key]
        assert 0 < gate < 512 and velocity == 90
        if channel == 9:
            lane = DRUM_LANES[key]
            program, key = DRUMS[key]
            assert program == programs[lane]
        else:
            lane = LANES[channel]
        expected.append((tick, tick+gate, lane, key, velocity))
        packets.append((tick, b"", bytes((lane | (64 if gate >= 256 else 0), key, velocity, gate % 256))))
    packets.append((END, b"", b"\x82"))
    score = struct.pack(">HI2xHHHHII", 1, 8, ppqn, 1, 16, 8, END, TEMPO) + encode(packets) + b"\x83"
    score += bytes(-len(score) % 4)
    decoded = seq.decode(score)
    assert decoded["notes"] == expected and decoded["loops"] == [0, END]
    assert decoded["tempos"] == [(END, TEMPO)] and decoded["tempo_loop_offset"] == 8
    assert decoded["programs"] == [(0, lane, p) for lane, p in programs.items()]
    reference = phase1d.reference_velocities(phase1d.STREET.read_bytes())
    leveled = phase1d.revoice(score, phase1d.dance_velocities(reference, score))
    return phase1e.sustain(leveled, TON.read_bytes())


def audit(score):
    song = seq.decode(score)
    notes = song["notes"]
    assert len(notes) == 585 and song["end"] == END and notes[0][0] == 0
    assert len(score) <= 51376 and len(score) % 4 == 0
    for lane in (3, 2, 4, 5, 6):
        part = [n for n in notes if n[2] == lane]
        print(lane, len(part), Counter(n[4] for n in part), sorted({b-a for a,b,*_ in part}), part[-1])
    for release in (0, 12):
        edges = []
        for offset in (0, END):
            for a, b, lane, _, _ in notes:
                voices = 2 if lane == 3 else 1
                edges.extend([(a+offset, voices), (b+offset+release, -voices)])
        live = peak = 0
        for _, change in sorted(edges):
            live += change
            peak = max(peak, live)
        assert peak <= 24
        print("peak voices", peak, "release ticks", release)
    print(len(score), sha256(score).hexdigest(), len(song["bends"]), "bend packets")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("midi", type=Path)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    result = convert(args.midi)
    audit(result)
    if args.write:
        OUTPUT.write_bytes(result)
    assert OUTPUT.read_bytes() == result
