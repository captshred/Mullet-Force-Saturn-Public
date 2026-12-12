"""Pack the approved Concept B PNG into Saturn RGB555 and row-major 8x8 cells."""
from pathlib import Path
import struct
import sys
from PIL import Image

root = Path(__file__).resolve().parents[1]
source = Image.open(sys.argv[1]).convert('RGB')
assert source.width == 3 * source.height
native = source.resize((720,240), Image.Resampling.LANCZOS)
# Reserve transparent index 0. Refine the palette against the native pixels.
indexed = native.quantize(255, method=Image.Quantize.MEDIANCUT, kmeans=3)
palette = indexed.getpalette()
colors = [0]
for i in range(255):
    r,g,b = (round(v*31/255) for v in palette[i*3:i*3+3])
    colors.append(0x8000 | r | g<<5 | b<<10)
cells = b''.join(indexed.crop((x,y,x+8,y+8)).tobytes()
                 for y in range(0,240,8) for x in range(0,720,8))
payload = struct.pack('>256H', *colors) + bytes(p+1 for p in cells)
(root/'assets/casino/CASINO.BIN').write_bytes(payload)
# Decode the actual packed stream for the native-size proof.
proof = Image.new('P',native.size)
proof.putpalette([(c>>s & 31)*255//31 for c in struct.unpack_from('>256H',payload)
                  for s in (0,5,10)])
for n in range(2700):
    tile = Image.frombytes('P',(8,8),payload[512+n*64:576+n*64])
    proof.paste(tile,(n%90*8,n//90*8))
proof.convert('RGB').save(root/'docs/secret-casino/native.png')
