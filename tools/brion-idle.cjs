// Offline indexed sprite animation. Run from the repository root with Node and ImageMagick 7.
const fs=require('node:fs'),assert=require('node:assert/strict')
const magick=(args,input)=>require('node:child_process').execFileSync('magick',args,{input})
const dir='docs/brion/idle/',base=fs.readFileSync('docs/brion/BR102.TGA')
assert.equal(require('node:crypto').createHash('sha256').update(base).digest('hex'),
  '6061e61398390651f70a23396d27e4fd4e08b24ecf8cbb373bc0241849cff97a')
const w=64,h=104,header=786,at=(x,y)=>header+(101-y)*w+x
const src=(x,y)=>y<0||y>=102||x<0||x>=64?0:base[at(x,y)]
// Positive displacements lift the shoulders. The fists trail on the inhale.
// Two extra transparent rows above the crown keep the origin fixed.
const poses=[
  // shoulder, fist, expanded ribs
  [0,0,0],[1,0,0],[1,1,1],[2,1,1],[2,2,1],[1,1,0]
]
const cycle=[[0,30],[1,12],[2,15],[3,12],[4,24],[3,12],[2,18],[5,15]]
const roof=magick(['docs/brion/Roof102.png','-depth','8','rgb:-'])
const clean=magick(['docs/midnight-rooftop/Roof.png','-crop','320x240+371+0','+repage','-depth','8','rgb:-'])
const images=[],stages=[]
for(const [i,[lift,hand,expand]] of poses.entries()){
  const t=Buffer.alloc(header+w*h)
  base.copy(t,0,0,header)
  t.writeUInt16LE(h,14)
  for(let y=-2;y<102;y++)for(let x=0;x<w;x++){
    // Keep the entire pack on the shoulder track and both boots on the floor.
    let sy=y+lift,sx=x
    if(x>=15 && y>=46)sy=y+Math.min(lift,Math.max(0,49-y))
    if(y>=50)sy=y
    if(x>=53 && y>=29 && y<48)sy=y+hand
    if(x>=9 && x<27 && y>=33 && y<46)sy=y+hand
    // Follow the front vest seam out by one pixel, narrowing at the belt.
    if(expand && y>=27 && y<=46 && x>=40 && x<=53)sx--
    t[at(x,y)]=src(sx,sy)
  }
  const name=dir+'BI0'+i+'.TGA'
  fs.writeFileSync(name,t)
  const data=fs.readFileSync(name)
  assert(data.subarray(18,header).equals(base.subarray(18,header)))
  assert(data.subarray(header,at(0,49)).equals(base.subarray(header,at(0,49))))
  if(!i)assert(data.subarray(header,base.length).equals(base.subarray(header)))
  const rgba=Buffer.alloc(w*h*4),scene=Buffer.from(roof)
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){
    const idx=data[at(x,y-2)],a=4*(y*w+x),b=3*((106+y)*320+255-x)
    assert(idx!==255)
    if(y<96)clean.copy(scene,b,b,b+3)
    if(!idx)continue
    for(let k=0;k<3;k++)scene[b+k]=rgba[a+k]=data[20+idx*3-k]
    rgba[a+3]=255
  }
  if(!i)assert(scene.equals(roof))
  const frame=dir+'Pose'+i+'.png'
  magick(['-size','64x104','-depth','8','rgba:-','-strip','PNG32:'+frame],rgba)
  images.push(frame)
  stages.push(scene)
}
const timings=cycle.flatMap(([i,ticks])=>['-delay',String(ticks*100/60),images[i]])
magick([...images,'+append','-strip',dir+'Strip.png'])
magick([dir+'Strip.png','-background','#232134','-alpha','remove','-sample','300%','-strip',dir+'Frames.png'])
magick([...timings,'-background','#232134','-alpha','remove','-sample','500%','-dither','None','-loop','0',dir+'Breathe.gif'])
// Render the rooftop directly from RGB frames with a single fixed palette.
const frames=cycle.map(([i])=>stages[i])
const tmp=fs.mkdtempSync(require('node:os').tmpdir()+'/brion-')
try{
  const entries=[]
  for(const [i,[,ticks]] of cycle.entries()){
    const file=tmp+'/'+i+'.png'
    magick(['-size','320x240','-depth','8','rgb:-','-strip',file],frames[i])
    entries.push('-delay',String(ticks*100/60),file)
  }
  magick([...entries,'-dither','None','+remap','-sample','200%','-loop','0',dir+'Rooftop.gif'])
}finally{fs.rmSync(tmp,{recursive:true})}
fs.writeFileSync(dir+'Timing.json',JSON.stringify({fps:60,origin:[32,104],poseAndTicks:cycle},null,2)+'\n')
