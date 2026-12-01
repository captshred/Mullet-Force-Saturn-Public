#!/usr/bin/env python3
"""Pack the production-palette heavy poses as aligned, big-endian RGB555."""
import argparse
import struct
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "assets/heavy-knockback"
POSES = (("recoil", 64, 64), ("plank", 112, 36), ("land", 112, 36))


def rgb555(r, g, b):
    return 0x8000 | r | (g << 5) | (b << 10)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify the committed pack")
    args = parser.parse_args()
    # Index zero is the transparent entry in the production hero palette.
    palette = (ROOT / "assets/gallery/GB0.TGA").read_bytes()[21:786]
    live = {rgb555(r >> 3, g >> 3, b >> 3) for b, g, r in struct.iter_unpack("BBB", palette)}
    pack = bytearray()
    for actor in ("buck", "chuck"):
        for pose, width, height in POSES:
            image = Image.open(ART / f"{actor}-{pose}.png")
            assert image.mode == "RGBA" and image.size == (width, height)
            words = []
            for r, g, b, a in image.getdata():
                assert a in (0, 255)
                color = rgb555(r >> 3, g >> 3, b >> 3) if a else 0
                assert not color or color in live, (actor, pose, color)
                words.append(color)
            pack.extend(struct.pack(f">{width * height}H", *words))
            assert len(pack) % 32 == 0
    assert len(pack) == 48640
    destination = ART / "HEAVY.BIN"
    if args.check:
        assert destination.read_bytes() == pack, "heavy texture pack differs"
    else:
        destination.write_bytes(pack)


if __name__ == "__main__":
    main()
