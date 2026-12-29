"""Build the native lobby extension and alternate casino effects bank."""
from pathlib import Path
from math import sin, pi, exp
import struct
from PIL import Image, ImageDraw
from level1_audio import build_ton

root = Path(__file__).resolve().parents[1]
out = root/'assets/casino'
data = (out/'CASINO.BIN').read_bytes()
palette = [tuple((c>>s & 31)*255//31 for s in (0,5,10))
           for c in struct.unpack_from('>256H', data)]
def ink(rgb):
    return min(range(1,256), key=lambda i: sum((a-b)**2 for a,b in zip(palette[i],rgb)))

room = Image.new('P',(1440,240))
room.putpalette(bytes(v for c in palette for v in c))
for n in range(5400):
    room.paste(Image.frombytes('P',(8,8),data[512+n*64:576+n*64]),(n%180*8,n//180*8))
wall = room.crop((0,0,400,240))
# Repeat unoccupied wallpaper, coffered ceiling and the original carpet.
wall.paste(room.crop((0,0,400,32)))
for x in range(0,400,48):
    wall.paste(room.crop((670,32,718,171)),(x,32))
wall.paste(room.crop((300,178,700,240)),(0,178))
wall.paste(room.crop((300,184,700,191)),(0,171))
for x in (12,132,324,382):
    wall.paste(room.crop((650,32,671,171)),(x,32))
wall.paste(room.crop((1027,43,1136,181)),(27,43))
for x in (142,339):
    wall.paste(room.crop((220,76,282,118)),(x-31,76))
    wall.paste(room.crop((233,118,269,179)),(x-18,118))

dark,wood,bronze,gold,light,white,plum = map(ink,[
    (23,6,17),(76,24,8),(147,62,8),(214,119,17),(255,186,52),(255,245,176),(48,5,54)])
d = ImageDraw.Draw(wall)
def frame(box,colors):
    x,y,r,b=box
    for i,c in enumerate(colors):
        d.rectangle((x+i,y+i,r-i,b-i),outline=c)
rim=[dark,bronze,light,gold,wood,dark]
d.rectangle((165,40,314,171),fill=wood)
frame((165,40,314,171),rim)
for x in (171,296):
    for i,c in enumerate([dark,gold,white,light,bronze,wood,gold,light,bronze,wood,dark,bronze,gold]):
        d.line((x+i,49,x+i,166),fill=c)
    for y in (48,151):
        frame((x-3,y,x+15,y+12),rim)
# Seven tiles per sliding leaf. Both leaves share a mirrored sunburst.
for i in range(56):
    v = .5+.34*sin(i*.19)+.15*sin(i*.43)
    c=ink((132+117*v,54+116*v,10+45*v))
    for x in (184+i,295-i):
        d.line((x,56,x,167),fill=c)
for x in (184,240):
    frame((x,56,x+55,167),rim)
    frame((x+7,63,x+48,160),[bronze,light,wood])
    for a in range(-3,4):
        d.line((x+27,111,x+27+a*6,67+abs(a)*4),fill=light)
        d.line((x+27,111,x+27+a*6,156-abs(a)*4),fill=bronze)
    for s,c in enumerate([wood,white,gold,bronze,plum,wood]):
        w=16-s
        d.polygon([(x+27,111-2*w),(x+27+w,111),(x+27,111+2*w),(x+27-w,111)],fill=c)
    d.ellipse((x+22,102,x+32,115),fill=dark,outline=light)
    d.polygon([(x+27,105),(x+30,109),(x+27,113),(x+24,109)],fill=light)
for y in (40,168):
    d.rectangle((161,y,318,y+8),fill=bronze)
    frame((161,y,318,y+8),[dark,gold,light,wood])
d.rounded_rectangle((210,32,269,55),9,fill=dark,outline=light,width=2)
for x in range(216,264,8):
    d.ellipse((x+1,41,x+6,46),fill=bronze,outline=gold)
lamp = wall.crop((216,40,224,48))
ImageDraw.Draw(lamp).ellipse((1,1,6,6),fill=white,outline=light)
cabin=wall.crop((184,56,296,168))
d=ImageDraw.Draw(cabin)
d.rectangle((0,0,111,111),fill=dark)
for x in (10,41,72):
    d.rectangle((x,8,x+29,99),fill=plum,outline=bronze)
    frame((x+2,11,x+27,96),[wood,gold,wood])
for y,c in enumerate([wood,light,gold,wood,dark]):
    d.line((4,70+y,107,70+y),fill=c)
d.polygon([(10,100),(101,100),(111,111),(0,111)],fill=wood)
def cells(im):
    return b''.join(im.crop((x,y,x+8,y+8)).tobytes()
                    for y in range(0,im.height,8) for x in range(0,im.width,8))
(out/'LOBBY.BIN').write_bytes(cells(wall)+cells(cabin)+cells(lamp))
proof=room.crop((1240,0,1840,240))
proof.paste(wall,(200,0))
proof.convert('RGB').save(root/'docs/secret-casino/lobby.png')

# Two short, dry 8-bit effects in the otherwise idle contact bank.
samples=[]
for motor in (False,True):
    pcm=bytearray()
    for i in range(3200):
        t=i/11025
        phase=2*pi*t
        value=(sin(phase*62+0.3*sin(phase*13))+.35*sin(phase*124)+.14*sin(phase*372)
               if motor else (sin(phase*1070)+.5*sin(phase*2812))*exp(-12*t))
        pcm.append(round(value*(40 if motor else 78)*min(1,i/24,(3200-i)/100))&255)
    samples.append(dict(pcm=bytes(pcm),rate=11025,root=60,bits=8,frames=len(pcm),loop=False,tl=0))
(out/'LIFT.TON').write_bytes(build_ton(samples))
