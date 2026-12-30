// Offline heavy run. Run from the root with Node and ImageMagick 7.
// Pass the private brionfullsprite.png to repack, or omit to review existing TGAs.
const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/run/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=96,H=106,name=i=>dir+'BN'+String(i).padStart(2,'0')+'.TGA'
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const write=(p,w,h,file)=>im([...raw(w,h),'-strip','PNG32:'+file],p)
// Contact, compression, drive, toe-off, flight and reach.
// Ankle X, clearance, boot pitch, knee X and knee Y, in screen pixels.
const leg=[
  [18,0,0,17,-22],[6,0,0,17,-23],[-6,0,0,11,-23],[-18,0,0,1,-23],
  [-27,10,35,-9,-26],[-31,19,56,-12,-29],
  [-29,26,72,-7,-28],[-21,29,77,2,-27],[-9,27,67,12,-29],
  [3,23,46,19,-34],[17,15,10,22,-36],[26,8,-20,21,-31]
]
const lift=[0,-4,-2,1,5,4]
const arms=[2,2,1,0,0,0,0,0,0,0,1,2]
const pump=[0,0,0,0,1,2,3,3,2,1,0,0]
const rad=d=>d*Math.PI/180
function pack(source){
  assert.equal(require('crypto').createHash('sha256').update(fs.readFileSync(source)).digest('hex'),
    '29262f9c384b04136e1cb16e72bfc07bf80fb8e7ab9f53522d99c03bac1b87a9')
  const sheet=im([source,'-crop','916x170+620+30','+repage','-depth','8','rgb:-'])
  const sample=(x,y)=>{
    x=Math.round(x);y=Math.round(y)+5
    if(x<0||x>=916||y<0||y>=170)return
    let a=(y*916+x)*3,r=sheet[a],g=sheet[a+1],b=sheet[a+2]
    if(Math.max(r,g,b)>8)return [r,g,b,255]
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
  for(let i=0;i<12;i++){
    const pose=arms[i],up=lift[i%6],m=0.7
    const cx=[78,221,360][pose],offset=[0,1,0][pose]
    const raster=Buffer.alloc(W*H*16)
    for(let j=0;j<H*2;j++)for(let k=0;k<W*2;k++){
      const x=(k+.5)/2-W/2,y=(j+.5)/2-H
      const u=x/m+cx,v=(y+up)/m+148+offset
      const run=(X,Y)=>X>[24,155,300][pose]&&X<[144,281,430][pose]?sample(X+480,Y-5):null
      const rel=u-cx, swing=pump[i]
      // Let the far fist disappear behind the rib cage as the near arm rises.
      let upper=run(u,v)
      if(swing && v>47 && rel>41-(v-47)*0.38)upper=null
      if(swing && v>43 && rel< -10){
        if(rel< -18)upper=rel>=-25 && v>52 && v<82?run(cx-11,v):null
        else if(v>52 && v<75)upper=run(cx-8,v)
      }
      let color
      if(swing && v>46 && v<89){
        const rx=rel+[0,-24,-13,-5][swing]
        if(rx< -15-(v-46)*0.5 && rx> -56){
          const far=sample(840+rx,v-5)
          if(far)color=far.map((c,k)=>k===3?c:c*0.74)
        }
      }
      // Independent thigh, cuff and boot tracks, back leg first.
      for(const near of [false,true]){
        const phase=(i+(near?0:6))%12
        const [foot,clear,angle,kx,ky]=leg[phase]
        const side=near?-2:2, ax=foot+side
        const hip=near?-6:6,hy=-41-up,knee=kx+side
        const ankle=-6-clear-9*Math.cos(rad(angle))
        const a=rad(angle), dx=x-ax,dy=y+clear+6
        const bx=(dx*Math.cos(a)+dy*Math.sin(a))/m
        const by=(dy*Math.cos(a)-dx*Math.sin(a))/m+144
        if(by>=130 && by<154 && bx>=-13 && bx<(near?16:26)){
          const boot=sample((near?32:90)+bx,by)
          if(boot)color=boot
        }
        // Project the texture along the bone, with overlapping rounded
        // joints. A single rigid boot sits behind each trouser cuff.
        function bone(x0,y0,x1,y1,r0,r1,u0,v0,u1,v1){
          const dx=x1-x0,dy=y1-y0,len=Math.hypot(dx,dy)
          const t=((x-x0)*dx+(y-y0)*dy)/(len*len)
          const f=Math.max(0,Math.min(1,t)),r=r0+(r1-r0)*f
          const side=((x-x0)*dy-(y-y0)*dx)/len
          const edge=Math.hypot(side,(t-f)*len*1.9)
          if(edge>r)return
          const du=u1-u0,dv=v1-v0
          const q=side/r*11/Math.hypot(du,dv)
          const c=sample(u0+du*f+q*dv,v0+dv*f-q*du)
          color=edge>r-0.9?[29,17,23,255]:c||[66,45,29,255]
        }
        const cuff=ax+9*Math.sin(a)-1
        if(near){
          bone(knee,ky,cuff,ankle,9,8,392,111,383,123)
          bone(hip,hy,knee,ky,11,9,402,93,392,111)
        }else{
          bone(knee,ky,cuff,ankle,8,7,85,111,86,125)
          bone(hip,hy,knee,ky,10,8,80,99,85,111)
        }
      }
      if(upper && v<90)color=upper
      if(swing){
        // Reuse the bent arm of the fourth WALK drawing, rotating about
        // the shoulder. Keep the sleeve behind the clenched hand.
        const a=rad([0,36,5,-17][swing]),dx=rel+14,dy=v-49
        const X=398+dx*Math.cos(a)+dy*Math.sin(a)
        const Y=51-dx*Math.sin(a)+dy*Math.cos(a)
        const forearm=(X-418)**2/27**2+(Y-68)**2/12**2<1 || (X-433)**2/11**2+(Y-65)**2/13**2<1
        const bicep=(X-401)**2/14**2+(Y-55)**2/20**2<1
        if(forearm||bicep)color=sample(X,Y)||color
      }
      if(color)raster.set(color,4*(j*2*W+k))
    }
    const p=im([...raw(2*W,2*H),'-filter','Lanczos','-resize','50%','-channel','RGB',
      '-unsharp','0x0.6+0.65+0.02','+channel','-depth','8','rgba:-'],raster)
    const t=Buffer.alloc(786+W*H)
    base.copy(t,0,0,786);t[12]=W;t[14]=H
    for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      const a=(y*W+x)*4
      if(p[a+3]>=110)t[786+(H-1-y)*W+x]=index(p[a],p[a+1],p[a+2])
    }
    fs.writeFileSync(name(i),t)
  }
}
if(process.argv[2])pack(process.argv[2])
const strip=Buffer.alloc(W*12*H*4)
for(let i=0;i<12;i++){
  const t=fs.readFileSync(name(i))
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const k=t[786+(H-1-y)*W+x]
    if(!k)continue
    assert(k<255)
    strip.set([t[20+k*3],t[19+k*3],t[18+k*3],255],4*((y*12+i)*W+x))
  }
}
write(strip,W*12,H,dir+'Strip.png')
const timed=files=>files.flatMap((file,i)=>['-delay',String([7,6,7][i%3]),file])
const tmp=fs.mkdtempSync(require('os').tmpdir()+'/brion-run-')
try{
  const poses=[],roofs=[]
  const roof=im(['docs/midnight-rooftop/Roof.png','-depth','8','rgba:-'])
  const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
  for(let i=0;i<12;i++){
    const path=tmp+'/p'+i+'.png'
    im([dir+'Strip.png','-crop',W+'x'+H+'+'+i*W+'+0','+repage',path])
    poses.push(path)
    const b=fs.readFileSync(name(i)).subarray(786)
    assert.equal(b.subarray(0,W).some(Boolean),i%6<4)
    assert(!b.subarray(-W).some(Boolean))
    for(let j=0;j<b.length;j++)if(b[j])assert(j%W>0&&j%W<W-1)
  }
  // The stance ankle is fixed in world space for four contact exposures.
  for(let f=0;f<24;f++){
    const i=f%12,camera=400-7*f,root=652-12*f-camera
    const scene=Buffer.alloc(320*240*4)
    for(let y=0;y<240;y++)roof.copy(scene,y*1280,4*(720*y+camera),4*(720*y+camera+320))
    for(let y=0;y<12;y++)for(let x=0;x<48;x++){
      const a=18+3*((11-y)*48+x)
      if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
      scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+root-24+x))
    }
    for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      const a=4*((12*y+i)*W+x)
      if(strip[a+3])strip.copy(scene,4*((210-H+y)*320+root+W/2-1-x),a,a+4)
    }
    const file=tmp+'/r'+f+'.png'
    write(scene,320,240,file)
    roofs.push(file)
  }
  im([...timed(poses),'-background','#232134','-alpha','remove',
    '-sample','400%','-loop','0','-layers','Optimize',dir+'Run.gif'])
  im([...timed(roofs),'-dither','None','+remap','-sample','200%',
    '-loop','0',dir+'Rooftop.gif'])
  im([dir+'Strip.png','-crop','576x106','+repage','-append','-background','#232134',
    '-alpha','remove','-sample','200%','-strip',dir+'Frames.png'])
}finally{fs.rmSync(tmp,{recursive:true})}
// Intersect sole pixels after translating each pose to world space.
for(const first of [0,6]){
  let overlap
  for(let i=first;i<first+4;i++){
    const sole=fs.readFileSync(name(i)).subarray(786,786+W)
    const row=Array.from(sole.keys()).filter(x=>sole[x]).map(x=>x+i*12)
    overlap=overlap?overlap.filter(x=>row.includes(x)):row
  }
  assert(overlap.length>=18)
  console.log('Support pixels held across four frames:',overlap.length)
}
