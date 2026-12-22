import jobs from '../../records/selected.json' with {type:'json'};
import { chromium } from 'playwright';
import { pathToFileURL } from 'node:url';
import { writeFileSync, mkdirSync } from 'node:fs';

const dir='buildtools/gallery/checks/';
mkdirSync(dir,{recursive:true});
const browser=await chromium.launch({channel:'chrome',headless:true});
try {
  const page=await browser.newPage({viewport:{width:1240,height:688},offline:true});
  const models=jobs.filter(j=>j.cat==='3d');
  for(let start=0;start<models.length;start+=10) {
    const block=models.slice(start,start+10);
    const cards=block.map(j=>'<article>'+[0,1,2,3].map(i=>'<img src="../../../higgsfield/thumbs/'+j.name+'-'+i+'.jpg" alt="'+j.name+'">').join('')+'</article>');
    writeFileSync(dir+'review.html','<!doctype html><meta charset=utf-8><style>body {margin:4px; background:#000; display:grid;grid-template-columns:1fr 1fr; gap:4px 12px} article{display:grid; grid-template-columns:repeat(4,1fr); justify-items:center}img{height:132px}</style>'+cards.join(''));
    await page.goto(pathToFileURL(dir+'review.html').href+'?'+start);
    await page.screenshot({path:dir+'models'+start+'.jpg',quality:92});
  }
} finally { await browser.close(); }
