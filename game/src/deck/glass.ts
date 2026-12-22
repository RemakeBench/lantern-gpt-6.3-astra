import {
  CanvasTexture, Mesh, MeshBasicNodeMaterial, PlaneGeometry, SRGBColorSpace,
  type Object3D, type Texture
} from 'three/webgpu'
import { fwidth, positionViewDirection, sin, smoothstep, texture, uv, vec3 } from 'three/tsl'
import type { Stage } from '../stage'

export function canvas(w:number,h:number,scale=2) {
  const sheet=document.createElement('canvas')
  sheet.width=Math.round(w*scale)
  sheet.height=Math.round(h*scale)
  const pen=sheet.getContext('2d',{alpha:false})!
  pen.scale(scale,scale)
  const map=new CanvasTexture(sheet)
  map.colorSpace=SRGBColorSpace
  return {pen,map}
}

// Coordinates in the instrument's local frame. The pilot looks through a
// shallow convex cover on the CRT and a flat cover on the handheld terminal.
export function face(
  parent:Object3D,name:string,map:Texture,x:number,y:number,z:number,
  w:number,h:number,r:number,brightness:number,ctx?:Stage,bow=0
) {
  const geo=new PlaneGeometry(w,h,bow?40:20,bow?24:14)
  const attr=geo.getAttribute('position'),st=geo.getAttribute('uv')
  for(let i=0;i<attr.count;i++) {
    const a=attr.getX(i),b=attr.getY(i)
    const u=Math.max(0,Math.abs(a)-w*.5+r),v=Math.max(0,Math.abs(b)-h*.5+r)
    const k=1-r/Math.max(Math.hypot(u,v),r)
    const X=a-Math.sign(a)*u*k,Y=b-Math.sign(b)*v*k
    const s=X/w,t=Y/h
    attr.setXYZ(i,X,Y,-bow*(s*s*2.6+t*t*1.6))
    st.setXY(i,.5+s,.5+t)
  }
  if(bow)geo.computeVertexNormals()
  const paint=new MeshBasicNodeMaterial()
  const base=texture(map).rgb.mul(brightness)
  if(ctx) {
    const {x:U,y:V}=uv()
    const q=U.sub(.5),p=V.sub(.5)
    const radius=q.mul(q).add(p.mul(p))
    const edge=smoothstep(.165,.48,radius).mul(bow?.43:.28).oneMinus()
    // Short, oblique work-light reflections track the hand on the flat LCD.
    const slant=U.add(V.mul(.49)).add(positionViewDirection.x.mul(.31))
    const lobe=smoothstep(.116,.125,slant).sub(smoothstep(.21,.249,slant))
    const streak=smoothstep(.974,.985,slant).sub(smoothstep(1.18,1.24,slant))
    const reflected=vec3(.68,.84,1).mul(lobe.mul(.015)).add(
      vec3(1,.83,.59).mul(streak.mul(smoothstep(.62,1,V)).mul(.038))
    )
    const marks=texture(ctx.maps.visor).rgb.mul(.095)
    // Fade very fine lines before they can alias on the lower quality preset.
    const rows=bow?78:114
    const contrast=smoothstep(.23,.55,fwidth(V).mul(rows)).oneMinus()
    const line=sin(V.mul(rows*2*Math.PI)).mul(contrast).mul(bow?.115:.055).add(1)
    paint.colorNode=base.mul(edge).mul(line).add(reflected).add(marks)
  } else paint.colorNode=base
  const screen=new Mesh(geo,paint)
  screen.name=name
  screen.position.set(x,y,z)
  parent.add(screen)
  return screen
}
