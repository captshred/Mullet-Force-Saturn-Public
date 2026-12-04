#!/usr/bin/env python3
"""Stitch the approved sources and append tiles using the resident arcade palette."""
import argparse
import hashlib
import json
import re
import runpy
import struct
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / 'assets/mega-arcade'
OLD = 720
BRIDGE = 80
WIDTH = 1520
HEIGHT = 240
SCALE = 3


def stitch(first, second):
    first = first.resize((OLD*SCALE, HEIGHT*SCALE), Image.Resampling.LANCZOS)
    second = second.resize((OLD*SCALE, HEIGHT*SCALE), Image.Resampling.LANCZOS)
    width = BRIDGE*SCALE
    a = first.crop((first.width-19,0,first.width,first.height)).transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    b = second.crop((0,0,19,second.height)).transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    a = a.resize((width,first.height),Image.Resampling.BICUBIC)
    b = b.resize(a.size,Image.Resampling.BICUBIC)
    # Continue the ceiling grid and floor with uninterrupted architectural
    # samples. Feather only the two short edge joins, outside the cabinets.
    bay = Image.new('RGB',a.size,'#271632')
    bay.paste(second.crop((1464,0,1464+width,105)),(0,0))
    bay.paste(second.crop((1470,566,1470+width,720)),(0,566))
    d = ImageDraw.Draw(bay)
    for y in range(105,566):
        shade=(y*17%11)//3
        d.line((0,y,width,y),fill=(38+shade,21+shade,51+shade))
    for x in (25,80,151,207):
        d.line((x,105,x,566),fill='#4c295e',width=3)
    for y in (211,230,524,550):
        d.line((0,y,width,y),fill='#763365',width=4)
    feather=44
    for x in range(feather):
        alpha=round(255*(1-x/feather)**2)
        left=Image.blend(bay.crop((x,0,x+1,bay.height)),a.crop((x,0,x+1,a.height)),alpha/255)
        y=width-x-1
        right=Image.blend(bay.crop((y,0,y+1,bay.height)),b.crop((y,0,y+1,b.height)),alpha/255)
        bay.paste(left,(x,0))
        bay.paste(right,(y,0))
    d = ImageDraw.Draw(bay)
    x = 92
    d.polygon([(x-7,128),(x+62,118),(x+62,563),(x-7,578)], fill='#22122f')
    d.polygon([(x,134),(x+49,124),(x+49,546),(x,559)], fill='#351b46')
    d.line([(x,134),(x,559)],fill='#603667',width=4)
    d.line([(x+49,124),(x+49,546)],fill='#130b23',width=7)
    for start,color,glow in [(214,'#ff68b7','#9b216a'),(235,'#70e8ff','#205a83')]:
        d.line([(x,start),(x+49,start-6)],fill=glow,width=13)
        d.line([(x,start),(x+49,start-6)],fill=color,width=4)
    d.line([(x,558),(x+49,545)],fill='#673663',width=5)
    result = Image.new('RGB',(WIDTH*SCALE,HEIGHT*SCALE))
    result.paste(first,(0,0))
    result.paste(bay,(first.width,0))
    result.paste(second,(first.width+width,0))
    return result


def pack(master, baseline, output):
    manifest = json.loads((baseline/'manifest.json').read_text())
    palette = (baseline/'ARPAL.BIN').read_bytes()
    words = [v for v, in struct.iter_unpack('>H',palette)]
    colors = [tuple(((word>>shift)&31)*255//31 for shift in (0,5,10)) for word in words[1:]]
    quant = Image.new('P',(1,1))
    quant.putpalette([v for color in colors+[colors[-1]] for v in color])
    artwork = master.resize((WIDTH,HEIGHT),Image.Resampling.LANCZOS)
    extension = artwork.crop((OLD,0,WIDTH,HEIGHT)).quantize(palette=quant,dither=Image.Dither.NONE)
    import sys
    sys.path.insert(0,str(ROOT/'tools'))
    codec = runpy.run_path(str(ROOT/'tools/pack-level1-panorama.py'))
    decoder = runpy.run_path(str(ROOT/'tools/validate-mega-arcade.py'))['decode_block']
    table = [tuple(map(int,m)) for m in re.findall(r'\{(-?\d+),(-?\d+)\}',(baseline/'header.h').read_text())]
    offsets = [v for v, in struct.iter_unpack('>I',(baseline/'AROFF.BIN').read_bytes())]
    data = (baseline/'ARPACK.BIN').read_bytes()
    raw = b''.join(decoder(data[start:end],table) for start,end in zip(offsets,offsets[1:]))
    tiles = [raw[i:i+64] for i in range(0,manifest['tiles']*64,64)]
    oldmap = [v for v, in struct.iter_unpack('>H',(baseline/'ARMAP.BIN').read_bytes())]
    keys = {tile:i for i,tile in enumerate(tiles)}
    cells = []
    runtime = Image.new('RGB',(WIDTH,HEIGHT))
    for first in range(0,WIDTH,128):
        for y in range(0,HEIGHT,8):
            for x in range(first,first+128,8):
                column=min(x,WIDTH-8)
                if column<OLD:
                    index=oldmap[(column//128*30+y//8)*16+column//8%16]
                else:
                    tile=bytes(min(i,254)+1 for i in extension.crop((column-OLD,y,column-OLD+8,y+8)).tobytes())
                    index=keys.setdefault(tile,len(tiles))
                    if index==len(tiles):tiles.append(tile)
                cells.append(index)
                if x<WIDTH:
                    rgb=Image.new('RGB',(8,8))
                    rgb.putdata([colors[i-1] for i in tiles[index]])
                    runtime.paste(rgb,(x,y))
    raw=b''.join(tiles)
    blocks=[list(codec['tokens'](raw[i:i+512].ljust(512,b'\0'))) for i in range(0,len(raw),512)]
    table,codes=codec['huffman'](blocks)
    offsets=[]
    packed=bytearray()
    for i,block in enumerate(blocks):
        assert len(packed)<=i*512
        offsets.append(len(packed))
        packed.extend(codec['encode'](block,codes))
    offsets.append(len(packed))
    packed.extend(bytes(-len(packed)%4))
    files={'ARPACK.BIN':bytes(packed),'AROFF.BIN':struct.pack(f'>{len(offsets)}I',*offsets),
           'ARMAP.BIN':struct.pack(f'>{len(cells)}H',*cells),'ARPAL.BIN':palette,
           'ARCADE.SEQ':(baseline/'ARCADE.SEQ').read_bytes()}
    stats=dict(source_dimensions=master.size,dimensions=(WIDTH,HEIGHT),
               map_dimensions=((WIDTH+127)//128*16,30),palette_colors=255,
               tiles=len(tiles),blocks=len(blocks),packed_data_bytes=offsets[-1],
               low_work_ram=len(blocks)*512,music=manifest['music'])
    stats['files']={n:dict(bytes=len(d),sha256=hashlib.sha256(d).hexdigest()) for n,d in files.items()}
    limits=dict(TILES=len(tiles),BLOCKS=len(blocks),PACK_BYTES=len(packed),
                PACK_DATA_BYTES=offsets[-1],OFFSET_BYTES=len(files['AROFF.BIN']),
                MAP_BYTES=len(files['ARMAP.BIN']),HUFF_NODES=len(table),SEQ_BYTES=len(files['ARCADE.SEQ']))
    assert stats['low_work_ram']<=1284*512
    assert limits['MAP_BYTES']+limits['OFFSET_BYTES']+8+len(tiles)*2<=36800+5140+8+10265*2
    output.mkdir(parents=True,exist_ok=True)
    for n,d in files.items():(output/n).write_bytes(d)
    (output/'manifest.json').write_text(json.dumps(stats,indent=2)+'\n')
    header='#ifndef MF_MEGA_ARCADE_DATA_H\n#define MF_MEGA_ARCADE_DATA_H\n'
    header+=''.join(f'#define MF_ARCADE_{k} {v}u\n' for k,v in limits.items())
    header+='#ifdef MF_ARCADE_BACKGROUND_DECODER\n'
    header+='static const short mf_arcade_huffman[MF_ARCADE_HUFF_NODES][2]={'+','.join('{%d,%d}'%p for p in table)+'};\n#endif\n#endif\n'
    (output/'header.h').write_text(header)
    print(json.dumps(stats,indent=2))
    return runtime


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('first','second','baseline','output','review'):parser.add_argument(name,type=Path)
    args=parser.parse_args()
    master=stitch(Image.open(args.first).convert('RGB'),Image.open(args.second).convert('RGB'))
    args.review.mkdir(parents=True,exist_ok=True)
    master.save(args.review/'stitched-master.png')
    master.crop((560*SCALE,0,960*SCALE,HEIGHT*SCALE)).save(args.review/'seam-detail.png')
    runtime=pack(master,args.baseline,args.output)
    runtime.save(args.review/'saturn-panorama.png')
    viewports=[runtime.crop((x,0,x+320,240)) for x in range(500,841,8)]
    viewports[0].save(args.review/'320px-scroll.gif',save_all=True,append_images=viewports[1:],
                     duration=80,loop=0,optimize=False)
