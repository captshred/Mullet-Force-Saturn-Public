#!/usr/bin/env python3
"""Convert private Phase A exports into public, native-size VDP1 textures."""

import argparse
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image, ImageDraw

OMIT = {'idle-04', 'gum-shot-03', 'jump-kick-03'}
ROOT = Path(__file__).resolve().parents[1]
ALIGN = 32


def strips(image, count):
    alpha = image.getchannel('A')
    height = image.height
    costs = {(0, 0): (0, [])}
    for n in range(1, count + 1):
        for end in range(n, height + 1):
            candidates = []
            for start in range(n-1, end):
                previous = costs.get((n-1, start))
                if previous is None:
                    continue
                bounds = alpha.crop((0, start, image.width, end)).getbbox()
                if not bounds:
                    continue
                left, _, right, _ = bounds
                width = (right-left+7)//8*8
                size = (width*(end-start)+ALIGN-1)//ALIGN*ALIGN
                candidates.append((previous[0]+size, previous[1]+[(left,start,left+width,end)]))
            if candidates:
                costs[n,end] = min(candidates)
    return costs[count,height]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('private_source', type=Path)
    parser.add_argument('private_preview', type=Path)
    args = parser.parse_args()
    out = ROOT/'assets/roxie'
    reference = args.private_source
    manifest = json.loads((reference/'manifest.json').read_text())
    records = [record for cycle in manifest['cycles'].values() for record in cycle
               if Path(record['file']).stem not in OMIT] + manifest['effects']
    assert len(records) == 22
    images = [Image.open(reference/r['file']).convert('RGBA') for r in records]
    options = [[strips(im,n) for n in range(1,5 if i < 20 else 2)] for i,im in enumerate(images)]
    plans = [(opts[0][0],0) for opts in options]
    # First keep definition usage low, then reclaim enough bytes for the shared area reserve.
    while sum(cost for cost,_ in plans) > 71680:
        swaps = [(cost-option[0],i,j) for i,(cost,last) in enumerate(plans)
                 for j,option in enumerate(options[i]) if j == last+1]
        saving,i,j = max(swaps)
        if saving <= 0:
            raise ValueError('Cannot fit Roxie in the texture budget')
        plans[i] = options[i][j][0],j

    arrays = [np.asarray(im) for im in images]
    rgb5 = np.concatenate([a[a[:,:,3]>0,:3]>>3 for a in arrays])
    samples = Image.fromarray(((rgb5<<3)|(rgb5>>2)).reshape(1,-1,3))
    colors = np.asarray(samples.quantize(colors=254, dither=Image.Dither.NONE).getpalette()[:762],
                        dtype=np.uint8).reshape(-1,3)>>3
    # Use the nearest actual Saturn color rather than the unrounded palette assignment.
    lookup = {}
    for rgb in np.unique(rgb5,axis=0):
        distances = np.sum((colors.astype(np.int16)-rgb)**2,axis=1)
        lookup[tuple(rgb)] = int(distances.argmin())+1
    table = np.zeros((32,32,32),dtype=np.uint8)
    for rgb,index in lookup.items():
        table[rgb] = index
    palette = np.vstack(([31,0,31],colors,[31,0,31])).astype(np.uint8)
    rgb8 = (palette<<3)|(palette>>2)
    pieces, frames = [], []
    palette_be = [0x8000 | int(r) | int(g)<<5 | int(b)<<10 for r,g,b in palette[:255]]
    chunks = [bytearray(struct.pack('>255H', *palette_be) + b'\0\0'), bytearray()]
    split = 20
    preview = Image.new('RGB',(1000,180*len(images)//4+180),'#262333')
    labels = ImageDraw.Draw(preview)
    labels.text((12,10),'Phase A artwork  /  indexed8 RGB555 palette',fill='white')
    for i,(im,a,record) in enumerate(zip(images,arrays,records)):
        r,g,b = np.moveaxis(a[:,:,:3]>>3,-1,0)
        mapped = Image.fromarray(np.where(a[:,:,3],table[r,g,b],0).astype(np.uint8),'P')
        mapped.putpalette(rgb8.flatten())
        rounded = mapped.convert('RGBA')
        rounded.putalpha(im.getchannel('A'))
        first = len(pieces)
        _, bounds = options[i][plans[i][1]]
        for left,top,right,bottom in bounds:
            piece = mapped.crop((left,top,right,bottom))
            w,h = piece.size
            chunk = chunks[0 if len(pieces) < split else 1]
            # Jo's color-bank convention reserves zero for transparent texels.
            chunk.extend(index+1 if index else 0 for index in piece.tobytes())
            chunk.extend(bytes((-w*h) % ALIGN))
            pieces.append((w,h,left-record['origin'][0],top-record['origin'][1]))
        frames.append((first,len(pieces)-first,Path(record['file']).stem))
        x,y = (i%4)*250,35+(i//4)*180
        for k,art in enumerate((im, rounded)):
            doubled = art.resize((art.width*2,art.height*2),Image.Resampling.NEAREST) if art.width<=60 else art
            if doubled.height>150:
                doubled = art
            preview.paste(doubled,(x+k*122,y+150-doubled.height),doubled)
        labels.text((x,y+150),frames[-1][2],fill='white')
    total=sum((w*h+31)&~31 for w,h,_,_ in pieces)
    assert total <= 71680 and len(pieces)+44 <= 114
    for i, chunk in enumerate(chunks):
        (out/f'ROXIE{i}.BIN').write_bytes(chunk)
    lines = [f'#define MF_ROXIE_BYTES {total}u',f'#define MF_ROXIE_DEFS {len(pieces)}',
             f'#define MF_ROXIE_CHUNK_SPLIT {split}',
             f'#define MF_ROXIE_CHUNK_0_BYTES {len(chunks[0])}',
             f'#define MF_ROXIE_CHUNK_1_BYTES {len(chunks[1])}',
             'static const struct { short w,h,x,y; } roxie_pieces[] = {']
    lines += [f'    {{{w},{h},{x},{y}}},' for w,h,x,y in pieces]
    lines += ['};','static const struct { unsigned char first,count; } roxie_frames[] = {']
    lines += [f'    {{{first},{count}}}, /* {name} */' for first,count,name in frames]
    lines += ['};']
    (ROOT/'src/roxie_data.h').write_text('\n'.join(lines)+'\n')
    preview.save(args.private_preview)
    print(f'{len(frames)-2} character textures composed from {len(pieces)} definitions including effects, {total} bytes')


if __name__ == '__main__':
    main()
