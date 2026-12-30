const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/knockdown/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=144,H=144,name=i=>dir+'BNK'+String(i).padStart(2,'0')+'.TGA'
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const write=(p,w,h,file)=>im([...raw(w,h),'-strip','PNG32:'+file],p)
const bg=['-background','#232134','-alpha','remove']
function animate(paths,durations,out,scale){
  let elapsed=0
  const seq=paths.flatMap((p,i)=>{
    const before=Math.round(elapsed*100/60)
    elapsed+=durations[i]
    return ['-delay',String(Math.round(elapsed*100/60)-before),p]
  })
  im([...seq,...bg,'-dither','None','+remap','-sample',scale,'-loop','0',dir+out+'.gif'])
}
const roof=im(['docs/midnight-rooftop/Roof.png','-crop','320x240+371+0','+repage','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/knockdown-')
function texture(id,w,h,fn){
  const data=Buffer.alloc(786+w*h)
  base.copy(data,0,0,786);data[12]=w;data[14]=h
  for(let y=0;y<h;y++)for(let x=0;x<w;x++)data[786+(h-1-y)*w+x]=fn(x,y)
  fs.writeFileSync(id,data)
  const t=fs.readFileSync(id),p=Buffer.alloc(w*h*4)
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
    const k=t[786+(h-y-1)*w+x]
    if(k)p.set([t[20+k*3],t[19+k*3],t[18+k*3],255],4*(y*w+x))
  }
  write(p,w,h,id.replace('.TGA','.png'))
  return {w,h,p}
}
  const palette=Array.from({length:254},(_,i)=>[20,19,18].map(k=>base[k+3*i+3]))
  const cache=new Map()
  function index(r,g,b){
    const k=(r<<16)|(g<<8)|b
    if(cache.has(k))return cache.get(k)
    let best=Infinity,id
    palette.forEach(([R,G,B],i)=>{
      const loss=3*(r-R)**2+4*(g-G)**2+2*(b-B)**2
      if(loss<best){best=loss;id=i+1}
    })
    cache.set(k,id);return id
  }
// Source drawing is the single HURT pose. Keep upper body and pack rigid.
const poses=[[0,0,0],[12,0,2],[32,8,6],[56,16,9],[76,23,5],[91,27,0],[84,21,2],[91,15,0]]
const order=[0,1,2,3,4,5,6,7,6,4,3,2,1,0]
const ticks=[5,4,4,4,4,3,4,26,5,4,4,5,6,7]
const src=process.argv[2]&&im([process.argv[2],'-crop','125x150+850+225','+repage','-depth','8','rgb:-'])
function pack(i){
  const [pitch,flex]=poses[i],angle=pitch*Math.PI/180
  const points=[]
  // Draw the two boots with different knee flexion during the fall.
  for(let y=14;y<144;y++)for(let x=6;x<121;x++){
    const a=3*(y*125+x)
    if(Math.max(...src.subarray(a,a+3))<8)continue
    const u=x-57,v=y-87
    const bend=Math.max(0,y-105),b=flex*(x<61?1:.4)*Math.PI/180
    const tuck=Math.min(1,Math.max(0,(pitch-38)/42))*Math.min(1,Math.max(0,v/27))
    const dx=u+Math.sin(b)*bend-(x>61?tuck*(i===7?26:12):0),dy=v+(Math.cos(b)-1)*bend+(x>61?tuck*7:0)
    points.push([(dx*Math.cos(angle)+dy*Math.sin(angle))*.83,
      (-dx*Math.sin(angle)+dy*Math.cos(angle))*.83,src.subarray(a,a+3)])
  }
  const top=Math.max(...points.map(p=>p[1]))
  const mid=(Math.min(...points.map(p=>p[0]))+Math.max(...points.map(p=>p[0])))/2
  const p=Buffer.alloc(W*H*16)
  for(const [x,y,color] of points){
    const X=Math.round(2*(72+x-mid)),Y=Math.round(2*(H-1+y-top))
    assert(X>=0&&X<2*W-2&&Y>=0&&Y<2*H-1)
    for(const off of [0,1,W*2,W*2+1])p.set([...color,255],4*(Y*2*W+X+off))
  }
  const q=im([...raw(W*2,H*2),'-filter','Lanczos','-resize','50%','-depth','8','rgba:-'],p)
  texture(name(i),W,H,(x,y)=>{
    const a=(y*W+x)*4
    return q[a+3]>=90?index(q[a],q[a+1],q[a+2]):0
  })
}
const records=[],files=[],roofs=[],cards=[]
let peak=0
for(let i=0;i<poses.length;i++){
  if(src)pack(i)
  const t=fs.readFileSync(name(i)),p=Buffer.alloc(W*H)
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  const xs=[],ys=[]
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const k=t[786+(H-1-y)*W+x]
    if(k){xs.push(x);ys.push(y);p[y*W+x]=k}
  }
  const left=Math.min(...xs),top=Math.min(...ys),h=H-top,w=8*Math.ceil((Math.max(...xs)-left+1)/8)
  assert.equal(Math.max(...ys),H-1)
  const span=[]
  for(let y=top;y<H;y++){
    const row=p.subarray(y*W+left,y*W+left+w)
    const x=row.findIndex(Boolean),end=row.findLastIndex(Boolean)+1
    span.push(Math.max(0,x),end-Math.max(0,x),...row.subarray(Math.max(0,x),end))
  }
  records.push(Buffer.from([w,h,72-left,h,...span]))
  const size=32*Math.ceil(w*h/32)
  peak=Math.max(peak,size)
  console.log(i,w,h,size,span.length+4)
  const file=name(i).replace('.TGA','.png')
  files.push(file)
  const scene=Buffer.from(roof),root=202,ground=210
  for(let y=0;y<12;y++)for(let x=0;x<48;x++){
    const a=18+3*((11-y)*48+x)
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((ground-8+y)*320+root-24+x))
  }
  p.forEach((k,j)=>{
    if(k)scene.set([t[20+k*3],t[19+k*3],t[18+k*3],255],4*((ground-H+Math.floor(j/W)-poses[i][2])*320+root+71-j%W))
  })
  roofs.push(tmp+'/'+i+'.png');write(scene,320,240,roofs[i])
  const card=tmp+'/c'+i+'.png'
  im([file,...bg,'-sample','200%','-gravity','south','-extent','288x320','-gravity','north','-font','DejaVu-Sans','-pointsize','18','-fill','#ffce65','-annotate','+0+6',String(i+1),card]);cards.push(card)
}
const header=Buffer.alloc(22)
header.write('BK01')
let at=22
for(let i=0;i<=8;i++){header.writeUInt16BE(at,4+2*i);at+=records[i]?.length||0}
const bank=Buffer.concat([header,...records])
fs.writeFileSync(dir+'BRDOWN.BIN',bank)
console.log({bytes:bank.length,peak})
animate(order.map(i=>files[i]),ticks,'Knockdown','300%')
animate(order.map(i=>roofs[i]),ticks,'Rooftop','100%')
im([...files,'+append',dir+'Strip.png'])
im(['(',...cards.slice(0,4),'+append',')','(',...cards.slice(4),'+append',')','-append',dir+'Frames.png'])
fs.rmSync(tmp,{recursive:true})
