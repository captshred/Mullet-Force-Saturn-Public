// Offline lossless storage tests, no runtime dependency.
const fs=require('fs'),z=require('zlib'),assert=require('assert/strict')
const dir='docs/brion/',base=fs.readFileSync(dir+'BR102.TGA')
const align=(v,n=32)=>Math.ceil(v/n)*n
function rect(p,w){
  const x=[],y=[]
  p.forEach((v,i)=>{if(v){x.push(i%w);y.push(Math.floor(i/w))}})
  if(!x.length)return 0
  return align(align(Math.max(...x)-Math.min(...x)+1,8)*(Math.max(...y)-Math.min(...y)+1))
}
const seen=new Set()
for(const group of ['idle','walk','run','punch','deploy']){
  let anchor,raw=0,crop=0,ind=0,delta=0,patch=0,peak=0
  const rows=[]
  for(const f of fs.readdirSync(dir+group).filter(f=>f.endsWith('.TGA')).sort()){
    const t=fs.readFileSync(dir+group+'/'+f),w=t[12],p=t.subarray(786)
    assert(t.subarray(18,786).equals(base.subarray(18,786)))
    assert(!seen.has(p.toString('base64')))
    seen.add(p.toString('base64'))
    const diff=p.map((v,i)=>v^(anchor?anchor[i]:0))
    const a=z.deflateRawSync(p,{level:9}),b=z.deflateRawSync(diff,{level:9})
    const useDelta=b.length<a.length
    const decoded=z.inflateRawSync(useDelta?b:a)
    assert.deepEqual(p,useDelta?decoded.map((v,i)=>v^anchor[i]):decoded)
    const size=useDelta?b.length:a.length
    raw+=align(p.length);crop+=rect(p,w);ind+=a.length;delta+=size
    const halves=[0,1].map(k=>rect(diff.map((v,i)=>Math.floor((i%w)*2/w)===k?v:0),w))
    const extra=anchor?halves[0]+halves[1]:rect(p,w)
    patch+=extra
    if(anchor)peak=Math.max(peak,extra)
    rows.push([f,rect(p,w),size,extra])
    anchor??=p
  }
  console.log(group,{raw,crop,ind,delta,patch,peak})
  if(group==='deploy')console.table(rows)
}
// The invariant layer excludes even single-pixel changes at silhouette edges.
const frames=Array.from({length:12},(_,i)=>fs.readFileSync(dir+'deploy/BD'+String(i).padStart(2,'0')+'.TGA').subarray(786))
const body=frames[0].map((v,i)=>frames.every(p=>p[i]===v)?v:0)
let bytes=rect(body,208),packed=0,max=0
for(const p of frames){
  const patch=p.map((v,i)=>body[i]?0:v)
  assert.deepEqual(patch.map((v,i)=>v||body[i]),p)
  const pair=[0,1].map(k=>rect(patch.map((v,i)=>Math.floor(i%208/104)===k?v:0),208))
  bytes+=pair[0]+pair[1];max=Math.max(max,pair[0]+pair[1])
  const data=z.deflateRawSync(patch,{level:9})
  assert.deepEqual(z.inflateRawSync(data),patch)
  packed+=data.length
}
console.log('Exact deployment layers',{body:rect(body,208),bytes,max,packed})
