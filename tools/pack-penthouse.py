"""Pack the owner PNG supplied as argv[1]. Same cell and CRAM order as CASINO.BIN."""
from pathlib import Path
from math import exp, pi, sin
import sys
import struct
from PIL import Image, ImageFilter
from casino_palette import quantize
from level1_audio import build_ton

root = Path(__file__).resolve().parents[1]
assets = root/'assets/casino'
docs = root/'docs/secret-casino/phase4b5'
source = Image.open(sys.argv[1]).convert('RGB')
assert source.size == (1536,1024)
room = source.resize((320,240),Image.Resampling.LANCZOS).filter(ImageFilter.UnsharpMask(.6,55,3))
# Reveal a recessed, dimmed inset behind the six sliding columns.
cabin = room.crop((5,40,17,128)).resize((48,88),Image.Resampling.NEAREST)
cabin = cabin.point(lambda x:x//3)
cabin.paste(room.crop((136,166,184,169)).point(lambda x:x//2),(0,48))
cabin.paste(room.crop((136,177,184,193)).point(lambda x:x//2),(0,72))
atlas = Image.new('RGB',(320,256))
atlas.paste(room)
for row in range(11):
    for col in range(6):
        n = row*6+col
        atlas.paste(cabin.crop((8*col,8*row,8*col+8,8*row+8)),(n%40*8,240+n//40*8))
palette,indexed = quantize(atlas)
payload = bytearray(struct.pack('>256H',*palette))
proof = Image.new('P',room.size)
proof.putpalette([(c>>s&31)*255//31 for c in palette for s in (0,5,10)])
for n in range(1266):
    x,y = n%40*8,n//40*8
    payload.extend(indexed.crop((x,y,x+8,y+8)).tobytes())
    if n<1200:
        proof.paste(Image.frombytes('P',(8,8),bytes(payload[-64:])),(x,y))
(assets/'PENT.BIN').write_bytes(payload)
proof.convert('RGB').save(docs/'Lobby.png')

# Short inharmonic bell strike, one-shot on the idle volleyball channel.
pcm = bytes(round(70*(sin(2*pi*1080*i/11025)+.44*sin(2*pi*2851*i/11025))*
                  exp(-8*i/11025)*min(1,i/35))&255 for i in range(6400))
tone = build_ton([dict(pcm=pcm,rate=11025,root=60,bits=8,frames=len(pcm),loop=False,tl=0)])
assert len(tone)==6492
(assets/'LIFT.TON').write_bytes(tone)
