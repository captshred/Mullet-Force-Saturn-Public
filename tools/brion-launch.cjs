const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/launch/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=120,name=i=>dir+'BL'+String(i).padStart(2,'0')+'.TGA'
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
// Offline ignition. Keep BD11 rigid through the belt. Boot travel relative to hips.
const lock=fs.readFileSync('docs/brion/deploy/BD11.TGA')
const roof=im(['docs/midnight-rooftop/Roof.png','-crop','320x240+371+0','+repage','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/launch-')
function nearest(r,g,b){
  let best=Infinity,k
  for(let i=1;i<255;i++){
    const d=(r-base[20+3*i])**2+2*(g-base[19+3*i])**2+(b-base[18+3*i])**2
    if(d<best){best=d;k=i}
  }
  return k
}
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
const flames=[],smoke=[]
for(let i=0;i<4;i++){
  flames.push(texture(dir+'JF0'+i+'.TGA',16,32,(x,y)=>{
    const a=y/[11,21,32,29][i],u=Math.abs(x-7.5+Math.sin(y*.49+i)*a*1.7)
    const edge=u/6.7+a*.88+.12*Math.sin(x*4+y*.6+i)
    if(a>=1||edge>1.06)return 0
    return edge>.84?nearest(239,50,9):edge>.61?nearest(255,137,9):edge>.4?nearest(255,223,34):nearest(255,252,209)
  }))
  smoke.push(texture(dir+'JS0'+i+'.TGA',32,32,(x,y)=>{
    let v=0
    for(const [cx,cy,r] of [[10,20,8],[21,19,9],[16,13,8],[6,24,5],[27,24,4]]){
      const a=(x-cx)**2+(y-cy)**2
      if(a<r*r*(.56+i*.15))v=Math.max(v,1+(y<cy+2)+(y<cy-2))
    }
    if(!v||((Math.imul(2654435761,x+y*32)>>>16)%17)<[0,2,7,13][i])return 0
    return nearest(45+v*32,40+v*30,64+v*31)
  }))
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
// Ground clearance of the pack, rear and lead ankle displacements, jet stage.
const poses=[[0,0,0,0,0,-1],[-2,-1,-2,1,-2,0],[-5,-2,-5,2,-5,1],
 [-7,-3,-7,3,-7,2],[-4,-2,-4,2,-4,3],[1,0,1,0,1,2],
 [9,3,4,-2,3,3],[23,6,5,-5,3,2],[42,10,4,-8,0,3],
 [61,13,2,-10,-4,2],[76,15,0,-11,-7,3],[86,16,-1,-12,-9,2]]
const ticks=[15,5,4,5,3,3,3,3,3,3,3,9],shots=[],roofs=[],cards=[]
const delays=[]
poses.forEach(([start,lx,ly,rx,ry,fire],i)=>{
  const body=texture(name(i),W,H,(x,y)=>{
    if(y<64)return lock[786+(109-y)*W+x]
    const front=x>=104
    const q=Math.min(1,(y-64)/28)
    const u=x-Math.round(q*(front?rx:lx)*(i<5?Math.max(0,1-Math.abs(y-80)/11):1)),v=y-Math.round(q*(front?ry:ly))
    if(v>=110||u<0||u>=W)return 0
    return lock[786+(109-v)*W+u]
  })
  const count=i>=5&&i<11?3:1
  for(let step=0;step<count;step++){
  delays.push(ticks[i]/count)
  const rise=start+Math.round(((poses[i+1]?.[0]??start)-start)*step/count)
  const scene=Buffer.from(roof),solo=Buffer.alloc(W*220*4)
  const span=48-Math.round(Math.max(0,rise)*.19)
  for(let y=0;y<12;y++)for(let x=0;x<span;x++){
    const a=18+3*((11-y)*48+Math.floor(x*48/span))
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+160-Math.floor(span/2)+x))
  }
  const card=Buffer.alloc(W*H*4)
  for(const [target,width,top] of [[scene,320,100-rise],[solo,W,96-rise],[card,W,0]]){
    const left=(width-W)/2
    if(i>=3&&i<=9&&target!==card)for(const side of [-1,1]){
      const age=i-3+step/3
      draw(target,width,smoke[Math.floor(age/2)],width/2-16+side*Math.round(50+age*5),top+rise+85-Math.round(age*2))
    }
    if(fire>=0)for(const x of [50,151]){
      const length=[11,21,Math.min(50,53+rise),Math.min(43,53+rise)][fire]+(step===1?-4:0)
      draw(target,width,flames[fire],left+x-8,top+57,length,x===151)
    }
    draw(target,width,body,left,top)
  }
  const path=tmp+'/'+i+'-'+step
  write(scene,320,240,path+'r.png');roofs.push(path+'r.png')
  write(solo,W,220,path+'s.png');shots.push(path+'s.png')
  if(step)continue
  write(card,W,H,path+'c.png')
  im([path+'c.png',...bg,'-sample','200%','-gravity','south','-extent','416x276','-gravity','north','-font','DejaVu-Sans','-pointsize','17','-fill','#ffce65','-annotate','+0+9',(i+1)+'   '+['Locked','Spark','Ignite','Brace','Thrust','Push','Liftoff','Climb','Climb','Tuck','Brake','Airborne'][i],path+'.png'])
  cards.push(path+'.png')
  }
})
animate(shots,delays,'Launch','200%')
animate(roofs,delays,'Rooftop','100%')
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
  if(!i)assert.deepEqual(p.subarray(10*W),lock.subarray(786))
  if(i<6)assert.equal(Math.floor(p.findIndex(Boolean)/W),10-rise)
  unique.add(p.toString('base64'))
  const [w,h,bytes]=measure(legs)
  total+=bytes;packed+=stream.length;peak=Math.max(peak,bytes)
  console.log(i+1,w,h,bytes,stream.length)
})
assert.equal(unique.size,12)
const upper=z.deflateRawSync(top,{level:9})
assert.deepEqual(z.inflateRawSync(upper),top)
packed+=upper.length
console.log({shared,total,peak,packed,projected:478407-60000+packed,remaining:65689-packed})
