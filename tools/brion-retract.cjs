const fs=require('node:fs'),assert=require('node:assert/strict')
const im=(args,input)=>require('child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
const dir='docs/brion/retract/',base=fs.readFileSync('docs/brion/BR102.TGA')
const W=208,H=110,name=i=>'docs/brion/deploy/'+'BD'+String(i).padStart(2,'0')+'.TGA'
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const write=(p,w,h,file)=>im([...raw(w,h),'-strip','PNG32:'+file],p)
// Reverse the approved rails and hinges, with a separate release and docking cadence.
const ticks=[12,3,3,4,3,3,4,4,4,5,5,10],files=[],roofs=[]
const labels=['Locked','Unlatch','Lift','Clear','Pivot','Swing','Fold','Slide','Nest','Dock','Catch','Stowed']
const last=fs.readFileSync('docs/brion/recovery/BR11.TGA')
assert.deepEqual(last.subarray(786+34*W),fs.readFileSync(name(11)).subarray(786))
const poses=ticks.map((ticks,i)=>({id:'BD'+String(11-i).padStart(2,'0'),ticks}))
fs.writeFileSync(dir+'Timing.json',JSON.stringify({fps:60,poses},null,2)+'\n')
const roof=im(['docs/midnight-rooftop/Roof.png','-depth','8','rgba:-'])
const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
const tmp=fs.mkdtempSync('/tmp/retract-')
for(let i=0;i<12;i++){
  const t=fs.readFileSync(name(11-i)),strip=Buffer.alloc(W*H*4)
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
  const file=tmp+'/pose'+i+'.png'
  write(strip,W,H,file);files.push(file)
  const camera=400,root=205
  const background=tmp+"/ground.png"
  const scene=Buffer.alloc(320*240*4)
  for(let y=0;y<240;y++)roof.copy(scene,y*1280,4*(720*y+camera),4*(720*y+camera+320))
  for(let y=0;y<12;y++)for(let x=0;x<48;x++){
    const a=18+3*((11-y)*48+x)
    if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
    scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+root-24+x))
  }
  if(i===0)write(scene,320,240,background)
  for(let y=0;y<H;y++)for(let x=0;x<W;x++){
    const a=4*(y*W+x)
    if(strip[a+3])strip.copy(scene,4*((210-H+y)*320+root-104+x),a,a+4)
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
animate(files,ticks,'Retract','300%')
animate(roofs,ticks,'Rooftop','100%')
const cards=files.map((file,i)=>{
  const path=tmp+'/card'+i+'.png'
  im([file,...bg,'-sample','200%','-gravity','south','-extent','416x270',
    '-gravity','north','-font','DejaVu-Sans','-pointsize','18','-fill','#ffce65',
    '-annotate','+0+13',(i+1)+'   '+labels[i]+'   /   '+ticks[i]+' ticks',path])
  return path
})
im([...[0,3,6,9].flatMap(i=>['(',...cards.slice(i,i+3),'+append',')']),'-append',dir+'Frames.png'])
const idle=require('../docs/brion/idle/Timing.json').poseAndTicks
const rest=idle.map(([id],i)=>{
  const file=tmp+'/idle'+i+'.png'
  im([tmp+'/ground.png','docs/brion/idle/Pose'+id+'.png','-geometry','+173+106','-composite',file])
  return file
})
animate([...roofs,...rest],[...ticks,...idle.map(p=>p[1])],'Return','100%')
im(['docs/brion/recovery/Rooftop.gif',dir+'Return.gif','-loop','0',dir+'Sequence.gif'])
fs.rmSync(tmp,{recursive:true})
