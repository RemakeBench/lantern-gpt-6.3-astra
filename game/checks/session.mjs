import {Instruments} from './instruments.mjs'
import {join} from 'node:path'
import {setTimeout as delay} from 'node:timers/promises'

export class Rejection extends Error {
  constructor(code,detail) {
    super(code+' '+JSON.stringify(detail))
    this.code=code
    this.detail=detail
  }
}
const rounded = n=>Number(n.toFixed(3))
const pose = ({stage,age,eye})=>({stage,age:rounded(age),eye:eye.map(rounded)})

// The game supplies no automation controls. Browser events below also work on
// uninstrumented pages. Keep an independent timestamped record of every one.
export class EventLog {
  held = new Set()
  cursor = [0,0]
  down = false
  rates = []
  since = performance.now()
  rateAt = null
  route = new Set()
  constructor(page,dir,stream,report,args) {
    Object.assign(this,{page,dir,stream,report,args,explore:report.explore,excursion:report.excursion})
    if (report.production && ['abort','burn'].includes(report.id)) this.instruments=new Instruments()
  }
  write(data) {
    this.stream.write(JSON.stringify({ms:rounded(performance.now()-this.since),...data})+'\n')
  }
  assert(code,pass,detail,quiet=false) {
    const evidence = {code,pass:!!pass,frames:this.last?.frames,...detail}
    this.write({test:evidence})
    this.report.checks.push(evidence)
    if (!quiet || !pass) console.log((pass?'  + ':'  ! ')+code,JSON.stringify(detail))
    if (!pass) throw new Rejection(code,evidence)
  }
  async sample() {
    const s = await this.page.evaluate(()=>window.orbit())
    if (!s?.flight || !Number.isInteger(s.frames) || !Number.isInteger(s.seen) ||
        !Number.isInteger(s.wrong)) throw Error('Missing observation fields')
    this.last = s
    this.instruments?.observe(s)
    const f=s.flight
    this.write({observation:s})
    if (this.report.errors.length) throw Error(this.report.errors.join('\n'))
    if (s.frames>0 && (s.wrong!==0 || s.seen!==s.frames)) {
      this.assert('ownership',false,{frames:s.frames,seen:s.seen,wrong:s.wrong,...pose(f)})
    }
    const now=performance.now()
    const start=this.rateAt
    if (!start || start.frame>s.frames || start.stage!==f.stage || s.paused || f.stage===0) {
      this.rateAt={time:now,frame:s.frames,stage:f.stage}
    } else if (now-start.time>=2000) {
      const span=(now-start.time)/1000
      this.rates.push({stage:f.stage,from:start.frame,to:s.frames,seconds:rounded(span),fps:rounded((s.frames-start.frame)/span)})
      this.rateAt=null
    }
    return s
  }
  async wait(code,check,seconds=8,onStep=null,interval=50) {
    const start=performance.now()
    let lastProgress=start
    let lastFrame=this.last?.frames
    let elapsed=0
    let current=this.last
    for (;;) {
      const prev=current
      current=await this.sample()
      const {flight:f,frames}=current
      if (frames!==lastFrame) {lastFrame=frames;lastProgress=performance.now()}
      if (prev?.flight.stage===f.stage) elapsed+=Math.max(0,f.age-prev.flight.age)
      if (check(f,current)) return f
      if (performance.now()-lastProgress>7500) throw Error(code+': frames stopped advancing')
      if (performance.now()-start>1000*Math.max(seconds*4,20)) throw Error(code+': wall clock timeout')
      if (elapsed>seconds) throw Error(code+': no progress '+JSON.stringify(pose(f)))
      if (onStep) await onStep(f,current,elapsed)
      await delay(interval)
    }
  }
  async frames(n=2) {
    const start=(await this.sample()).frames
    return this.wait('render',(_,s)=>s.frames>=start+n,5,null,20)
  }
  async dwell(seconds) {
    const {flight:{age,stage}} = await this.sample()
    return this.wait('dwell',f=>f.stage!==stage || f.age>=age+seconds,seconds+3)
  }
  async keys(...names) {
    const update=async (key,pressed)=>{
      this.write({key,pressed})
      if (pressed) {
        await this.page.keyboard.down(key)
        this.held.add(key)
      } else {
        await this.page.keyboard.up(key)
        this.held.delete(key)
      }
    }
    for (const key of this.held) if (!names.includes(key)) await update(key,false)
    for (const key of names) if (!this.held.has(key)) await update(key,true)
  }
  async tap(key) {
    this.write({press:key})
    await this.page.keyboard.press(key,{delay:55})
    return this.frames()
  }
  async move(x,y,steps=1) {
    this.cursor=[Math.round(x),Math.round(y)]
    this.write({mouse:this.cursor,steps})
    await this.page.mouse.move(...this.cursor,{steps})
  }
  async shift(x,y,steps=1) {
    return this.move(this.cursor[0]+x,this.cursor[1]+y,steps)
  }
  async button(pressed) {
    this.write({primary:pressed})
    if (pressed) await this.page.mouse.down()
    else await this.page.mouse.up()
    this.down=pressed
    return this.frames()
  }
  async click(selector) {
    const button = selector.startsWith('#') ? this.page.locator(selector) :
      this.page.getByRole('button',{name:selector,exact:true})
    await button.waitFor()
    const box = await button.boundingBox()
    if (!box) throw Error('Not visible: '+selector)
    const x=Math.floor(box.x+box.width/2), y=Math.floor(box.y+box.height/2)
    this.write({click:selector,client:[x,y]})
    await button.click({delay:45})
    this.cursor=[x,y]
  }
  async release() {
    if (this.page.isClosed()) return
    if (this.down) await this.page.mouse.up()
    await this.keys()
    if (this.last?.locked) await this.page.keyboard.press('Escape')
  }
  async shot(name) {
    const before = await this.sample()
    const path = name+'.png'
    await this.page.screenshot({path:join(this.dir,path),timeout:15000,scale:'css'})
    const after = await this.sample()
    const capture={path,from:before.frames,to:after.frames,...pose(before.flight)}
    this.write({capture})
    this.report.screens.push(capture)
    // PNG encoding time is part of the capture, exclude that interval from FPS.
    this.rateAt=null
  }
  async mark(stage,name,inside) {
    const {flight:f,save} = await this.sample()
    this.assert(name,f.stage===stage && f.eye.every(Number.isFinite) && inside(f.eye,f),{...pose(f),save})
    if (stage>0) this.assert('checkpoint-'+stage,save===stage,{stage,save},true)
    this.route.add(stage)
  }
  finish() {
    this.instruments?.check(this)
    const {frames,seen,wrong} = this.last
    this.assert('ownership',frames>0 && seen===frames && wrong===0,{frames,seen,wrong})
  }
}
