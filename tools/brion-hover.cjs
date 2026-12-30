const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/hover/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=120,name=i=>dir+'BH'+String(i).padStart(2,'0')+'.TGA'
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
const lock=fs.readFileSync('docs/brion/deploy/BD11.TGA')
const roof=im(['docs/midnight-rooftop/Roof.png','-crop','320x240+371+0','+repage','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/hover-')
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
function draw(dst,width,src,left,top,height=src.h,flip=false){
  for(let y=0;y<height;y++)for(let x=0;x<src.w;x++){
    const a=4*(Math.floor(y*src.h/height)*src.w+(flip?src.w-1-x:x))
    if(!src.p[a+3])continue
    const b=4*((top+y)*width+left+x)
    assert(b>=0&&b<dst.length)
    src.p.copy(dst,b,a,a+4)
  }
}
// Locked upper, trailing boots. Start at the apex of the approved ascent.
const launch='docs/brion/launch/'
const flames=[2,3].map(n=>({w:16,h:32,p:im([launch+'JF0'+n+'.png','-depth','8','rgba:-'])}))
const poses=[[16,-1,-12,-9],[17,-2,-11,-10],[17,-3,-10,-10],
 [16,-3,-9,-9],[15,-2,-9,-8],[14,-1,-10,-6],
 [13,1,-11,-5],[13,2,-12,-5],[14,3,-13,-6],
 [15,3,-14,-7],[16,2,-14,-8],[16,0,-13,-9]]
const shots=[],roofs=[],cards=[],delays=[]
const height=t=>Math.round(80+6*Math.cos(t*Math.PI/36))
poses.forEach(([lx,ly,rx,ry],i)=>{
  const body=texture(name(i),W,H,(x,y)=>{
    if(y<64)return lock[786+(109-y)*W+x]
    const front=x>=104
    const q=Math.min(1,(y-64)/28)
    const u=x-Math.round(q*(front?rx:lx)),v=y-Math.round(q*(front?ry:ly))
    if(v>=110||u<0||u>=W)return 0
    return lock[786+(109-v)*W+u]
  })
  for(let j=0;j<3;j++){
    const tick=i*6+j*2,rise=height(tick)
    const scene=Buffer.from(roof),solo=Buffer.alloc(W*140*4)
    const span=48-Math.round(Math.max(0,rise)*.19)
    for(let y=0;y<12;y++)for(let x=0;x<span;x++){
      const a=18+3*((11-y)*48+Math.floor(x*48/span))
      if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
      scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+160-Math.floor(span/2)+x))
    }
    for(const [dst,width,y] of [[scene,320,100-rise],[solo,W,94-rise]]){
      const left=(width-W)/2
      for(const [side,x] of [50,151].entries()){
        const f=tick/2,phase=tick*Math.PI/36
        const h=Math.round(42-5*Math.cos(phase)+[0,-3,2,-1,3,-2][(f+side*2)%6])
        draw(dst,width,flames[(f+side)%2],left+x-8,y+57,h,!!side)
      }
      draw(dst,width,body,left,y)
    }
    const path=tmp+'/'+tick
    write(scene,320,240,path+'r.png');roofs.push(path+'r.png')
    write(solo,W,140,path+'s.png');shots.push(path+'s.png')
    delays.push(2)
    if(j)continue
    im([path+'s.png',...bg,'-sample','200%','-gravity','south','-extent','416x316','-gravity','north','-font','DejaVu-Sans','-pointsize','17','-fill','#ffce65','-annotate','+0+9',String(i+1).padStart(2,'0')+'    /    '+rise+' px',path+'.png'])
    cards.push(path+'.png')
  }
})
assert.equal(height(70),height(0))
animate(shots,delays,'Hover','300%')
animate(roofs,delays,'Rooftop','100%')
im([launch+'Rooftop.gif',dir+'Rooftop.gif','-loop','0',dir+'Transition.gif'])
im([...[0,3,6,9].flatMap(i=>['(',...cards.slice(i,i+3),'+append',')']),'-append',dir+'Frames.png'])
im([...poses.map((_,i)=>name(i).replace('.TGA','.png')),'+append',dir+'Strip.png'])
fs.rmSync(tmp,{recursive:true})
// Independent lower panels, decoded against the same locked upper every time.
const z=require('zlib'),align=n=>Math.ceil(n/32)*32
let shared,total=0,packed=0,peak=0
const unique=new Set()
function measure(p){
  let xs=[],ys=[]
  p.forEach((k,j)=>{if(k){xs.push(j%W);ys.push(Math.floor(j/W))}})
  const w=Math.ceil((Math.max(...xs)-Math.min(...xs)+1)/8)*8,h=Math.max(...ys)-Math.min(...ys)+1
  return [w,h,align(w*h)]
}
const top=lock.subarray(786+(110-64)*W)
shared=measure(top)[2]
poses.forEach(([rise],i)=>{
  const t=fs.readFileSync(name(i)),p=t.subarray(786)
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  const legs=p.subarray(0,(H-64)*W)
  const stream=z.deflateRawSync(legs,{level:9})
  assert.deepEqual(Buffer.concat([z.inflateRawSync(stream),top]),p)
  if(!i)assert.deepEqual(t,fs.readFileSync(launch+'BL11.TGA'))
  unique.add(p.toString('base64'))
  const [w,h,bytes]=measure(legs)
  total+=bytes;if(i)packed+=stream.length;peak=Math.max(peak,bytes)
  console.log(i+1,w,h,bytes,stream.length)
})
assert.equal(unique.size,12)
console.log({shared,total,peak,packed,projected:447464-60000+packed,remaining:96632-packed})
