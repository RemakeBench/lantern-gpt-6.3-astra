// Numeric verification only. No renderer or browser.
import assert from 'node:assert/strict'
import { stat } from 'node:fs/promises'
import { Matrix4, Vector3, Quaternion } from 'three'
import { io } from './motion-lib.mjs'
const round=x=>Number(x.toFixed(5))
const table=n=>n.getWorldTranslation().map(round)
for(const tag of ['suit','keeper']) {
  const path='studio/payload/'+tag+'Rig.glb'
  const bytes=(await stat(path)).size
  assert(bytes<4_000_000)
  const doc=await io.read(path)
  const root=doc.getRoot(), mesh=root.listMeshes()[0]
  const prim=mesh.listPrimitives()[0], material=prim.getMaterial()
  assert.equal(root.listMeshes().length,1)
  assert.equal(mesh.listPrimitives().length,1)
  for(const t of [material.getBaseColorTexture(),material.getNormalTexture(),
    material.getMetallicRoughnessTexture(),material.getOcclusionTexture()]) {
    assert.equal(t.getMimeType(),'image/webp')
    assert(t.getSize()[0]>=1536)
  }
  const skin=root.listSkins()[0], joints=skin.listJoints(), inv=skin.getInverseBindMatrices()
  const positions=prim.getAttribute('POSITION'), jointIds=prim.getAttribute('JOINTS_0')
  const weights=prim.getAttribute('WEIGHTS_0')
  const rest=root.listNodes().map(n=>[n,n.getMatrix()])
  function reset(){for(const [n,m] of rest)n.setMatrix(m)}
  const node=name=>root.listNodes().find(n=>n.getName()===name)
  const vertices=Array.from({length:positions.getCount()},(_,i)=>{
    const ids=jointIds.getElement(i,[]),v=positions.getElement(i,[]),w=weights.getElement(i,[])
    assert(ids.every(n=>Number.isInteger(n)&&n>=0&&n<joints.length))
    assert(v.every(Number.isFinite)&&w.every(Number.isFinite))
    assert(Math.abs(w.reduce((a,b)=>a+b)-1)<.0001)
    return {p:new Vector3(...v),ids,w}
  })
  const matrices=joints.map((_,i)=>new Matrix4().fromArray(inv.getElement(i,[])))
  const skinPose=()=>{
    const transforms=joints.map((b,i)=>new Matrix4().fromArray(b.getWorldMatrix()).multiply(matrices[i]))
    return vertices.map(({p,ids,w})=>{
      const q=new Vector3()
      for(let k=0;k<4;k++)if(w[k])q.addScaledVector(p.clone().applyMatrix4(transforms[ids[k]]),w[k])
      return q
    })
  }
  const maxMove=points=>points.reduce((d,q,i)=>Math.max(d,q.distanceTo(vertices[i].p)),0)
  const error=maxMove(skinPose())
  assert(error<.0001)
  const anchors=tag==='suit'?['RightMount','RightGrip','RightIndexPad','RightThumbPad','RightForeArm','RightShoulder']:
    ['Gaze','LensLeft','LensRight','BoomPivot','ElbowPivot','NozzlePivot','Spray']
  console.log(tag,bytes,'bytes',vertices.length,'vertices',prim.getIndices().getCount()/3,'faces',joints.length,'joints')
  console.log('Bind error',error,'m')
  for(const name of anchors)console.log(name,table(node(name)))
  const clips=root.listAnimations()
  const required=tag==='suit'?['Idle','GripLeft','GripRight','PointLeft','PointRight']:['Idle','DriveLeft','DriveRight','Mist']
  assert.deepEqual(clips.map(a=>a.getName()).sort(),required.sort())
  for(const clip of clips) {
    const name=clip.getName(),channels=clip.listChannels()
    const time=channels[0].getSampler().getInput()
    const frames=time.getCount(), length=time.getMax([])[0]
    if(name==='Idle')assert.equal(frames,121)
    let movement=0, closure=0
    for(const t of [0,.25,.5,.75,1]){
      reset()
      for(const c of channels){
        const out=c.getSampler().getOutput()
        assert.equal(out.getCount(),frames)
        const value=out.getElement(Math.round(t*(frames-1)),[])
        if(c.getTargetPath()==='rotation'){
          assert(Math.abs(new Quaternion().fromArray(value).length()-1)<.0001)
          c.getTargetNode().setRotation(value)
        } else c.getTargetNode().setTranslation(value)
      }
      const delta=maxMove(skinPose())
      if(t===1)closure=delta
      movement=Math.max(movement,delta)
    }
    assert(movement>.001,name)
    if(!name.startsWith('Grip')&&!name.startsWith('Point'))assert(closure<.0003,name)
    console.log(name,round(length),'s',channels.length,'channels',frames,'samples',round(movement),'m max sampled displacement')
    if(name==='GripRight'||name==='PointRight')console.log('Pad positions',table(node('RightIndexPad')),table(node('RightThumbPad')))
    reset()
  }
}
