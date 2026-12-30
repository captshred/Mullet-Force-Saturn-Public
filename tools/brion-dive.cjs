const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/dive/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=144,name=i=>dir+'BV'+String(i).padStart(2,'0')+'.TGA'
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
const tmp=fs.mkdtempSync('/tmp/dive-')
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
// Four authored flight silhouettes. Coordinates relative to the dive strip.
const anchors=[[100,68],[297,62],[510,70],[746,86]]
const flight=[[-1,0],[-2,0],[-3,0],[0,5],[0,1],[1,0],[1,5],[2,2],[2,9],[3,6],[3,15],[3,24]]
const timing=[12,5,5,5,4,9,3,3,3,3,3,3]
const trajectory=[[109,74],[107,72],[104,70],[101,66],[99,64],[98,62],[101,64],[107,69],[118,77],[136,90],[166,115],[208,151],[234,174]]
const source=process.argv[2]
const src=source&&im([source,'-crop','850x151+450+594','+repage','-depth','8','rgb:-'])
function pack(id,key,angle){
  if(key<0){
    const hover=fs.readFileSync('docs/brion/hover/BH0'+(-key-1)+'.TGA')
    return texture(id,W,H,(x,y)=>y>=12&&y<132?hover[786+(131-y)*W+x]:0)
  }
  const raster=Buffer.alloc(W*H*16),a=angle*Math.PI/180,c=Math.cos(a),s=Math.sin(a)
  for(let j=0;j<2*H;j++)for(let k=0;k<2*W;k++){
    const u=(k/2-104)/.85,v=(j/2-72)/.85
    const x=Math.round(anchors[key][0]+c*u+s*v),y=Math.round(anchors[key][1]-s*u+c*v)
    if(x<[4,195,409,646][key]||x>[188,386,619,832][key]||y<0||y>131)continue
    const b=3*(850*y+x),r=src[b],g=src[b+1],bl=src[b+2]
    if(Math.max(r,g,bl)<10)continue
    const hot=r>bl*1.6&&r>60
    if(key===0&&((y>115&&x>108)||(x>144&&y>80)||(y>124&&!hot)))continue
    if(key===1&&((x>350&&y>80)||y>121))continue
    if(key===2&&x>585&&y>80)continue
    if(key===3&&(x<718&&y<52||x<682&&y<62))continue
    if(key===0&&y>100&&x<62&&!hot)continue
    if(key===1&&y>93&&x<251&&!hot)continue
    if(key===2&&x<473&&y>58&&!hot)continue
    if(key===3&&((y<49&&x<732)||(x<690&&y>82&&!hot)))continue
    raster.set([r,g,bl,255],4*(j*2*W+k))
  }
  const p=im([...raw(2*W,2*H),'-filter','Lanczos','-resize','50%','-channel','RGB','-unsharp','0x0.6+0.6+0.02','+channel','-depth','8','rgba:-'],raster)
  return texture(id,W,H,(x,y)=>{
    const a=4*(y*W+x)
    return p[a+3]>=112?index(p[a],p[a+1],p[a+2]):0
  })
}
const jets=[2,3].map(n=>({w:16,h:32,p:im(['docs/brion/launch/JF0'+n+'.png','-depth','8','rgba:-'])}))
const cards=[],shots=[],roofs=[],durations=[],z=require('zlib')
let packed=0,peak=0,total=0
flight.forEach(([key,angle],i)=>{
  const file=name(i)
  if(source)pack(file,key,angle)
  const t=fs.readFileSync(file),p=t.subarray(786),px=Buffer.alloc(W*H*4)
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  const xs=[],ys=[]
  p.forEach((v,j)=>{
    if(!v)return
    const x=j%W,y=H-1-Math.floor(j/W)
    xs.push(x);ys.push(y)
    px.set([t[20+3*v],t[19+3*v],t[18+3*v],255],4*(y*W+x))
  })
  const w=Math.ceil((Math.max(...xs)-Math.min(...xs)+1)/8)*8,h=Math.max(...ys)-Math.min(...ys)+1
  const crop=Buffer.alloc(w*h),left=Math.min(...xs),bottom=H-1-Math.max(...ys)
  for(let y=0;y<h;y++)p.copy(crop,y*w,(bottom+y)*W+left,(bottom+y)*W+Math.max(...xs)+1)
  const bytes=Math.ceil(w*h/32)*32,buf=z.deflateRawSync(crop,{level:9})
  assert.deepEqual(z.inflateRawSync(buf),crop)
  assert(bytes<=20480)
  console.log(i+1,w,h,bytes,buf.length,Math.min(...xs),Math.max(...xs),Math.min(...ys),Math.max(...ys))
  if(key>=0){packed+=buf.length;total+=bytes;peak=Math.max(peak,bytes)}
  const body={w:W,h:H,p:px}
  const path=tmp+'/'+i
  const solo=Buffer.alloc(px.length)
  if(key<0)for(const x of [50,151])draw(solo,W,jets[i%2],x-8,69,40-i*6,x>100)
  draw(solo,W,body,0,0)
  write(solo,W,H,path+'.png');shots.push(path+'.png')
  im([path+'.png',...bg,'-sample','200%','-gravity','south','-extent','416x318','-gravity','north','-font','DejaVu-Sans','-pointsize','17','-fill','#ffce65','-annotate','+0+6',(i+1)+'    /    '+timing[i]+' ticks',path+'c.png'])
  cards.push(path+'c.png')
  const steps=i<6?1:2
  for(let j=0;j<steps;j++){
    const [cx,cy]=trajectory[i].map((v,k)=>Math.round(v+(trajectory[i+1][k]-v)*(i===11?j:j/steps)))
    const scene=Buffer.from(roof)
    for(let y=0;y<12;y++)for(let x=0;x<36;x++){
      const a=18+3*((11-y)*48+Math.floor(x*48/36))
      if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
      scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+cx-18+x))
    }
    assert(cx-104+Math.min(...xs)>=0&&cx-104+Math.max(...xs)<320&&cy-72+Math.min(...ys)>=0&&cy-72+Math.max(...ys)<210)
    draw(scene,320,{w:W,h:H,p:solo},cx-104,cy-72)
    const f=path+'r'+j+'.png'
    write(scene,320,240,f);roofs.push(f);durations.push(timing[i]/steps)
  }
})
console.log({total,peak,packed,projection:347340+packed,free:136756-packed})
animate(shots,timing,'Dive','200%')
animate(roofs,durations,'Rooftop','100%')
im([...[0,3,6,9].flatMap(i=>['(',...cards.slice(i,i+3),'+append',')']),'-append',dir+'Frames.png'])
im([...flight.map((_,i)=>name(i).replace('.TGA','.png')),'+append',dir+'Strip.png'])
fs.rmSync(tmp,{recursive:true})
