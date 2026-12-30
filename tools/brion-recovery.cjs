const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/recovery/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=144,name=i=>dir+'BR'+String(i).padStart(2,'0')+'.TGA'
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
const roof=im(['docs/midnight-rooftop/Roof.png','-crop','320x240+400+0','+repage','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/recover-')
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
const z=require('zlib')
const read=f=>fs.readFileSync('docs/brion/'+f+'.TGA')
const contact=read('impact/BK11')
const effect=id=>({w:16,h:32,p:im(['docs/brion/launch/JF0'+id+'.png','-depth','8','rgba:-'])})
const jets=[0,1,2,3].map(effect)
const smoke=[0,1,2,3].map(id=>({w:32,h:32,p:im(['docs/brion/launch/JS0'+id+'.png','-depth','8','rgba:-'])}))
// Pivot from the hands, tuck the boots, then arrest the short hop on the jets.
const angles=[0,5,13,23,34]
const refs=[null,null,null,null,null,11,9,7,5,3,1,0]
const lift=[0,0,1,6,15,21,18,10,1,-7,-2,0]
const ticks=[8,4,4,4,3,5,4,3,3,5,5,14]
const shots=[],roofs=[],cards=[]
let packed=0,peak=0,total=0
for(let i=0;i<12;i++){
  const ref=refs[i]===null?contact:read('launch/BL'+String(refs[i]).padStart(2,'0'))
  const a=(angles[i]||0)*Math.PI/180,c=Math.cos(a),s=Math.sin(a)
  const legs=read('launch/BL11')
  texture(name(i),W,H,(x,y)=>{
    if(!i)return ref[786+(143-y)*W+x]
    if(i>=5)return y<120?ref[786+(119-y)*W+x]:0
    const dx=x-([0,105,107,106,103][i]),dy=y-([0,74,71,66,62][i])
    const u=Math.round(106+dx*c-dy*s),v=Math.round(75+dx*s+dy*c)
    if(i>=3){
      const ax=dx+11*c+8*s,ay=dy-11*s+8*c
      const wu=Math.round(95+ax),wv=Math.round(67+ay)
      if(wu>0&&wu<112&&wv>45&&wv<73){
        const wing=contact[786+(143-wv)*W+wu]
        if(wing)return wing
      }
      if(u<100&&v<73&&v>45)return v>57&&x>70?legs[786+(119-y)*W+x]:0
    }
    if(u>=0&&u<W&&v>=0&&v<H&&!(i>=1&&u<86&&v>72)){
      const k=ref[786+(143-v)*W+u]
      if(k)return k
    }
    const footX=x+[0,21,17,10,3][i],footY=y+[0,0,0,1,1][i]
    if(footX>=0&&footX<W&&footY>=65&&footY<120)return legs[786+(119-footY)*W+footX]
    return 0
  })
  const t=fs.readFileSync(name(i)),pixels=t.subarray(786),rgba=Buffer.alloc(W*H*4)
  if(!i)assert.deepEqual(t,contact)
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
  assert(bytes<=20480)
  if(i===11)assert.deepEqual(pixels.subarray(34*W),read("deploy/BD11").subarray(786))
  const fresh=i>0&&i<5
  if(fresh){packed+=stream.length;total+=bytes;peak=Math.max(peak,bytes)}
  else if(i>=5)assert.deepEqual(pixels.subarray(24*W),ref.subarray(786))
  console.log(i+1,w,h,bytes,stream.length,fresh?'new':'reuse')
  const solo=Buffer.alloc(W*160*4),scene=Buffer.from(roof)
  for(let y=0;y<12;y++)for(let x=0;x<48;x++){
    const a=18+3*((11-y)*48+x)
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+181+x))
  }
  for(const [dst,width,left,floor] of [[solo,W,0,140],[scene,320,101,210]]){
    const top=floor-(i===0?108:110)-lift[i]
    if(i>=3&&i<=7){
      const stage=[0,0,0,1,2,3,2,1][i]
      if(i<5)draw(dst,width,jets[stage],left+[0,0,57,50,47][i],top+[0,0,64,64,60][i],12+10*(i-2))
      else for(const x of [50,151])draw(dst,width,jets[stage],left+x-8,top+57,[43,33,18][i-5],x===151)
    }
    draw(dst,width,{w:W,h:H,p:rgba},left,top)
    if(i>=8&&i<11)for(const side of [-1,1])draw(dst,width,smoke[[0,2,3][i-8]],left+88+side*(35+7*(i-8)),floor-24-(i-8)*2)
  }
  const path=tmp+'/'+i
  write(scene,320,240,path+'r.png');roofs.push(path+'r.png')
  write(solo,W,160,path+'.png');shots.push(path+'.png')
  im([path+'.png',...bg,'-sample','200%','-gravity','south','-extent','416x354','-gravity','north','-font','DejaVu-Sans','-pointsize','17','-fill','#ffce65','-annotate','+0+8',(i+1)+'   /   '+ticks[i]+' ticks',path+'c.png'])
  cards.push(path+'c.png')
}
console.log({total,peak,packed,projection:328216+packed,free:155880-packed})
animate(shots,ticks,'Recovery','200%')
animate(roofs,ticks,'Rooftop','100%')
im(['docs/brion/impact/Sequence.gif',dir+'Rooftop.gif','-loop','0',dir+'Sequence.gif'])
im([...[0,3,6,9].flatMap(i=>['(',...cards.slice(i,i+3),'+append',')']),'-append',dir+'Frames.png'])
im([...ticks.map((_,i)=>name(i).replace('.TGA','.png')),'+append',dir+'Strip.png'])
fs.rmSync(tmp,{recursive:true})
