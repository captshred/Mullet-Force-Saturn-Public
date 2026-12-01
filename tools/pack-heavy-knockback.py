#!/usr/bin/env python3
"""Pack owner-supplied heavy poses using clothing ramps from the live hero palette."""
import argparse
import struct
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "assets/heavy-knockback"
POSES = (("recoil", 48, 48), ("plank", 96, 32), ("land", 96, 32))

# RGB values are expanded RGB555 swatches sampled from the standing actors.
RAMPS = {
    "buck_jacket": ((41, 41, 49), (98, 115, 156), (115, 131, 172),
                    (139, 148, 189), (172, 189, 213), (197, 213, 230),
                    (222, 222, 230), (238, 246, 255)),
    "buck_denim": ((16, 24, 41), (24, 32, 57), (32, 41, 74), (41, 57, 90),
                   (57, 74, 115), (74, 90, 131), (90, 106, 156), (115, 131, 172)),
    "chuck_jacket": ((8, 8, 24), (16, 24, 49), (16, 32, 65), (24, 41, 82),
                     (32, 49, 98), (41, 65, 123), (74, 82, 106), (156, 156, 172)),
    "chuck_denim": ((8, 16, 32), (16, 32, 65), (24, 41, 90), (32, 57, 106),
                    (49, 74, 139), (57, 90, 156), (74, 106, 172), (115, 139, 180)),
    "chuck_hair": ((32, 0, 0), (49, 8, 8), (65, 16, 8), (82, 24, 16),
                   (98, 24, 8), (106, 24, 16), (115, 32, 16), (131, 41, 16)),
}


def rgb555(r, g, b):
    return 0x8000 | r | (g << 5) | (b << 10)


def matched_color(actor, pose, x, y, rgb):
    r, g, b = rgb
    luminance = (r * 3 + g * 6 + b) // 10
    recoil = pose == "recoil"
    if actor == "chuck" and (x < (22 if recoil else 33)) and (not recoil or y < 20):
        if r - g >= 36 and g * 2 <= r and b <= g + 7:
            return ramp("chuck_hair", luminance, 18, 124)
    if actor == "buck" and b >= g and abs(r - g) <= 26 and abs(b - r) <= 40:
        jacket = x < 24 and y < 31 if recoil else 23 <= x < 47
        if jacket and luminance >= 43:
            return ramp("buck_jacket", luminance, 40, 227)
        trousers = 10 <= x < 36 and 26 <= y < 41 if recoil else 47 <= x < 79
        if trousers and luminance >= 27:
            return ramp("buck_denim", luminance, 30, 141)
    if actor == "chuck" and b > g and b - r >= 15:
        jacket = x < 23 and y < 31 if recoil else 29 <= x < 51
        if jacket:
            return ramp("chuck_jacket", luminance, 21, 177)
        trousers = 8 <= x < 36 and 26 <= y < 42 if recoil else 51 <= x < 79
        if trousers:
            return ramp("chuck_denim", luminance, 21, 177)
    return rgb555(r >> 3, g >> 3, b >> 3)


def ramp(name, value, low, high):
    shades = RAMPS[name]
    span = high - low
    index = min(span, max(0, value - low)) * (len(shades) - 1)
    return rgb555(*((c * 31 + 127) // 255 for c in shades[(index + span // 2) // span]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify the committed pack")
    args = parser.parse_args()
    palette = (ROOT / "assets/gallery/GB0.TGA").read_bytes()[18:786]
    live = {rgb555(r >> 3, g >> 3, b >> 3) for b, g, r in struct.iter_unpack("BBB", palette)}
    for shades in RAMPS.values():
        assert all(rgb555(*((c * 31 + 127) // 255 for c in rgb)) in live for rgb in shades)

    pack = bytearray()
    for actor in ("buck", "chuck"):
        for pose, width, height in POSES:
            image = Image.open(ART / f"{actor}-{pose}.png")
            assert image.mode == "RGBA" and image.size == (width, height)
            words = []
            for i, (r, g, b, a) in enumerate(image.getdata()):
                assert a in (0, 255)
                words.append(matched_color(actor, pose, i % width, i // width, (r, g, b)) if a else 0)
            pack.extend(struct.pack(f">{width * height}H", *words))
            assert len(pack) % 32 == 0
    assert len(pack) == 33792
    destination = ART / "HEAVY.BIN"
    if args.check:
        assert destination.read_bytes() == pack, "heavy texture pack differs"
    else:
        destination.write_bytes(pack)


if __name__ == "__main__":
    main()
