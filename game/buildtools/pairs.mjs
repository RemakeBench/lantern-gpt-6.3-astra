// Run in game/ after completing both recorded playthroughs.
// node buildtools/pairs.mjs records/film records/final/burn screens
import { access, mkdir, writeFile } from 'node:fs/promises'
import { join, resolve } from 'node:path'
import sharp from 'sharp'

const [flight, burn, out] = process.argv.slice(2)
if (process.argv.length !== 5 || !flight || !burn || !out) {
  throw new Error('Usage: node buildtools/pairs.mjs <film-route captures> <burn captures> <output directory>')
}
const film = 'higgsfield/inputs'
if ([film, flight, burn].some(dir => resolve(dir) === resolve(out))) {
  throw new Error('Use a separate directory for the comparisons.')
}

// One original film still per beat. The extra views share their beat's still.
const beats = [
  ['0147', 'LANTERN-4 over Earth', '00-title',     'Title'],
  ['0407', 'Dock A',               '01-approach',  'Docking'],
  ['0673', 'Zero gravity',         '02-corridor',  'Corridor'],
  ['1120', 'Flight recorder',      '03-extracted', 'Avionics'],
  ['1261', 'Hatch 05',             '04-hatch',     'Hatch'],
  ['1463', 'G-03',                 '05-contact',   'Greenhouse'],
  ['1643', 'Earth at night',       '06-cupola',    'Cupola'],
  ['1910', 'Deorbit countdown',    '07-tablet',    'Tablet'],
  ['2157', 'Tow into sunrise',     '08-abort',     'Sunrise'],
]
function view(id, name, folder = flight) {
  const beat = id.slice(0, 2)
  const [frame, scene] = beats[Number(beat)]
  return {
    id, name, beat, frame, scene,
    still: join(film, 'orbit-' + frame + '.jpg'),
    capture: join(folder, id + '.png'),
  }
}
const route = beats.map(([, , id, name]) => view(id, name))
const alternate = view('08-burn', 'Alternate ending · Confirm deorbit (game only)', burn)
const extras = []
for (const shot of [
  view('02-rail', 'Handrail grip'),
  view('02-lock-check', 'Lock check'),
  view('04-seam', 'Light along the floor seam'),
  view('05-mist', 'Misting the racks'),
  view('06-beside', 'G-03 at the window'),
  view('08-credits', 'End credits'),
]) {
  try {
    await access(shot.capture)
    extras.push(shot)
  } catch (e) {
    if (e.code !== 'ENOENT') throw e
  }
}

const w = 1280, h = 720, bar = 66, gutter = 4
const width = 2 * w + gutter, height = h + bar
const shots = [...route, alternate, ...extras]
for (const { still, capture } of shots) {
  await access(still)
  const meta = await sharp(capture).metadata()
  if (meta.width !== w || meta.height !== h) {
    throw new Error(`Expected a ${w}×${h} gameplay capture at ${capture}, got ${meta.width}×${meta.height}.`)
  }
}

// Labels stay entirely above the two pictures. The game PNG goes in at 1:1.
function label(kind, number, title) {
  return Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${bar}">
    <rect width="${w}" height="${bar}" fill="#101820"/>
    <g font-family="monospace" font-size="25">
      <text x="24" y="41" fill="#b8c8d3">${kind}</text>
      <text x="115" y="41" fill="#f3c683">${number}</text>
      <text x="218" y="42" font-family="sans-serif" font-size="27" fill="#f0f3f4">${title}</text>
    </g></svg>`)
}
await mkdir(out, { recursive: true })
for (const { id, name, beat, frame, scene, still, capture } of shots) {
  const left = await sharp(still).resize(w, h, { fit: 'contain', background: 'black' }).png().toBuffer()
  await sharp({ create: { width, height, channels: 3, background: '#080c10' } })
    .composite([
      { input: label('FILM', frame, scene), left: 0, top: 0 },
      { input: label('GAME', beat, name), left: w + gutter, top: 0 },
      { input: left, left: 0, top: bar },
      { input: capture, left: w + gutter, top: bar },
    ])
    .removeAlpha().png({ compressionLevel: 4 }).toFile(join(out, id + '.png'))
  console.log(`${id}.png  ←  ${still}  +  ${capture}`)
}

function figure({ id, name, beat, frame, scene }) {
  return `<figure id="${id}">
    <a href="${id}.png" title="Open at full resolution">
      <img loading="${id === route[0].id ? 'eager' : 'lazy'}" width="${width}" height="${height}" src="${id}.png"
           alt="Film frame ${frame}, ${scene} on the left. Gameplay ${beat}, ${name} on the right.">
      <span class="caption"><span>orbit-${frame}.jpg &nbsp; + &nbsp; ${id}.png</span><span>Full size ↗</span></span>
    </a>
  </figure>`
}

const html = `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LANTERN · Film and gameplay</title>
<style>
:root{color-scheme:dark;--gold:#f3c683;--ink:#080c10;--line:#23313d;--soft:#a6b8c5;--mono:ui-monospace,Menlo,Consolas,monospace}
*{box-sizing:border-box}
body{max-width:${width + 96}px;margin:auto;padding:0 clamp(12px,3vw,48px) 5em;background:var(--ink);color:#eef1f4;font:16px/1.55 system-ui,sans-serif}
header,nav,.caption{display:flex;align-items:center;justify-content:space-between}
header{padding:2.4em 0 1.3em;flex-wrap:wrap;gap:1em}
h1,h2{margin:0;font-size:clamp(21px,2vw,34px);font-weight:430;letter-spacing:-.02em}
h1 span{display:block;color:var(--gold);font:14px/1.8 var(--mono);letter-spacing:.36em}
p{margin:.4em 0 0;color:var(--soft);font-size:14px}
nav{position:sticky;top:0;z-index:1;border-block:1px solid var(--line);background:var(--ink);font:clamp(12px,1vw,16px)/1.5 var(--mono)}
a{color:inherit;text-decoration:none;display:block}
nav a{padding:1em 0;white-space:nowrap}
nav b{color:var(--gold);font-weight:400}
nav a:hover,.caption span:last-child,a:hover .caption{color:var(--gold)}
a:focus-visible{outline:2px solid var(--gold);outline-offset:3px}
section{padding-top:clamp(20px,2.4vw,40px)}
section+section{border-top:1px solid var(--line)}
figure,section{scroll-margin-top:72px}
figure{margin:0 0 clamp(26px,3.5vw,60px)}
p+figure{margin-top:1.4em}
img{display:block;width:100%;height:auto;cursor:zoom-in}
.caption{margin-top:.75em;color:var(--soft);font:clamp(11px,.9vw,15px)/1.4 var(--mono)}
figure:target img{outline:1px solid var(--gold);outline-offset:3px}
@media(max-width:1100px){nav span{display:none}}
@media(max-width:500px){nav{font-size:11px}header{padding-top:1.5em}.caption{font-size:10px}}
</style>
</head>
<body>
<header id="top">
  <h1><span>LANTERN</span>Film and gameplay</h1>
  <p>Film on the left, game on the right. Open any pair for a full-size view.</p>
</header>
<nav aria-label="Jump to a comparison">
  ${route.map(({ id, beat, name }) => `<a href="#${id}" aria-label="${beat} ${name}"><b>${beat}</b><span> ${name}</span></a>`).join('\n  ')}
  <a href="#alternate">Alternate</a>
  ${extras.length ? '<a href="#extras">Extras</a>' : ''}
  <a href="#top" aria-label="Back to top">↑</a>
</nav>
<main>
<section aria-label="Film route">
  ${route.map(figure).join('\n  ')}
</section>
<section id="alternate">
  <h2>Alternate ending</h2>
  <p>Confirming deorbit leads to a game-only ending. The film’s sunrise shot appears here for contrast.</p>
  ${figure(alternate)}
</section>
${extras.length ? `<section id="extras">
  <h2>Additional views</h2>
  <p>These gameplay details share the film frame for their scene.</p>
  ${extras.map(figure).join('\n  ')}
</section>` : ''}
</main>
</body>
</html>
`
await writeFile(join(out, 'index.html'), html)
console.log(`${shots.length} comparisons · ${width}×${height} · ${join(out, 'index.html')}`)
