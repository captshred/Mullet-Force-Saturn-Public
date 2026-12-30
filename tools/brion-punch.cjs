// Offline heavy punch. Run from the root with Node and ImageMagick 7.
// Pass the private brionfullsprite.png to repack, or omit to review existing TGAs.
const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/punch/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=120,H=106,name=i=>dir+'BP'+String(i).padStart(2,'0')+'.TGA'
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const write=(p,w,h,file)=>im([...raw(w,h),'-strip','PNG32:'+file],p)
function pack(source){
  assert.equal(require('crypto').createHash('sha256').update(fs.readFileSync(source)).digest('hex'),
    '29262f9c384b04136e1cb16e72bfc07bf80fb8e7ab9f53522d99c03bac1b87a9')
  const sheet=im([source,'-crop','270x140+320+233','+repage','-depth','8','rgb:-'])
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
  // Upper drawing, hip shift, crouch, reach beyond the key drawing.
  const poses=[[1,0,0,0],[1,-3,2,-4],[1,-6,4,-7],[0,-2,3,-9],
               [0,6,1,0],[0,10,2,17],[0,8,3,12],[0,3,3,-3]]
  for(const [i,[guard,shift,drop,reach]] of poses.entries()){
    const raster=Buffer.alloc(2*W*2*H*4)
    for(let j=0;j<2*H;j++)for(let k=0;k<2*W;k++){
      const y=134+(j/2-H)/.84
      const weight=Math.min(1,(134-y)/62)
      let v=y-drop*weight
      let u=58+(k/2-48)/.84-shift*weight
      if(v<80 && guard){
        u+=126
        // Fold the far hand back toward the chest for the windup.
        if(u>210 && v<62)u+=Math.min(22-reach,(u-210)*6)
      }else if(!guard && v<68 && (v>45 || u>85) && u>76){
        // Separate the upper fist from the face before translating it.
        if(v<=45){
          u-=reach
          if(u<85)continue
        }else u-=reach*Math.min(1,(u-76)/(18+reach))
      }
      const x=Math.round(u),row=Math.round(v)
      if(row<0||row>=135||x<(guard&&v<80?130:5)||x>(guard&&v<80?260:117))continue
      const a=(row*270+x)*3,r=sheet[a],g=sheet[a+1],b=sheet[a+2]
      if(Math.max(r,g,b)>8)raster.set([r,g,b,255],4*(j*2*W+k))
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
const strip=Buffer.alloc(W*8*H*4)
for(let i=0;i<8;i++){
  const t=fs.readFileSync(name(i))
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const k=t[786+(H-1-y)*W+x]
    if(!k)continue
    assert(k<255)
    strip.set([t[20+k*3],t[19+k*3],t[18+k*3],255],4*((y*8+i)*W+x))
  }
}
write(strip,W*8,H,dir+'Strip.png')
const timed=files=>files.flatMap((file,i)=>['-delay',String([55,10,24,6,4,12,7,13][i]),file])
const tmp=fs.mkdtempSync(require('os').tmpdir()+'/brion-punch-')
try{
  const poses=[],roofs=[]
  const roof=im(['docs/midnight-rooftop/Roof.png','-depth','8','rgba:-'])
  const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
  for(let i=0;i<8;i++){
    const path=tmp+'/p'+i+'.png'
    im([dir+'Strip.png','-crop',W+'x'+H+'+'+i*W+'+0','+repage',path])
    poses.push(path)
    const b=fs.readFileSync(name(i)).subarray(786)
    assert.equal(b.subarray(0,W).some(Boolean),true)
    assert(!b.subarray(-W).some(Boolean))
    for(let j=0;j<b.length;j++)if(b[j])assert(j%W>0&&j%W<W-1)
  }
  for(let f=0;f<8;f++){
    const i=f,camera=371,root=204
    const scene=Buffer.alloc(320*240*4)
    for(let y=0;y<240;y++)roof.copy(scene,y*1280,4*(720*y+camera),4*(720*y+camera+320))
    for(let y=0;y<12;y++)for(let x=0;x<48;x++){
      const a=18+3*((11-y)*48+x)
      if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
      scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+root-24+x))
    }
    for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      const a=4*((8*y+i)*W+x)
      if(strip[a+3])strip.copy(scene,4*((210-H+y)*320+root+48-1-x),a,a+4)
    }
    const file=tmp+'/r'+f+'.png'
    write(scene,320,240,file)
    roofs.push(file)
  }
  im([...timed(poses),'-background','#232134','-alpha','remove',
    '-sample','400%','-loop','0','-layers','Optimize',dir+'Punch.gif'])
  im([...timed(roofs),'-dither','None','+remap','-sample','200%',
    '-loop','0',dir+'Rooftop.gif'])
  im([dir+'Strip.png','-crop','480x106','+repage','-append','-background','#232134',
    '-alpha','remove','-sample','200%','-strip',dir+'Frames.png'])
}finally{fs.rmSync(tmp,{recursive:true})}
