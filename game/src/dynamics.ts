import { Matrix4, Quaternion, Vector3 } from 'three/webgpu'

export type Controls = {
  held: Set<string>
  pressed: Set<string>
  released: Set<string>
  dx: number
  dy: number
  gestureY?: number // signed drag delta before look inversion
}

export type Decision = 'abort' | 'burn'
export type Target = 'top' | 'bottom' | 'handle' | 'crank' | 'rail' | 'object' | ''
export const LOOK = 0.0025 // radians per pixel after sensitivity
export const targets = {
  top: new Vector3(1.42, .195, -18.12),
  bottom: new Vector3(1.42, -.195, -18.12),
  handle: new Vector3(1.39, 0, -17.91),
  crank: new Vector3(.22, -.02, -29.78)
}
// Paired rails at x=±1.62, y=-.32. Right rail interrupted for the recorder.
export const rails = [
  { x: -1.62, start: -1, end: -29 },
  { x: 1.62, start: -1, end: -15 },
  { x: 1.62, start: -21, end: -29 },
]
// Straight parts of the yellow grips in hull/cupola.ts. Each pair has
// mirrored X, centre height, station Z and half-length between bends.
const uprights = [
  [1.735,-.119,-46.672,.30], [1.735,-.119,-48.146,.30],
  [1.735,-.119,-48.914,.30], [1.735,-.119,-50.388,.30],
  [1.825,.06,-50.727,.322],
]
const cargo = () => [
  new Vector3(.08, -.12, -5.4),
  new Vector3(-.65, .36, -9.2),
  new Vector3(.53, .4, -11.6)
].map(pos => ({ pos, vel: new Vector3(), spin: 0, pushed: false }))

const X = new Vector3(1,0,0), Y = new Vector3(0,1,0), Z = new Vector3(0,0,1)
const LEVEL = new Quaternion()
const TAU = 2*Math.PI
const BURN_IN = 14*3600+22*60+7
const recorder = new Vector3(1.63,0,-18)
function limit(v:number, lo:number, hi:number) { return Math.max(lo,Math.min(hi,v)) }
function chase(v:number, target:number, d:number) { return v + limit(target-v,-d,d) }
const wrap = (v:number) => Math.atan2(Math.sin(v),Math.cos(v))
function rotate(v:number, target:number, speed:number, dt:number) {
  const step = wrap(target-v)*(1-Math.exp(-speed*3*dt))
  return v + limit(step,-speed*dt,speed*dt)
}
// Bay centres and spacing from the planted middle tier in hull/garden.
const bayZ = (bay:number) => -31.02-1.977*bay
const lane = -.49
function stop(v:Vector3, delta:number) { v.setLength(Math.max(0,v.length()-delta)) }
function ease(value:number) {
  const t = limit(value,0,1)
  return t*t*(3-2*t)
}
// At the pane the crawler runs out of forward travel. Ease outward as
// the pilot closes the last metre, keeping the shared glance farther aft.
function nearPane(z:number) { return ease((-z-48.5)/1.3) }
function stroke(value:number) { return value>1-1e-6 ? 1 : Math.max(0,value) }
function bound(p:Vector3, v:Vector3, axis:'x'|'y'|'z', low:number, high:number, restitution=0) {
  if (p[axis]<low) {
    p[axis] = low
    if (v[axis]<0) v[axis] *= -restitution
  } else if (p[axis]>high) {
    p[axis] = high
    if (v[axis]>0) v[axis] *= -restitution
  }
}

export class Flight {
  stage = 0
  clock = 0
  age = 0
  eye = new Vector3()
  attitude = new Quaternion()
  velocity = new Vector3()
  hint = ''
  events: string[] = [] // frame-local
  credits = false
  decision: Decision | null = null
  ending = 0 // 0..1
  lamp = false
  fuel = 1 // 0..1
  range = 52.4 // m to contact
  closing = 0 // positive toward port
  offset = 0 // lateral distance
  tilt = 0 // angle radians
  warning = ''
  docked = false
  contacts: {speed:number, eye:number[], tilt:number, soft:boolean}[] = []
  cargo = cargo()
  target: Target = ''
  held: Target = ''
  rail = new Vector3() // nearest grasp point
  pushes = 0 // rail launches
  latches = [false, false] // true after unlatching [top,bottom]
  lift = 0 // 0..1, translate -0.57m X
  turn = 0 // 0..1, rotate +PI/2 around X
  stow = 0 // 0..1
  leds = 5
  power = 1 // 0..1 avionics
  crank = 0 // radians 0..2PI clockwise
  door = 0 // 0..1
  robot = new Vector3(lane, -1.6, -39)
  crop = new Vector3(1.41,.06,-39)
  yaw = 0 // radians about +Y, 0 faces +Z
  head = 0 // absolute yaw in radians
  nod = 0 // positive upward in radians
  beams = false
  mist = 0 // 0..1
  mode: 'travel' | 'check' | 'mist' | 'notice' | 'follow' | 'beside' = 'travel'
  met = false
  tablet = 0 // 0..1
  choice: Decision = 'abort'
  countdown = BURN_IN // s

  // Transient mechanics. Save points restore the beat at a stable position.
  readonly blocked: boolean
  private align = false
  private warnTime = 0
  private latchTime = 0
  private turnTime = -1
  private openTime = -1
  private graspAngle = 0
  private sweep = 0
  private crankArc = 0
  private hotCargo = -1
  private occupied = false
  private jetOn = false
  private brakeOn = false
  private lastJet = -1
  private seenRail = false
  private seenBrake = false
  private seenLamp = false
  private sceneTime = 0
  private roverDirection = 1
  private bay = 3
  private meetTime = -1
  private alongside = -1
  private joinedAt = -1
  private glanceAt = -1
  private gazeTime = 0
  private selectX = 0
  private decisionAge = 0
  private turnOffset = new Vector3()
  private axis = new Vector3()
  private to = new Vector3()
  private dir = new Vector3()
  private step = new Quaternion()
  private aim = new Matrix4()
  private centre = new Vector3()
  private sep = new Vector3()
  private normal = new Vector3()
  private bridge = 0

  constructor(blocked = false) {
    this.blocked = blocked
    this.reset(0)
  }

  reset(stage: number, decision?: Decision) {
    this.clock = 0
    this.age = 0
    this.stage = stage
    this.credits = false
    this.decision = stage === 8 ? decision ?? 'abort' : null
    this.ending = 0
    this.attitude.identity()
    this.velocity.set(0,0,0)
    this.eye.set(0, 0, [0,54,-1.2,-13.15,-18,-30.12,-46.25,-48,0][stage] ?? 0)
    if (stage === 1) this.eye.set(1.85,-1.2,54)
    this.align = false
    this.jetOn = this.brakeOn = false
    this.lastJet = -1
    this.seenRail = this.seenBrake = this.seenLamp = false
    this.warning = this.hint = ''
    this.warnTime = this.latchTime = 0
    this.contacts.length = this.events.length = 0
    this.docked = stage >= 2
    this.updatePort()
    this.lamp = false
    this.fuel = 1
    this.cargo = cargo()
    this.target = this.held = ''
    this.hotCargo = -1
    this.occupied = false
    this.pushes = 0
    this.rail.set(0,0,0)
    this.latches.fill(stage >= 4)
    this.lift = this.turn = this.stow = stage >= 4 ? 1 : 0
    this.leds = stage >= 4 ? 0 : 5
    this.power = stage >= 4 ? 0 : 1
    this.turnTime = this.openTime = -1
    this.crank = stage >= 5 ? TAU : 0
    this.door = stage >= 5 ? 1 : 0
    this.graspAngle = this.sweep = this.crankArc = 0
    this.robot.set(stage >= 6 ? -.74 : lane,-1.6,stage >= 6 ? this.eye.z - .5 : -39)
    this.crop.set(1.41,.06,-39)
    this.yaw = this.head = stage >= 6 ? Math.PI : 0
    this.nod = this.mist = 0
    this.beams = false
    this.mode = stage >= 6 ? 'beside' : 'travel'
    this.met = stage >= 6
    this.sceneTime = 0
    this.roverDirection = 1
    this.bay = 3
    this.meetTime = this.met ? 10 : -1
    this.alongside = -1
    this.joinedAt = this.glanceAt = -1
    this.gazeTime = 0
    this.tablet = stage === 7 ? 1 : 0
    this.choice = 'abort'
    this.countdown = BURN_IN
    this.selectX = this.decisionAge = this.bridge = 0
    if (stage === 0 || stage === 8) this.exterior()
    if (stage >= 2 && stage <= 6) this.findTarget()
    this.advise()
  }

  private enter(stage: number) {
    this.stage = stage
    this.age = 0
    this.held = this.target = ''
  }

  update(dt: number, input: Controls) {
    // Poll button edges once. Substep free flight so a slow frame cannot miss a collision.
    this.events.length = 0
    this.clock += dt
    this.age += dt
    this.warnTime = Math.max(0,this.warnTime - dt)
    if (!this.warnTime) this.warning = ''
    if (this.stage === 0 || this.stage === 8) {
      this.exterior()
    } else if (this.stage === 7) {
      this.select(dt,input)
    } else if (this.stage === 1) {
      if (!this.docked) this.look(dt,input)
      this.fly(dt,input)
    } else {
      if (input.pressed.has('KeyF')) {
        this.lamp = !this.lamp
        this.seenLamp = true
        this.events.push('lamp')
      }
      const startingDrag = input.pressed.has('Primary') && (this.target==='handle' || this.target==='crank')
      if ((!this.held || this.held === 'rail') && !startingDrag) this.look(dt,input)
      this.findTarget()
      this.useHands(dt,input)
      this.suit(dt,input)
      this.mechanisms(dt)
      this.garden(dt)
      this.findTarget()
      this.cupola(dt,input)
    }
    this.advise()
  }

  private exterior() {
    if (!this.stage) {
      const t = (1-Math.cos(.061*this.clock + .25))*.5
      const a=.733-.349*t, d=119-11*t, s=-18.2-1.6*t
      this.centre.set(s*Math.cos(a),4.75,-36+s*Math.sin(a))
      this.eye.copy(this.centre).add(this.axis.set(-d*Math.sin(a),-20+20*t,d*Math.cos(a)))
    } else {
      const burn = this.decision === 'burn'
      const duration = burn ? 12 : 15
      const t = this.ending = Math.min(1,this.age/duration)
      if (burn) {
        const pan = t*(.7+.3*t)
        this.eye.set(1+34*pan,1+27*pan,16+59*pan)
        this.centre.set(0,0,-24)
      } else {
        const a=-.94+.17*t, d=111, s=5
        this.centre.set(s*Math.cos(a),-9,-35+s*Math.sin(a))
        this.eye.copy(this.centre).add(this.axis.set(-d*Math.sin(a),-4,d*Math.cos(a)))
      }
      if (this.age >= duration - 3.5 && !this.credits) {
        this.credits = true
        this.events.push('credits')
      }
    }
    this.aim.lookAt(this.eye,this.centre,Y)
    this.attitude.setFromRotationMatrix(this.aim)
  }

  private look(dt: number, {held,pressed,dx,dy}: Controls) {
    if (pressed.has('KeyX') || held.has('KeyX')) this.align = true
    const roll = Number(held.has('KeyQ')) - Number(held.has('KeyE'))
    if (dx || dy || roll) this.align = false
    if (this.align) {
      this.attitude.rotateTowards(LEVEL, 2.8*dt)
      if (this.attitude.angleTo(LEVEL) < .0001) {
        this.attitude.identity()
        this.align = false
      }
    } else {
      // Local axes, without an implicit horizon or pitch singularity.
      if (dx) this.attitude.multiply(this.step.setFromAxisAngle(Y,-dx*LOOK))
      if (dy) this.attitude.multiply(this.step.setFromAxisAngle(X,-dy*LOOK))
      if (roll) this.attitude.multiply(this.step.setFromAxisAngle(Z,roll*1.25*dt))
      this.attitude.normalize()
    }
  }

  private controls(input: Controls) {
    const k = input.held
    const braking = k.has('ShiftLeft') || k.has('ShiftRight')
    const down = k.has('KeyC') || k.has('ControlLeft') || k.has('ControlRight')
    this.axis.set(Number(k.has('KeyD'))-Number(k.has('KeyA')),
      Number(k.has('Space'))-Number(down),Number(k.has('KeyS'))-Number(k.has('KeyW')))
    if (braking) this.axis.set(0,0,0)
    if (braking && !this.brakeOn && this.velocity.lengthSq()>.0001) {
      this.events.push('brake')
      this.seenBrake = true
    }
    this.brakeOn = braking
    const thrust = this.axis.lengthSq()>0 && !this.held
    if (thrust && !this.jetOn && this.clock-this.lastJet > .23) {
      this.events.push('thruster')
      this.lastJet = this.clock
    }
    this.jetOn = thrust
    return braking
  }

  private updatePort() {
    this.range = this.stage === 1 ? Math.max(0,this.eye.z-1.6) : 0
    this.closing = this.stage === 1 ? -this.velocity.z : 0
    this.offset = this.stage === 1 ? Math.hypot(this.eye.x,this.eye.y) : 0
    this.tilt = this.stage === 1 ? this.attitude.angleTo(LEVEL) : 0
  }

  private fly(dt: number, input: Controls) {
    if (this.docked) {
      this.latchTime += dt
      if (this.latchTime >= 1.8) {
        this.enter(2)
        this.lamp = false
        this.eye.set(0,0,-1.2)
        this.attitude.identity()
        this.align = false
        this.brakeOn = this.jetOn = this.seenBrake = false
        this.findTarget()
        this.updatePort()
      }
      return
    }
    const braking = this.controls(input)
    const n = Math.ceil(dt * 120)
    const p = this.eye, v = this.velocity
    const drive = this.dir.set(0,0,this.axis.z).applyQuaternion(this.attitude)
    const a = this.axis.applyQuaternion(this.attitude)
    const manualX = a.x-drive.x, manualY = a.y-drive.y
    for (let i = 0; i < n; i++) {
      const h = dt/n
      if (braking) stop(v,1.9*h)
      else {
        // The tug's manoeuvring jets arrest sideways motion automatically.
        // Nose/throttle motion coasts. In the final 4 m a new approach uses vernier thrust.
        const tracking = Math.max(1-Math.abs(drive.z),Math.abs(v.z))
        v.x = Math.abs(manualX) > .001 ? limit(v.x + .78*manualX*h,-.68,.68) :
          chase(v.x,limit(drive.x*tracking,-.68,.68),1.6*h)
        v.y = Math.abs(manualY) > .001 ? limit(v.y + .78*manualY*h,-.68,.68) :
          chase(v.y,limit(drive.y*tracking,-.68,.68),1.6*h)
        const cap = p.z <= 5.6 ? .22 : 1.22
        if (a.z>0 || -v.z<cap) v.z = limit(v.z + .42*a.z*h, Math.min(v.z, -cap), .9)
      }
      p.addScaledVector(v,h)
      bound(p,v,'x',-10,10)
      bound(p,v,'y',-10,10)
      if (p.z>96) { p.z=96; v.z=0 }
      if (p.z<=1.6 && v.z<0) {
        p.z = 1.6
        this.updatePort()
        const speed = v.length()
        const soft = speed<=.30 && this.offset<=.75 && this.tilt<=.22
        this.contacts.push({speed, soft, eye:p.toArray(), tilt:this.tilt})
        if (soft) {
          this.docked = true
          this.events.push('dock')
          v.set(0,0,0)
          this.warning = ''
          break
        }
        this.events.push('bounce')
        this.warning = speed > .3 ? 'Hard contact' : this.offset>.75 ? 'Off centre' : 'Skew contact'
        this.warnTime = 6
        v.set(v.x*.3,v.y*.3,limit(speed*.65,.35,.68))
      }
    }
    this.updatePort()
  }

  private findTarget() {
    const p = this.eye
    this.dir.set(0,0,-1).applyQuaternion(this.attitude)
    if (this.held==='rail' && this.rail.z<-45) return // keep the same grip when looking away
    this.target = ''
    let nearest = Infinity
    for (const rail of rails) {
      this.to.set(rail.x,-.32,limit(p.z,rail.end,rail.start))
      const d = this.to.distanceToSquared(p)
      if (d < nearest) {
        nearest = d
        this.rail.copy(this.to)
      }
    }
    if (nearest <= 1.1*1.1) this.target = 'rail'
    if (p.z<-44.7) {
      // Project the sightline onto each short vertical rail and keep the
      // closest aim. The long corridor rails still use proximity alone.
      const d = this.dir, side = d.x<0 ? -1 : 1
      let best = .20*.20
      for (const [width,y,z,half] of uprights) {
        const x = side*width, dx = x-p.x, dz = z-p.z
        const t = (dx*d.x+dz*d.z)/Math.max(.0001,d.x*d.x+d.z*d.z)
        const grip = limit(p.y+t*d.y,y-half,y+half)
        const offset = this.to.set(dx,grip-p.y,dz)
        const depth = offset.dot(d)
        if (depth<=0 || offset.lengthSq()>1.9*1.9) continue
        const miss = offset.addScaledVector(d,-depth).lengthSq()
        if (miss<best) {
          best = miss
          this.rail.set(x,grip,z)
          this.target = 'rail'
        }
      }
    }
    this.hotCargo = -1
    for (let i=0; i<this.cargo.length; i++) {
      if (this.aimingAt(this.cargo[i].pos,1.65,.22)) {
        this.hotCargo = i
        this.target = 'object'
      }
    }
    if (this.stage === 3 && this.turnTime < 0) {
      if (!this.latches[0] || !this.latches[1]) {
        if (!this.latches[0] && this.aimingAt(targets.top,2.12,.20)) this.target = 'top'
        if (!this.latches[1] && this.aimingAt(targets.bottom,2.12,.20)) this.target = 'bottom'
      } else {
        this.turnOffset.copy(targets.handle).sub(recorder).applyAxisAngle(X,this.turn*Math.PI/2).add(recorder)
        this.turnOffset.x -= .57*this.lift
        if (this.aimingAt(this.turnOffset,2.12,.29)) this.target = 'handle'
      }
    }
    if (this.stage === 4 && this.crank < TAU && this.aimingAt(targets.crank,2.1,.46))
      this.target = 'crank'
  }

  private aimingAt(point: Vector3, reach: number, radius: number) {
    const diff = this.to.copy(point).sub(this.eye)
    const depth = diff.dot(this.dir)
    return depth>0 && diff.lengthSq() <= reach*reach &&
      diff.addScaledVector(this.dir,-depth).lengthSq() <= radius*radius
  }

  private useHands(dt: number, input: Controls) {
    const click = input.pressed.has('Primary')
    const pressed = input.held.has('Primary')
    if (!this.held && (click || (pressed && !this.occupied && this.target === 'rail'))) {
      this.occupied = !!this.target
      switch (this.target) {
        case 'top':
        case 'bottom':
          this.latches[Number(this.target === 'bottom')] = true
          this.velocity.set(0,0,0)
          this.events.push('latch')
          break
        case 'object':
          this.impulse(this.hotCargo, this.dir, 1.12)
          break
        case 'handle':
          this.held = 'handle'
          this.events.push('grab')
          break
        case 'crank':
          this.held = 'crank'
          this.sweep = this.crankArc = 0
          this.graspAngle = this.crank
          this.events.push('crank')
          break
        case 'rail':
          this.held = 'rail'
          this.seenRail = true
          this.events.push('grab')
          break
      }
    }
    if (this.held) this.velocity.set(0,0,0)
    const dy = input.gestureY ?? input.dy
    if (this.held === 'rail') {
      this.fuel = Math.min(1,this.fuel+.6*dt)
      if (!pressed || input.released.has('Primary')) {
        const k = input.held
        if (!k.has('ShiftLeft') && !k.has('ShiftRight')) {
          this.controls(input)
          if (this.axis.lengthSq() < .001) this.axis.z = -1
          this.velocity.copy(this.axis).applyQuaternion(this.attitude).setLength(1.06)
          this.events.push('push')
          this.pushes++
        }
      }
    }
    if (this.held === 'handle') {
      if (this.lift<1) {
        this.lift = stroke(this.lift-input.dx/190)
        if (this.lift===1) this.events.push('lift')
      } else {
        this.turn = stroke(this.turn-dy/180)
        if (this.turn===1) {
          this.turnTime = 0
          this.events.push('extract')
          this.held = ''
        }
      }
    } else if (this.held === 'crank') {
      // Project mouse motion onto the changing tangent at the rim. A straight
      // rightwards pull works too, so small mouse pads can ratchet in strokes.
      const steps = Math.max(1,Math.ceil(Math.hypot(input.dx,dy)/8))
      for (let i=0; i<steps; i++) {
        const a = this.crankArc
        this.crankArc += (input.dx*Math.cos(a)+dy*Math.sin(a))*TAU/(650*steps)
      }
      this.sweep += input.dx*TAU/650
      this.crank = TAU*stroke((this.graspAngle + Math.max(this.sweep,this.crankArc))/TAU)
      if (this.crank===TAU) {
        this.openTime = 0
        this.held = ''
        this.events.push('unlock')
      }
    }
    if (!pressed || input.released.has('Primary')) {
      this.held = ''
      this.occupied = false
    }
  }

  private suit(dt: number, input: Controls) {
    const braking = this.controls(input)
    const locked = this.held || this.turnTime >= 0
    const thrust = !locked && this.axis.lengthSq() > 0
    const n = Math.ceil(dt * 120)
    const p = this.eye, v = this.velocity
    this.axis.normalize().applyQuaternion(this.attitude)
    for (let i=0; i<n; i++) {
      const h = dt/n
      if (locked) v.set(0,0,0)
      else if (braking) stop(v,1.85*h)
      else if (thrust) {
        const impulse = Math.min(.65*h,this.fuel/.09)
        // Inertial rail launches can be faster than the suit's governed cruise.
        const speed = Math.max(.65,v.length())
        const before = this.to.copy(v)
        v.addScaledVector(this.axis,impulse).clampLength(0,speed)
        const used = Math.max(before.distanceTo(v),impulse*.15)
        this.fuel = Math.max(0,this.fuel-.09*used)
      } else if (this.fuel < .12) {
        // A small reserve accumulator avoids stranding a motionless suit.
        this.fuel = Math.min(.12,this.fuel+.025*h)
      }
      v.multiplyScalar(1-.033*h)
      p.addScaledVector(v,h)
      this.obstacles()
      this.floaters(h)
    }
  }

  private obstacles() {
    const p = this.eye, v = this.velocity
    const limitZ = this.blocked ? -7.5 : this.door < .965 ? -29.14 : -50.45
    bound(p,v,'z',limitZ,-.6)
    const choke = ease((-p.z-28)/1.5)*ease((p.z+47)/1.5)
    const width = 1.30-.47*choke
    const rack = 1.30-.70*ease((2.15-Math.abs(p.z+18))/.95)
    bound(p,v,'x',-width,Math.min(width,rack))
    bound(p,v,'y',-1.10,1.10)
    if (p.z<=-13 && this.stage===2) this.enter(3)
    if (p.z<=-30 && this.stage===4) this.enter(5)
    if (p.z<=-46 && this.stage===5) {
      this.enter(6)
      this.alongside = p.x>0 ? -1 : 1
      this.events.push('cupola')
    }

    // Soft shoulder clearance around the moving bot's head and treads.
    if (this.door>0 && p.z < -29) {
      const diff = this.sep.copy(p).sub(this.robot)
      diff.y = Math.max(0,diff.y-1.14)
      const r = diff.length()
      const clearance = .64+.50*nearPane(p.z)
      if (r<clearance && r>0) {
        diff.divideScalar(r)
        p.addScaledVector(diff,clearance-r)
        v.addScaledVector(diff,-Math.min(0,v.dot(diff)))
        bound(p,v,'z',limitZ,-.6)
        bound(p,v,'x',-width,width)
      }
    }
  }

  private impulse(index: number, dir: Vector3, speed: number) {
    const c = this.cargo[index]
    c.vel.addScaledVector(dir,speed).clampLength(0,1.3)
    c.pushed = true
    this.events.push('cargo')
  }

  private floaters(h: number) {
    for (let i=0; i<this.cargo.length; i++) {
      const c = this.cargo[i]
      c.pos.addScaledVector(c.vel,h)
      c.vel.multiplyScalar(1-.08*h)
      bound(c.pos,c.vel,'x',-1.66,1.66,.64)
      bound(c.pos,c.vel,'y',-1.31,1.31,.64)
      bound(c.pos,c.vel,'z',-12.94,-.36,.56)
      c.spin += h*(.08+1.5*c.vel.length())
      const normal = this.normal.copy(c.pos).sub(this.eye)
      const d = normal.length()
      if (d < .48 && d>0) {
        normal.divideScalar(d)
        c.pos.addScaledVector(normal,.48-d)
        const impact = this.velocity.dot(normal)-c.vel.dot(normal)
        if (impact>0) {
          this.impulse(i,normal,impact*1.40)
          this.velocity.addScaledVector(normal,-.032*impact)
        }
      }
      for (let j=0; j<i; j++) {
        const b = this.cargo[j]
        const n = this.sep.copy(c.pos).sub(b.pos)
        const gap = n.length()
        if (gap<.32 && gap>0) {
          n.divideScalar(gap)
          c.pos.addScaledVector(n,(.32-gap)*.5)
          b.pos.addScaledVector(n,(gap-.32)*.5)
          const impulse = Math.max(0,b.vel.dot(n)-c.vel.dot(n))*.82
          c.vel.addScaledVector(n,impulse)
          b.vel.addScaledVector(n,-impulse)
        }
      }
    }
  }

  private mechanisms(dt: number) {
    if (this.turnTime>=0) {
      this.turnTime += dt
      this.stow = ease((this.turnTime-3.9)/.6)
      const left = Math.max(0,5-Math.floor(this.turnTime/.7))
      if (left<this.leds) this.events.push('led')
      this.leds = left
      this.power = 1-ease((this.turnTime-3.6)/.75)
      if (this.turnTime>=4.5) {
        this.events.push('blackout')
        this.turnTime = -1
        this.enter(4)
      }
    }
    if (this.openTime>=0) {
      this.openTime += dt
      this.door = ease(this.openTime/1.8)
      if (this.door === 1) {
        this.events.push('hatch')
        this.openTime = -1
      }
    }
  }

  private garden(dt: number) {
    if (this.stage < 4) return
    const bot = this.robot, p = this.eye
    const besideX = this.alongside*(.83+.33*nearPane(p.z))
    const before = this.mode
    this.sceneTime += dt
    if (!this.met && this.stage >= 5 && Math.abs(p.z-bot.z) <= 3.10) {
      this.met = true
      this.meetTime = 0
      // If interrupted in transit, finish the closest tray after the greeting.
      this.bay = Math.round((bayZ(0)-bot.z-.32)/1.977)
      this.events.push('notice')
    }

    // Roll in reverse down the aisle. This keeps the boom on the same side
    // of the track heading and the identification plate facing the hatch.
    if (!this.met) {
      if (this.mode === 'travel') {
        const stopZ = bayZ(this.bay)-.32
        bot.z = chase(bot.z,stopZ,dt*.57)
        if (bot.z === stopZ) this.mode = 'check'
      } else if (this.mode === 'check' && this.sceneTime>=2.4) {
        this.mode = 'mist'
      } else if (this.mode === 'mist' && this.sceneTime>=3.5) {
        this.mode = 'travel'
        if (this.bay===2 || this.bay===5) this.roverDirection *= -1
        this.bay -= this.roverDirection
      }
    } else {
      this.meetTime += dt
      if (this.meetTime<4.2) this.mode = 'notice'
      else if (this.meetTime<6.4) this.mode = 'check'
      else if (this.meetTime<9.6) this.mode = 'mist'
      else {
        const dome = this.stage>=6
        const aimX = dome ? besideX : lane
        // Make room for the pilot to pass before following.
        const aimZ = dome ? limit(p.z-1,-50.30,-31) : Math.min(bot.z,limit(p.z+2.2,-46,-31))
        const follow = this.to.set(aimX,-1.6,aimZ).sub(bot)
        const gap = follow.length()
        if (gap>.12) {
          const speed = Math.min(gap*1.6,gap>3 ? 1.45 : 1.08)
          bot.addScaledVector(follow,Math.min(1,speed*dt/gap))
        }
        this.mode = dome && gap<.45 ? 'beside' : 'follow'
      }
    }
    if (before!==this.mode) {
      this.sceneTime = 0
      if (this.mode==='mist') this.events.push('mist')
    }

    const dz = p.z-bot.z, dx = p.x-bot.x
    const visitor = Math.atan2(dx,dz)
    const tending = this.mode==='mist' || this.mode==='check'
    const passing = Math.abs(dz)<1.15 && this.stage===5
    let body = 0
    let look = 1.02+.17*Math.sin(this.sceneTime*1.9)
    let pitch = .16
    if (this.mode==='notice') {
      // The quick head swivel leads the heavier differential drive.
      body = visitor
      look = visitor
    } else if (tending) {
      body = .48
      const t = this.sceneTime
      const scan = this.mode==='check' ? -.26*Math.sin(t*2.85) : .21*Math.sin(t*2.04)
      const centre = bayZ(this.bay)
      const lateral = limit(bot.z+.32-centre,-.31,.31)
      this.crop.set(1.41,.046+.044*Math.cos(t*3.6),centre+lateral+scan)
    } else if (this.mode==='follow') {
      body = this.stage>=6 ? Math.atan2(besideX-bot.x,Math.min(-.35,p.z-1-bot.z)) :
        dz>1.15 ? .16 : Math.PI
      look = visitor
    } else if (this.mode==='beside') {
      const glance = this.windowGlance()
      body = Math.PI + .58*wrap(visitor-Math.PI)*glance
      look = Math.PI + wrap(visitor-Math.PI)*glance
      pitch = .13+.18*glance
    }
    // Swing the raised boom clear of the middle of the aisle on a close pass.
    if (passing) body = dz>0 ? Math.PI*.56 : Math.PI*.80
    this.yaw = rotate(this.yaw,body,2.45,dt)

    if (tending || this.mode==='notice' || this.mode==='follow') {
      const goal = tending ? this.crop : p
      // Measure from the gaze pivot, allowing for the lamp pair being 20.6 cm
      // above the joint. This keeps its beam centred even as the chassis turns.
      const c = Math.cos(this.yaw), s = Math.sin(this.yaw)
      const x = goal.x-bot.x+.0459*c+.0352*s, z = goal.z-bot.z-.0459*s+.0352*c
      const y = goal.y-bot.y-.918
      look = Math.atan2(x,z)
      pitch = Math.atan2(y,Math.hypot(x,z))-Math.asin(Math.min(1,.206/Math.hypot(x,y,z)))
    }
    const heading = rotate(this.head,look,3.05,dt)
    this.head = this.yaw + limit(wrap(heading-this.yaw),-1.68,1.68)
    // The lower rim and rear cables must stay clear of the equipment deck.
    pitch = limit(pitch,-.44,.46)
    this.nod = rotate(this.nod,pitch,1.8,dt)
    this.beams = this.mode==='notice' && Math.abs(wrap(look-this.head))<.09 &&
      Math.abs(pitch-this.nod)<.065
    const wet = this.mode==='mist' && !passing && Math.abs(wrap(this.yaw-.48))<.15
    this.mist = chase(this.mist,wet ? 1 : 0,dt*(wet ? 2.8 : 12))
  }

  // G-03 looks up on arrival even if the pilot is watching Earth. Moving
  // closer to the glass can briefly restart follow mode, but not the greeting.
  private windowGlance() {
    if (this.joinedAt<0) this.joinedAt = this.clock
    const elapsed = this.clock-this.joinedAt
    const firstLook = this.glanceAt-this.joinedAt
    if (firstLook<2.3) return ease(elapsed/.92)*(1-ease((elapsed-2.7)/1.6))

    // For a late look, ease back from the exact point reached on the turn
    // away, hold eye contact briefly, then return to the horizon once.
    const t = this.clock-this.glanceAt
    const turnedAway = ease((firstLook-2.7)/1.6)
    return (1-turnedAway*(1-ease(t/.92)))*(1-ease((t-1.75)/1.45))
  }

  private cupola(dt: number, input: Controls) {
    if (this.stage!==6) return
    if (this.joinedAt>=0 && this.glanceAt<0) {
      // A short look at the lamp pair counts. Sweeping past it on the
      // periphery of the visor does not dismiss the invitation.
      const face = this.to.copy(this.robot).sub(this.eye)
      face.y += 1.12
      this.gazeTime = face.normalize().dot(this.dir)>.95 ? this.gazeTime+dt : 0
      if (this.gazeTime>=.16) this.glanceAt = this.clock
    }
    const viewing = this.eye.z <= -47 && this.dir.z<-.55
    this.bridge = viewing ? this.bridge+dt : 0
    if (this.bridge>0 && input.pressed.has('Tab')) {
      this.enter(7)
      this.velocity.set(0,0,0)
      this.events.push('tablet')
    }
  }

  private select(dt: number, input: Controls) {
    this.tablet = Math.min(1,this.tablet + dt*2.2)
    this.garden(dt)
    if (!this.decision) {
      this.countdown = Math.max(0,this.countdown-dt)
      const key = input.pressed
      const previous = this.choice
      this.selectX = limit(this.selectX+input.dx,-45,45)
      if (key.has('ArrowLeft') || key.has('KeyA')) this.selectX = -45
      if (key.has('ArrowRight') || key.has('KeyD')) this.selectX = 45
      if (this.selectX< -8) this.choice = 'abort'
      if (this.selectX>  8) this.choice = 'burn'
      if (this.choice !== previous) this.events.push('select')
      if (this.tablet===1 && (key.has('Enter') || key.has('Primary') || !this.countdown)) {
        this.decision = this.countdown ? this.choice : 'burn'
        this.events.push(this.decision)
      }
    } else {
      this.decisionAge += dt
      if (this.decisionAge>=2.4) {
        this.enter(8)
        this.tablet = 0
        this.lamp = false
        this.events.push('sunrise')
        this.exterior()
      }
    }
  }

  // One set of cues drives both the cockpit and the hint line. Slow jets
  // only govern a fresh approach inside the last four metres.
  get dockingCue() {
    const final = this.range<=4
    const offCentre = Math.max(Math.abs(this.eye.x),Math.abs(this.eye.y))>.48
    const skew = this.tilt>.12 || (offCentre && this.tilt>.02) || this.tilt*Math.min(this.range,30)>.65
    const speed = this.velocity.length()
    // A small amount of axial drift is normal when sliding into line.
    if ((this.warning && this.closing<-.03) ||
        (final && this.brakeOn && speed>0) ||
        (final && this.closing>.03 && (speed>.30 || offCentre || skew))) return 'BRAKE'
    if (skew) return 'LEVEL'
    if (offCentre) return 'CENTRE'
    return final ? 'FINAL' : 'ALIGNED'
  }

  private dockPrompt() {
    if (this.docked) return 'Dock A secured  ·  Equalising pressure'
    const cue = this.dockingCue
    if (cue==='BRAKE') return this.warning && this.closing<0 ?
      this.warning+'  ·  Hold Shift to stop the rebound' : 'Hold Shift now until the tug stops'
    if (cue==='LEVEL') return 'X to level with Dock A  ·  Mouse to aim, Q / E to roll'
    const release = this.brakeOn ? 'Release Shift  ·  ' : ''
    if (cue==='CENTRE') {
      // Finish one axis first so the directions do not trade places as
      // soon as two similar errors cross.
      const {x,y} = this.eye
      const move = Math.abs(x)>.48 ? x>0 ? 'A to slide left' : 'D to slide right' :
        y>0 ? 'C to descend' : 'Space to rise'
      return (release || 'Centre the green cross  ·  ')+move
    }
    if (Math.hypot(this.velocity.x,this.velocity.y)>.25)
      return 'Release the controls to steady the tug'
    if (cue==='FINAL') return release+'Hold W for soft contact  ·  Limit 0.30 m/s'
    if (this.brakeOn) return 'Release Shift  ·  W to reach 4 m'
    if (this.closing>1.1) return this.axis.z<-.8 ?
      'Release W to coast  ·  Hold Shift at 4 m' : 'Coasting  ·  Hold Shift when the range reaches 4 m'
    return 'W to approach Dock A  ·  S to reverse  ·  Brake at 4 m with Shift'
  }

  // Translate aim errors to the player’s view, even upside down. Directions
  // refer to where to look, so they work with either mouse inversion setting.
  private lookDirection(point: Vector3, height=0, tolerance=.06) {
    const view = this.to.copy(point).sub(this.eye)
    view.y += height
    view.applyQuaternion(this.step.copy(this.attitude).invert()).normalize()
    if (view.z>=0 && Math.abs(view.y)<.9) return view.x<0 ? 'left' : 'right'
    const side = Math.abs(view.x)<tolerance ? '' : view.x<0 ? 'left' : 'right'
    const vertical = Math.abs(view.y)<tolerance ? '' : view.y<0 ? 'down' : 'up'
    return vertical && side ? vertical+' and '+side : vertical || side
  }

  private reachPrompt() {
    const p = this.eye
    const hatch = this.stage===4
    const handle = this.latches[0] && this.latches[1]
    const top = !this.latches[0] && (this.latches[1] || p.y>=0)
    const point = hatch ? targets.crank : handle ? this.turnOffset : top ? targets.top : targets.bottom
    const part = hatch ? 'yellow wheel' : handle ? 'black handle' : top ? 'top latch' : 'bottom latch'
    const object = hatch ? 'hatch 05' : 'the recorder'
    if (p.distanceTo(point)<=(hatch ? 2.1 : 2.12)) {
      if (this.velocity.length()>.06) return 'Hold Shift to stop by '+object
      return 'Mouse to aim '+this.lookDirection(point)+' at the '+part
    }
    if (this.fuel<.05) return this.gasPrompt()
    if (hatch && p.z>-26) return this.dir.z>-.85 ?
      'X to face hatch 05  ·  Follow the gold seam' : 'W to follow the gold seam to hatch 05'
    if (!hatch && p.z>-15 && this.attitude.angleTo(LEVEL)<.45)
      return 'W towards the five lights on the right wall'
    if (p.z<point.z-1.5 && this.dir.z<-.9)
      return 'Past the recorder  ·  S to reverse'
    const direction = this.lookDirection(point,0,.24)
    if (direction) return 'Mouse to look '+direction+' at '+object
    return 'W to get closer to '+object+'  ·  Shift to stop'
  }

  private gasPrompt() {
    if (this.target==='rail') return 'Hold left mouse to refill at the rail'
    if (this.brakeOn || this.jetOn) return 'Gas low  ·  Release thrust and Shift to recharge'
    return 'Coast while your reserve gas refills'
  }

  private advise() {
    this.hint = this.prompt()
    const dark = this.eye.z<-11.8 && (this.stage===3 || (this.stage===4 && this.door<1))
    if (dark && this.hint && !this.lamp && !this.held)
      this.hint += this.seenLamp ? '  ·  F for light' : '  ·  F for your suit lamp'
  }

  private prompt() {
    const p = this.eye
    if (this.stage===1) return this.dockPrompt()
    if (this.stage<2 || this.stage===8) return ''
    if (this.stage===7) return this.decision ? '' :
      'Mouse or ← / → to choose  ·  Click or Enter to commit'
    if (this.held==='rail') {
      if (this.brakeOn) return 'Release left mouse to let go without pushing off'
      if (this.axis.lengthSq()) return 'Release thrust  ·  Keep holding the rail'
      if (this.fuel<1) return 'Refilling suit gas  ·  Keep holding the rail'
      if (this.dir.z>-.85) return 'X to face forward  ·  Release left mouse to push off'
      return 'Gas full  ·  Release left mouse to push off along your sightline'
    }
    if (this.held==='handle') return this.lift<1 ?
      'Hold and drag left to pull the recorder free' : 'Keep holding  ·  Drag up to turn it out'
    if (this.held==='crank' || this.target==='crank') {
      if (!this.crank && !this.held) return 'Hold left mouse and drag right to open hatch 05'
      // A partial turn survives release. Reserve 100% for the actual unlock.
      const percent = this.crank ? limit(Math.round(100*this.crank/TAU),1,99) : 0
      return 'Wheel '+percent+'%  ·  '+(this.held==='crank' ?
        'Turn clockwise or drag right  ·  Release to regrip' :
        'Hold left mouse and drag right to resume')
    }
    if (this.target==='top' || this.target==='bottom') return 'Click to release the '+this.target+' latch'
    if (this.target==='handle') return this.lift<1 ?
      'Hold left mouse and drag left to pull' : 'Hold left mouse and drag up to finish the turn'
    if (this.target==='object') return 'Click to push the loose item away'
    if (this.target==='rail' && this.stage>=5)
      return this.fuel<1 ? this.gasPrompt() : 'Hold left mouse to grab the rail'
    if (this.stage===3) return this.turnTime>=0 ? '' : this.reachPrompt()
    if (this.stage===4 && this.door<1) return this.crank===TAU ? '' : this.reachPrompt()
    if (this.stage===5 && this.met && this.mode!=='follow') {
      const direction = this.lookDirection(this.robot,1.12,.12)
      const brake = this.velocity.length()>.1
      if (direction) return (brake ? 'Shift to stop  ·  ' : '')+'Mouse to look '+direction+' at G-03'
      return brake ? 'Shift to stop beside G-03' : ''
    }
    if (this.stage===6 && p.z<=-47) {
      if (this.joinedAt>=0 && this.glanceAt<0) {
        const direction = this.lookDirection(this.robot,1.12,.18)
        if (direction) return 'Mouse to look '+direction+' at G-03'+
          (this.bridge ? '  ·  Tab for tablet' : '  ·  X to face Earth')
        return ''
      }
      if (this.glanceAt>=0 && this.clock-this.glanceAt<2.2) return ''
      if (!this.bridge) return 'X to face Earth  ·  Tab to raise your tablet'
      return 'Tab to raise your tablet'
    }
    if (this.fuel<.05) return this.gasPrompt()
    const level = this.attitude.angleTo(LEVEL)<.45
    if (this.stage===2) {
      if (this.target==='rail' && (!this.seenRail || this.fuel<.18)) return this.gasPrompt()
      if (!level) return 'X to face down the corridor  ·  Mouse to look, Q / E to roll'
      if (!this.seenRail && this.age<6 && p.z>-4)
        return 'W A S D to thrust  ·  Space / C for height  ·  Shift to brake'
      if (!this.seenRail && p.z>-10) return p.y>.48 ?
        'C to descend towards the yellow rails' : 'A / D towards a yellow rail  ·  Hold left mouse to grab'
      if (!this.seenBrake && this.velocity.length()>.1)
        return 'Mouse to look  ·  Q / E to roll  ·  Shift to stop'
      return 'W towards the red lights  ·  Find the flight recorder'
    }
    if (this.stage===4) return level ?
      'Hatch clear  ·  W to enter the greenhouse' : 'X to face the greenhouse  ·  W to enter'
    if (this.stage===5) {
      if (!this.met) return level ?
        'W to approach G-03  ·  Shift to slow your drift' : 'X to face the aisle  ·  W to approach G-03'
      if (!level) return 'X to face the cupola  ·  W to follow the aisle'
      if (p.z>=this.robot.z && p.z-this.robot.z<1 && p.x<.16 && p.y<.18)
        return 'D to pass G-03 on the right'
      return 'W along the aisle to the cupola'
    }
    return level ? 'W to drift up to the window' : 'X to face the window  ·  W to move closer'
  }

  read() {
    const {stage, clock, age, hint, credits, decision, ending, lamp, fuel, range, closing, offset, tilt,
      warning, docked, target, held, pushes, lift, turn, stow, leds, power, crank, door, yaw, head,
      nod, beams, mist, mode, met, tablet, choice, countdown, blocked} = this
    return {stage, clock, age, hint, credits, decision, ending, lamp, fuel, range, closing, offset, tilt,
      warning, docked, target, held, pushes, lift, turn, stow, leds, power, crank, door, yaw, head,
      nod, beams, mist, mode, met, tablet, choice, countdown, blocked, eye:this.eye.toArray(),
      velocity:this.velocity.toArray(), attitude:this.attitude.toArray(), rail:this.rail.toArray(),
      robot:this.robot.toArray(), cargo:this.cargo.map(c => ({...c,pos:c.pos.toArray(),vel:c.vel.toArray()})),
      contacts:this.contacts.map(c => ({...c,eye:c.eye.slice()})), latches:this.latches.slice(), events:this.events.slice()}
  }
}

