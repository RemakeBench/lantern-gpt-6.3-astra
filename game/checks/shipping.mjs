// Run with node checks/shipping.mjs from game/ against an existing static build.
import assert from 'node:assert/strict'
import { createHash } from 'node:crypto'
import { lstat, mkdir, readdir, readFile, writeFile } from 'node:fs/promises'
import { createServer } from 'node:http'
import { extname, resolve } from 'node:path'
import { chromium } from 'playwright'

const host = '127.0.0.1', port = 5652, prefix = '/missions/lantern/'
const base = 'http://' + host + ':' + port + prefix
const out = 'records/shipping'
const viewport = {width:1280, height:720}
const report = {
  startedUTC:new Date().toISOString(), url:base+'?instrument=1', pass:false,
  budgetBytes:150_000_000, buildBytes:0, responseBodyBytes:0,
  files:{}, requests:[], errors:[], warnings:[], blocked:[], timesMs:{}
}
const types = {
  '.html':'text/html; charset=utf-8', '.js':'text/javascript', '.css':'text/css',
  '.json':'application/json', '.glb':'model/gltf-binary', '.webp':'image/webp',
  '.rgba':'application/octet-stream', '.mp4':'video/mp4', '.mp3':'audio/mpeg', '.wav':'audio/wav'
}

// Snapshot one build. No request path reaches the filesystem, even if the
// server receives encoded separators, dot segments or an absolute URL.
const files = new Map()
async function snapshot(dir) {
  assert((await lstat('dist/'+dir)).isDirectory())
  for (const entry of await readdir('dist/'+dir,{withFileTypes:true})) {
    const name = dir+entry.name
    if (entry.isDirectory()) await snapshot(name+'/')
    else {
      assert(entry.isFile(), 'Non-regular build entry '+name)
      const body = await readFile('dist/'+name)
      assert(body.length>0 && types[extname(name)], 'Empty or unknown asset '+name)
      report.files[name] = {bytes:body.length,sha256:createHash('sha256').update(body).digest('hex')}
      report.buildBytes += body.length
      files.set(name,body)
    }
  }
}
function match(path) {
  if (!path.startsWith(prefix)) return
  const name = path.slice(prefix.length) || 'index.html'
  if (files.has(name)) return name
}
const served = new Set()
const server = createServer((req,res)=>{
  const name = match(req.url.split('?')[0])
  if (!name || req.headers.host!==host+':'+port || req.method!=='GET') {
    report.errors.push('Rejected '+req.method+' '+req.url)
    return res.writeHead(404).end()
  }
  const body = files.get(name)
  const headers = {'Content-Type':types[extname(name)], 'Accept-Ranges':'bytes'}
  let start = 0, end = body.length-1
  // Chrome may seek in the MP4 during startup.
  const range = req.headers.range
  if (range) {
    const parts = /^bytes=(\d+)-(\d*)$/.exec(range)
    if (parts) {
      start = Number(parts[1])
      if (parts[2]) end = Math.min(end,Number(parts[2]))
    }
    if (!parts || start>end) {
      report.errors.push('Invalid range '+name+' '+range)
      return res.writeHead(416,{'Content-Range':'bytes */'+body.length}).end()
    }
    headers['Content-Range'] = 'bytes '+start+'-'+end+'/'+body.length
  }
  const status = range ? 206 : 200, bytes = end-start+1
  report.requests.push({path:req.url,status,bytes,range})
  report.responseBodyBytes += bytes
  served.add(name)
  res.writeHead(status,{...headers,'Content-Length':bytes}).end(body.subarray(start,end+1))
})

let browser
await mkdir(out,{recursive:true})
try {
  for (const key of ['HOME','TMPDIR','npm_config_cache','PLAYWRIGHT_BROWSERS_PATH']) {
    assert(process.env[key] && resolve(process.env[key]).startsWith(resolve('.')+'/'), key+' must be under game/')
  }
  await snapshot('')
  assert(files.has('index.html'))
  await new Promise((ok,fail)=>server.once('error',fail).listen(port,host,ok))
  browser = await chromium.launch({channel:'chrome',headless:true,args:['--window-size=1280,720'],downloadsPath:process.env.TMPDIR})
  report.chrome = browser.version()
  const context = await browser.newContext({viewport,deviceScaleFactor:1,serviceWorkers:'block'})
  await context.route('**/*',route=>{
    const url = new URL(route.request().url())
    if (url.href.startsWith(base) && match(url.pathname)) return route.continue()
    report.blocked.push(url.href)
    return route.abort()
  })
  await context.routeWebSocket('**/*',socket=>{
    report.blocked.push(socket.url())
    return socket.close()
  })
  context.on('requestfailed',r=>report.errors.push(r.url()+' '+r.failure()?.errorText))
  context.on('response',r=>{if(!r.ok())report.errors.push(r.status()+' '+r.url())})
  const page = await context.newPage()
  page.setDefaultTimeout(15_000)
  page.on('pageerror',e=>report.errors.push(String(e)))
  page.on('console',msg=>{
    if(msg.type()==='error')report.errors.push(msg.text())
    if(msg.type()==='warning')report.warnings.push(msg.text())
  })
  await page.addInitScript(()=>{delete Navigator.prototype.gpu})
  const begin = performance.now()
  const mark = name=>report.timesMs[name] = Math.round(performance.now()-begin)
  const observe = async name=>{
    const state = await page.evaluate(()=>{
      const {flight,backend,frames,seen,wrong,locked,paused,active,video,audio,buffer} = window.orbit()
      const {stage,age,eye,range,closing} = flight
      const urls = Array.from(document.querySelectorAll('[href],[src],form'),
        el=>el.href || el.src || el.action).filter(Boolean)
      return {stage,age,eye,range,closing,backend,frames,seen,wrong,locked,paused,active,video,
        audio:{state:audio.state,files:audio.files,total:audio.total,errors:audio.errors},
        buffer,urls,gpuPresent:'gpu' in navigator,viewport:[innerWidth,innerHeight,devicePixelRatio],
        canvasLocked:document.pointerLockElement===document.querySelector('#world')}
    })
    report[name] = state
    mark(name)
    assert.equal(state.gpuPresent,false)
    assert.equal(state.backend,'WebGL2')
    assert.deepEqual(state.viewport,[1280,720,1])
    assert.deepEqual(state.buffer,[1280,720])
    assert(state.seen>0 && state.seen===state.frames && !state.wrong,'Camera ownership')
    for (const url of state.urls) assert(url==='data:,' || url.startsWith(base),'External link '+url)
    if (name!=='title') assert(state.active && !state.paused && state.locked && state.canvasLocked && state.stage===1)
    return state
  }

  await page.goto(report.url,{waitUntil:'domcontentloaded'})
  mark('domReady')
  const start = page.getByRole('button',{name:'Start',exact:true})
  await start.waitFor({timeout:30_000})
  await page.getByRole('heading',{name:'LANTERN',exact:true}).waitFor()
  await page.waitForFunction(()=>[...document.images].every(img=>img.complete && img.naturalWidth))
  report.pageTitle = await page.title()
  assert.match(report.pageTitle,/LANTERN/)
  assert.equal((await observe('title')).stage,0)
  await start.click()
  mark('startClicked')
  await page.waitForFunction(()=>{
    const s = window.orbit()
    return s.locked && s.flight.stage===1 && s.flight.age>.1 && s.video.playing && s.video.frames>=2
  })
  const before = await observe('beforeW')
  assert(before.closing===0, "Expected a stationary tug")
  await page.keyboard.down('w')
  mark('keyDown')
  try {
    await page.waitForFunction(age=>window.orbit().flight.age>=age+.8,before.age)
  } finally {
    await page.keyboard.up('w')
    mark('keyUp')
  }
  await page.waitForFunction(()=>{const a=window.orbit().audio;return a.files===a.total || a.errors.length>0})
  const after = await observe('afterW')
  report.forwardMetres = before.eye[2]-after.eye[2]
  assert(report.forwardMetres>.05 && after.range<before.range && after.closing>0,'W did not move tug')
  assert(after.video.playing && !after.video.error && after.video.duration>0 &&
    after.video.frames>before.video.frames && (after.video.time>before.video.time || after.video.loops>before.video.loops))
  assert(after.audio.state==='running' && after.audio.total>0 && after.audio.files===after.audio.total)
  assert.deepEqual(after.audio.errors,[])
  await page.screenshot({path:out+'/cockpit.png',scale:'css'})
  const last = await observe('finish')
  assert(last.frames>after.frames && last.video.playing && !last.video.error)
  assert.equal(page.url(),report.url)
  report.missing = [...files.keys()].filter(name=>!served.has(name))
  report.filesServed = served.size
  assert.deepEqual(report.missing,[])
  assert.deepEqual(report.blocked,[])
  assert.deepEqual(report.errors,[])
  assert(report.buildBytes<report.budgetBytes && report.responseBodyBytes<report.budgetBytes)
  report.pass = true
} catch (error) {
  report.failure = error.stack
  console.error(error,report.errors,report.blocked)
  process.exitCode = 1
} finally {
  try { await browser?.close() }
  finally {
    if (server.listening) await new Promise(done=>{server.close(done);server.closeAllConnections()})
    report.completedUTC = new Date().toISOString()
    await writeFile(out+'/report.json',JSON.stringify(report,null,2)+'\n')
    const {pass,chrome,filesServed,buildBytes,responseBodyBytes,timesMs,forwardMetres} = report
    console.log({pass,chrome,filesServed,buildBytes,responseBodyBytes,timesMs,forwardMetres})
  }
}
