# LANTERN

You pilot recovery tug 9. Dock with LANTERN-4 and retrieve its flight recorder before the station deorbits.

## Play locally

Use a desktop browser with hardware acceleration, a keyboard and a mouse. The game selects WebGPU and falls back to WebGL2. The built site is in [dist/](dist/). Serve that folder at any path on a static HTTP server. All runtime requests are relative to the page. Opening the HTML through a local file URL can block modules and hardware access.

With Python 3 installed, run this command from `game/` to play the supplied build.

```sh
python3 -m http.server 5623 --bind 127.0.0.1 --directory dist
```

Open [the local game](http://127.0.0.1:5623/). Click **Start** to capture the pointer and enable sound. The game saves each chapter in this browser under the current site address. **Continue** loads the most recent chapter. **Start** or **Restart** begins a new run. Press Escape or P to pause. If the browser releases the pointer, click Resume.

## Develop and build

These commands run from `game/`. The tested versions are Node.js 22.22.3 and npm 10.9.8. The development and preview servers listen on the loopback interface. Use Ctrl+C to stop the development server before starting the preview.

```sh
npm install
npm run dev
```

[Development server](http://127.0.0.1:5620/)

```sh
npm run build
npm run preview
```

[Production preview](http://127.0.0.1:5621/) · [Force the WebGL2 fallback](http://127.0.0.1:5621/?gl=1)

The build uses preprocessed assets in `public/cargo/`. It requires no cloud credentials or asset-generation steps. Keep the production files together when moving the site. Source art, the local gallery and test recordings stay separate from the player download.

## Flight manual

| Action | Input |
| --- | --- |
| Look or point the tug | Move the mouse |
| Forward or reverse thrust | W / S |
| Slide sideways | A / D |
| Rise or descend | Space / C or Control |
| Roll | Q / E |
| Brake | Hold Shift |
| Face forward and level | X |
| Lamp | F |
| Grab a nearby rail | Hold the left button. Release to push off along your sightline. |
| Push a floating object or release a catch | Aim and click |
| Pull and turn the recorder | Hold the grip, drag left, then drag up |
| Turn the hatch crank | Hold the wheel and turn clockwise. Rightward strokes also drive the ratchet. |
| Raise the tablet at the window | Tab |
| Move between commands | Mouse, arrow keys or A / D |
| Commit the selected command | Click or press Enter |
| Pause | P or Escape |

In the tug, line up with the port before accelerating. Release W and you will keep closing. Brake to a stop inside the last four metres, then ease forward again with W. The final approach jets are limited to 0.22 m/s. A fast or misaligned contact bounces. Latching needs a total speed of 0.30 m/s or less, a lateral error within 0.75 m and an orientation within about 13 degrees.

In the suit, a short burst of thrust is enough to start drifting. Grabbing a rail recharges the gas reserve. Use short corrections at the recorder and stop before operating the handle.

### Optional controller

Use **Controls → Gamepad** for the standard browser mapping. Click Start or Resume with the mouse first. Use the left stick for thrust and the right stick to look. A and B change height, the bumpers roll, LT brakes, X levels and Y toggles the lamp. Squeeze RT to interact. For the recorder or wheel, hold RT and move the right stick. Raise the tablet with View, choose with the D-pad, then commit with A or RT. Menu pauses.

## Evidence and credits

- [Playtest results](PLAYTEST.md) and [replay driver](checks/README.md)
- [Production report](REPORT_GAME.md)
- [Local Higgsfield gallery](higgsfield/index.html) and [generation log](HIGGSFIELD.md)
- [Model preparation](studio/STATIC.md), [rigging](studio/motion.md) and [surface maps](studio/FLAT.md)
- [C++ lighting baker](buildtools/lumen/README.md) and [lightmap layout](buildtools/lumen/MAPPING.md)

- [Uncut flight with game audio](playthrough.webm) and [comparison stills](screens/index.html)
