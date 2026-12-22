import type { Preferences } from './channel'
import type { Controls } from './dynamics'
import { connectedPads, deltas, idlePad, readPad } from './controller/pad'
import { controllerText } from './controller/guide'
export { padControls } from './controller/guide'

let usingPad = false
let lastHint = '', converted = ''
export function padHint(keyboardHint: string): string {
  if (!usingPad) return keyboardHint
  if (keyboardHint !== lastHint) {
    lastHint = keyboardHint
    converted = controllerText(keyboardHint)
  }
  return converted
}

const bindings = new Set([
  'KeyW', 'KeyA', 'KeyS', 'KeyD', 'Space', 'KeyC', 'ControlLeft', 'ControlRight',
  'KeyQ', 'KeyE', 'KeyX', 'ShiftLeft', 'ShiftRight', 'KeyF', 'Tab',
  'ArrowLeft', 'ArrowRight', 'Enter',
])

export function createCommands(canvas: HTMLCanvasElement, options: Preferences, pauseKey: () => void) {
  const locked = () => document.pointerLockElement === canvas
  const manual = new Set<string>()
  let pad = idlePad
  let lastPoll = performance.now()
  const held = new Set<string>()
  let pressed = new Set<string>()
  let released = new Set<string>()
  let x = 0, y = 0

  function clear() {
    manual.clear()
    // Don't immediately pause again if Menu stays down through Resume.
    pad = pad.menu ? { ...idlePad, menu: true } : idlePad
    usingPad = false
    lastPoll = performance.now()
    held.clear()
    pressed.clear()
    released.clear()
    x = y = 0
  }

  function set(key: string, down: boolean) {
    if (down) {
      if (!held.has(key)) pressed.add(key)
      held.add(key)
    } else if (held.delete(key)) {
      released.add(key)
    }
  }

  function manualKey(code: string, down: boolean) {
    if (down) {
      usingPad = false
      manual.add(code)
    } else manual.delete(code)
    set(code, down || pad.keys.has(code))
  }

  function keyboard(event: KeyboardEvent) {
    const down = event.type === 'keydown'
    const code = event.code === 'NumpadEnter' ? 'Enter' : event.code
    if (code === 'KeyP') {
      if (locked()) event.preventDefault()
      else if (event.metaKey || event.ctrlKey || event.altKey ||
               (event.target instanceof Element && event.target.closest('input,select,textarea,[contenteditable]'))) return
      if (down && !event.repeat) pauseKey()
      return
    }
    if (!locked() || !bindings.has(code)) return
    event.preventDefault()
    if (!event.repeat) manualKey(code, down)
  }

  function primary(event: MouseEvent) {
    if (!locked() || event.button !== 0) return
    event.preventDefault()
    manualKey('Primary', event.type === 'mousedown')
  }

  document.addEventListener('keydown', keyboard)
  document.addEventListener('keyup', keyboard)
  document.addEventListener('mousedown', primary)
  document.addEventListener('mouseup', primary)
  document.addEventListener('mousemove', event => {
    if (!locked()) return
    if (event.movementX || event.movementY) usingPad = false
    x += event.movementX
    y += event.movementY
  })
  document.addEventListener('contextmenu', event => {
    if (locked()) event.preventDefault()
  })
  document.addEventListener('pointerlockchange', clear)
  window.addEventListener('blur', clear)

  function poll(dt?: number): Controls {
    const now = performance.now()
    const seconds = dt ?? (now - lastPoll) / 1000
    lastPoll = now
    if (locked()) {
      const input = readPad(connectedPads(), pad, manual)
      pad = input.state
      if (pad === idlePad) usingPad = false
      else if (pad.x || pad.y || input.pressed.length || input.pause) usingPad = true
      for (const key of input.released) set(key, false)
      for (const key of input.pressed) set(key, true)
      if (input.pause) pauseKey()
    }
    // Keep both edges even for a keyboard/mouse tap shorter than a frame.
    const sample = {
      held: new Set(held), pressed, released,
      ...deltas(x, y, pad, seconds, options.sensitivity, options.invert),
    }
    pressed = new Set()
    released = new Set()
    x = y = 0
    return sample
  }

  return { poll, clear }
}
