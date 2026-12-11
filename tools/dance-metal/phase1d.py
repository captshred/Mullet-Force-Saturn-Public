#!/usr/bin/env python3
"""Revoice the two integrated cues against the approved Drop Zone street mix."""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
from pathlib import Path
import struct
import sys

import phase1b

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from drop_zone_sequence import encode, packets
from seq import decode

OUTPUT = ROOT / "assets/music-rebalance"
STREET = ROOT / "assets/cd/STAGE.SEQ"
VICTORY = ROOT / "assets/bruce-victory/YOUWIN.SEQ"
VICTORY_TONE_OFFSET = 2112
DANCE_LANES = (0, 1, 2, 0, 3, 4, 6, 7, 11, 12)
VICTORY_CYMBAL_VELOCITY = 84


def header_end(score):
    song, = struct.unpack_from(">I", score, 2)
    offset, = struct.unpack_from(">H", score, song + 4)
    return song + offset


def reference_velocities(street):
    """Read the actual playing programs, including same-tick program changes."""
    assert sha256(street).hexdigest() == "8c24f95f35ddc7b6cc81de739077093dab8ff0c3fa27f89de8d0c5fc7d6e015f"
    programs = {}
    histograms = defaultdict(Counter)
    for _, _, event in packets(street[header_end(street):]):
        opcode = event[0]
        lane = opcode & 15
        if opcode & 0xf0 == 0xc0:
            programs[lane] = event[1]
        elif opcode < 0x80:
            histograms[programs[lane]][event[2]] += 1
    return histograms


def dance_velocities(reference, score):
    notes = decode(score)["notes"]
    kick_ticks = {tick for tick, _, lane, _, _ in notes if lane == 4}
    crash_ticks = {tick for tick, _, lane, _, _ in notes if lane == 7}
    stacked_accents = kick_ticks & crash_ticks
    # Keep the six stacked phrase entrances below clipping in the native
    # three-ball/jump/combat stress capture. Apply the trim to the onset
    # only; the reference velocities resume at the next attack.
    accent_headroom = {0: 57, 1: 57, 2: 57, 4: 60, 7: 65}
    primary = {lane: reference[program].most_common(1)[0][0]
               for lane, program in enumerate(DANCE_LANES)}
    last_drum = {}

    def velocity(tick, lane, source):
        assert source == 90
        value = primary[lane]
        if tick in stacked_accents and lane in accent_headroom:
            return accent_headroom[lane]
        if lane < 4:
            return value
        previous = last_drum.get(lane, -96)
        last_drum[lane] = tick
        quarter = tick % 96 == 0
        # Keep the pulse strong and separate the weaker kick and snare
        # pickups with values already used by their Drop Zone programs.
        if lane == 4 and not quarter:
            return 103 if (tick // 96) % 2 else 119
        if lane == 5:
            return 127 if quarter else 96
        if lane in (8, 9) and tick - previous <= 48:
            return 125 if 125 in reference[DANCE_LANES[lane]] else 126
        return value

    return velocity


def victory_velocities(reference):
    guitar = reference[0].most_common(1)[0][0]
    bass = reference[2].most_common(1)[0][0]

    def velocity(_tick, lane, source):
        if lane < 3:
            # Retain the cue's accent order while offsetting the bank-5
            # guitar descriptor's extra TL around the Drop Zone attack.
            return guitar + 4 - round((115 - source) * 0.7)
        if lane == 4:
            return bass
        if lane in (8, 9, 10):
            # Match the street cymbals without editing the relocated aliases.
            assert source == 127
            return VICTORY_CYMBAL_VELOCITY
        return source

    return velocity


def revoice(score, velocity, sequence_end=None):
    """Rewrite attack velocity only. Validate every other decoded field."""
    first = header_end(score)
    events = list(packets(score[first:]))
    canonical = score[:first] + encode(events) + b"\x83"
    end = len(score) if sequence_end is None else sequence_end
    assert canonical.ljust(end, b"\0") == score[:end]
    updated = []
    for tick, gate, event in events:
        if event[0] < 0x80:
            value = velocity(tick, event[0] & 15, event[2])
            assert 1 <= value <= 127
            event = event[:2] + bytes((value,)) + event[3:]
        updated.append((tick, gate, event))
    result = (score[:first] + encode(updated) + b"\x83").ljust(end, b"\0") + score[end:]
    assert len(result) == len(score) and result[end:] == score[end:]
    before, after = decode(score), decode(result)
    assert [note[:-1] for note in before.pop("notes")] == [note[:-1] for note in after.pop("notes")]
    assert before == after
    return result


def payloads(write=False):
    approved_dance = phase1b.payloads()
    approved_win = VICTORY.read_bytes()
    assert sha256(approved_win).hexdigest() == "f8e974fecc1e06a15361b2d35c47b06f178f86b955ca51d1af21415ac1e21a41"
    reference = reference_velocities(STREET.read_bytes())
    dance = approved_dance["COMBAT/DANCELP.SEQ"]
    rebalance = {
        "DANCELP.SEQ": revoice(dance, dance_velocities(reference, dance)),
        "YOUWIN.SEQ": revoice(approved_win, victory_velocities(reference), VICTORY_TONE_OFFSET),
    }
    if write:
        OUTPUT.mkdir(parents=True, exist_ok=True)
    for name, data in rebalance.items():
        path = OUTPUT / name
        if write:
            path.write_bytes(data)
        else:
            assert path.read_bytes() == data, path
    return {f"COMBAT/{name}": data for name, data in rebalance.items()}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    payloads(args.write)
    print("PASS Phase 1D scores: reference-derived velocities, unchanged arrangement and victory descriptors")
