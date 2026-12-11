#!/usr/bin/env python3
"""Set Dance Metal's native drum gates from the resident one-shot samples."""
import argparse
from collections import defaultdict
from fractions import Fraction
from hashlib import sha256
from math import ceil
import struct

from phase1d import DANCE_LANES, ROOT, decode, encode, header_end, packets, payloads as phase1d_payloads

OUTPUT = ROOT / "assets/music-sustain/DANCELP.SEQ"


def drum_gates(score, tone):
    """Cap each complete sample gate at the next attack of its own program."""
    song = decode(score)
    loop_start, loop_end = song["loops"]
    assert len({microseconds for _, microseconds in song["tempos"]}) == 1
    quarter_us = song["tempos"][0][1]

    attacks = defaultdict(list)
    for tick, _, lane, key, _ in song["notes"]:
        if lane >= 4:
            attacks[lane].append((tick, key))

    gates = {}
    for lane, hits in attacks.items():
        program = DANCE_LANES[lane]
        voice, = struct.unpack_from(">H", tone, 8 + 2 * program)
        layer = voice + 4
        assert tone[voice + 2] == 0 and tone[layer + 3] & 0x60 == 0
        assert tone[layer + 26] == 0
        frames, = struct.unpack_from(">H", tone, layer + 8)
        keys = {key for _, key in hits}
        assert len(keys) == 1
        octave, remainder = divmod(tone[layer + 25] - keys.pop(), 12)
        assert not remainder and 0 <= octave <= 2
        # The one-shot stops at LEA. Give the nominal gate 2% plus one
        # tick of margin, as the recorded driver clock runs ~1.6% fast.
        nominal = Fraction(frames * (1 << octave) * song["ppqn"] * 1_000_000,
                           44_100 * quarter_us)
        natural = ceil(nominal * Fraction(50, 49)) + 1
        main_first = next(tick for tick, _ in hits if tick >= loop_start)
        times = [tick for tick, _ in hits] + [loop_end - loop_start + main_first]
        for tick, following in zip(times, times[1:]):
            assert following > tick
            gates[tick, lane] = min(natural, following - tick)
    return gates


def sustain(score, tone):
    gates = drum_gates(score, tone)
    start = header_end(score)
    events = []
    for tick, extension, event in packets(score[start:]):
        opcode = event[0]
        lane = opcode & 15
        if opcode < 0x80 and lane >= 4:
            # All resident Dance Metal one-shots fit the SEQ 9-bit gate.
            length = gates[tick, lane]
            assert 0 < length < 512
            extension = b""
            event = bytes((lane | (64 if length >= 256 else 0), *event[1:3], length % 256))
        events.append((tick, extension, event))

    result = score[:start] + encode(events) + b"\x83"
    assert len(result) <= len(score)
    result = result.ljust(len(score), b"\0")
    before, after = decode(score), decode(result)
    expected = [(a, a + gates[a, lane] if lane >= 4 else b, lane, key, velocity)
                for a, b, lane, key, velocity in before.pop("notes")]
    assert after.pop("notes") == expected and before == after
    return result


def payloads(write=False):
    approved = phase1d_payloads()["COMBAT/DANCELP.SEQ"]
    tone = (ROOT / "assets/cd/STAGE.TON").read_bytes()
    assert sha256(tone).hexdigest() == "7c6c438fa265d1825242c0f54f55d70db5a441861a56bca151e802d358b0375a"
    result = sustain(approved, tone)
    if write:
        OUTPUT.write_bytes(result)
    else:
        assert OUTPUT.read_bytes() == result, OUTPUT
    return {f"COMBAT/{OUTPUT.name}": result}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    payloads(args.write)
    print("PASS Dance Metal natural drum gates, same-program retriggers and preserved score")
