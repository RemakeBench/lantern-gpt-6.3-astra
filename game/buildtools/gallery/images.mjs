// Generate small web thumbnails of the original production sheets. Each
// invocation handles at most 10 source images to keep local work brief.
import sharp from 'sharp';
import { mkdirSync } from 'node:fs';
import jobs from '../../records/selected.json' with {type:'json'};

sharp.concurrency(2);
sharp.cache(false);
const start=Number(process.argv[2] || 0);
const items=jobs.filter(j=>j.cat==='image').slice(start,start+10);
mkdirSync('higgsfield/thumbs',{recursive:true});
for (const item of items) {
  const img=sharp('higgsfield/'+item.file,{sequentialRead:true});
  const source='higgsfield/thumbs/'+item.name;
  await img.resize(1640,960,{fit:'inside',withoutEnlargement:true})
    .flatten({background:'#141d22'}).jpeg({quality:90}).toFile(source+'-large.jpg');
  await sharp(source+'-large.jpg').resize(844,520,{fit:'inside'})
    .jpeg({quality:88}).toFile(source+'.jpg');
  console.log(item.name);
}
