'use strict';
const $=selector=>document.querySelector(selector);
const text=v=>String(v).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const icons={
  play:'M6 4 19 12 6 20Z',
  search:'M20.5 20.5 16 16 M18 10.5A7.5 7.5 0 1 1 3 10.5A7.5 7.5 0 1 1 18 10.5Z',
  expand:'M15 4 H20 V9 M4 15V20H9 M20 4 14 10 M4 20 10 14',
  download:'M12 3V15M7 10 12 15 17 10 M4 16V20H20V16',
  check:'M4 13 9.5 18 20 6',
  prev:'M15 5 8 12 15 19',next:'M9 5 16 12 9 19',
  close:'M5 5 19 19M19 5 5 19',down:'M5 9 12 16 19 9'
};
const icon=name=>`<svg aria-hidden="true" viewBox="0 0 24 24" fill="${name==='play'?'currentColor':'none'}" stroke="currentColor" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round"><path d="${icons[name]}"/></svg>`;
const model={
  nano_banana_3:'Nano Banana 3',seedance_2_6:'Seedance 2.6',mirelo_text_to_audio:'Mirelo',
  tripo_p2_image_to_3d:'Tripo P2',meshy_rigging:'Meshy Rigging'
};
const cats={all:'All',image:'Images','3d':'Models',video:'Video',audio:'Audio'};
const groups=[...new Set(jobs.map(j=>j.group))];
const groupIndex=group=>String(groups.indexOf(group)+1).padStart(2,'0');
const price=list=>list.reduce((s,j)=>s+j.price,0);
const credits=value=>value+(value===1?' credit':' credits');
const duration=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0');
const size=n=>n>=1048576?(n/1048576).toFixed(1)+' MB':Math.round(n/1024)+' KB';
const count=(n,label)=>n+' '+label+(n===1?'':'s');
const picked=j=>j.picked?`<span class="picked">${icon('check')}Selected</span>`:'<span>Alternate</span>';
const poster=(j,index)=>`thumbs/${j.name}${index===undefined?'':'-'+index}.jpg`;
const summary=list=>`${count(new Set(list.map(j=>j.group)).size,'asset')} · ${count(list.length,'job')} · ${credits(price(list))}`;
const video=jobs.find(j=>j.cat==='video');
const lookup=new Map(jobs.map(j=>[j.name,j]));
const fields=new Map(jobs.map(j=>[j.name,
  [j.group,j.title,j.use,j.reason,j.id,j.model,model[j.model],j.file,j.input,j.prompt,j.status,j.cat,j.time,
  j.cat==='3d'?'model glb turntable':'',j.cat==='audio'?'sound effect foley':''].join(' ').toLowerCase()
]));
const inspector=$('#inspector'), gallery=$('#gallery'), find=$('#find'), jump=$('#jump');
let type='all', visible=jobs, sequence=[], current=0;
$('#totals').innerHTML=summary(jobs).split(' · ').map(s=>`<span>${s.replace(/^[\d.]+/,'<b>$&</b>')}</span>`).join('<i></i>');
$('#categories').innerHTML=Object.entries(cats).map(([c,title])=>
  `<button data-type="${c}">${title}<span>${c==='all'?jobs.length:jobs.filter(j=>j.cat===c).length}</span></button>`
).join('');
$('#preview').innerHTML=`${icon('play')}Play approach <span>${duration(video.seconds)}</span>`;
$('.loupe').innerHTML=icon('search');
$('.jump').insertAdjacentHTML('beforeend',icon('down'));
$('#previous').innerHTML=icon('prev');
$('#next').innerHTML=icon('next');
$('#close').innerHTML=icon('close');

function sound(j) {
  const bars=j.bars.map((n,i)=>{
    const y=Math.max(1,n*.49);
    return `M${i*3+1.5},${50-y}v${2*y}`;
  }).join('');
  return `<div class="audio media">
    <svg aria-hidden="true" class="wave" viewBox="0 0 384 100" preserveAspectRatio="none">
      <path fill="none" stroke="currentColor" stroke-width="1.5" d="${bars}"/>
    </svg>
    <audio controls preload="metadata" aria-label="${text(j.title)}" src="${j.file}"></audio>
  </div>`;
}
function clip(j) {
  return `<video controls playsinline preload="metadata" poster="${poster(j)}" aria-label="${j.title}" src="${j.file}"></video>`;
}
function media(j) {
  if(j.cat==='audio')return sound(j);
  if(j.cat==='video')return `<div class="media">${clip(j)}</div>`;
  if(j.cat==='3d'){
    const rig=j.views.length===5;
    const button=i=>`<button data-open="${j.name}" data-view="${i}" title="${j.views[i]}">
      <img loading="lazy" alt="${text(j.group)} · ${j.views[i]}" src="${poster(j,i)}">
    </button>`;
    return `<div class="media turntable">${button(rig?4:0)}
      <div class="rail">${(rig?[0,1,2,3]:[1,2,3]).map(button).join('')}</div></div>`;
  }
  const framing=j.title==='Turnaround sheet'?'sheet':
    ['ident','badge','inventory','labels','plants','crown','visor'].includes(j.name)?'single full':'single';
  return `<button data-open="${j.name}" class="media ${framing}">
    <img loading="lazy" alt="${text(j.group)} · ${text(j.title)}" src="${poster(j)}">
    <span class="expand">${icon('expand')}</span></button>`;
}
function download(j,full=false) {
  return `<a class="download" href="${j.file}" download title="Download ${j.file} · ${size(j.bytes)}" aria-label="Download original ${j.file}">
    ${icon('download')}${full?'Download '+j.file+' · '+size(j.bytes):j.file.split('.').pop().toUpperCase()}</a>`;
}
function card(j){
  return `<article class="job" data-job="${j.id}">
    ${media(j)}
    <div class="copy">
      <div class="title"><button data-open="${j.name}">${text(j.title)}</button>${picked(j)}</div>
      <div class="model">${text(model[j.model])} <i></i> ${credits(j.price)}</div>
      <p class="reason">${text(j.reason)}</p>
      <div class="actions"><button data-open="${j.name}" aria-label="Job details for ${j.file}">Job details ${icon('next')}</button>${download(j)}</div>
    </div>
  </article>`;
}
// Build the full contact sheet once. Filtering preserves media playback state
// and avoids repeatedly reloading the underlying thumbnail files from disk.
gallery.innerHTML=groups.map(name=>{
  const list=jobs.filter(j=>j.group===name), index=groupIndex(name);
  return `<section id="asset-${index}" class="group" aria-label="${text(name)}">
    <div class="grouphead"><span class="number">${index}</span><h2>${text(name)}</h2>
      <span class="rule"></span><span class="amount"></span></div>
    <div class="cards">${list.map(card).join('')}</div>
  </section>`;
}).join('');
const cards=[...gallery.querySelectorAll('article')];
function pause(except) {
  document.querySelectorAll('audio,video').forEach(el=>{if(el!==except&&!el.paused)el.pause()});
}
document.addEventListener('play',ev=>pause(ev.target),true);
function filter(restore=false) {
  const scrolled=restore && $('#filters').getBoundingClientRect().top<=1;
  const query=find.value.trim().toLowerCase().split(/\s+/);
  visible=jobs.filter((j,i)=>{
    const show=(type==='all'||j.cat===type)&&query.every(word=>fields.get(j.name).includes(word));
    cards[i].hidden=!show;
    if(!show)cards[i].querySelector('audio,video')?.pause();
    return show;
  });
  let options='<option value="">Jump to asset</option>';
  for(const name of groups) {
    const list=visible.filter(j=>j.group===name), index=groupIndex(name), group=$('#asset-'+index);
    group.hidden=!list.length;
    if(!list.length)continue;
    group.style.setProperty('--columns',Math.min(3,list.length));
    group.dataset.count=Math.min(3,list.length);
    group.querySelector('.amount').textContent=list.length>1?count(list.length,'job')+' · '+credits(price(list)):credits(price(list));
    options+=`<option value="${index}">${index} · ${text(name)}</option>`;
  }
  gallery.classList.toggle('solo',visible.length===1);
  jump.innerHTML=options;
  jump.disabled=visible.length===0;
  document.querySelectorAll('[data-type]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.type===type));
  $('#summary').hidden=type==='all'&&!find.value.trim();
  $('#matches').textContent=visible.length?summary(visible):'No matching jobs. Try a filename or a shorter search.';
  if(scrolled)
    window.scrollTo(0,$('#top').offsetHeight);
}
function reset() {type='all';find.value='';filter(true)}
$('#reset').onclick=reset;
find.oninput=()=>filter(true);
$('#categories').onclick=ev=>{
  const button=ev.target.closest('button');
  if(button){type=button.dataset.type;filter(true)}
};
jump.onchange=()=>{
  if(!jump.value)return;
  const target=$('#asset-'+jump.value);
  target.scrollIntoView({block:'start'});
  jump.value='';
};
filter();

function fieldsFor(j) {
  const inputs=j.inputs.length?j.inputs.map(f=>
    `<a href="${f}" ${f.endsWith('.glb')?'download':'target="_blank" rel="noopener"'}>${text(f)}</a>`
  ).join(''):'Text only';
  const prompt=j.prompt || (j.model==='meshy_rigging'
    ? 'No text prompt. The input was a 3D model with the idle action requested.'
    : 'No text prompt. Tripo P2 used the input image directly.');
  return `<div class="kicker">${text(j.title)}${picked(j)}</div>
    <h3 id="jobTitle">${text(j.group)}</h3>
    <p class="reason">${text(j.reason)}</p>
    ${download(j,true)}
    <dl>
      <dt>Use</dt><dd>${text(j.use)}</dd>
      <dt>Model and price</dt><dd>${text(model[j.model])} · ${credits(j.price)}<code>${text(j.model)}</code></dd>
      <dt>Job ID</dt><dd><code>${j.id}</code></dd>
      <dt>Submitted</dt><dd>${text(j.time.replace('T',' ').replace('Z',' UTC'))} · ${text(j.status)}</dd>
      <dt>Input</dt><dd>${inputs}</dd>
      <dt>Prompt</dt><dd class="prompt">${text(prompt)}</dd>
    </dl>`;
}
function inspect(index,view=0) {
  pause();
  current=index;
  const j=sequence[index], stage=$('#stage');
  $('#counter').textContent=`${index+1} / ${sequence.length}`;
  $('#previous').disabled=index===0;
  $('#next').disabled=index===sequence.length-1;
  if(j.cat==='audio')stage.innerHTML=sound(j);
  if(j.cat==='video')stage.innerHTML=clip(j);
  if(j.cat==='image')stage.innerHTML=`<img class="large" src="${poster(j,'large')}" alt="${text(j.group)}">`;
  if(j.cat==='3d') {
    stage.innerHTML=`<img class="large" alt="">
      <div role="group" aria-label="Turntable views" class="viewlist">
        ${j.views.map((label,i)=>`<button data-angle="${i}"><img src="${poster(j,i)}" alt="">${label}</button>`).join('')}
      </div>`;
    const setAngle=n=>{
      const img=stage.querySelector('.large');
      img.src=poster(j,n);
      img.alt=j.group+' · '+j.views[n];
      stage.querySelectorAll('[data-angle]').forEach((button,i)=>{
        button.setAttribute('aria-pressed',i===n);
        button.onclick=()=>setAngle(i);
      });
    };
    setAngle(view);
  }
  $('#details').innerHTML=fieldsFor(j);
  if(!inspector.open)inspector.showModal();
  $('.inspection').scrollTop=0;
  $('#details').scrollTop=0;
}
gallery.onclick=ev=>{
  const button=ev.target.closest('[data-open]');
  if(!button)return;
  sequence=visible;
  inspect(sequence.indexOf(lookup.get(button.dataset.open)),Number(button.dataset.view||0));
};
$('#preview').onclick=()=>{
  sequence=jobs;
  inspect(sequence.indexOf(video));
  $('#stage video').play().catch(()=>{});
};
$('#previous').onclick=()=>inspect(current-1);
$('#next').onclick=()=>inspect(current+1);
$('#close').onclick=()=>inspector.close();
inspector.onclose=()=>{if(inspector.open)return;$('#stage').replaceChildren();$('#details').replaceChildren()};
inspector.onclick=ev=>{
  if(ev.target!==inspector)return;
  const r=inspector.getBoundingClientRect();
  if(ev.clientX<r.left||ev.clientX>r.right||ev.clientY<r.top||ev.clientY>r.bottom)inspector.close();
};
document.addEventListener('keydown',ev=>{
  if(ev.metaKey||ev.ctrlKey||ev.altKey)return;
  if(inspector.open) {
    if(ev.target.matches('audio, video'))return;
    if(ev.key==='ArrowRight'&&current+1<sequence.length)inspect(current+1);
    if(ev.key==='ArrowLeft'&&current>0)inspect(current-1);
  } else if(ev.key==='/'&&ev.target!==find) {
    ev.preventDefault();find.focus();find.select();
  } else if(ev.key==='Escape'&&ev.target===find) {
    find.value='';find.blur();filter(true);
  }
});
