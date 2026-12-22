// Standard gamepad layout, using the browser's button order. The previous
// sample is independent of the browser's live, mutable Gamepad objects.
export interface PadState {
  index: number
  id: string
  keys: ReadonlySet<string>
  menu: boolean
  x: number
  y: number
}

export const idlePad: PadState = {
  index: -1, id: '', keys: new Set(), menu: false, x: 0, y: 0,
}

const inactive = { state: idlePad, pressed: [], released: [], pause: false }

export function connectedPads(source: Pick<Navigator, 'getGamepads'> = navigator): readonly (Gamepad | null)[] {
  try { return source.getGamepads?.() ?? [] }
  catch { return [] } // Embedded pages may deny the gamepad permission.
}

function mapPad(pad: Gamepad, previous: PadState): PadState {
  const { axes, buttons, index, id } = pad
  const keys = new Set<string>()
  const pressed = (i: number) => buttons[i]?.pressed ?? false
  // Thrust uses the same jets as the keyboard. Separate thresholds for
  // engaging and releasing a jet keep small stick movements from chattering.
  function analog(code: string, value: number) {
    if (value >= (previous.keys.has(code) ? .24 : .40)) keys.add(code)
  }
  analog('KeyA', -axes[0])
  analog('KeyD', axes[0])
  analog('KeyW', -axes[1])
  analog('KeyS', axes[1])
  analog('ShiftLeft', buttons[6]?.value)
  analog('Primary', buttons[7]?.value)
  if (pressed(0)) {
    keys.add('Space')
    keys.add('Enter') // Only read on the tablet, where thrust is disabled.
  }
  if (pressed(1)) keys.add('KeyC')
  if (pressed(2)) keys.add('KeyX')
  if (pressed(3)) keys.add('KeyF')
  if (pressed(4)) keys.add('KeyQ')
  if (pressed(5)) keys.add('KeyE')
  if (pressed(8)) keys.add('Tab')
  if (pressed(14)) keys.add('ArrowLeft')
  if (pressed(15)) keys.add('ArrowRight')

  // Radial dead zone and a gentle ramp for aiming at the recorder catches.
  // Values are in mouse pixels per second, capped on diagonals as well.
  const radius = Math.hypot(axes[2], axes[3])
  const t = (Math.min(1, radius) - .16) / .84
  const speed = t > 0 ? 900 * t * (.2 + .8 * t) / radius : 0
  const x = speed ? axes[2] * speed : 0
  const y = speed ? axes[3] * speed : 0
  return { index, id, keys, menu: pressed(9), x, y }
}

function samplePads(pads: readonly (Gamepad | null)[], previous: PadState) {
  // Stay with the current pad throughout a hold or drag. An idle controller
  // in a lower-numbered slot must never block one the player is using.
  let candidate = idlePad
  let owner = idlePad
  for (const pad of pads) {
    if (!pad?.connected || pad.mapping !== 'standard' || pad.axes.length < 4 || pad.buttons.length < 16) continue
    const same = previous.index === pad.index && previous.id === pad.id
    const state = mapPad(pad, same ? previous : idlePad)
    if (same) owner = state
    if (state.keys.size || state.menu || state.x || state.y) {
      if (same) return state
      if (candidate === idlePad) candidate = state
    }
  }
  return candidate === idlePad ? owner : candidate
}

// Keep brief presses and releases distinct, suppress repeat toggles, and
// leave a mouse grip or keyboard input intact when the pad lets go.
export function readPad(pads: readonly (Gamepad | null)[], previous: PadState, manual: ReadonlySet<string>) {
  const state = samplePads(pads, previous)
  if (state === idlePad && previous === idlePad) return inactive
  const pressed = [...state.keys].filter(key => !previous.keys.has(key))
  const released = [...previous.keys].filter(key => !state.keys.has(key) && !manual.has(key))
  const pause = state.menu && !previous.menu
  return { state, pressed, released, pause }
}

export function deltas(x: number, y: number, pad: PadState, dt: number, sensitivity: number, invert: boolean) {
  const seconds = Math.max(0, Math.min(.05, dt))
  const dx = (x + pad.x * seconds) * sensitivity
  const gestureY = (y + pad.y * seconds) * sensitivity
  return { dx, dy: invert ? -gestureY : gestureY, gestureY }
}
