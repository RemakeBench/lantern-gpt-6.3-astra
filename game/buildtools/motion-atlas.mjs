import sharp from 'sharp'
import assert from 'node:assert/strict'

// Move complete UV islands by integral texels, retaining their seam bleed.
// The suit's hands use only a small fraction of the full-body 4096² maps.
export function atlas(prim,width,padding=8) {
  const uv=prim.getAttribute('TEXCOORD_0')
  const parent=Array.from({length:uv.getCount()},(_,i)=>i)
  const find=i=>i===parent[i]?i:(parent[i]=find(parent[i]))
  const indices=prim.getIndices().getArray()
  for(let i=0;i<indices.length;i+=3) {
    const [a,b,c]=indices.subarray(i,i+3)
    parent[find(a)]=find(b)
    parent[find(b)]=find(c)
  }
  const islands = new Map()
  for(let i=0;i<parent.length;i++) {
    const id=find(i)
    if(!islands.has(id))islands.set(id,[])
    islands.get(id).push(i)
  }
  const boxes = Array.from(islands.values(),vertices=>{
    const pts=vertices.map(v=>uv.getElement(v,[]))
    const [x,y]=[0,1].map(j=>Math.floor(width*Math.min(...pts.map(v=>v[j])))-padding)
    const [x1,y1]=[0,1].map(j=>Math.ceil(width*Math.max(...pts.map(v=>v[j])))+padding)
    return {vertices,x,y,w:x1-x,h:y1-y}
  }).sort((a,b)=>b.h-a.h)
  let side = Math.ceil(Math.sqrt(boxes.reduce((t,b)=>t+b.w*b.h,0))/128)*128
  function place() {
    const heights=new Int32Array(side)
    for(const box of boxes) {
      let best=Infinity
      for(let i=0;i<=side-box.w;i++) {
        let y=0
        for(let j=i;j<i+box.w;j++) {
          y=Math.max(y,heights[j])
          if(y>=best)break
        }
        if(y<best) {
          best=y
          box.u=i
          box.v=y
        }
      }
      if(best+box.h>side)return false
      heights.fill(best+box.h,box.u,box.u+box.w)
    }
    return true
  }
  while(!place())side+=128
  assert(side<4096)
  for(const b of boxes) for(const v of b.vertices) {
    const [u0,v0]=uv.getElement(v,[])
    uv.setElement(v,[(u0*width-b.x+b.u)/side,(v0*width-b.y+b.v)/side])
  }
  console.log(boxes.length,'UV islands repacked to',side)
  return {
    side,
    async pack(t) {
      assert.deepEqual(t.getSize(),[width,width])
      const data=await sharp(t.getImage()).removeAlpha().raw().toBuffer()
      const dest=Buffer.alloc(side*side*3)
      for(const b of boxes) {
        for(let j=0;j<b.h;j++) {
          const read=3*width*Math.min(width-1,Math.max(0,b.y+j))
          const write=3*((b.v+j)*side+b.u)
          for(let i=0;i<b.w;i++) {
            const at=read+3*Math.min(width-1,Math.max(0,b.x+i))
            for(let k=0;k<3;k++) dest[write+3*i+k]=data[at+k]
          }
        }
      }
      return sharp(dest,{raw:{width:side,height:side,channels:3}})
    }
  }
}
