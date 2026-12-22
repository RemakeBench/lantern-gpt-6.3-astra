// Offline regression checks against the dispatched records. No server needed.
import { chromium } from 'playwright';
import { pathToFileURL } from 'node:url';
import { strict as assert } from 'node:assert';
import jobs from '../../records/selected.json' with {type:'json'};
const browser=await chromium.launch({channel:'chrome',headless:true});
const errors=[];
const page=await browser.newPage({viewport:{width:1280,height:720},deviceScaleFactor:1,offline:true,acceptDownloads:false});
page.setDefaultTimeout(5000);
page.on('pageerror',e=>errors.push(e.message));
page.on('console',m=>{if(m.type()==='error')errors.push(m.text())});
page.on('request',r=>{if(!/^(file|data):/.test(r.url()))errors.push('Remote request')});
try{
  await page.goto(pathToFileURL('higgsfield/index.html').href);
  assert.equal(await page.locator('.job').count(),jobs.length);
  assert.equal(await page.locator('.group').count(),new Set(jobs.map(j=>j.group)).size);
  const totals=await page.locator('#totals').innerText();
  assert(totals.includes(jobs.reduce((s,j)=>s+j.price,0)+' credits'));
  for(const type of ['image','3d','audio','video','all']) {
    await page.locator('[data-type="'+type+'"]').click();
    assert.equal(await page.locator('.job:visible').count(),jobs.filter(j=>j.cat===type||type==='all').length);
  }
  await page.keyboard.press('/');
  await page.keyboard.type('Spray');
  assert((await page.locator('.job:visible').count())>=1);
  await page.locator('#find').fill('zzznomatchesxyz');
  assert.equal(await page.locator('.job:visible').count(),0);
  await page.locator('#reset').click();
  await page.locator('#find').fill('keeper3.glb');
  assert.equal(await page.locator('.job:visible').count(),2);
  await page.locator('#find').fill(jobs[1].id);
  assert.equal(await page.locator('.job:visible').count(),1);
  await page.locator('#reset').click();
  await page.locator('#jump').selectOption('20');
  const top=await page.locator('#asset-20').boundingBox();
  assert(top.y>58&&top.y<150);
  await page.locator('footer a').click();
  await page.locator('#preview').click();
  await page.waitForFunction(()=>document.querySelector('#stage video')?.currentTime>0.08);
  await page.keyboard.press('Escape');
  await page.locator('[data-type=audio]').click();
  for(const el of await page.locator('article audio').all()){
    await el.evaluate(async a=>{a.muted=true;await a.play()});
    await page.waitForFunction(a=>a.currentTime>0.045, await el.elementHandle());
    await el.evaluate(a=>a.pause());
  }
  await page.locator('[data-type=all]').click();
  await page.locator('[data-open=keeper3]').first().click();
  await page.locator('[data-angle="2"]').click();
  assert((await page.locator('#stage .large').getAttribute('src')).endsWith('keeper3-2.jpg'));
  await page.keyboard.press('ArrowRight');
  assert((await page.locator('#details').innerText()).includes('meshy_rigging'));
  await page.locator('#previous').click();
  assert((await page.locator('#details').innerText()).includes('tripo_p2_image_to_3d'));
  await page.locator('#close').click();
  console.log('PASS filters, search, jump, modal keyboard navigation, video and 8 audio playbacks');
  const stats=await page.evaluate(async rows=>{
    const $=s=>document.querySelector(s);
    const result={cards:0,images:0,turntable:0,inputs:0};
    const check=(ok,error)=>{if(!ok)throw Error(error)};
    for(const j of rows) {
      const card=$('[data-job="'+j.id+'"]');
      const info=s=>card.querySelector(s);
      check(info('.download').getAttribute('href')===j.file,'Link '+j.file);
      check(card.closest('section').querySelector('h2').textContent===j.group,'Group '+j.name);
      check(info('.reason').textContent===j.reason && !!info('.picked')===j.picked,'Selection '+j.name);
      for(const img of card.querySelectorAll('img')) {
        img.loading='eager';await img.decode();
        const box=img.getBoundingClientRect();
        check(box.width>30&&box.height>30 && img.naturalWidth>0,'Thumbnail '+j.file);
      }
      info('.actions button').click();
      const details=$('#details'), all=details.textContent;
      for(const key of [j.id,j.model,j.prompt,j.use,j.price+' credit',j.reason,j.file,j.status])
        check(all.includes(key),j.file+' · missing '+key);
      const inputs=j.input?j.input.split(', ').map(i=>i.replace(/^higgsfield\//,'')):[];
      const links=[...details.querySelectorAll('dd a')].map(a=>a.getAttribute('href'));
      check(inputs.join('|')===links.join('|'),'Inputs '+j.name);
      result.inputs+=links.length;
      if(j.cat==='image'){await $('#stage img').decode();result.images++}
      if(j.cat==='3d'){
        const views=[...document.querySelectorAll('#stage [data-angle]')];
        check(views.length===(j.model==='meshy_rigging'?5:4),'Views '+j.name);
        for(const b of views){
          b.click();await $('#stage .large').decode();
          check($('#stage .large').src===b.querySelector('img').src,'View '+j.name);
          result.turntable++;
        }
      }
      $('#close').click();result.cards++;
    }
    return result;
  },jobs);
  console.log('PASS source records and all media',stats);
  for(const width of [320,360,390,520,620,621,730,741,765,800,900,901,1024,1061,1280]){
    await page.setViewportSize({width,height:720});
    const overflow=await page.evaluate(()=>{
      const bad=[...document.querySelectorAll('nav .inside, #categories, .filters, .title, .grouphead, article, .cards')].filter(el=>el.scrollWidth>el.clientWidth+2);
      if(document.documentElement.scrollWidth>innerWidth)bad.push(document.body);
      return bad.slice(0,4).map(el=>[el.className,el.scrollWidth,el.clientWidth]);
    });
    assert(!overflow.length,'Overflow at '+width+' '+JSON.stringify(overflow));
  }
  console.log('PASS 15 responsive widths from 320 to 1280 CSS px');
  assert.deepEqual(errors,[]);
  console.log('PASS no console errors or external requests');
}finally{
  await browser.close();
}
