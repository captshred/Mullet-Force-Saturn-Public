#!/usr/bin/env python3
"""Repack the approved indexed wall with the stage at its final world position."""
import argparse
from pathlib import Path
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BASELINE = "5a48e91a5acca6672610247c94e2a7ae8d648155"
ASSETS = Path("assets/arcade-dance-floor")
WIDTH, HEIGHT = 720, 88
MAP_BYTES = 90 * 11 * 2
SHIFT = 150
STAIRWELL_START = 2104 - 1440


def base_wall():
    return subprocess.check_output(
        ["git", "show", f"{BASELINE}:{ASSETS / 'DJWALL.BIN'}"], cwd=ROOT)


def decode(data):
    names = struct.unpack(">990H", data[:MAP_BYTES])
    cells = data[MAP_BYTES:]
    assert len(cells) % 64 == 0 and max(names) < len(cells) // 64
    return [b"".join(cells[tile*64+y%8*8:tile*64+y%8*8+8]
                     for tile in names[y//8*90:(y//8+1)*90])
            for y in range(HEIGHT)]


def relocate(original, clean):
    rows = []
    for installed, bare in zip(decode(original), decode(clean), strict=True):
        stage_pixels = [(x, pixel) for x, pixel in enumerate(installed[:STAIRWELL_START])
                        if pixel != bare[x]]
        row = bytearray(installed)
        for x, _ in stage_pixels:
            row[x] = bare[x]
        for x, pixel in stage_pixels:
            assert SHIFT <= x < STAIRWELL_START
            row[x-SHIFT] = pixel
        assert row[STAIRWELL_START:] == installed[STAIRWELL_START:]
        rows.append(bytes(row))

    # Keep the base wall patterns and deduplicate all moved cells exactly.
    patterns = [clean[i:i+64] for i in range(MAP_BYTES, len(clean), 64)]
    ids = {pattern: index for index, pattern in enumerate(patterns)}
    names = []
    for y in range(0, HEIGHT, 8):
        for x in range(0, WIDTH, 8):
            tile = b"".join(row[x:x+8] for row in rows[y:y+8])
            if tile not in ids:
                ids[tile] = len(patterns)
                patterns.append(tile)
            names.append(ids[tile])
    payload = struct.pack(">990H", *names) + b"".join(patterns)
    assert decode(payload) == rows
    return payload


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    result = relocate(base_wall(), (ROOT / ASSETS / "DANCEWAL.BIN").read_bytes())
    args.output.write_bytes(result)
    print(f"{(len(result)-MAP_BYTES)//64} tiles, {len(result)} bytes")
