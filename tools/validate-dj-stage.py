#!/usr/bin/env python3
"""Lock production DJ stage payloads to approved Candidate B."""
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


def payloads():
    report = json.loads((APPROVED / "resources.json").read_text())
    wall = (ASSETS / "DJWALL.BIN").read_bytes()
    stage = (ASSETS / "DJSTAGE.BIN").read_bytes()
    assert wall == (APPROVED / "wall-map-tiles.bin").read_bytes()
    assert stage == (APPROVED / "sprites.bin").read_bytes()
    assert len(wall) == report["wall_payload_bytes"] == MAP_BYTES + 267 * 64
    assert len(stage) == report["sprite_bank_bytes"] == 4768
    assert sha256(wall).hexdigest() == report["wall_payload_sha256"] == "a16ed184fc778276d4168a7ed31430692097fa985edd3a5b6ce4e81e36aa1592"
    assert sha256(stage).hexdigest() == report["sprite_bank_sha256"] == "f64f57e3b304ddf11db99c1b43d151ae8ba3ca8f09c0efef716b542124dbdc32"
    previous = (ASSETS / "DANCEWAL.BIN").read_bytes()
    assert wall[MAP_BYTES:len(previous)] == previous[MAP_BYTES:]
    old_map, wall_map = ids(previous[:MAP_BYTES]), ids(wall[:MAP_BYTES])
    assert max(wall_map) == 266 and len(set(wall_map) - set(range(28))) == 239
    assert all(old == new or col % 90 >= 57 for col, (old, new) in enumerate(zip(old_map, wall_map)))
    assert all(wall[MAP_BYTES:]), "NBG1 wall must use opaque ARPAL entries"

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
    print("PASS approved DJ wall and stage bytes, NBG1 tile prefix, RGB555 and upload alignment")
