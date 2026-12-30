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
  // Body shift, knee bend, shoulder socket, humerus and forearm angles.
  const poses=[
    [0,0,37,50,85,-35],[-2,1,34,51,101,-33],[-4,3,31,53,118,-29],
    [-5,4,29,54,129,-24],[-2,3,34,53,113,-25],[3,1,45,51,68,-33],
    [7,0,56,51,32,-20],[9,0,62,51,7,-5],[8,1,60,52,13,-8],
    [6,2,53,52,39,-20],[3,2,44,52,68,-31],[1,1,39,51,82,-34]]
  const pixel=(x,y)=>{
    x=Math.round(x);y=Math.round(y)
    if(x<5||x>258||y<0||y>134)return
    const a=(270*y+x)*3,r=sheet[a],g=sheet[a+1],b=sheet[a+2]
    if(Math.max(r,g,b)>8)return [r,g,b,255]
  }
  // Inverse rigid transforms keep both bone lengths and the knuckles fixed.
  function joint(x,y,degrees){
    const a=degrees*Math.PI/180,c=Math.cos(a),s=Math.sin(a)
    return (u,v)=>[(u-x)*c+(v-y)*s,(v-y)*c-(u-x)*s]
  }
  for(const [i,[shift,drop,sx,sy,A,B]] of poses.entries()){
    const raster=Buffer.alloc(2*W*2*H*4)
    const upper=joint(sx,sy,A-23)
    const rad=A*Math.PI/180
    const ex=sx+18*Math.cos(rad),ey=sy+18*Math.sin(rad)
    const lower=joint(ex,ey,B+17)
    // Keep the rear fist beside the cheek, tucking inward on extension.
    const sway=[0,1,2,3,2,0,-2,-3,-3,-2,-1,0][i]
    const rear=joint(92+shift+sway,33+drop+sway*0.5,-86+sway*2)
    for(let j=0;j<2*H;j++)for(let k=0;k<2*W;k++){
      const y=134+(j/2-H)/.84,x=58+(k/2-48)/.84
      const weight=Math.min(1,(134-y)/62)
      const v=y-drop*weight,u=x-shift*weight
      let p
      const [rx,ry]=rear(x,y)
      // Reflect across the forearm axis so the thumb faces the cheek.
      if(rx<15&&Math.abs(ry)<12&&(rx>=-21||(rx+21)**2+ry**2<97))p=pixel(243+rx,44-ry)
      if((u-83)**2/81+(v-54)**2/260<1)p=p||pixel(220+(v-54)*.55,45-(u-83))
      if(v>=79){
        if(u<116)p=pixel(u,v)||p
      }else if(u>8&&u<=(v<56?85:88)){
        // Cover the source guard arm with olive cloth under the moving sleeve.
        if(v>46&&v<76&&u<52&&u>19){
          if(u>=20+Math.max(0,(v-64)*.6))p=pixel(33+(u-20)*.49,49+(v-46)*.7)||p
        }else if(v<61||u>24)p=pixel(u+126,v)||p
      }
      const [a,b]=upper(x,y)
      if((a/12)**2+(b/12)**2<=1 || (a>=0&&a<22&&Math.abs(b)<10)){
        const X=57+a,Y=52+b
        if(Y>=44&&Y<67&&X>49)p=pixel(X,Y)||p
      }
      const [l,m]=lower(x,y)
      if((l>=0&&l<43&&m>-20&&m<10)||(l*l+m*m<80)){
        const X=71+l,Y=58+m
        if(Y>= (X<87?47:39)&&Y<68)p=pixel(X,Y)||p
      }
      if(p)raster.set(p,4*(j*2*W+k))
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
const timed=files=>files.flatMap((file,i)=>['-delay',String([48,8,8,16,5,4,3,9,5,6,8,9][i]),file])
const tmp=fs.mkdtempSync(require('os').tmpdir()+'/brion-punch-')
try{
  const poses=[],roofs=[]
  const roof=im(['docs/midnight-rooftop/Roof.png','-depth','8','rgba:-'])
  const shadow=fs.readFileSync('assets/cd/SHADOW.TGA')
  for(let i=0;i<12;i++){
    const path=tmp+'/p'+i+'.png'
    im([dir+'Strip.png','-crop',W+'x'+H+'+'+i*W+'+0','+repage',path])
    poses.push(path)
    const b=fs.readFileSync(name(i)).subarray(786)
    assert.equal(b.subarray(0,W).some(Boolean),true)
    assert(!b.subarray(-W).some(Boolean))
    for(let j=0;j<b.length;j++)if(b[j])assert(j%W>0&&j%W<W-1)
  }
  for(let f=0;f<12;f++){
    const i=f,camera=371,root=204
    const scene=Buffer.alloc(320*240*4)
    for(let y=0;y<240;y++)roof.copy(scene,y*1280,4*(720*y+camera),4*(720*y+camera+320))
    for(let y=0;y<12;y++)for(let x=0;x<48;x++){
      const a=18+3*((11-y)*48+x)
      if(shadow[a]===255&&shadow[a+1]===0&&shadow[a+2]===255)continue
      scene.set([shadow[a+2],shadow[a+1],shadow[a],255],4*((202+y)*320+root-24+x))
    }
    for(let y=0;y<H;y++)for(let x=0;x<W;x++){
      const a=4*((12*y+i)*W+x)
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
