"""Pack the approved Purple Spade panels (left, right) into Saturn RGB555 and row-major 8x8 cells."""
from pathlib import Path
import struct
import sys
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
def extend(original):
    """Prepend approved tiles in each row without re-quantizing the original."""
    folder = root/'docs/secret-casino/phase4b4'
    palette = [tuple((c>>s & 31)*255//31 for s in (0,5,10))
               for c in struct.unpack_from('>256H', original)]
    lookup = {rgb:i for i,rgb in enumerate(palette) if i}
    extension = Image.open(folder/'Extension.png').convert('RGB')
    assert extension.size == (568,240)
    indices = Image.frombytes('P', extension.size, bytes(lookup[c] for c in struct.iter_unpack("BBB", extension.tobytes())))
    result = bytearray(original[:512])
    for row in range(30):
        for x in range(0,568,8):
            result.extend(indices.crop((x,row*8,x+8,row*8+8)).tobytes())
        start = 512+row*180*64
        result.extend(original[start:start+180*64])
    return bytes(result)

runtime = root/'assets/casino/CASINO.BIN'
if len(sys.argv)==1:
    # Repack from a checkout with either the original or extended layout.
    data = runtime.read_bytes()
    stride = (len(data)-512)//30
    assert stride in (180*64,251*64)
    original = data[:512]+b''.join(data[end-180*64:end] for end in range(512+stride,len(data)+1,stride))
    runtime.write_bytes(extend(original))
    sys.exit(0)

def panel(path):
    source = Image.open(path).convert('RGB')
    assert source.width == 3 * source.height
    return np.asarray(source.resize((720,240), Image.Resampling.LANCZOS), dtype=float)

left,right = map(panel,sys.argv[1:3])
pixels = np.concatenate([left,right],axis=1)
# Carry the last ceiling bay to the first right beam. Bridge the unoccupied
# wallpaper and dado with material sampled from the same row of each panel.
for top,bottom,period,radius in [(0,20,46,14),(20,34,12,10),(34,114,28,9),
                                 (114,169,25,8),(169,240,22,21)]:
    for dx in range(-radius,radius):
        a = left[top:bottom,720+dx-(period if dx>=0 else 0)]
        b = right[top:bottom,dx+(period if dx<0 else 0)]
        if top==34 and dx<0:
            b = left[top:bottom,719-dx-period]
        if top==114 and dx<0:
            b = left[top:bottom,719-dx-period]
        weight = (dx+radius)/(2*radius)
        pixels[top:bottom,720+dx] = a*(1-weight)+b*weight
native = Image.fromarray(np.rint(pixels).astype('uint8'))
# Reserve transparent index 0. Refine the palette against the native pixels.
indexed = native.quantize(255, method=Image.Quantize.MEDIANCUT, kmeans=3)
palette = indexed.getpalette()
colors = [0]
for i in range(255):
    r,g,b = (round(v*31/255) for v in palette[i*3:i*3+3])
    colors.append(0x8000 | r | g<<5 | b<<10)
# Quantization to the hardware grid can collapse many dark shades.
# Spend freed entries on the largest remaining population-weighted errors.
colors = list(dict.fromkeys(colors))
pixels = np.asarray(native, dtype=np.int32).reshape(-1,3)
grid = (pixels*31+127)//255
codes, counts = np.unique(32768+grid @ [1,32,1024], return_counts=True)
def rgb(code):
    return ((code >> np.array([0,5,10])) & 31)*255//31
def distance(values,code):
    return ((values-rgb(code))**2) @ [3,4,2]
values = rgb(codes[:,None])
errors = np.minimum.reduce([distance(values,c) for c in colors[1:]])
while len(colors)<256:
    c = int(codes[np.argmax(errors*counts)])
    colors.append(c)
    errors = np.minimum(errors,distance(values,c))
assert len(set(colors)) == 256
# Match against decoded colors, without adding dither to neon edges.
best = np.full(len(pixels), 1<<30)
indices = np.zeros(len(pixels), dtype=np.uint8)
for i,c in enumerate(colors[1:],1):
    error = distance(pixels,c)
    indices[error < best] = i
    best = np.minimum(best,error)
indexed = Image.frombytes('P',native.size,indices.tobytes())
cells = b''.join(indexed.crop((x,y,x+8,y+8)).tobytes()
                 for y in range(0,240,8) for x in range(0,1440,8))
payload = struct.pack('>256H', *colors) + cells
runtime.write_bytes(extend(payload))
# Decode the actual packed stream for the native-size proof.
proof = Image.new('P',native.size)
proof.putpalette([(c>>s & 31)*255//31 for c in struct.unpack_from('>256H',payload)
                  for s in (0,5,10)])
for n in range(5400):
    tile = Image.frombytes('P',(8,8),payload[512+n*64:576+n*64])
    proof.paste(tile,(n%180*8,n//180*8))
proof.convert('RGB').save(root/'docs/secret-casino/native.png')
proof.crop((608,0,832,240)).resize((672,720),Image.Resampling.NEAREST).save(root/'docs/secret-casino/seam.png')
frames = [proof.crop((x,0,x+320,240)) for x in range(1120,-1,-8)]
frames[0].save(root/'docs/secret-casino/scroll.gif',save_all=True,append_images=frames[1:],
               duration=[700]+[70]*(len(frames)-2)+[900],loop=0,optimize=False)
