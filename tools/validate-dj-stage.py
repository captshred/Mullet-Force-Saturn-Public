#!/usr/bin/env python3
"""Lock the DJ stage textures and verify that the wall delta is door-only."""
from hashlib import sha256
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[1]
APPROVED = ROOT / "docs/arcade-dj-stage-phase4b/B"
ASSETS = ROOT / "assets/arcade-dance-floor"
MAP_BYTES = 90 * 11 * 2


def ids(data):
    return [value for value, in struct.iter_unpack(">H", data)]


def wall_rows(data):
    names = ids(data[:MAP_BYTES])
    tiles = data[MAP_BYTES:]
    for y in range(88):
        yield b"".join(tiles[tile*64+y%8*8:tile*64+y%8*8+8]
                       for tile in names[y//8*90:(y//8+1)*90])


def payloads():
    report = json.loads((APPROVED / "resources.json").read_text())
    wall = (ASSETS / "DJWALL.BIN").read_bytes()
    stage = (ASSETS / "DJSTAGE.BIN").read_bytes()
    installed = (APPROVED / "wall-map-tiles.bin").read_bytes()
    assert sha256(installed).hexdigest() == report["wall_payload_sha256"] == "a16ed184fc778276d4168a7ed31430692097fa985edd3a5b6ce4e81e36aa1592"
    assert stage == (APPROVED / "sprites.bin").read_bytes()
    assert len(wall) == MAP_BYTES + 294 * 64
    assert len(stage) == report["sprite_bank_bytes"] == 4768
    assert sha256(wall).hexdigest() == "f0721f8ee0bbffcebb358254da642cb10ae5e28459cdae6a607071940e24404a"
    assert sha256(stage).hexdigest() == report["sprite_bank_sha256"] == "f64f57e3b304ddf11db99c1b43d151ae8ba3ca8f09c0efef716b542124dbdc32"
    previous = (ASSETS / "DANCEWAL.BIN").read_bytes()
    assert wall[MAP_BYTES:len(previous)] == previous[MAP_BYTES:]
    old_map, wall_map = ids(previous[:MAP_BYTES]), ids(wall[:MAP_BYTES])
    assert max(wall_map) == 293 and len(set(wall_map) - set(range(28))) == 266
    assert all(old == new or col % 90 >= 57 for col, (old, new) in enumerate(zip(old_map, wall_map)))
    assert all(wall[MAP_BYTES:]), "NBG1 wall must use opaque ARPAL entries"
    # Native X265–316, Y101–163 at camera X1840 maps to this rear-wall crop.
    changed = 0
    for y, (old, new) in enumerate(zip(wall_rows(installed), wall_rows(wall), strict=True)):
        assert len(old) == len(new) == 720
        if 20 <= y < 83:
            assert old[:664] == new[:664] and old[716:] == new[716:]
            changed += sum(a != b for a, b in zip(old[664:716], new[664:716]))
        else:
            assert old == new
    assert changed

    offset = 0
    for item, (width, height) in zip(report["textures"], [(88, 5), (88, 8), (72, 8), (24, 27)], strict=True):
        actual = width * height * 2
        stored = (actual + 31) & ~31
        assert (item["width"], item["height"], item["offset"], item["stored_bytes"]) == (width, height, offset, stored)
        assert item["lut_offset"] is None and not any(stage[offset+actual:offset+stored])
        pixels = ids(stage[offset:offset+actual])
        assert all(pixel & 0x8000 or (item["name"] == "ball" and pixel == 0) for pixel in pixels)
        offset += stored
    assert offset == len(stage)
    return {"COMBAT/DJWALL.BIN": wall, "COMBAT/DJSTAGE.BIN": stage}


if __name__ == "__main__":
    payloads()
    print("PASS door-only indexed wall delta, 266 added tiles and exact Candidate B VDP1 payload")
