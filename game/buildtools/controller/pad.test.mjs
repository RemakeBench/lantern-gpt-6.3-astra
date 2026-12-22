// Run with Node 22.18+ from game/ using node --test buildtools/controller/pad.test.mjs.
// Controller snapshots only. No DOM, browser input injection or game state.
import assert from 'node:assert/strict'
import test from 'node:test'
import { connectedPads, deltas, idlePad, readPad } from '../../src/controller/pad.ts'
import { controllerText, padControls } from '../../src/controller/guide.ts'

function pad({ buttons = {}, axes = [0,0,0,0], index = 0, ...rest } = {}) {
  return {
    index, id: String(index), connected: true, mapping: 'standard', axes,
    buttons: Array.from({length: 17}, (_, i) => ({
      pressed: buttons[i] >= .5, value: buttons[i] ?? 0,
    })),
    ...rest,
  }
}
const sample = (gamepad, previous = idlePad, manual = []) =>
  readPad([gamepad], previous, new Set(manual))

test('unavailable APIs, empty slots and non-standard mappings are inert', () => {
  assert.deepEqual(connectedPads({}), [])
  assert.deepEqual(connectedPads({getGamepads() { throw Error('blocked') }}), [])
  for (const device of [null, pad({mapping: ''}), pad({connected: false}), pad({axes: [0,1]})]) {
    assert.equal(sample(device).state, idlePad)
  }
})

test('all buttons have their expected single-frame edges, holds and releases', () => {
  const buttons = {
    0:['Space', 'Enter'], 1:['KeyC'], 2:['KeyX'], 3:['KeyF'], 4:['KeyQ'], 5:['KeyE'],
    6:['ShiftLeft'], 7:['Primary'], 8:['Tab'], 14:['ArrowLeft'], 15:['ArrowRight'],
  }
  for (const [button, keys] of Object.entries(buttons)) {
    const device = pad({buttons:{[button]:1}})
    const pulse = sample(device)
    assert.deepEqual(pulse.pressed, keys)
    assert.deepEqual([...pulse.state.keys], keys)
    assert.deepEqual(sample(pad(), pulse.state).released, keys)
    const held = sample(device, pulse.state)
    assert.deepEqual(held.pressed, [])
    assert.deepEqual(held.released, [])
    assert.deepEqual(sample(pad(), held.state).released, keys)
  }
})

test('Menu pauses once per press', () => {
  const menu = pad({buttons:{9:1}})
  const first = sample(menu)
  assert.ok(first.pause)
  assert.equal(sample(menu, first.state).pause, false)
  const released = sample(pad(), first.state)
  assert.equal(released.pause, false)
  assert.ok(sample(menu, released.state).pause)
})

test('opposite thrust directions switch without leaving jets active', () => {
  const forward = sample(pad({axes:[-1,-1,0,0]}))
  assert.deepEqual(forward.pressed, ['KeyA', 'KeyW'])
  const reverse = sample(pad({axes:[1,1,0,0]}), forward.state)
  assert.deepEqual(reverse.released, forward.pressed)
  assert.deepEqual(reverse.pressed, ['KeyD', 'KeyS'])
})

test('neutral stick drift and small thrust/trigger fluctuations cause no spurious edges', () => {
  const input = n => pad({axes:[n,0,.1,-.1], buttons:{7:n}})
  assert.equal(sample(input(.3)).state, idlePad)
  const engaged = sample(input(.45))
  assert.deepEqual(engaged.pressed, ['KeyD', 'Primary'])
  const held = sample(input(.3), engaged.state)
  assert.deepEqual(held.released, [])
  assert.deepEqual(sample(input(.2), held.state).released, engaged.pressed)
})

test('right stick has a fine aim ramp, circular speed cap and consistent angular travel', () => {
  const aim = (x,y) => sample(pad({axes:[0,0,x,y]})).state
  const max = aim(1,0)
  assert.equal(max.x, 900)
  assert.ok(aim(.3,0).x > 0 && aim(.3,0).x < 90)
  const diagonal = aim(1,1)
  assert.ok(Math.abs(Math.hypot(diagonal.x, diagonal.y)-max.x) < 1e-6)
  for (const fps of [30,60,90,120,144]) {
    const frame = deltas(0,0,max,1/fps,1,false)
    assert.ok(Math.abs(frame.dx * fps - 900) < 1e-6)
  }
  assert.equal(deltas(0,0,max,2,1,false).dx, 45)
})

test('sensitivity combines pad and mouse deltas, invert Y affects only aiming', () => {
  const up = sample(pad({axes:[0,0,0,-1]})).state
  assert.deepEqual(deltas(4,5,up,1/60,2,true), {dx:8,dy:20,gestureY:-20})
  assert.deepEqual(deltas(4,5,idlePad,1/60,2,true), {dx:8,dy:-10,gestureY:10})
  assert.deepEqual(deltas(4,5,idlePad,1/60,2,false), {dx:8,dy:10,gestureY:10})
})

test('a disconnect clears pad keys and leaves overlapping manual input held', () => {
  const grip = sample(pad({buttons:{7:1,4:1}}))
  const disconnected = sample(null, grip.state, ['Primary'])
  assert.deepEqual(disconnected.released, ['KeyQ'])
  assert.equal(disconnected.state, idlePad)
  assert.deepEqual(sample(null, disconnected.state).released, [])
  assert.deepEqual(new Set(sample(null, grip.state).released), new Set(['KeyQ','Primary']))
})

test('idle slots do not block active pads, and switching pads clears stale controls', () => {
  const first = pad({buttons:{3:1}})
  const second = pad({index:2,buttons:{7:1}})
  const grip = readPad([pad(),null,second], idlePad, new Set())
  assert.equal(grip.state.index, 2)
  assert.equal(readPad([first,null,second], grip.state, new Set()).state.index, 2)
  const switched = readPad([first,null,pad({index:2})], grip.state, new Set())
  assert.equal(switched.state.index, 0)
  assert.deepEqual(switched.released, ['Primary'])
  assert.deepEqual(switched.pressed, ['KeyF'])
  const hotSwap = sample(pad({id:'new', buttons:{7:.3}}), sample(pad({buttons:{7:1}})).state)
  assert.deepEqual(hotSwap.released, ['Primary'])
})

test('pad instructions preserve port names and reflect both drag axes and tablet actions', () => {
  assert.equal(padControls.length, 16)
  const cases = [
    ['Centre Dock A  ·  A to slide left  ·  Shift to brake', 'Centre Dock A  ·  Left stick ← to slide left  ·  LT to brake'],
    ['W A S D to thrust  ·  Space / C for height', 'Left stick to thrust  ·  A / B for height'],
    ['Hold left mouse to grip', 'Hold RT to grip'],
    ['F for your suit lamp', 'Y for your suit lamp'],
    ['Click to release the top latch', 'Press RT to release the top latch'],
    ['Hold and drag left to pull the recorder free', 'Hold RT and move the right stick left to pull the recorder free'],
    ['Keep holding  ·  Drag up to turn it out', 'Hold RT and move the right stick up to turn it out'],
    ['Turn clockwise or drag right  ·  Regrip to continue', 'Hold RT and move the right stick right  ·  Regrip to continue'],
    ['Tab to raise your tablet', 'View to raise your tablet'],
    ['Mouse or ← / → to choose  ·  Click or Enter to commit', 'D-pad ← / → to choose  ·  A or RT to commit'],
  ]
  for (const [original, expected] of cases) assert.equal(controllerText(original), expected)
})
