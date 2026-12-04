#!/usr/bin/env python3
"""Remove the transition bay from the approved master and indexed tile map."""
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
REMOVED = 80
WIDTH = 1440
HEIGHT = 240
SCALE = 3


def stitch(previous):
    assert previous.size == ((WIDTH+REMOVED)*SCALE, HEIGHT*SCALE)
    result = Image.new('RGB',(WIDTH*SCALE,HEIGHT*SCALE))
    result.paste(previous.crop((0,0,OLD*SCALE,HEIGHT*SCALE)))
    result.paste(previous.crop(((OLD+REMOVED)*SCALE,0,previous.width,previous.height)),(OLD*SCALE,0))
    return result


def pack(master, baseline, output):
    manifest = json.loads((baseline/'manifest.json').read_text())
    assert manifest['dimensions'] == [WIDTH+REMOVED,HEIGHT]
    palette = (baseline/'ARPAL.BIN').read_bytes()
    words = [v for v, in struct.iter_unpack('>H',palette)]
    colors = [tuple(((word>>shift)&31)*255//31 for shift in (0,5,10)) for word in words[1:]]
    import sys
    sys.path.insert(0,str(ROOT/'tools'))
    codec = runpy.run_path(str(ROOT/'tools/pack-level1-panorama.py'))
    decoder = runpy.run_path(str(ROOT/'tools/validate-mega-arcade.py'))['decode_block']
    table = [tuple(map(int,m)) for m in re.findall(r'\{(-?\d+),(-?\d+)\}',(baseline/'header.h').read_text())]
    offsets = [v for v, in struct.iter_unpack('>I',(baseline/'AROFF.BIN').read_bytes())]
    data = (baseline/'ARPACK.BIN').read_bytes()
    raw = b''.join(decoder(data[start:end],table) for start,end in zip(offsets,offsets[1:]))
    previous_tiles = [raw[i:i+64] for i in range(0,manifest['tiles']*64,64)]
    oldmap = [v for v, in struct.iter_unpack('>H',(baseline/'ARMAP.BIN').read_bytes())]
    tiles, keys = [], {}
    cells = []
    runtime = Image.new('RGB',(WIDTH,HEIGHT))
    for first in range(0,WIDTH,128):
        for y in range(0,HEIGHT,8):
            for x in range(first,first+128,8):
                column=min(x,WIDTH-8)
                source=column if column<OLD else column+REMOVED
                tile=previous_tiles[oldmap[(source//128*30+y//8)*16+source//8%16]]
                index=keys.setdefault(tile,len(tiles))
                if index==len(tiles):
                    tiles.append(tile)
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
    for name in ('baseline','output','review'):parser.add_argument(name,type=Path)
    args=parser.parse_args()
    previous=Image.open(args.baseline/'stitched-master.png').convert('RGB')
    master=stitch(previous)
    args.review.mkdir(parents=True,exist_ok=True)
    master.save(args.review/'stitched-master.png')
    start,end=600*SCALE,920*SCALE
    before=previous.crop((start,0,end,previous.height))
    after=master.crop((start,0,end,master.height))
    comparison=Image.new('RGB',(end-start,2*(previous.height+34)),'#171521')
    draw=ImageDraw.Draw(comparison)
    for i,(label,panel) in enumerate((('Before | 80 px transition bay',before),('After | original pillar at the join',after))):
        top=i*(previous.height+34)
        draw.text((12,top+8),label,fill='white')
        comparison.paste(panel,(0,top+34))
    comparison.save(args.review/'seam-detail.png')
    runtime=pack(master,args.baseline,args.output)
    runtime.save(args.review/'saturn-panorama.png')
    viewports=[runtime.crop((x,0,x+320,240)) for x in range(500,841,8)]
    viewports[0].save(args.review/'320px-scroll.gif',save_all=True,append_images=viewports[1:],
                     duration=80,loop=0,optimize=False)
