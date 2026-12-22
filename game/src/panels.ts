import type { PanelPort, Preferences } from './channel'
import { padControls, padHint } from './commands'
import './panels.css'

type Page = 'home' | 'settings' | 'controls'
type Screen = 'menu' | 'paused' | 'fly' | 'title'

const checkpoints = [
  '', 'Dock A', 'Transfer corridor', 'Avionics', 'Hatch 05',
  'Greenhouse', 'Cupola', 'Tablet', 'Ending',
]

const identity = import.meta.env.BASE_URL+'cargo/ident.webp'
const wordmark = `
  <h1 aria-label="LANTERN" class="wordmark">
    <img src="${identity}" width="4096" height="512" alt="LANTERN" draggable="false">
  </h1>`

function button(label: string, action = label, extra = '') {
  return `<button type="button" data-action="${action}" aria-label="${label}">
    ${label}${extra ? `<small aria-hidden="true">${extra}</small>` : ''}
  </button>`
}

function menu(paused: boolean, port: PanelPort) {
  const saved = port.saved ? button('Continue','Continue',checkpoints[port.saved]) : ''
  const header = paused ?
    `<p class="cap">Tug 9 &nbsp;/&nbsp; ${checkpoints[port.vehicle.stage]}</p><h2>Paused</h2>` :
    `<p class="cap">Orbital recovery &nbsp;/&nbsp; Tug 9</p>
      ${wordmark}
      <p class="mission">Dock at LANTERN-4 and recover the flight recorder before the deorbit burn.</p>`
  return `${header}<nav class="menu" aria-label="${paused ? 'Paused' : 'Main menu'}">
    ${paused ? button('Resume') : button('Start') + saved}
    ${button('Settings')}${button('Controls')}
    ${paused ? button('Restart') + button('Main menu') : ''}
  </nav>`
}

const commands = [
  ['Mouse', 'Aim and look around'],
  ['W S', 'Thrust forward or back'],
  ['A D', 'Slide left or right'],
  ['Space / C', 'Rise or descend'],
  ['Q E', 'Roll left or right'],
  ['Shift', 'Brake to a stop'],
  ['X', 'Level and face forward'],
  ['F', 'Toggle suit lamp'],
  ['Left click', 'Push an item or release a latch'],
  ['Hold click', 'Grab a rail to refill suit gas'],
  ['Release', 'Push off along your sightline'],
  ['Drag', 'Pull the recorder or turn a crank'],
  ['Tab', 'Raise the tablet at the window'],
  ['← →', 'Choose a command'],
  ['Enter', 'Confirm the selection'],
  ['P / Esc', 'Pause'],
]
function commandRows(bindings: string[][]) {
  const rows = bindings.map(([keys,action])=>`<div><dt>${keys}</dt><dd>${action}</dd></div>`)
  return `<dl>${rows.slice(0,8).join('')}</dl><dl>${rows.slice(8).join('')}</dl>`
}

function controls() {
  return `<p class="cap">Tug 9 &nbsp;/&nbsp; Flight manual</p>
    <div class="control-heading">
      <h2>Controls</h2>
      <div class="devices" role="group" aria-label="Show controls for">
        <button type="button" data-action="Keyboard" aria-pressed="true">Keyboard + mouse</button>
        <button type="button" data-action="Gamepad" aria-pressed="false">Gamepad</button>
      </div>
    </div>
    <div class="commands" id="bindings">${commandRows(commands)}</div>
    <p class="note">Centre Dock A and brake in the last 4 metres. Touch down at 0.30 m/s or less.</p>
    ${button('Back')}`
}

function settings() {
  function range(key: keyof Preferences, name: string, min: number, max: number, step: number) {
    return `<div class="pref">
      <label for="${key}">${name}</label>
      <input type="range" id="${key}" min="${min}" max="${max}" step="${step}">
      <output for="${key}" id="${key}-value"></output>
    </div>`
  }
  return `<p class="cap">Tug 9 &nbsp;/&nbsp; Configuration</p><h2>Settings</h2>
    <div class="pref">
      <label for="quality">Quality</label>
      <select id="quality">
        <option value="low">Low</option><option value="medium">Medium</option><option value="high">High</option>
      </select>
    </div>
    ${range('sound','Volume',0,1,.01)}
    ${range('fov','Field of view',48,84,1)}
    ${range('sensitivity','Sensitivity',.25,2.5,.05)}
    <div class="pref"><label for="invert">Invert Y</label><input type="checkbox" id="invert"></div>
    ${button('Back')}`
}

const headsUp = `
  <div class="hud" aria-hidden="true">
    <div id="gas"><span id="charge"></span><i></i><span id="lamp">Lamp</span></div>
    <div id="reticle"></div>
  </div>
  <div id="guide" hidden><span id="verb" role="status"></span></div>`

function hint(node: HTMLElement, text: string) {
  node.replaceChildren()
  const parts = text.split(/((?<!Dock )\b(?:[WASDCQEXFBY]|Shift|Space|Tab|Enter|LB|RB|LT|RT|View|D-pad|[Ll]eft stick|[Rr]ight stick)\b|[←→↑↓])/g)
  for (const [index,word] of parts.entries()) {
    if (!word) continue
    if (index % 2) {
      const key = document.createElement('kbd')
      key.textContent = word
      node.append(key)
    } else node.append(word)
  }
}

export function createPanels(port: PanelPort): () => void {
  const panel = document.querySelector<HTMLElement>('#panel')!
  const find = <T extends HTMLElement = HTMLElement>(id: string) => panel.querySelector<T>('#'+id)!
  let previous: Screen | '' = '', page: Page = 'home'
  let lastPage: Page | '' = ''
  let checkpoint = -1, lastHint = '', lastGas = -1, lastFocus = '', lastProblem = ''
  let ready = false
  let hud: { gas:HTMLElement, charge:HTMLElement, lamp:HTMLElement, reticle:HTMLElement,
    verb:HTMLElement, guide:HTMLElement } | undefined

  function renderSettings() {
    const opts = port.options
    for (const key of ['sound','sensitivity','fov'] as const) {
      const slider = find<HTMLInputElement>(key)
      if (slider.valueAsNumber !== opts[key]) slider.valueAsNumber = opts[key]
      const value = key==='sound' ? Math.round(opts[key]*100)+'%' :
        key==='sensitivity' ? opts[key].toFixed(2)+'×' : opts[key]+'°'
      find<HTMLOutputElement>(key+'-value').value = value
    }
    find<HTMLInputElement>('invert').checked = opts.invert
    find<HTMLSelectElement>('quality').value = opts.quality
  }

  // Navigation stays in the same overlay in flight and at the title. Only
  // rebuild at page boundaries, so a slider retains pointer and keyboard focus.
  function draw(screen: Screen) {
    panel.className = screen+' '+page
    lastProblem = lastHint = lastFocus = ''
    lastGas = -1
    hud = undefined
    if (screen==='fly') {
      panel.innerHTML = headsUp
      hud = {gas:find('gas'), charge:find('charge'), lamp:find('lamp'),
        reticle:find('reticle'), guide:find('guide'), verb:find('verb')}
    } else if (screen==='title') {
      panel.innerHTML = `<div class="signoff">${wordmark}<p>made in C++ and Three.js</p></div>
        <nav class="endnav" hidden>${button('Restart')}${button('Main menu')}</nav>`
    } else {
      const body = page==='controls' ? controls() : page==='settings' ? settings() : menu(screen==='paused',port)
      panel.innerHTML = `<div class="sheet"><div class="inner">${body}<p role="alert" id="problem" hidden></p></div></div>`
      if (page==='settings') renderSettings()
    }
  }

  function refresh() {
    if (!ready) {
      if (document.getElementById('splash')) return
      ready = true
    }
    const f = port.vehicle
    const screen: Screen = f.credits ? 'title' : !port.active ? 'menu' : port.paused ? 'paused' : 'fly'
    if (screen!==previous) page = 'home'
    if (previous!==screen || page!==lastPage || checkpoint!==port.saved && screen==='menu') {
      draw(screen)
      previous = screen
      lastPage = page
      checkpoint = port.saved
    }
    if (screen==='title') {
      const nav = panel.querySelector<HTMLElement>('.endnav')!
      if (f.ending>=1 && nav.hidden) nav.hidden = false
    } else if (hud) {
      const inside = f.stage>=2 && f.stage<=6
      const gas = inside ? Math.round(f.fuel*100) : -2
      if (gas !== lastGas) {
        hud.gas.hidden = !inside
        hud.gas.classList.toggle('low',gas<18)
        hud.charge.textContent = 'Gas '+gas+'%'
        hud.gas.style.setProperty('--charge',gas+'%')
        lastGas = gas
      }
      hud.lamp.hidden = !f.lamp
      const focus = !inside ? 'off' : f.held ? 'grip' : f.target && f.target!=='rail' ? 'target' : 'idle'
      if (focus!==lastFocus) {
        hud.reticle.className = focus
        lastFocus = focus
      }
      const guide = port.problem || padHint(f.hint)
      if (guide !== lastHint) {
        hint(hud.verb,guide)
        hud.guide.hidden = !guide
        lastHint = guide
      }
      hud.guide.classList.toggle('alert',!!f.warning)
    } else if (lastProblem!==port.problem) {
      const warning = find('problem')
      warning.textContent = port.problem
      warning.hidden = !port.problem
      lastProblem = port.problem
    }
  }

  panel.addEventListener('input',event=>{
    const input = event.target
    if (input instanceof HTMLSelectElement) port.change({quality:input.value as Preferences['quality']})
    else if (input instanceof HTMLInputElement) {
      if (input.id==='invert') port.change({invert:input.checked})
      else port.change({[input.id]:input.valueAsNumber})
    }
    if (page==='settings') renderSettings()
  })
  panel.addEventListener('click',event=>{
    if (!(event.target instanceof Element)) return
    const action = event.target.closest('button')?.dataset.action
    switch (action) {
      case 'Start': case 'Restart': port.engage(false); break
      case 'Continue': port.engage(true); break
      case 'Resume': port.resume(); break
      case 'Main menu': port.leave(); break
      case 'Settings': page = 'settings'; break
      case 'Controls': page = 'controls'; break
      case 'Keyboard': case 'Gamepad':
        for (const device of panel.querySelectorAll<HTMLButtonElement>('.devices button')) {
          device.setAttribute('aria-pressed', String(device.dataset.action === action))
        }
        find('bindings').innerHTML = commandRows(action === 'Gamepad' ? padControls : commands)
        return
      case 'Back': page = 'home'; break
      default: return
    }
    refresh()
    if (event.detail===0) panel.querySelector<HTMLElement>('button,select')?.focus()
  })
  refresh()
  return refresh
}
