from pathlib import Path
import zlib,csv
d=Path('docs/brion')
seen=set();pieces=set();bank=b'';rows=[]
for group in ['standing','idle','walk','run','punch']:
 total=[0]*7
 start=len(bank)
 for f in ([d/'BR102.TGA'] if group=='standing' else sorted((d/group).glob('*.TGA'))):
  t=f.read_bytes();w,h=t[12],t[14];p=t[786:];assert len(p)==w*h and t[18:786]==(d/'BR102.TGA').read_bytes()[18:786]
  xs=[i%w for i,b in enumerate(p) if b];ys=[i//w for i,b in enumerate(p) if b]
  l=min(xs);a=max(xs)-l+1;b=max(ys)-min(ys)+1;c=(a+7)//8*8
  buf=b''.join(p[y*w+l:y*w+l+a].ljust(c,b'\0') for y in range(min(ys),max(ys)+1))
  align=lambda n:(n+31)//32*32
  key=(c,b,buf);unique=key not in seen;seen.add(key)
  new=0
  for y in range(0,h,8):
   for x in range(0,w,8):
    tile=b''.join(p[j*w+x:j*w+x+8] for j in range(y,min(y+8,h))).ljust(64,b'\0')
    if any(tile) and tile not in pieces:new+=64;pieces.add(tile)
  bank+=buf
  spans=sum(1 for i,v in enumerate(buf) if v and (i==0 or not buf[i-1] or i%255==0))
  vals=[align(len(p)),align(len(buf)),align(len(buf))*unique,new,len(zlib.compress(buf,9)),sum(bool(i) for i in buf),sum(bool(i) for i in buf)+3*spans]
  rows.append([group,f.name,w,h,a,b,c,*vals]);total=[x+y for x,y in zip(total,vals)]
 print(group,total,len(zlib.compress(bank[start:],9)))
print('total', [sum(r[i] for r in rows) for i in range(7,14)],len(seen),len(pieces),len(zlib.compress(bank,9)))
with open('../poses.csv','w') as f:csv.writer(f).writerows([['group','file','width','height','tightW','tightH','alignedW','full','crop','unique','new8x8','zlib','opaque','spanEstimate'],*rows])
