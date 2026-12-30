// Offline wing deployment. Run from the root with Node and ImageMagick 7.
// Pass the private brionfullsprite.png to repack, or omit to review existing TGAs.
const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/deploy/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=110,name=i=>dir+'BD'+String(i).padStart(2,'0')+'.TGA'
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const write=(p,w,h,file)=>im([...raw(w,h),'-strip','PNG32:'+file],p)
function pack(source){
  assert.equal(require('crypto').createHash('sha256').update(fs.readFileSync(source)).digest('hex'),
    '29262f9c384b04136e1cb16e72bfc07bf80fb8e7ab9f53522d99c03bac1b87a9')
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
  function sample(left,x,y){
    const a=3*((415+Math.round(y))*1536+left+Math.round(x))
    if(Math.max(src[a],src[a+1],src[a+2])>9)return src.subarray(a,a+3)
  }
  // Extension of paired shoulder rails, panel pitch relative to lock, lamp power.
  const keys=[[0,0,0],[.12,67,.15],[.27,61,.3],[.46,51,.5],[.69,37,.7],
    [.89,18,.85],[1,0,1],[1,-14,1],[1,-19,1],[1,-10,.9],[1,3,.7],[1,0,.55]]
  keys.forEach(([rail,angle,power],i)=>{
    const raster=Buffer.alloc(4*W*H*4)
    const c=Math.cos(angle*Math.PI/180),s=Math.sin(angle*Math.PI/180)
    for(let j=0;j<2*H;j++)for(let k=0;k<2*W;k++){
      const x=78+(k/2-W/2)/.715,y=146+(j/2-H)/.715
      let color
      if(x>=14&&x<143&&y>=1&&y<146)color=sample(380,x,y)
      if(!color&&rail){
        const side=x<72?-1:1
        const hinge=72+side*(26+27*rail),top=36-12*rail
        const dx=(x-hinge)*side,dy=y-top
        const u=dx*c+dy*s,v=dy*c-dx*s
        const sx=side<0?84:194
        // Fixed root, vertical thruster housing and separately hinged outer plate.
        if(dx>=-29&&dx<4&&dy>=-6&&dy<12)color=sample(1250,sx+side*dx,24+dy)
        if(rail>.35&&dx>=-3&&dx<(dy<28?8:26)&&dy>=10&&dy<54){
          const engine=sample(1250,sx+side*dx,24+dy)
          if(engine)color=engine[0]>125&&engine[2]<100?engine.map(a=>a*power):engine
        }
        if(u<10+rail*96&&!(side<0&&u>65&&v<22)&&u>=-2&&u<74&&v>=-7&&v<24+.42*u){
          const plate=sample(1250,sx+side*u,24+v)
          if(plate)color=plate
        }
      }
      if(color)raster.set([...color,255],4*(j*2*W+k))
    }
    const w=W*2,h=H*2
    const p=im([...raw(w,h),'-filter','Lanczos','-resize','208x110!','-channel','RGB',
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
const ticks=[20,4,4,3,3,3,3,3,5,3,3,24],files=[],roofs=[],labels=['Folded','Release','Separate','Extend','Pivot','Open','Spread','Rise','Stop','Settle','Latch','Locked']
const roof=im(['docs/midnight-rooftop/Roof.png','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/deploy-')
for(let i=0;i<12;i++){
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
  const camera=371,root=180
  const scene=Buffer.alloc(320*240*4)
  for(let y=0;y<240;y++)roof.copy(scene,y*1280,4*(720*y+camera),4*(720*y+camera+320))
  for(let y=0;y<12;y++)for(let x=0;x<48;x++){
    const a=18+3*((11-y)*48+x)
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+root-24+x))
  }
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const a=4*(y*W+x)
    if(strip[a+3])strip.copy(scene,4*((210-H+y)*320+root+104-1-x),a,a+4)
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
animate(files,ticks,'Deploy','300%')
animate(roofs,ticks,'Rooftop','100%')
const cards=files.map((file,i)=>{
  const path=tmp+'/card'+i+'.png'
  im([file,...bg,'-sample','200%','-gravity','south','-extent','416x270',
    '-gravity','north','-font','DejaVu-Sans','-pointsize','18','-fill','#ffce65',
    '-annotate','+0+13',(i+1)+'   '+labels[i]+'   /   '+ticks[i]+' ticks',path])
  return path
})
im([...[0,3,6,9].flatMap(i=>['(',...cards.slice(i,i+3),'+append',')']),'-append',dir+'Frames.png'])
fs.rmSync(tmp,{recursive:true})
