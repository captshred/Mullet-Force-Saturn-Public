const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/hurt/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=88,H=112,name=i=>dir+'BHT'+String(i).padStart(2,'0')+'.TGA'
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
const tmp=fs.mkdtempSync('/tmp/hurt-')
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
fs.mkdirSync(dir,{recursive:true})
const idle=fs.readFileSync('docs/brion/idle/BI00.TGA')
assert(idle.subarray(18,786).equals(base.subarray(18,786)))
const files=[],roofs=[]
// Rotate the shoulders around the belt. Compress the knees above the fixed boots.
for(const [i,angle,shift,sink] of [[0,.23,-3,-1],[1,.12,-4,5],[2,-.025,-2,3],[3,0,0,0]]){
  const id=i===3?tmp+'/idle.TGA':name(i)
  const {p}=texture(id,W,H,(x,y)=>{
    const v=y-8,weight=Math.min(1,Math.max(0,(82-v)/28))
    const a=angle*weight,u=x-44-shift*weight,d=v-53-sink*weight
    const X=Math.round(32+u*Math.cos(a)-d*Math.sin(a)),Y=Math.round(53+u*Math.sin(a)+d*Math.cos(a))
    if(X<0||X>=64||Y<0||Y>=104)return 0
    if(i<2){
      if(Y===10&&X>=33&&X<=36)return 0x1e
      if(Y===11&&X>=33&&X<=36)return 0xb6
      if(Y===16&&X>=34&&X<=36)return i===0?1:0x3d
    }
    return idle[786+(103-Y)*64+X]
  })
  files.push(id.replace('.TGA','.png'))
  const scene=Buffer.from(roof)
  for(let y=0;y<12;y++)for(let x=0;x<48;x++){
    const a=18+3*((11-y)*48+x)
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+178+x))
  }
  for(let j=0;j<W*H;j++)if(p[4*j+3])scene.set(p.subarray(4*j,4*j+4),4*((210-H+Math.floor(j/W))*320+245-j%W))
  roofs.push(tmp+'/'+i+'.png');write(scene,320,240,roofs[i])
}
for(const [paths,title,scale] of [[files,'Hurt','400%'],[roofs,'Rooftop','100%']])
  animate([3,0,1,2].map(i=>paths[i]),[36,6,14,8],title,scale)
im([...files.slice(0,3),'+append',dir+'Strip.png'])
fs.rmSync(tmp,{recursive:true})
