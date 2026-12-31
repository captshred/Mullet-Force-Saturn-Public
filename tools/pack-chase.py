"""Owner-side conversion. Public builds consume CHASE.BIN directly."""
from pathlib import Path
import json,struct,subprocess,sys
from PIL import Image
root=Path(__file__).resolve().parents[1]
# Five-column glyphs extend the chunky arcade HUD lettering.
alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZ!':"
rows="""0e1b1b1f1b1b1b 1e1b1b1e1b1b1e 0f18181818180f 1e1b1b1b1b1b1e 1f18181e18181f 1f18181e181818
0f18181b1b1b0f 1b1b1b1f1b1b1b 1f06060606061f 070303031b1b0e 1b1b1e1c1e1b1b 1818181818181f
111b1f1f1b1b1b 11191d1f171311 0e1b1b1b1b1b0e 1e1b1b1e181818 0e1b1b1b1f0e03 1e1b1b1e1c1b1b
0f18180e03031e 1f060606060606 1b1b1b1b1b1b0e 1b1b1b1b1b0e04 1b1b1b1f1f1b11 1b1b0e040e1b1b
1b1b0e06060606 1f0303060c181f 06060606060006 06060400000000 00060000000600""".split()
font=dict(zip(alphabet,map(bytes.fromhex,rows),strict=True))
def build(folder,music):
    spec=json.loads((root/'assets/chase/sequence.json').read_text())
    shots=spec['shots']
    palettes=bytearray()
    pixels=bytearray()
    commands=bytearray()
    glyphs={}
    for i,shot in enumerate(shots):
        src=Image.open(folder/shot['file']).convert('RGB')
        assert src.size==(1448,1086)
        img=src.resize((320,240),Image.Resampling.LANCZOS)
        if shot.get('letterbox'):
            crop=img.crop((0,0,320,184))
            img=Image.new('RGB',(320,240))
            img.paste(crop,(0,28))
        q=img.quantize(251,method=Image.Quantize.MEDIANCUT)
        pal=q.getpalette()
        colors=[0]+[0x8000|(r>>3)|((g>>3)<<5)|((b>>3)<<10) for r,g,b in zip(pal[::3],pal[1::3],pal[2::3])]
        colors.extend([0]*(252-len(colors)))
        palettes+=struct.pack('>256H',*colors,0x83ff,0xffff,0x9401,0)
        pixels+=bytes(x+1 for x in q.tobytes())
        layers=[]
        def layer(sprite,x,y,start,end):
            layers.append(struct.pack('>BBBbHH',sprite,i+1,(x//2) if sprite>=len(shots) else x%256,y-120 if sprite>=len(shots) else y,start,end))
        keys=shot.get('camera',[[0,0,0]])
        for n,(tick,x,y) in enumerate(keys):
            layer(i,x,y,tick,keys[n+1][0] if n+1<len(keys) else 65535)
        last=0
        for line,y,style in shot.get('lines',[]):
            pitch,height,color={'name':(10,9,252),'text':(12,11,253),'shout':(16,18,253)}[style]
            x=160-len(line)*pitch//2
            assert x>=16
            for char in line:
                if style!='name':last+=shot.get('pace',3)
                if char!=' ':
                    key=char,style
                    if key not in glyphs:
                        glyph=Image.new('L',(5,7))
                        glyph.putdata([color if row&(16>>k) else 0 for row in font[char] for k in range(5)])
                        tile=Image.new('L',(16,24))
                        tile.paste(glyph.resize((pitch-2,height),Image.Resampling.NEAREST))
                        glyphs[key]=(len(shots)+len(glyphs),tile.tobytes())
                    layer(glyphs[key][0],x,y,last,65535)
                x+=pitch
        commands+=struct.pack('>HHBBH',shot['ticks'],last,len(layers),shot.get('cue',0),shot.get('cue_tick',0))+b''.join(layers)
    pixels+=b''.join(t for _,t in glyphs.values())
    assert len(pixels)<457208 and len(commands)<=2040
    audio=subprocess.check_output(['ffmpeg','-v','error','-i',str(music),'-t',str(sum(s["ticks"] for s in shots)/60),'-ac','1','-ar','22050','-f','s8','-'])
    assert len(audio)==round(sum(s["ticks"] for s in shots)*22050/60)
    data=struct.pack('>BBHI',len(shots),len(glyphs),spec['target'],len(audio))+commands.ljust(2040,b'\0')+palettes+pixels+audio
    assert len(data)<=0xc0000
    (root/'assets/chase/CHASE.BIN').write_bytes(data)
    print(len(glyphs),len(pixels),len(data))
if __name__=='__main__':build(Path(sys.argv[1]),Path(sys.argv[2]))
