// Run from repository root with Node 18+, ImageMagick 7 and DejaVu Sans.
// node tools/pack-brion.cjs [path/to/brionhq.png]
// With no private source, rebuild all proofs from the committed Saturn TGAs.
const fs=require('node:fs'), assert=require('node:assert/strict')
const dir='docs/brion/', read=fs.readFileSync
const sizes=[94,102,110], path=n=>dir+'BR'+String(n).padStart(3,'0')+'.TGA'
assert.deepEqual(sizes,[101,110,119].map(h=>Math.round((h+Math.round(h*0.85))/2)))
function magick(args,input){
  return require('node:child_process').execFileSync('magick',args,{input,maxBuffer:16000000})
}
const raw=(w,h)=>['-size',w+'x'+h,'-depth','8','rgba:-']
const expand=v=>Math.round(v*255/31)
function pack(source){
  assert.equal(require('crypto').createHash('sha256').update(read(source)).digest('hex'),
    '8bd8775d46c4402fe3b8f84ea790eb5301bb299f2a16016eb1a248d6e5c3e1c9')
  // Isolate the near-black field, keep dark outlines and fill enclosed ink.
  const master=magick([source,'(','+clone','-channel','RGB','-separate','+channel',
    '-evaluate-sequence','max','-threshold','3%','-morphology','Close','Disk:6',
    '-morphology','Open','Disk:2','-morphology','Dilate','Disk:2',
    '-fill','gray50','-draw','color 0,0 floodfill','-fill','white','-opaque','black',
    '-threshold','75%',')','-alpha','off','-compose','CopyOpacity','-composite',
    '-trim','+repage','-depth','8','png:-'])
  // The retracted hardware is entirely between crown and soles.
  const frames=sizes.map(n=>{
    const h=n, w=Math.round(909*h/1492)
    const pixels=magick(['png:-','-filter','Lanczos','-resize',w+'x'+h+'!',
      '-channel','RGB','-unsharp','0x0.65+0.85+0.015','+channel','-depth','8','rgba:-'],master)
    assert.equal(pixels.length,w*h*4)
    return {n,w,h,pixels}
  })
  // Select a single palette for all candidates from the actual RGB555 grid.
  const freq=new Map()
  function key(p,i){
    return (p[i]>>3)|((p[i+1]>>3)<<5)|((p[i+2]>>3)<<10)
  }
  for(const {pixels:p} of frames)for(let i=0;i<p.length;i+=4)if(p[i+3]>=120){
    const k=key(p,i)
    freq.set(k,(freq.get(k)||0)+1)
  }
  const colors=Array.from(freq,([k,count])=>({k,count,d:Infinity,r:k&31,g:k>>5&31,b:k>>10}))
  const palette=Buffer.alloc(768)
  let next=colors.find(c=>!c.k)||colors[0]
  // Jo adds one before applying key 1. Never emit 255 (wraps to zero).
  for(let i=1;i<=254;i++){
    palette.set([next.b,next.g,next.r].map(expand),3*i)
    let max=-1, winner
    for(const c of colors){
      const d=3*(c.r-next.r)**2+4*(c.g-next.g)**2+2*(c.b-next.b)**2
      if(d<c.d){c.d=d;c.id=i}
      const error=c.d*Math.sqrt(c.count)
      if(error>max){winner=c;max=error}
    }
    next=winner
  }
  const index=new Map(colors.map(c=>[c.k,c.id]))
  for(const {n,w,h,pixels:p} of frames){
    const width=Math.ceil(w/8)*8, left=Math.floor((width-w)/2)
    const t=Buffer.alloc(786+width*h)
    t.set([0,1,1,0,0,0,1,24,0,0,0,0,width,0,h,0,8,0])
    t.set(palette,18)
    for(let i=0;i<w*h;i++)if(p[4*i+3]>=120)
      t[786+(h-1-Math.floor(i/w))*width+left+i%w]=index.get(key(p,4*i))
    fs.writeFileSync(path(n),t)
  }
}
if(process.argv[2])pack(process.argv[2])
function canvas(w,h){return {w,h,p:Buffer.alloc(w*h*4)}}
function decode(file){
  const t=read(file), w=t.readUInt16LE(12), h=t.readUInt16LE(14), img=canvas(w,h)
  assert.equal(t[17],0)
  assert.equal(t.length,t[1]?786+w*h:18+w*h*3)
  for(let i=0;i<w*h;i++){
    const k=t[786+i], a=t[1]?18+3*k:18+3*i
    if(t[1]?(!k||k===255):t[a]==255&&t[a+1]==0&&t[a+2]==255)continue
    const j=(h-1-Math.floor(i/w))*w+i%w
    img.p.set([t[a+2],t[a+1],t[a]].map(v=>expand(v>>3)),4*j)
    img.p[4*j+3]=255
  }
  return img
}
function paste(dst,src,x,y,flip=false){
  for(let j=0;j<src.h;j++)for(let i=0;i<src.w;i++){
    const a=4*(j*src.w+i)
    if(src.p[a+3])dst.p.set(src.p.subarray(a,a+4),4*((j+y)*dst.w+x+(flip?src.w-1-i:i)))
  }
}
function hero(name,xs){
  const img=canvas(128,92)
  xs.forEach((x,i)=>paste(img,decode('assets/gallery/G'+name+i+'.TGA'),x,[4,24,80][i]))
  return img
}
const buck=hero('B',[46,34,25]), chuck=hero('C',[41,31,23]), shadow=decode('assets/cd/SHADOW.TGA')
function bounds(img){
  let l=img.w,r=0,t=img.h,b=0,count=0
  for(let y=0;y<img.h;y++)for(let x=0;x<img.w;x++)if(img.p[4*(y*img.w+x)+3]){
    l=Math.min(l,x);r=Math.max(r,x);t=Math.min(t,y);b=Math.max(b,y);count++
  }
  return {l,r,t,b,count}
}
console.log('Buck',bounds(buck),'Chuck',bounds(chuck))
const font=['-font','DejaVu-Sans-Bold','-pointsize','13','-fill','#f3cf76']
const pal=read(path(102)).subarray(18,786)
const swatches=canvas(16,16)
for(let i=1;i<255;i++)swatches.p.set([pal[i*3+2],pal[i*3+1],pal[i*3],255],i*4)
const png=(img,name,args=[])=>magick([...raw(img.w,img.h),...args,'-strip','PNG32:'+dir+name+'.png'],img.p)
png(swatches,'Palette',['-sample','256x256'])
for(const n of sizes){
  const br=decode(path(n)), {w,h}=br, b=bounds(br)
  assert.equal(b.b-b.t+1,n)
  assert.deepEqual(read(path(n)).subarray(18,786),pal)
  console.log(n,w,h,b,'aligned',Math.ceil(w*h/32)*32)
  png(br,'Native'+n)
  png(br,'Detail'+n,['-sample','600%'])
  const panel=canvas(320,148)
  for(const x of [60,155,255])paste(panel,shadow,x-24,130)
  paste(panel,buck,60-64,46)
  paste(panel,chuck,155-64,46)
  paste(panel,br,255-w/2,138-h,true)
  png(panel,'Scale'+n,['-background','#222139','-alpha','remove','-sample','300%',
    '-background','#141327','-gravity','North','-splice','0x44',...font,'-pointsize','18',
    '-gravity','NorthWest','-annotate','+148+11','BUCK    88 px','-annotate','+405+11','CHUCK    88 px',
    '-annotate','+655+11','BRION    '+h+' px    /    '+Math.round(h/88*100)+'%'])
  const roof=canvas(320,240)
  roof.p=magick(['docs/midnight-rooftop/Roof.png','-crop','320x240+371+0','+repage','-depth','8','rgba:-'])
  for(const x of [46,136,224])paste(roof,shadow,x-24,202)
  paste(roof,buck,46-64,118)
  paste(roof,chuck,136-64,118)
  paste(roof,br,224-w/2,210-h,true)
  png(roof,'Roof'+n)
}
magick([...sizes.map(n=>dir+'Scale'+n+'.png'),'-append','-strip',dir+'Compare.png'])
magick([...sizes.map(n=>dir+'Roof'+n+'.png'),'+append','-sample','200%','-strip',dir+'Arena.png'])
// A checker under the actual RGBA pixels reveals fringes and interior holes.
const matte=canvas(288,144)
for(let i=0;i<matte.w*matte.h;i++){
  const c=((i%288>>3)^(Math.floor(i/288)>>3))&1?233:170
  matte.p.set([c,c,c,255],4*i)
}
for(let i=0;i<3;i++){
  const file=path(sizes[i]),sprite=decode(file)
  const t=read(file)
  assert.equal(t[2],1)
  assert.equal(sprite.w%8,0)
  assert.equal(t[16],8)
  assert(!t.subarray(786).includes(255))
  paste(matte,sprite,48+i*96-sprite.w/2,132-sprite.h)
}
png(matte,'Alpha',['-sample','300%'])
magick(['-size','1184x540','xc:#19192a',dir+'Alpha.png','-geometry','+22+64','-composite',
  dir+'Palette.png','-geometry','+906+64','-composite',...font,'-pointsize','18',
  '-annotate','+22+39','BINARY ALPHA    /    94 px                  102 px                 110 px',
  '-annotate','+906+39','RGB555    /    254 colors',
  '-pointsize','15','-fill','#f5f5ff','-annotate','+908+360','00   Transparent',
  '-annotate','+908+388','01–FE   Opaque',
  '-annotate','+908+416','FF   Reserved',
  '-annotate','+22+524','Same foot line    /    No baked floor shadow or thruster effects',
  '-strip',dir+'Inspection.png'])
