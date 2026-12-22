// Run in game/ after the thumbnail tools. The deliverable opens from disk,
// with inline styles, data and script. Only its media use relative paths.
import { readFileSync, statSync, writeFileSync } from 'node:fs';
import { strict as assert } from 'node:assert';
import jobs from '../../records/selected.json' with {type:'json'};
import media from './media.json' with {type:'json'};
const dir='buildtools/gallery/', here='higgsfield/';
const read=f=>readFileSync(dir+f,'utf8');
const order=[
  'G-03','Pressure suit','Tug 9','Mission patch','Cockpit CRT','Tug video monitor',
  'Cockpit sticks','Cockpit controls','Dock A','Docking ring','Water pouch','Lock check',
  'Pressure frames','Wayfinding','Corridor lockers','Insulation','Handrails','Visor dust',
  'Transfer deck','Ceiling trays','Enamel lining','Avionics bays','Bay conduits',
  'Recorder','Recorder latch','Hatch 05','Release crank',
  'Hydroponic rack','Growing deck','Tomatoes','Basil','Tablet','Row signs',
  'Station spine','Solar panels','Habitat wheel','Collector mirror',
  'Daylight Earth','Night Earth','Aurora','Canopy struts','Wordmark'
];
const labels={
  glasswake:'Approach footage',irrigate:'Irrigation spray',track:'Track motor',nod:'Head servo',
  collar:'Collar impact',mitt:'Glove contact',spool:'Crank ratchet',isolator:'Latch release',breach:'Hatch motion',
  pelagic:'Ocean and clouds',sodium:'City lights',crown:'Auroral emission',prism:'Mirror coating',
  array:'Photovoltaic tiles',tread:'Floor tile',sill:'Ceiling panels',liner:'Wall panel',roverDeck:'Drainage tile',
  bus:'Cable trays',control:'Flight deck',cameraShell:'Window ribs',ident:'Title lettering',badge:'Tug insignia',
  inventory:'Drifting checklist',labels:'Station signage',flax:'Cargo wrap',gasket:'Safety paint',visor:'Glass texture',
  plants:'Crop labels',flux:'Foliage texture'
};
const requireFile=path=>{
  assert(/^[a-zA-Z0-9.\/-]+$/.test(path) && !path.includes('..'));
  const size=statSync(here+path).size;
  assert(size>0);
  return size;
};
assert.equal(new Set(order).size,order.length);
assert.equal(new Set(jobs.map(j=>j.id)).size,jobs.length);
assert.equal(new Set(jobs.map(j=>j.group)).size,order.length);
for(const j of jobs) {
  const rig=j.model==='meshy_rigging';
  assert(order.includes(j.group));
  j.title=labels[j.name] || (j.cat==='image'?'Turnaround sheet':rig?'Rigged model':'3D model');
  j.bytes=requireFile(j.file);
  j.inputs=j.input?j.input.split(', ').map(s=>s.replace(/^higgsfield\//,'')):[];
  for(const path of j.inputs) requireFile(path);
  if(j.cat==='3d') {
    j.views=['Three-quarter','Front','Side','Rear'];
    if(rig) j.views.push('Source rig');
    j.views.forEach((_,i)=>requireFile('thumbs/'+j.name+'-'+i+'.jpg'));
  } else if(j.cat==='image') {
    requireFile('thumbs/'+j.name+'.jpg');requireFile('thumbs/'+j.name+'-large.jpg');
  } else {
    assert(media[j.name].seconds>0);
    if(j.cat==='video') requireFile('thumbs/'+j.name+'.jpg');
    Object.assign(j,media[j.name]);
  }
}
const rank={image:0,'3d':1,video:2,audio:3};
jobs.sort((a,b)=>order.indexOf(a.group)-order.indexOf(b.group)||rank[a.cat]-rank[b.cat]);
const safe=data=>JSON.stringify(data).replaceAll('<','\\u003c');
const output=read('shell.html').replace('/* STYLES */',()=>read('style.css'))
  .replace('/* LOGIC */',()=>read('gallery.js')).replace('/* DATA */',()=>safe(jobs));
writeFileSync(here+'index.html',output);
console.log(jobs.length+' jobs · '+order.length+' assets · '+jobs.reduce((s,j)=>s+j.price,0)+' credits');
