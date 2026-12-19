"""Run with the private logo PNG and stereo WAV, in that order."""
import hashlib
import sys
import wave
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter
from level2_audio_assets import voice

cd = Path(__file__).resolve().parents[1] / 'assets/cd'
logo = Image.open(sys.argv[1])
assert logo.mode == 'RGB' and logo.size == (1844, 853)
# Near-black noise reaches the canvas edges. Measure the silhouette without
# masking the shadows inside it. Preserve narrow highlights during reduction.
bounds = Image.fromarray(np.asarray(logo).max(axis=2) > 12).getbbox()
assert bounds == (86, 24, 1762, 835)
crop = logo.crop(bounds)
size = (304, round(304 * crop.height / crop.width))
assert size == (304, 147)
channels = []
for band in crop.split():
    light = (np.asarray(band, dtype=np.float32) / 255) ** 1.6
    small = Image.fromarray(light).resize(size, Image.Resampling.LANCZOS)
    channels.append(np.clip(np.asarray(small), 0, 1) ** (1/1.6))
logo = Image.fromarray(np.rint(np.stack(channels, axis=2) * 255).astype('uint8'))
logo = logo.filter(ImageFilter.UnsharpMask(radius=0.8, percent=35, threshold=6))

# Seven rows per glyph. Shear toward the right and bevel with a warm edge.
glyphs = {
    'P': [30, 27, 27, 30, 24, 24, 24],
    'R': [30, 27, 27, 30, 28, 30, 27],
    'E': [31, 24, 24, 30, 24, 24, 31],
    'S': [15, 24, 24, 14, 3, 3, 30],
    'T': [31, 12, 12, 12, 12, 12, 12],
    'A': [14, 27, 27, 31, 27, 27, 27],
    ' ': [0]*7,
}
mask = Image.new('L', (208, 28))
for i, c in enumerate('PRESS START'):
    for y, row in enumerate(glyphs[c]):
        for x in range(5):
            if row & (16 >> x):
                left = 4 + 18*i + x*3 + 6-y
                mask.paste(255, (left, 2+y*3, left+3, 5+y*3))
prompt = Image.new('RGB', mask.size)
prompt.paste('#913408', (0, 2), mask.filter(ImageFilter.MaxFilter(3)))
for y in range(28):
    prompt.paste('#fff6d5' if y < 13 else '#ffbd46', (0,y,208,y+1),
                 mask.crop((0,y,208,y+1)))

prompt = prompt.resize((104, 14), Image.Resampling.LANCZOS)

def rgb555(image):
    r, g, b = ((np.asarray(image, dtype=np.uint16) * 31 + 127) // 255).transpose(2,0,1)
    return (0x8000 | b << 10 | g << 5 | r).astype('>u2').tobytes()

with wave.open(sys.argv[2]) as wav:
    assert wav.getparams()[:4] == (2, 2, 44100, 308700)
    stereo = np.frombuffer(wav.readframes(308700), '<i2').reshape(-1,2).astype(float)
# Last excursion above -50.3 dBFS, rounded up for aligned transfer.
end = (np.where(abs(stereo) > 100)[0][-1] + 16) & ~15
assert end == 231392
mono = stereo[:end].mean(axis=1)
mono[-882:] *= np.linspace(1, 0, 882)
pcm = mono.round().astype('>i2').tobytes()
_, data = voice((cd/'FX.TON').read_bytes(), 2)
boom = data[:15840]
assert hashlib.sha256(boom).hexdigest() == 'babcdea5af0ba835ad35a0c923cd4c5cfc7d28cc2d8fe938ec527dc4d36cd7aa'
(cd.parent/'title/TITLE.BIN').write_bytes(rgb555(logo) + rgb555(prompt) + pcm + boom)
print(end/44100, abs(mono).max())

# Decode the packed words so both previews show the exact runtime textures.
packed = np.fromfile(cd.parent/'title/TITLE.BIN', dtype='>u2')
screen = Image.new('RGB', (320, 240))
offset = 0
for w, h, x, y in [(304, 147, 8, 21), (104, 14, 108, 192)]:
    words = packed[offset:offset+w*h].reshape(h, w)
    assert np.all(words & 0x8000) and w % 8 == 0 and offset % 16 == 0
    rgb = np.stack([(words >> shift) & 31 for shift in (0, 5, 10)], axis=2)
    screen.paste(Image.fromarray(((rgb << 3) | (rgb >> 2)).astype('uint8')), (x,y))
    offset += w*h
out = cd.parents[1]/'docs/title'
screen.save(out/'hq.png')
screen.resize((1280, 960), Image.Resampling.NEAREST).save(out/'hq-4x.png')
