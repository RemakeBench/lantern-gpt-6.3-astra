// Run inside game/. Each invocation captures a short batch of Chrome stills.
// node buildtools/gallery/capture.mjs probe 0 5
// node buildtools/gallery/capture.mjs stills 0 4
// node buildtools/gallery/capture.mjs media
import { chromium } from 'playwright';
import { createServer } from 'vite';
import { writeFileSync, mkdirSync } from 'node:fs';
import jobs from '../../records/selected.json' with {type:'json'};
import { angles } from './orientation.mjs';

const tool = 'buildtools/gallery', thumbs='higgsfield/thumbs';
const [mode,from='0',n='4']=process.argv.slice(2);
if(!['media','probe','stills'].includes(mode)) throw Error('Expected media, probe or stills');
mkdirSync(tool+'/checks',{recursive:true});
mkdirSync(thumbs,{recursive:true});
const server = await createServer({
  configFile:false, envDir:false, root:process.cwd(), cacheDir:'.cache/vite-gallery',
  server:{ port:5633,host:'127.0.0.1',strictPort:true,open:false,hmr:false,
    watch:null,fs:{allow:[process.cwd()]} },
  optimizeDeps:{entries:[tool+'/index.html']}
});
let browser;
try {
  await server.listen();
  const url='http://127.0.0.1:5633/'+tool+'/';
  browser=await chromium.launch({channel:'chrome',headless:true});
  async function open(width,height) {
    const page=await browser.newPage({viewport:{width,height},deviceScaleFactor:1});
    page.on('pageerror',e=>console.error(e.message));
    page.on('console',m=>{if(m.type()==='error')console.error(m.text());});
    await page.route('**/*', r=>r.request().url().startsWith('http://127.0.0.1:5633/')?r.continue():r.abort());
    await page.goto(url);
    await page.waitForFunction(()=>!!window.stage,null,{timeout:8000});
    return page;
  }
  if(mode==='media') {
    const page=await open(1152,648);
    const metadata={};
    for(const j of jobs.filter(j=>j.cat==='audio')) {
      metadata[j.name]=await page.evaluate(f=>window.stage.inspectAudio(f),j.file);
      console.log(j.name,metadata[j.name].seconds);
    }
    for(const j of jobs.filter(j=>j.cat==='video')) {
      metadata[j.name]=await page.evaluate(f=>window.stage.inspectVideo(f),j.file);
      console.log(j.name,metadata[j.name]);
      await page.screenshot({path:thumbs+'/'+j.name+'.jpg',quality:91});
    }
    writeFileSync(tool+'/media.json',JSON.stringify(metadata,null,1)+'\n');
    await page.close();
  } else {
    const probe=mode==='probe';
    const limit=probe?8:5;
    if(+n>limit) throw Error('Use smaller batches');
    const side=probe?272:704;
    const models=jobs.filter(j=>j.cat==='3d').slice(+from,+from + +n);
    for(const j of models) {
      const page=await open(side,side);
      const [front=90,tilt=8]=angles[j.name]??[];
      const views=probe?[[front,tilt]]:[[front+29,Math.max(tilt,14)],[front,2],[front-89,8],[front-169,7]];
      for(const [index,[yaw,alt]] of views.entries()) {
        if(index===0) await page.evaluate(([f,y,a])=>window.stage.load(f,y,a),[j.file,yaw,alt]);
        else await page.evaluate(([y,a])=>window.stage.pose(y,a),[yaw,alt]);
        const path=probe?tool+'/checks/'+j.name+'.jpg':thumbs+'/'+j.name+'-'+index+'.jpg';
        await page.screenshot({path,quality:91});
      }
      if(!probe && j.model==='meshy_rigging') {
        await page.evaluate(yaw=>window.stage.showRig(yaw,4),front+8);
        await page.screenshot({path:thumbs+'/'+j.name+'-4.jpg',quality:91});
      }
      console.log(j.name,views.length);
      await page.close();
    }
  }
} finally {
  await browser?.close();
  await server.close();
}
