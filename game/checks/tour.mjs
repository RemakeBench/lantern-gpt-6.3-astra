// Run from game/. Inputs always go through Playwright's keyboard and mouse.
// Instrumentation is detached, read-only telemetry from the shipped renderer.
import { chromium } from 'playwright'
import { parseArgs } from 'node:util'
import { mkdir, writeFile, readdir, readFile, stat, rename } from 'node:fs/promises'
import { createWriteStream } from 'node:fs'
import { createHash } from 'node:crypto'
import { resolve, relative, join } from 'node:path'
import { EventLog, Rejection } from './session.mjs'
import { closeMix, joinMix } from './sound.mjs'
import { play, settings } from './mission.mjs'

const {values:args} = parseArgs({options:{
  case:{type:'string',default:'abort'}, port:{type:'string',default:'5620'},
  out:{type:'string'}, record:{type:'boolean'}, gl:{type:'boolean'}, dpr:{type:'string',default:'1'},
  excursion:{type:'boolean'}, audio:{type:'boolean'}, explore:{type:'boolean'}, headed:{type:'boolean'}, dist:{type:'boolean'}, slow:{type:'boolean'},
}})
if (args.excursion) Object.assign(args,{explore:true,record:true,audio:true})
if (args.audio && !args.record) throw Error('--audio requires --record')
const port = +args.port
const scale = +args.dpr
if (!Number.isInteger(port) || port<5600 || port>5699) throw Error('Use a port from 5600 through 5699')
if (![1,1.5].includes(scale)) throw Error('DPR must be 1 or 1.5')
const negatives = {input:'input', block:'corridor', camera:'ownership'}
const suite = ['input','camera','block','settings','abort','burn']
if (!['suite', ...suite].includes(args.case)) throw Error('Use --case suite or one of ' + suite.join(', '))
const out = resolve(args.out || ('records/'+args.case+'-'+Date.now()))
if (!relative('.',out) || relative('.',out).startsWith('..')) throw Error('Choose a directory inside game/')
for (const name of ['HOME','TMPDIR','npm_config_cache']) {
  if (!process.env[name] || relative('.',resolve(process.env[name])).startsWith('..')) throw Error(`Set ${name} under game/ before launch. See checks/README.md.`)
}
await mkdir(out,{recursive:true})
const stamp = () => new Date().toISOString()
const sha = data => createHash('sha256').update(data).digest('hex')
async function inventory(paths) {
  const files = {}
  async function walk(path) {
    const info = await stat(path)
    if (info.isDirectory()) {
      for (const child of (await readdir(path)).sort()) await walk(join(path,child))
    } else if (info.isFile()) {
      files[path] = {bytes:info.size,modified:info.mtime.toISOString(),sha256:sha(await readFile(path))}
    }
  }
  for (const path of paths) await walk(path)
  return files
}
const production = args.dist || port===5621
const sources = ['index.html','src','public','package.json','package-lock.json']
const original = production ? await inventory([...sources,'dist']) : {}
if (production) {
  await writeFile(join(out,'files.json'),JSON.stringify(original,null,2))
  for (const [path,file] of Object.entries(original)) {
    if (!path.startsWith('dist/') && file.modified > original['dist/index.html'].modified)
      throw Error(`Build predates ${path}. Rebuild before recording.`)
  }
}
function isDetection(id,error,state) {
  if (!(error instanceof Rejection) || error.code!==negatives[id] || !(state?.frames>0)) return false
  const d=error.detail
  if (id==='camera') return d.wrong>0
  if (id==='input') return d.from.every((value,i)=>Math.abs(d.to[i]-value)<.001) && d.seconds>=1
  if (id==='block') return d.stuck && d.stallSeconds>=3 && d.forwardHeld && Math.abs(d.to[2]+7.5)<.03
  return false
}

async function run(id) {
  const dir = args.case==='suite' ? join(out,id) : out
  const video = args.record && ['abort','burn'].includes(id) && (id==='abort' || args.case==='burn')
  const expected = negatives[id]
  await mkdir(dir,{recursive:true})
  const stream = createWriteStream(join(dir,'flight.ndjson'),{flags:'w'})
  const url = new URL('http://127.0.0.1:'+port+'/')
  url.searchParams.set('instrument','1')
  if (expected) url.searchParams.set('fault',id)
  if (args.gl) url.searchParams.set('gl','1')
  if (video && args.audio) url.searchParams.set('soundtap','1')
  const report = {
    id,url:url.href,started:stamp(),viewport:{width:1280,height:720},dpr:scale,video:!!video,
    production,excursion:!!args.excursion && ['abort','burn'].includes(id),
    explore:!!args.explore && ['abort','burn'].includes(id),expectedFailure:expected || null,checks:[],screens:[],errors:[],network:[],console:[]
  }
  const requests = []
  let browser,context,page,log
  console.log('\n'+id+'  '+report.url+'  '+dir)
  try {
    browser = await chromium.launch({
      headless:!args.headed,channel:'chrome',args:['--window-size=1280,720'],
      downloadsPath:process.env.TMPDIR,
    })
    report.chrome = browser.version()
    context = await browser.newContext({
      viewport:report.viewport,deviceScaleFactor:scale,
      ...(video ? {recordVideo:{dir,size:report.viewport}} : {}),
    })
    page = await context.newPage()
    page.setDefaultTimeout(12000)
    page.on('pageerror', e=>report.errors.push(e.stack || e.message))
    page.on('crash',()=>report.errors.push('Renderer crashed'))
    page.on('console', msg=>{
      if (['warning','error'].includes(msg.type()) && report.console.length<100)
        report.console.push({kind:msg.type(),message:msg.text().slice(0,1000)})
    })
    page.on('response', res=>{
      const {pathname} = new URL(res.url())
      const record = {path:pathname,status:res.status(),type:res.request().resourceType()}
      report.network.push(record)
      if (!res.ok() && ![304].includes(res.status())) report.errors.push(res.status()+' '+pathname)
      if (production && ['document','script','stylesheet'].includes(record.type) && res.ok()) {
        requests.push(res.body().then(bytes=>{
          record.sha256 = sha(bytes)
          const file = pathname==='/' ? 'dist/index.html' : 'dist'+decodeURIComponent(pathname)
          if (original[file]?.sha256!==record.sha256) report.errors.push('Stale or unexpected response '+pathname)
        }).catch(e=>report.errors.push(e.message)))
      }
    })
    log = new EventLog(page,dir,stream,report,args)
    await page.goto(url.href,{waitUntil:'domcontentloaded',timeout:60000})
    await page.getByRole('button',{name:'Start',exact:true}).waitFor({timeout:120000})
    if (id==='settings') await settings(log)
    else await play(log,id)
    if (expected) throw Error('Fault escaped its detector: '+id)
    report.verdict = 'PASS'
  } catch (e) {
    if (expected && isDetection(id,e,log?.last)) {
      report.verdict = 'DETECTED'
      report.detection = e.detail
      console.log('Detected '+expected,e.detail)
    } else {
      report.verdict = 'FAIL'
      report.error = e.stack || String(e)
      console.error(report.error,log?.last?.flight)
    }
    if (page && !page.isClosed()) await page.screenshot({path:join(dir,'failure.png'),timeout:4000}).catch(()=>{})
  } finally {
    try {
      if (log?.mix && report.verdict==='PASS') await closeMix(log)
      await log?.release()
      await Promise.all(requests)
      const recording = page?.video()
      await context?.close()
      if (recording) {
        const source = await recording.path()
        const output=join(dir,'playthrough.webm')
        if (report.audio) {
          const imageTrack=join(dir,'picture.webm')
          await rename(source,imageTrack)
          await joinMix(log,imageTrack,output)
        } else await rename(source,output)
        report.videoBytes = (await stat(join(dir,'playthrough.webm'))).size
        if (!report.videoBytes) throw Error('Empty video')
      }
    } catch (error) { report.errors.push(error.message) }
    await browser?.close().catch(e=>report.errors.push(e.message))
    await new Promise(done=>stream.end(done))
    if (production) {
      if (!report.network.some(r=>r.type==='script' && r.sha256)) report.errors.push('No script bytes verified')
      if (JSON.stringify(original)!==JSON.stringify(await inventory([...sources,'dist']))) report.errors.push('Files changed during run')
    }
    if (report.errors.length) {console.error(report.errors);report.verdict='FAIL'}
    report.finished = stamp()
    report.last = log?.last
    report.rates = log?.rates
    await writeFile(join(dir,'result.json'),JSON.stringify(report,null,2)+'\n')
    console.log(id, report.verdict,report.checks.length+' observations',report.finished)
  }
  return report.verdict!=='FAIL'
}
for (const id of args.case==='suite' ? suite : [args.case]) {
  if (!await run(id)) process.exitCode=1
}
