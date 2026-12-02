#!/usr/bin/env python3
"""Pack the authored Rat-Bird sprites using the stable hero RGB555 palette."""
import argparse
import struct
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "assets/rat-birds"
POSES = ("flap-a", "flap-b", "dive", "hit", "splat")

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--check", action="store_true")
args = parser.parse_args()
raw = (ROOT / "assets/gallery/GB0.TGA").read_bytes()[18:786]
palette = {
    (r >> 3, g >> 3, b >> 3): i + 1
    for i, (b, g, r) in enumerate(struct.iter_unpack("BBB", raw))
    if 0 < i < 255
}
payload = bytearray()
sheet = Image.new("RGBA", (230, 43))
draw = ImageDraw.Draw(sheet)
for i, pose in enumerate(POSES):
    height = 16 if pose == "splat" else 20
    sprite = Image.open(ART / f"{pose}.png")
    assert sprite.mode == "RGBA" and sprite.size == (32, height)
    assert set(sprite.getchannel("A").getdata()) == {0, 255}
    assert (255, 255, 246, 255) in sprite.getdata(), f"{pose} lost its tooth highlight"
    for r, g, b, a in sprite.getdata():
        payload.append(palette[r >> 3, g >> 3, b >> 3] if a else 0)
    assert len(payload) % 32 == 0
    display_height = 19 if pose == "splat" else 24
    display = sprite.resize((38, display_height), Image.Resampling.NEAREST)
    original_box, visible_box = sprite.getbbox(), display.getbbox()
    for first, last in ((0, 2), (1, 3)):
        assert 100*(visible_box[last]-visible_box[first]) >= 115*(original_box[last]-original_box[first])
    sheet.alpha_composite(display, (i * 46 + 4, 28 - display_height))
    draw.text((i * 46 + 3, 32), pose, fill="white", stroke_width=1, stroke_fill="#24242a")
assert len(payload) == 3072
dest = ART / "RATBIRD.BIN"
preview = sheet.resize((4*sheet.width, 4*sheet.height), Image.Resampling.NEAREST)
if args.check:
    assert dest.read_bytes() == payload
    assert Image.open(ROOT / "docs/rat-birds-native.png").tobytes() == sheet.tobytes()
    assert Image.open(ROOT / "docs/rat-birds-4x.png").tobytes() == preview.tobytes()
else:
    dest.write_bytes(payload)
    sheet.save(ROOT / "docs/rat-birds-native.png")
    preview.save(ROOT / "docs/rat-birds-4x.png")
