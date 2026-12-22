// Every movement is sent to the pointer-locked canvas through Playwright.
// Interpolate against the observed clock so a missed display frame doesn't
// make a glance last twice as long. No frame scheduling inside the page.
import { Quaternion, Vector3 } from 'three'

export const ahead = [0,0,-1]
export const direction = (f,point)=>point.map((x,i)=>x-f.eye[i])
const ease = t=>t*t*(3-2*t)

// Take a great-circle route in the frame of the suit. Headings are expressed
// as directions in station space. Neither axis assumes an upright helmet.
export function pixels(log,vector) {
  const {flight,settings}=log.last
  const delta=new Vector3(...vector).normalize().applyQuaternion(new Quaternion(...flight.attitude).invert())
  const radius=Math.hypot(delta.x,delta.y)
  const angle=Math.atan2(radius,-delta.z)
  const scale=angle/(Math.max(radius,1e-9)*.0025*settings.sensitivity)
  return [delta.x*scale,delta.y*scale*(settings.invert?1:-1)]
}

export async function stroke(log,seconds,path,observe) {
  const [x,y]=log.cursor
  const start=(await log.sample()).flight.clock
  let complete=false
  await log.wait('mouse stroke',f=>{
    observe?.(f)
    return complete
  },seconds+3,async f=>{
    const t=Math.min(1,(f.clock-start)/seconds)
    const [dx,dy]=path(ease(t))
    const u=Math.round(x+dx), v=Math.round(y+dy)
    if (u!==log.cursor[0] || v!==log.cursor[1]) await log.move(u,v)
    complete=t>=1
  },5)
  const end=await log.frames(1)
  observe?.(end)
  return end
}

export async function glance(log,vector,seconds) {
  const [dx,dy]=pixels(log,vector)
  return stroke(log,seconds,t=>[t*dx,t*dy])
}

export function inspect(log,point,seconds) {
  return glance(log,direction(log.last.flight,point),seconds)
}

// Return under mouse control before using X to remove any residual bank.
// A six-axis suit accumulates roll on a closed yaw and pitch excursion.
export async function straighten(log,seconds) {
  await glance(log,ahead,seconds)
  await log.tap('x')
  return log.wait('trim',f=>Math.abs(f.attitude[3])>.999999,4)
}
