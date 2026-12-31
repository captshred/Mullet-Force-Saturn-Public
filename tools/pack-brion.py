"""Build roof-only resident banks. All pixels retain BR102 indices."""
from pathlib import Path
import struct
from collections import defaultdict
root=Path('docs/brion')
pal=(root/'BR102.TGA').read_bytes()[18:786]
def jet_tone():
    # Level 2 program 3, including its loop flag, envelope and original PCM16.
    src=Path("assets/wingsuit/WDEATH.TON").read_bytes()
    header=bytearray(src[:204])
    assert header[172:176]==bytes.fromhex("0021ea04") and len(src)==125444+12832*2+4
    header[173:176]=(0x200000|204).to_bytes(3,"big")
    # Unused programs must never reference samples beyond the smaller lease.
    header[8:14]=header[14:16]*3
    return header+src[125444:]  # retain the four-byte cyclic guard

def encode(data,key):
    # Literal packets (1..128), copies (4..131) from output or group key.
    d=defaultdict(list)
    for i in range(len(key)-3):d[key[i:i+4]].append(32768+i)
    out=bytearray()
    i=start=0
    def flush():
        for j in range(start,i,128):
            a=data[j:min(i,j+128)]
            out.append(len(a)-1)
            out.extend(a)
    while i<len(data):
        n=1
        for p in reversed(d[data[i:i+4]][-24:]):
            src=key if p>=32768 else data
            k=p&32767
            limit=min(len(src)-k,len(data)-i,131)
            if limit<=n or src[k+n]!=data[i+n]:continue
            m=4
            while m<limit and data[i+m]==src[k+m]:m+=1
            if m>n:n,at=m,p
            if n==131:break
        if n>1:
            flush()
            out.extend(struct.pack('>BH',124+n,at))
            start=i+n
        for j in range(i,i+n):d[data[j:j+4]].append(j)
        i+=n
    flush()
    return out

groups='idle/BI punch/BP launch/JF launch/JS hurt/BHT walk/BW run/BN deploy/BD launch/BL hover/BH dive/BV impact/BK recovery/BR escape/BE'.split()
def build():
    frames=[]
    for group in groups:
        for i,path in enumerate(sorted(root.glob(group+'??.TGA'))):
            t=path.read_bytes()
            w,h=struct.unpack_from('<HH',t,12)
            assert t[18:786]==pal and len(t)==786+w*h
            rows=[t[786+j*w:786+(j+1)*w] for j in reversed(range(h))]
            bottom=max(j for j,r in enumerate(rows) if any(r))+1
            top=next(j for j,r in enumerate(rows) if any(r))
            left=min(k for r in rows for k,b in enumerate(r) if b)
            right=max(k for r in rows for k,b in enumerate(r) if b)+1
            width=(right-left+7)&~7
            left=min(left,w-width)
            data=b''.join(r[left:left+width] for r in rows[top:bottom])
            ax=48 if group=='punch/BP' else w//2
            ay={'BV':72,'BE':72,'BK':108,'BL':110,'BH':110,'BR':110 if i else 108}.get(path.stem[:2],h)
            frames.append((group,i,width,bottom-top,ax-left,ay-top,data))
    return frames
if __name__=='__main__':
    frames=build()
    pinned=bytearray()
    body=bytearray(1)  # Keep GFS transfer length word aligned.
    toc=bytearray()
    for id,(group,i,w,h,x,y,data) in enumerate(frames):
        if not i or id==23:
            key=b''
            base=id
            start=len(body)
        if id<23:
            ptr=len(pinned)
            pinned+=data+bytes(-len(data)%32)
        else:
            ptr=len(body)
            body+=encode(data,key)
            if not key:key=data
        toc+=struct.pack('>IBBBBBBBB',ptr,w,h,x,y,base,0,0,0)
        if not i:print(id,group,len(pinned),len(body))
    colors=bytearray(512)
    for j in range(256):
        b,g,r=pal[3*j:3*j+3]
        struct.pack_into('>H',colors,2*j,32768+(b>>3)*1024+(g>>3)*32+(r>>3))
    print(len(frames),len(pinned),len(body)+len(toc)+512,max(len(f[-1]) for f in frames))
    Path('assets/casino/BRPIN.BIN').write_bytes(colors+toc+pinned)
    Path('assets/casino/BRION.BIN').write_bytes(colors+toc+body)
