const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/escape/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=144,name=i=>dir+'BE'+String(i).padStart(2,'0')+'.TGA'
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
const tmp=fs.mkdtempSync('/tmp/escape-')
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
// Native silhouettes from the final four drawings in the supplied sheet.
const source=process.argv[2],z=require('zlib')
const art=source&&im([source,'-crop','455x210+1081+755','+repage','-depth','8','rgb:-'])
const centers=[[102,122],[246,92],[359,59],[429,35]]
function convert(i){
  const [cx,cy]=centers[i],raster=Buffer.alloc(W*H*16)
  for(let j=0;j<H*2;j++)for(let k=0;k<W*2;k++){
    const x=Math.round(cx+(k/2-104)/1.02),y=Math.round(cy+(j/2-72)/1.02)
    if(x<[16,168,306,403][i]||x>[179,304,394,444][i]||y<[78,49,36,21][i]||y>[189,140,90,53][i])continue
    const a=(455*y+x)*3,r=art[a],g=art[a+1],b=art[a+2]
    if(Math.max(r,g,b)<10)continue
    const fire=r>65&&(r>b*1.6||g>210)
    if(i===0&&(x<58&&y>122&&y<135||y>158&&(!fire||x<114&&x>80&&g<115)||x<87&&y>125&&!fire||x>137&&y>141||x>168&&y>123))continue
    if(i===1&&(x<228&&y>84&&!fire||y>120&&!fire||x<190&&y>80||x<202&&y>78&&y<92))continue
    if(i===2&&x<345&&y>59&&!fire)continue
    raster.set([r,g,b,255],4*(j*2*W+k))
  }
  const p=im([...raw(W*2,H*2),'-filter','Lanczos','-resize','50%','-depth','8','rgba:-'],raster)
  texture(name(i),W,H,(x,y)=>{
    const a=4*(y*W+x)
    return p[a+3]>=114?index(p[a],p[a+1],p[a+2]):0
  })
}
let packed=0,total=0,peak=0
function read(file,newPose=false){
  const t=fs.readFileSync(file),w=t[12],h=t[14],p=t.subarray(786)
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  const xs=[],ys=[]
  p.forEach((v,j)=>{if(v){xs.push(j%w);ys.push(Math.floor(j/w))}})
  const l=Math.min(...xs),b=Math.min(...ys),cw=Math.ceil((Math.max(...xs)-l+1)/8)*8,ch=Math.max(...ys)-b+1
  if(newPose){
    const buf=Buffer.alloc(cw*ch)
    for(let y=0;y<ch;y++)p.copy(buf,y*cw,(y+b)*w+l,(y+b)*w+Math.max(...xs)+1)
    const stream=z.deflateRawSync(buf,{level:9}),size=Math.ceil(buf.length/32)*32
    assert.deepEqual(z.inflateRawSync(stream),buf)
    assert(size<=20480)
    packed+=stream.length;total+=size;peak=Math.max(peak,size)
    console.log(file,cw,ch,size,stream.length)
  }
  return {p,w,h}
}
const load=(prefix,i)=>read('docs/brion/'+prefix+String(i).padStart(2,'0')+'.TGA')
const poses=centers.map((_,i)=>{if(art)convert(i);return read(name(i),true)})
const jets=[2,3].map(i=>load('launch/JF',i)),clouds=[0,1,2,3].map(i=>load('launch/JS',i))
const hover=[0,1,2,3].map(i=>load('hover/BH',i))
assert.deepEqual(hover[0].p,load('launch/BL',11).p)
function draw(dst,width,img,x,y,scale=1,sy=scale){
  const w=Math.round(img.w*scale),h=Math.round(img.h*sy)
  for(let j=0;j<h;j++)for(let i=0;i<w;i++){
    const u=Math.round(x-w/2)+i,v=Math.round(y-h/2)+j
    if(u<0||u>=width||v<0||v>=dst.length/(4*width))continue
    const n=img.p[(img.h-1-Math.floor((j+.5)*img.h/h))*img.w+Math.floor((i+.5)*img.w/w)]*3
    if(n)dst.set([base[n+20],base[n+19],base[n+18],255],4*(v*width+u))
  }
}
// Pose, center X/Y, uniform perspective scale. Samples every two ticks.
const keys=[[0,-1,160,74,1],[6,-2,159,75,1],[12,-3,156,77,1],[18,-4,152,80,1],
 [24,0,151,81,1],[30,0,160,77,.97],[36,1,178,68,.95],[42,1,201,57,.81],
 [48,2,228,44,1],[54,2,254,32,.71],[60,3,276,22,1],[68,3,300,7,.56],[76,3,321,-10,.25]]
const cards=[],shots=[],roofs=[],ticks=[]
for(let t=0;t<=76;t+=2){
  const n=keys.findLastIndex(k=>k[0]<=t),[at,id,x,y,s]=keys[n],end=keys[n+1]||keys[n]
  const f=(t-at)/(end[0]-at||1),cx=x+f*(end[2]-x),cy=y+f*(end[3]-y),scale=s+f*(end[4]-s)
  const scene=Buffer.from(roof),solo=Buffer.alloc(W*H*4)
  const span=Math.max(0,32-Math.max(0,t-24)*2)
  for(let j=0;j<12;j++)for(let i=0;i<span;i++){
    const a=18+3*((11-j)*48+Math.floor(i*48/span))
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+j)*320+Math.round(cx-span/2)+i))
  }
  for(let birth=24;birth<=Math.min(t,42);birth+=4){
    const age=t-birth
    if(age<16)draw(scene,320,clouds[Math.floor(age/4)],101+(birth-24)*1.7-age,132-(birth-24)*1.5-age*.6,.45+age*.045)
  }
  for(const [dst,width,px,py] of [[scene,320,cx,cy],[solo,W,104,72]]){
    if(id<0){
      for(const dx of [-54,47])draw(dst,width,jets[(t/2)%2],px+dx,py+18,1,1.3+.12*Math.sin(t))
      draw(dst,width,hover[-1-id],px,py)
    }else draw(dst,width,poses[id],px,py,scale)
  }
  const path=tmp+'/'+t
  write(scene,320,240,path+'r.png');roofs.push(path+'r.png')
  write(solo,W,H,path+'.png');shots.push(path+'.png')
  ticks.push(t===76?24:2)
  if(t===at&&n<12){
    im([path+'.png',...bg,'-sample','200%','-gravity','south','-extent','416x322','-gravity','north','-font','DejaVu-Sans','-pointsize','17','-fill','#ffce65','-annotate','+0+8',(n+1)+'   /   '+at+' ticks',path+'c.png'])
    cards.push(path+'c.png')
  }
}
animate(shots,ticks,'Escape','200%')
animate(roofs,ticks,'Rooftop','100%')
im(['docs/brion/launch/Rooftop.gif',dir+'Rooftop.gif','-loop','0',dir+'Sequence.gif'])
im([...[0,3,6,9].flatMap(i=>['(',...cards.slice(i,i+3),'+append',')']),'-append',dir+'Frames.png'])
im([...poses.map((_,i)=>name(i).replace('.TGA','.png')),'+append',dir+'Strip.png'])
console.log({total,peak,packed,projection:353969+packed,free:130127-packed})
fs.rmSync(tmp,{recursive:true})
