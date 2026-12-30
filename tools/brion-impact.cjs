const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/impact/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=144,name=i=>dir+'BK'+String(i).padStart(2,'0')+'.TGA'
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
const roof=im(['docs/midnight-rooftop/Roof.png','-crop','349x240+371+0','+repage','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/impact-')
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
// One impact drawing, pivot about the planted near hand. Separate debris.
const source=process.argv[2],z=require('zlib')
const src=source&&im([source,'-crop','240x130+1296+630','+repage','-depth','8','rgb:-'])
const dive=fs.readFileSync('docs/brion/dive/BV11.TGA')
const smoke=Array.from({length:4},(_,i)=>({w:32,h:32,p:im(['docs/brion/launch/JS0'+i+'.png','-depth','8','rgba:-'])}))
const ticks=[3,2,2,3,3,3,3,4,4,5,6,10]
const pitch=[0,8,5,2,0,-2,-1,1,2,1,0,0]
const pan=[0,6,12,18,22,25,27,28,29,29,29,29]
const shake=[0,-2,3,-2,1,-1,1,0,0,0,0,0]
function pack(i){
  if(!i)return texture(name(i),W,H,(x,y)=>dive[786+(H-1-y)*W+x])
  const a=pitch[i]*Math.PI/180,c=Math.cos(a),s=Math.sin(a)
  const p=Buffer.alloc(W*H*16)
  for(let j=0;j<H*2;j++)for(let k=0;k<W*2;k++){
    const dx=(k/2-137)/.85,dy=(j/2-108)/.85
    const x=Math.round(144+dx*c+dy*s),y=Math.round(114+dy*c-dx*s)
    if(x<10||x>210||y<24||y>113||y<44&&x<98||x<59&&y>69)continue
    if(y>94&&x<120||y>99&&x<129||y>105&&x>157&&x<182)continue
    if(x<78&&y<48||x>156&&x<181&&y>=100)continue
    if(x>=180&&(y>110||x>208||x>194&&(y<97+(x-198)*.55||y>108-(x-194)*.20)))continue
    if(x>=74&&x<106&&y>91||x<73&&y>92)continue
    const b=3*(240*y+x),r=src[b],g=src[b+1],blue=src[b+2]
    if((Math.max(r,g,blue)<10&&!(x>72&&x<140&&y>61&&y<89))||x>194&&y<96||x>192&&y>108||x<70&&y>74&&r>150)continue
    p.set([r,g,blue,255],4*(j*2*W+k))
  }
  const q=im([...raw(2*W,2*H),'-filter','Lanczos','-resize','50%','-channel','RGB','-unsharp','0x0.6+0.6+0.02','+channel','-depth','8','rgba:-'],p)
  texture(name(i),W,H,(x,y)=>{
    const b=4*(y*W+x)
    return q[b+3]>112?index(q[b],q[b+1],q[b+2]):0
  })
}
const shots=[],roofs=[],cards=[],seen=new Set()
let packed=0,peak=0,total=0
for(let i=0;i<12;i++){
  if(source)pack(i)
  const t=fs.readFileSync(name(i)),pixels=t.subarray(786),rgba=Buffer.alloc(W*H*4)
  if(!i)assert.deepEqual(t,dive)
  assert(t.subarray(18,786).equals(base.subarray(18,786)))
  const xs=[],ys=[]
  pixels.forEach((v,j)=>{
    if(!v)return
    const x=j%W,y=H-1-Math.floor(j/W)
    xs.push(x);ys.push(y)
    rgba.set([t[20+3*v],t[19+3*v],t[18+3*v],255],4*(y*W+x))
  })
  const l=Math.min(...xs),b=H-1-Math.max(...ys),w=Math.ceil((Math.max(...xs)-l+1)/8)*8,h=H-b-Math.min(...ys)
  const buf=Buffer.alloc(w*h)
  for(let y=0;y<h;y++)pixels.copy(buf,y*w,(b+y)*W+l,(b+y)*W+Math.max(...xs)+1)
  const key=pixels.toString('base64'),bytes=Math.ceil(w*h/32)*32,stream=z.deflateRawSync(buf,{level:9})
  assert.deepEqual(z.inflateRawSync(stream),buf)
  if(i&&!seen.has(key)){total+=bytes;packed+=stream.length;peak=Math.max(peak,bytes)}
  console.log(i+1,w,h,bytes,stream.length,seen.has(key)?'reuse':'first')
  seen.add(key)
  const solo=Buffer.alloc(248*144*4),scene=Buffer.alloc(320*240*4)
  const left=130-pan[i],top=102+shake[i]
  for(let y=0;y<240;y++){
    const offset=4*(349*Math.max(0,Math.min(239,y-shake[i]))+pan[i])
    roof.copy(scene,y*1280,offset,offset+1280)
  }
  for(let y=0;y<12;y++)for(let x=0;x<48;x++){
    const a=18+3*((11-y)*48+x)
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((top+100+y)*320+left+80+x))
  }
  for(const [dst,width,X,Y] of [[solo,248,20,0],[scene,320,left,top]]){
    const dot=(x,y,r,g,b)=>{
      x=Math.round(x)+X;y=Math.round(y)+Y
      if(x<0||x>=width||y<0||y>=dst.length/4/width)return
      const k=index(r,g,b)*3
      dst.set([base[k+2],base[k+1],base[k],255],4*(y*width+x))
    }
    if(i>=2&&i<=10)for(const side of [-1,1])for(let j=0;j<2;j++){
      const age=i-2,off=side*(20+age*5+j*20)
      draw(dst,width,smoke[Math.min(3,Math.floor(age/2.2))],X+108+off,Y+85-age*2+j*5)
    }
    draw(dst,width,{w:W,h:H,p:rgba},X,Y)
    if(i&&i<10)for(const origin of [139,177]){
      const age=i-1
      for(let n=0;n<13;n++){
        const angle=.1+2.94*n/12,speed=3+(n*7%9)
        const len=age<3?[19,38,22][age]:4
        for(let k=0;k<len;k++){
          const d=age<3?k*speed/10:age*speed*.8-k
          const x=origin+d*Math.cos(angle),y=107-d*Math.sin(angle)+(age<3?0:age*age*.48)
          if(y>108)continue
          const hot=k<len*.43&&age<3
          for(let m=0;m<(hot?3:1);m++)dot(x,y-m,255,hot?244:135,hot?159:10)
        }
      }
    }
  }
  const path=tmp+'/'+i
  write(scene,320,240,path+'r.png');roofs.push(path+'r.png')
  write(solo,248,144,path+'.png');shots.push(path+'.png')
  im([path+'.png',...bg,'-sample','150%','-gravity','south','-extent','372x250','-gravity','north','-font','DejaVu-Sans','-pointsize','16','-fill','#ffce65','-annotate','+0+6',(i+1)+'    /    '+ticks[i]+' ticks',path+'c.png'])
  cards.push(path+'c.png')
}
console.log({total,peak,packed,projection:348139+packed,free:135957-packed})
animate(shots,ticks,'Impact','200%')
animate(roofs,ticks,'Rooftop','100%')
im(['docs/brion/dive/Rooftop.gif',dir+'Rooftop.gif','-loop','0',dir+'Sequence.gif'])
im([...[0,3,6,9].flatMap(i=>['(',...cards.slice(i,i+3),'+append',')']),'-append',dir+'Frames.png'])
im([...ticks.map((_,i)=>name(i).replace('.TGA','.png')),'+append',dir+'Strip.png'])
fs.rmSync(tmp,{recursive:true})
