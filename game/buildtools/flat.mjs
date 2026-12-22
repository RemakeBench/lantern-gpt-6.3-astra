/**
 * Prepare supplied Nano Banana PNGs for Three. No scene, GPU or renderer is opened.
 * From game/ run node buildtools/flat.mjs orbit, then cabin, marks, detail, report.
 * A single ID can replace a batch name for a targeted retry.
 */
import {readFile,writeFile,mkdir,stat,rename} from 'node:fs/promises'
import {strict as check} from 'node:assert'
import sharp from 'sharp'

sharp.concurrency(1)
sharp.cache(false)
const parts={
  orbit:['pelagic','sodium','prism','crown','array'],
  cabin:['cameraShell','control','liner','sill','tread','bus','roverDeck'],
  marks:['inventory','labels','plants','badge','ident'],
  detail:['flax','gasket','visor','flux']
}
// Width, lossy WebP quality. Zero selects lossless encoding.
const recipes={
  pelagic:[4096,89],sodium:[4096,91],prism:[2048,88],crown:[2048,96],array:[2048,89],
  cameraShell:[2048,87],control:[2048,92],liner:[2048,86],sill:[2048,88],tread:[1024,86],
  bus:[2048,87],roverDeck:[2048,86],inventory:[1152,93],labels:[2048,94],plants:[2048,94],
  badge:[1024,94],ident:[4096,0],flax:[1024,90],gasket:[1024,89],visor:[2048,0],flux:[2048,88]
}
const signs={
  labels:['DOCK A','STORES','PUMP BAY','AVIONICS','HATCH 05','HORTICULTURE','CUPOLA','EGRESS'],
  plants:['GENOVESE BASIL','CHERRY TOMATO','LITTLE GEM','CHARD','SWEET PEPPER','ROMA TOMATO','MINT','DWARF PEA']
}
// Measured changes in average scanline luminance, adjusted at dark separators.
const cuts={
  labels:[0,514,1027,1540,2052,2564,3077,3589,4096],
  plants:[0,515,1027,1539,2051,2563,3075,3587,4096]
}
const dir='studio/payload/',meta='studio/flat/'
await Promise.all([mkdir(dir,{recursive:true}),mkdir(meta,{recursive:true})])

function bytesToImage(raw,width,height,channels){
  return sharp(raw,{raw:{width,height,channels}})
}
async function atlas(path,id,width){
  const {data,info}=await sharp(path).removeAlpha().raw().toBuffer({resolveWithObject:true})
  check.deepEqual([info.width,info.height,info.channels],[4096,4096,3])
  const rows=[]
  for(let i=0;i<8;i++){
    const y0=cuts[id][i],y1=cuts[id][i+1]
    const bytes=data.subarray(y0*4096*3,y1*4096*3)
    rows.push(await bytesToImage(bytes,4096,y1-y0,3).resize(width,width/8,{fit:'fill'}).raw().toBuffer())
  }
  return bytesToImage(Buffer.concat(rows),width,width,3)
}
async function title(path){
  // Active ink bounds on the 4992 x 3328 source are x=464..4514, y=1423..1907.
  const w=4096,h=512
  const alpha=await sharp(path).extract({left:441,top:1409,width:w,height:h}).greyscale().raw().toBuffer()
  check.equal(alpha.length,w*h)
  const rgba=Buffer.alloc(w*h*4,255)
  for(let i=0;i<alpha.length;i++)rgba[4*i+3]=alpha[i]
  return bytesToImage(rgba,w,h,4)
}
async function badge(path,width){
  // The embroidered outer edge is slightly off center on its original black field.
  const rgba=await sharp(path).extract({left:208,top:211,width:3680,height:3680})
    .resize(width,width).ensureAlpha().raw().toBuffer()
  const radius=1831/3680*width
  for(let y=0;y<width;y++)for(let x=0;x<width;x++){
    const d=Math.hypot(x+.5-width/2,y+.5-width/2)
    rgba[(y*width+x)*4+3]=Math.round(255*Math.min(1,Math.max(0,radius+.5-d)))
  }
  return bytesToImage(rgba,width,width,4)
}
async function convert(id){
  const [width,quality]=recipes[id]
  const path='higgsfield/'+id+'.png',dest=dir+id+'.webp'
  const src=await sharp(path).metadata()
  let image
  if(id==='ident')image=await title(path)
  else if(id==='badge')image=await badge(path,width)
  else if(signs[id])image=await atlas(path,id,width)
  else image=sharp(path).resize({width,withoutEnlargement:true,kernel:'lanczos3'})
  const encoded=await image.webp(quality
    ? {quality,effort:4,smartSubsample:true,alphaQuality:100}
    : {lossless:true,effort:3}).toBuffer()
  const info=await sharp(encoded).metadata()
  const transparent=id==='ident'||id==='badge'
  check.equal(info.format,'webp')
  check.equal(info.width,width)
  check.equal(info.hasAlpha,transparent)
  const details={
    id,source:path,sourceBytes:(await stat(path)).size,sourceSize:[src.width,src.height],
    path:dest,width:info.width,height:info.height,quality:quality||'lossless',alpha:transparent,bytes:encoded.length
  }
  if(signs[id]){
    const pad=2/width
    details.rows=signs[id].map((text,i)=>({
      i,text,sourcePixels:[cuts[id][i],cuts[id][i+1]],v:[(7-i)/8,(8-i)/8],
      offset:[pad,(7-i)/8+pad],repeat:[1-2*pad,.125-2*pad]
    }))
  }
  await writeFile(dest+'.tmp',encoded)
  await rename(dest+'.tmp',dest)
  await writeFile(meta+id+'.json',JSON.stringify(details,null,2)+'\n')
  console.log(id,info.width+'x'+info.height,encoded.length,transparent?'RGBA':'RGB')
}
async function report(){
  const assets={}
  const mb=n=>(n/1e6).toFixed(2)
  let bytes=0,sourceBytes=0
  for(const id of Object.keys(recipes)){
    const d=JSON.parse(await readFile(meta+id+'.json','utf8'))
    const buffer=await readFile(d.path)
    check.equal(buffer.length,d.bytes)
    const {data,info}=await sharp(buffer).raw().toBuffer({resolveWithObject:true})
    check.deepEqual([info.width,info.height,info.channels],[d.width,d.height,d.alpha?4:3])
    if(id==='ident'){
      const original=await sharp(d.source).extract({left:441,top:1409,width:4096,height:512}).greyscale().raw().toBuffer()
      for(let i=0;i<original.length;i++){
        check.equal(data[i*4+3],original[i])
        if(original[i])check(data[i*4]===255&&data[i*4+1]===255&&data[i*4+2]===255)
      }
    }
    if(id==='badge'){
      check.equal(data[3],0)
      check.equal(data[(d.height/2*d.width+d.width/2)*4+3],255)
    }
    assets[id]=d
    bytes+=d.bytes
    sourceBytes+=d.sourceBytes
  }
  console.log(Object.keys(assets).length,'maps',bytes,'bytes')
  await writeFile('studio/flat.json',JSON.stringify(assets,null,2)+'\n')
  const lines=[
    '# Flat art',
    '',
    'These '+Object.keys(assets).length+' WebP files occupy **'+mb(bytes)+' MB** ('+bytes.toLocaleString('en-US')+' bytes) from '+mb(sourceBytes)+' MB of source PNGs. Each decoded successfully in Sharp. All maps retain their original top-to-bottom order and sRGB color encoding.',
    '',
    '| WebP | Pixels | MB | Quality | Alpha |',
    '|---|---:|---:|---:|---|',
    ...Object.values(assets).map(d=>'| ['+d.id+'](payload/'+d.id+'.webp) | '+d.width+' × '+d.height+' | '+mb(d.bytes)+' | '+d.quality+' | '+(d.alpha?'yes':'no')+' |'),
    '',
    'The title is a centered crop of the original wordmark. Its grayscale values are the alpha channel, with white text color. A byte comparison checked every alpha value against the crop. The badge uses a circular mask inside the stitched rim. The visor and aurora retain their black fields for additive composition.',
    '',
    '## Sign rows',
    '',
    'Both atlases preserve all eight signs. The converter isolates the rows at measured source boundaries and fits each complete strip to 2048 × 256 pixels. Row 0 is the top of each image. The V ranges below use the default Three.js TextureLoader setting flipY = true. U spans 0 to 1. With flipY disabled, use V from i/8 to (i+1)/8.',
    '',
    '| i | Labels | Plants | V min | V max |',
    '|---:|---|---|---:|---:|',
    ...assets.labels.rows.map(({i,text,v})=>'| '+i+' | '+text+' | '+assets.plants.rows[i].text+' | '+v[0].toFixed(3)+' | '+v[1].toFixed(3)+' |'),
    '',
    'For two pixels of bleed protection, use the per-row offset and repeat values in [flat.json](flat.json). Equivalent Three.js settings for a separate texture view of row i are',
    '',
    '~~~ts',
    'const pad = 2 / 2048',
    'view.offset.set(pad, (7 - i) / 8 + pad)',
    'view.repeat.set(1 - 2 * pad, 1 / 8 - 2 * pad)',
    '~~~',
    '',
    '## Reproduction',
    '',
    'Run the batches separately from the game directory after installing the locked dependencies.',
    '',
    '~~~sh',
    ...[...Object.keys(parts),'report'].map(batch=>'node buildtools/flat.mjs '+batch),
    '~~~',''
  ]
  await writeFile('studio/FLAT.md',lines.join('\n'))
}
const arg=process.argv[2]
if(arg==='report')await report()
else if(Object.hasOwn(parts,arg))for(const id of parts[arg])await convert(id)
else if(Object.hasOwn(recipes,arg))await convert(arg)
else throw Error('Choose orbit, cabin, marks, detail, report or a surface ID')
