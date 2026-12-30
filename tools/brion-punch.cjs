// Offline heavy punch. Run from the root with Node and ImageMagick 7.
// Pass the private brionpunch.png to repack, or omit to review existing TGAs.
const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/punch/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=112,H=104,name=i=>dir+'BP'+String(i).padStart(2,'0')+'.TGA'
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const write=(p,w,h,file)=>im([...raw(w,h),'-strip','PNG32:'+file],p)
function pack(source){
  assert.equal(require('crypto').createHash('sha256').update(fs.readFileSync(source)).digest('hex'),
    '18f5bef3aab052a00c275c209b8e7f176b3525d1fccef2f8f6df5c606bca6339')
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
  const src=im([source,'-depth','8','rgb:-'])
  // Label-free column limits, stance centre, bottom exclusive. Same scale throughout.
  const cells=[[30,360,183,581],[360,720,527,581],[720,1040,874,577],
    [1040,1449,1201,576],[1449,1810,1602,578],[1810,2172,1982,583]]
  const w=479,h=445
  cells.forEach(([left,right,center,bottom],i)=>{
    const raster=Buffer.alloc(w*h*4)
    for(let y=0;y<h;y++)for(let x=0;x<w;x++){
      const u=center+x-205,v=bottom+y-h
      if(u<left||u>=right||v<134)continue
      const a=(2172*v+u)*3,b=(y*w+x)*4
      src.copy(raster,b,a,a+3)
      raster[b+3]=255
    }
    // Remove only connected black matte. Keep internal dark linework.
    const stack=[]
    function visit(j){
      const a=j*4
      if(!raster[a+3]||Math.max(...raster.subarray(a,a+3))>10)return
      raster[a+3]=0;stack.push(j)
    }
    for(let j=0;j<w*h;j++)if(j%w===left-center+205||j%w===right-center+204||j<w||j>=w*(h-1))visit(j)
    while(stack.length){
      const j=stack.pop()
      for(const d of [1,-1,w,-w])visit(j+d)
    }
    const p=im([...raw(w,h),'-filter','Lanczos','-resize','112x104!','-channel','RGB',
      '-unsharp','0x0.65+0.7+0.02','+channel','-depth','8','rgba:-'],raster)
    const t=Buffer.alloc(786+W*H)
    base.copy(t,0,0,786);t[12]=W;t[14]=H
    for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      const a=(y*W+x)*4
      if(p[a+3]>=116)t[786+(H-1-y)*W+x]=index(p[a],p[a+1],p[a+2])
    }
    fs.writeFileSync(name(i),t)
  })
}
if(process.argv[2])pack(process.argv[2])
const ticks=[6,14,3,5,4,10],files=[],roofs=[],labels=['Ready','Windup','Rotation','Extension','Retraction','Recovery']
const roof=im(['docs/midnight-rooftop/Roof.png','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/punch-')
for(let i=0;i<6;i++){
  const t=fs.readFileSync(name(i)),strip=Buffer.alloc(W*H*4)
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  const xs=[],ys=[]
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const k=t[786+(H-1-y)*W+x]
    if(!k)continue
    assert(k<255&&x>0&&x<W-1)
    strip.set([t[20+k*3],t[19+k*3],t[18+k*3],255],4*(y*W+x))
    xs.push(x);ys.push(y)
  }
  const w=Math.max(...xs)-Math.min(...xs)+1,h=H-Math.min(...ys),aw=Math.ceil(w/8)*8
  console.log(labels[i],w,h,aw,32*Math.ceil(aw*h/32),Math.max(...ys))
  const file=name(i).replace('.TGA','.png')
  write(strip,W,H,file);files.push(file)
  const camera=371,root=204
  const scene=Buffer.alloc(320*240*4)
  for(let y=0;y<240;y++)roof.copy(scene,y*1280,4*(720*y+camera),4*(720*y+camera+320))
  for(let y=0;y<12;y++)for(let x=0;x<48;x++){
    const a=18+3*((11-y)*48+x)
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+root-24+x))
  }
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const a=4*(y*W+x)
    if(strip[a+3])strip.copy(scene,4*((210-H+y)*320+root+48-1-x),a,a+4)
  }
  roofs.push(tmp+'/'+i+'.png');write(scene,320,240,roofs[i])
}
im([...files,'+append',dir+'Strip.png'])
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
animate(files,ticks,'Punch','400%')
animate(roofs,ticks,'Rooftop','100%')
const idle=require('../docs/brion/idle/Timing.json').poseAndTicks
const breathe=idle.map(([id],i)=>{
  const path=tmp+'/idle'+i+'.png'
  im(['docs/brion/idle/Pose'+id+'.png','-background','none','-splice','16x0','-extent','112x104',path])
  return path
})
// Split the rest exposure around the attack.
animate([breathe[0],...files,...breathe],[15,...ticks,15,...idle.slice(1).map(x=>x[1])],'IdlePunch','400%')
const cards=files.map((file,i)=>{
  const path=tmp+'/card'+i+'.png'
  im([file,...bg,'-sample','300%','-gravity','south','-extent','336x366',
    '-gravity','north','-font','DejaVu-Sans','-pointsize','18','-fill','#ffce65',
    '-annotate','+0+13',(i+1)+'   '+labels[i]+'   /   '+ticks[i]+' ticks',path])
  return path
})
im(['(',...cards.slice(0,3),'+append',')','(',...cards.slice(3),'+append',')','-append',dir+'Frames.png'])
fs.rmSync(tmp,{recursive:true})
