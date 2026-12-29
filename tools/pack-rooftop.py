"""Pack the full owner-provided roof.png, preserving its 3:1 framing."""
from pathlib import Path
import struct
import sys
from PIL import Image, ImageFilter
from casino_palette import quantize

root = Path(__file__).resolve().parents[1]
source = Image.open(sys.argv[1]).convert("RGB")
assert source.size == (2172, 724)
frame = source.resize((720, 240), Image.Resampling.LANCZOS)
colors, indexed = quantize(frame.filter(ImageFilter.UnsharpMask(.65, 50, 3)))
data = bytearray(struct.pack(">256H", *colors))
for y in range(0, 240, 8):
    for x in range(0, 720, 8):
        data.extend(indexed.crop((x, y, x+8, y+8)).tobytes())
(root/"assets/casino/ROOF.BIN").write_bytes(data)

# Decode the packed tiles for review, including hardware channel rounding.
proof = Image.new("P", frame.size)
proof.putpalette([(c>>s & 31)*255//31 for c in colors for s in (0,5,10)])
for n in range(2700):
    tile = Image.frombytes("P", (8,8), bytes(data[512+n*64:576+n*64]))
    proof.paste(tile, (n%90*8, n//90*8))
proof.convert("RGB").save(root/"docs/midnight-rooftop/Roof.png")
