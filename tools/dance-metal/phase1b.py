#!/usr/bin/env python3
"""Pack the mini-game score and lead-only tone descriptor from approved audio."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from closed_hat_reclamation import layer_and_address
from drop_zone_sequence import encode, packets
from seq import decode

ASSETS = ROOT / "assets/dance-metal"
STAGE_TON_ADDRESS = 0x5245C
SCORE_ADDRESS = 0x1C580
SCORE_BANK = 4
LEAD_BANK = 7
LEAD_TL = 44


def score_for_lead(approved):
    # CC32 selects the lead descriptor at both initialization points.
    start, = struct.unpack_from(">I", approved, 2)
    offset, = struct.unpack_from(">H", approved, start + 4)
    start += offset
    remap = []
    for tick, gate, event in packets(approved[start:]):
        if event == bytes((0xb3, 32, 1)):
            event = bytes((0xb3, 32, LEAD_BANK))
        remap.append((tick, gate, event))
    result = approved[:start] + encode(remap) + b"\x83"
    result += bytes(-len(result) % 4)
    original = decode(approved)
    original["controls"] = [(t, c, cc, LEAD_BANK if c == 3 and cc == 32 else v)
                            for t, c, cc, v in original["controls"]]
    assert decode(result) == original and len(result) == len(approved)
    return result


def lead_tone(stage, address):
    mix, velocity, peg, plfo, first_voice = struct.unpack_from(">5H", stage)
    shift = mix - 10
    descriptor = bytearray(struct.pack(">5H", mix-shift, velocity-shift, peg-shift,
                                       plfo-shift, first_voice-shift))
    descriptor.extend(stage[mix:first_voice])
    layer, pcm = layer_and_address(stage, 0)
    header = bytearray(stage[layer-4:layer])
    assert header[2] == 0 and stage[layer+15] == 0
    header[2] = 1
    layer = bytearray(stage[layer:layer+32])
    pcm = STAGE_TON_ADDRESS + pcm - address
    assert 0 <= pcm < 0x80000
    layer[3] = (layer[3] & 0xf0) | (pcm >> 16)
    struct.pack_into(">H", layer, 4, pcm & 0xffff)
    descriptor.extend(header + layer)
    # A second phase-aligned dry layer adds the closest native gain step.
    # 1 + 10 ** (-44 * 0.375 / 20) = 1.14962. Both read the same PCM.
    layer[15] = LEAD_TL
    descriptor.extend(layer)
    descriptor.extend(bytes(-len(descriptor) % 4))
    return bytes(descriptor)


def payloads(write=False):
    approved = (ASSETS / "DANCE.SEQ").read_bytes()
    assert sha256(approved).hexdigest() == "ff9efce978530d2a7ac2cfcd285ae7f172d86993c5ea1643a8a61a06890bb692"
    score = score_for_lead(approved)
    tone_address = SCORE_ADDRESS + len(score)
    tone = lead_tone((ROOT / "assets/cd/STAGE.TON").read_bytes(), tone_address)
    assert tone_address + len(tone) <= 0x24580
    header = f"""#ifndef MF_DANCE_METAL_DATA_H
#define MF_DANCE_METAL_DATA_H
#define MF_DANCE_SEQ_ADDR 0x{SCORE_ADDRESS:x}u
#define MF_DANCE_SEQ_BYTES {len(score)}u
#define MF_DANCE_SEQ_BANK {SCORE_BANK}u
#define MF_DANCE_LEAD_ADDR 0x{tone_address:x}u
#define MF_DANCE_LEAD_BYTES {len(tone)}u
#define MF_DANCE_LEAD_BANK {LEAD_BANK}u
#endif
""".encode()
    files = {"DANCELP.SEQ": score, "DANCELD.TON": tone}
    for path, content in [(ASSETS / name, data) for name, data in files.items()] + [
            (ROOT / "src/dance_metal_data.h", header)]:
        if write:
            path.write_bytes(content)
        else:
            assert path.read_bytes() == content, path
    return {f"COMBAT/{name}": data for name, data in files.items()}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    payloads(args.write)
    print("PASS Dance Metal note data, lead-only routing and shared PCM descriptor")
