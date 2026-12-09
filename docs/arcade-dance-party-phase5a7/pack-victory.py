"""Pack approved palette indices for the Jo Engine's TGA palette layout."""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ART = ROOT / "docs/arcade-victory-proportion-correction"
PALETTE = Image.open(ROOT / "assets/gallery/GC2.TGA").getpalette()
PAYLOAD = ROOT / "assets/arcade-dance-floor/VPOSE.BIN"

packed = bytearray()
for name, height in (("buck", 98), ("chuck", 100)):
    pose = Image.open(ART / f"{name}-victory.png")
    assert pose.mode == "P" and pose.size == (72, height)
    assert pose.info["transparency"] == 0
    pixels = pose.tobytes()
    palette = pose.getpalette()
    for index in set(pixels) - {0}:
        assert index < 255
        assert all(palette[i] >> 3 == PALETTE[i] >> 3 for i in range(3*index, 3*index+3))
    packed.extend(pixel + 1 if pixel else 0 for pixel in pixels)
PAYLOAD.write_bytes(packed)
