#!/usr/bin/env python3
"""Pack five native Rat-Bird frames and one Saturn VDP1 RGB555 lookup table."""
import argparse
import struct
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "assets/rat-birds"
POSES = ("flap-a", "flap-b", "dive", "hit", "splat")


def rgb555(pixel):
    r, g, b, a = pixel
    assert a in (0, 255)
    if not a:
        return 0
    return 0x8000 | (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def rgba(word):
    if not word:
        return (0, 0, 0, 0)
    return (*[((word >> shift) & 31) * 255 // 31 for shift in (0, 5, 10)], 255)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    frames = [Image.open(ART / f"{pose}.png") for pose in POSES]
    palette = sorted({0, *(rgb555(px) for frame in frames for px in frame.getdata())})
    assert len(palette) <= 16 and 0xFFFF in palette
    palette.extend([0] * (16 - len(palette)))

    payload = bytearray()
    sheet = Image.new("RGBA", (240, 43))
    draw = ImageDraw.Draw(sheet)
    for i, (pose, frame) in enumerate(zip(POSES, frames)):
        height = 20 if pose == "splat" else 24
        assert frame.mode == "RGBA" and frame.size == (40, height)
        assert set(frame.getchannel("A").getdata()) == {0, 255}
        assert (255, 255, 255, 255) in frame.getdata()
        pixels = [palette.index(rgb555(px)) for px in frame.getdata()]
        packed = bytes((left << 4) | right for left, right in zip(pixels[::2], pixels[1::2]))
        reconstructed = [rgba(palette[n]) for b in packed for n in (b >> 4, b & 15)]
        assert reconstructed == list(frame.getdata()), pose
        payload.extend(packed)
        payload.extend(bytes(-len(payload) % 32))
        sheet.alpha_composite(frame, (i*48+4, 28-height))
        draw.text((i*48+3, 32), pose, fill="white", stroke_width=1, stroke_fill="#24242a")

    payload.extend(struct.pack(">16H", *palette))
    assert len(payload) == 2368
    preview = sheet.resize((4*sheet.width, 4*sheet.height), Image.Resampling.NEAREST)
    outputs = {ROOT / "docs/rat-birds-native.png": sheet, ROOT / "docs/rat-birds-4x.png": preview}
    target = ART / "RATBIRD.BIN"
    if args.check:
        assert target.read_bytes() == payload
        for path, expected in outputs.items():
            actual = Image.open(path)
            assert actual.size == expected.size and actual.tobytes() == expected.tobytes()
    else:
        target.write_bytes(payload)
        for path, image in outputs.items():
            image.save(path)


if __name__ == "__main__":
    main()
