#!/usr/bin/env python3
"""One transparent eight-pixel RGB555 starburst for all glint sizes."""
import struct
from pathlib import Path

palette = {
    ".": 0,
    "c": (18, 29, 31),
    "p": (29, 18, 31),
    "l": (27, 23, 31),
    "s": (29, 30, 31),
    "w": (31, 31, 31),
}
pixels = (
    "...c....",
    "...s....",
    "..lws...",
    "pswwwslp",
    ".pswwl..",
    "..lws...",
    "...s....",
    "...c....",
)


def word(pixel):
    rgb = palette[pixel]
    if not rgb:
        return 0
    r, g, b = rgb
    return 0x8000 | b << 10 | g << 5 | r


if __name__ == "__main__":
    root = Path(__file__).resolve().parents[2]
    output = root / "assets/arcade-dance-floor/DJSHINE.BIN"
    output.write_bytes(b"".join(struct.pack(">H", word(c)) for row in pixels for c in row))
