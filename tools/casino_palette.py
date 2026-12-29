"""Shared Saturn palette conversion for casino backgrounds."""
import numpy as np
from PIL import Image


def quantize(native):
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
    return colors, indexed
