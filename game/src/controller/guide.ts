export const padControls: string[][] = [
  ['Right stick', 'Aim and look around'],
  ['Left stick ↑↓', 'Thrust forward or back'],
  ['Left stick ←→', 'Slide left or right'],
  ['A / B', 'Rise or descend'],
  ['LB / RB', 'Roll left or right'],
  ['LT', 'Brake to a stop'],
  ['X', 'Level and face forward'],
  ['Y', 'Toggle suit lamp'],
  ['RT', 'Push an item or release a latch'],
  ['Hold RT', 'Grab a rail to refill suit gas'],
  ['Release RT', 'Push off along your sightline'],
  ['RT + stick', 'Use right stick to pull or crank'],
  ['View / Select', 'Raise the tablet at the window'],
  ['D-pad ← →', 'Choose a command'],
  ['A / RT', 'Confirm the selection'],
  ['Menu / Start', 'Pause · click Resume to return'],
]

// Replace input instructions in one pass. The "A" in Dock A is an address.
const phrases: Record<string, string> = {
  'Mouse or ← / → to choose': 'D-pad ← / → to choose',
  'Click or Enter': 'A or RT',
  'Hold the recorder handle and drag left': 'Hold RT and move the right stick left',
  'Hold and drag left': 'Hold RT and move the right stick left',
  'Keep holding  ·  Drag up': 'Hold RT and move the right stick up',
  'Hold the crank and drag right': 'Hold RT and move the right stick right',
  'Turn clockwise or drag right  ·  Release to regrip': 'Hold RT and move the right stick right',
  'Turn clockwise or drag right': 'Hold RT and move the right stick right',
  'Hold left mouse and turn clockwise': 'Hold RT and move the right stick right',
  'Hold left mouse and drag left': 'Hold RT and move the right stick left',
  'Hold left mouse and drag up': 'Hold RT and move the right stick up',
  'Hold left mouse and drag right': 'Hold RT and move the right stick right',
  'Hold left mouse': 'Hold RT',
  'Release left mouse': 'Release RT',
  'Release to push off': 'Release RT to push off',
  'click each one': 'press RT on each',
  'Click': 'Press RT',
  'Mouse': 'Right stick',
  'W A S D': 'Left stick',
  'W / S': 'Left stick ↑ / ↓',
  'A / D': 'Left stick ← / →',
  'Space / C': 'A / B',
  'Q / E': 'LB / RB',
  'W': 'Left stick ↑',
  'S': 'Left stick ↓',
  'A': 'Left stick ←',
  'D': 'Left stick →',
  'C': 'B',
  'Space': 'A',
  'Shift': 'LT',
  'F': 'Y',
  'Tab': 'View',
}
const inputs = new RegExp('(?<!Dock )\\b(?:' + Object.keys(phrases).join('|') + ')\\b', 'g')

export function controllerText(hint: string) {
  return hint.replace(inputs, key => phrases[key])
}
