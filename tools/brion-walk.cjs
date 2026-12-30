// Offline heavy walk. Run from the root with Node and ImageMagick 7.
// Pass the private brionfullsprite.png to repack, or omit to review existing TGAs.
const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/walk/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=88,H=106,name=i=>dir+'BW'+String(i).padStart(2,'0')+'.TGA'
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const write=(p,w,h,file)=>im([...raw(w,h),'-strip','PNG32:'+file],p)
// One heel strike every six exposures. Support foot moves six game pixels
// opposite the root on every step. Swing foot rolls off its toe then clears.
const lift=[0,-2,-1,1,2,1]
const arms=[0,0,1,1,2,2,3,3,2,2,1,1]
const swing=[[-18,0,0],[-19,4,18],[-15,8,21],[-5,10,9],[7,8,-6],[16,4,-13]]
const rad=d=>d*Math.PI/180
function pack(source){
  assert.equal(require('crypto').createHash('sha256').update(fs.readFileSync(source)).digest('hex'),
    '29262f9c384b04136e1cb16e72bfc07bf80fb8e7ab9f53522d99c03bac1b87a9')
  const sheet=im([source,'-crop','480x158+620+35','+repage','-depth','8','rgb:-'])
  const sample=(x,y)=>{
    x=Math.round(x);y=Math.round(y)
    if(x<0||x>=480||y<0||y>=158)return
    let a=(y*480+x)*3,r=sheet[a],g=sheet[a+1],b=sheet[a+2]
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
    // Source coordinates follow the waist across the four walk drawings.
    const cx=[70,192,301,412][pose], offset=[1,2,1,1][pose]
    const raster=Buffer.alloc(W*H*16)
    for(let j=0;j<H*2;j++)for(let k=0;k<W*2;k++){
      const x=(k+.5)/2-W/2,y=(j+.5)/2-H
      const u=x/m+cx,v=(y+up)/m+153+offset
      const upper=u>=[10,130,243,357][pose]&&u<[120,240,352,470][pose]?sample(u,v):null
      let color
      // Independent thigh, cuff and boot tracks, back leg first.
      for(const near of [false,true]){
        const phase=(i+(near?0:6))%12
        let [ax,clear,angle]=phase<6?[18-phase*6,0,0]:swing[phase-6]
        ax+=near?-2:2
        const hip=near?-5:5,hy=-42-up
        const knee=(ax+hip)/2+[1,5,6,5,3,1,1,4,10,15,13,7][phase]
        const ky=-24-up*.55-clear*.6
        const ankle=-14-clear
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
        const cuff=ax-1
        if(near){
          bone(knee,ky,cuff,ankle,9,8,392,111,383,123)
          bone(hip,hy,knee,ky,11,9,402,93,392,111)
        }else{
          bone(knee,ky,cuff,ankle,8,7,85,111,86,125)
          bone(hip,hy,knee,ky,10,8,80,99,85,111)
        }
      }
      if(upper && (v<92+offset || (pose===0 && v<100 && (u<61||u>94)) ||
         (pose===1 && v<98 && u>213)))color=upper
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
    // In the mid-swing drawing, tuck the far fist four pixels higher
    // behind the belly. Keep the contact drawing (fists already level).
    if(pose===1){
      const old=Buffer.from(t),at=(x,y)=>786+(H-1-y)*W+x
      const edge=[63,63,63,63,63,62,62,62,61,60,60,60,60,60,61,61,61,60,60]
      for(let row=0;row<edge.length;row++){
        const y=47-up+row
        for(let x=edge[row];x<=68;x++){
          if(row+4<edge.length)t[at(x,y)]=old[at(x,y+4)]
          else if(i===3 && x<63 && row>=16)t[at(x,y)]=old[at(x,y+3)]
          else t[at(x,y)]=0
        }
      }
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
const tmp=fs.mkdtempSync(require('os').tmpdir()+'/brion-walk-')
try{
  const poses=[],roofs=[]
  const roof=im(['docs/midnight-rooftop/Roof.png','-depth','8','rgba:-'])
  const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
  for(let i=0;i<12;i++){
    const path=tmp+'/p'+i+'.png'
    im([dir+'Strip.png','-crop',W+'x'+H+'+'+i*W+'+0','+repage',path])
    poses.push(path)
    const b=fs.readFileSync(name(i)).subarray(786)
    assert(b.subarray(0,W).some(Boolean)&&!b.subarray(-W).some(Boolean))
    for(let j=0;j<b.length;j++)if(b[j])assert(j%W>0&&j%W<W-1)
  }
  // The stance ankle is fixed in world space for all six exposures.
  for(let f=0;f<36;f++){
    const i=f%12,camera=400-4*f,root=628-6*f-camera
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
  im([...poses,'-background','#232134','-alpha','remove','-delay','10','-set','delay','10',
    '-sample','400%','-loop','0','-layers','Optimize',dir+'Walk.gif'])
  im([...roofs,'-set','delay','10','-dither','None','+remap','-sample','200%',
    '-loop','0',dir+'Rooftop.gif'])
  im([dir+'Strip.png','-crop','528x106','+repage','-append','-background','#232134',
    '-alpha','remove','-sample','200%','-strip',dir+'Frames.png'])
}finally{fs.rmSync(tmp,{recursive:true})}
// Intersect sole pixels after translating each pose to world space.
for(const first of [0,6]){
  let overlap
  for(let i=first;i<first+6;i++){
    const sole=fs.readFileSync(name(i)).subarray(786,786+W)
    const row=Array.from(sole.keys()).filter(x=>sole[x]).map(x=>x+i*6)
    overlap=overlap?overlap.filter(x=>row.includes(x)):row
  }
  assert(overlap.length>=18)
  console.log('Support pixels held across six frames:',overlap.length)
}
