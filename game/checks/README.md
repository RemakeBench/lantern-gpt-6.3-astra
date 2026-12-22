# Replaying the flight in Chrome

Run from `game/`. Start the development server or build and preview first. The installed Playwright package launches the local stable Google Chrome channel with a fresh temporary profile for each session. Keep the temporary directories inside the project.

```sh
mkdir -p .home .cache/npm
export HOME="$PWD/.home" TMPDIR="$PWD/.cache" npm_config_cache="$PWD/.cache/npm"
export PLAYWRIGHT_BROWSERS_PATH="$PWD/.cache/ms-playwright"
unset PYTHONPATH
node checks/tour.mjs --case abort --port 5620 --out records/sandbox
node checks/tour.mjs --case suite --port 5621 --dist --out records/release
```

The suite runs in series. For a single session choose one case.

| Case | Expected observation |
| --- | --- |
| `input` | W reaches the browser, simulation advances for at least a second and the tug remains fixed. |
| `camera` | The cumulative renderer audit reports at least one incorrect view. |
| `block` | After a real dock and airlock transfer, forward thrust stalls at the test obstacle at z = −7.50 m for three seconds. |
| `settings` | Change the sliders, invert vertical aim, select each quality, pause, resume, restart, return to the menu, reload and continue from a saved checkpoint. |
| `abort` | Hit the port too fast, recover, fly the full route and select abort with the keyboard. |
| `burn` | Approach softly on the first try, fly the full route and select deorbit with the mouse. |

Positive runs must reach all their checks. An injected defect returns `DETECTED` only for its matching failed check with the expected measurements. An unrelated failure, missed defect, JavaScript exception, frozen page or missing reading fails the run. A nonzero exit code means at least one case failed.

## Options

- `--gl` requests the WebGL2 fallback. The renderer must report that backend.
- `--dpr 1.5` requests a native 1920 × 1080 drawing surface at the 1280 × 720 viewport. Check the recorded pixel dimensions and preset to confirm the actual buffer size.
- `--slow` lingers longer on the title, window and tablet.
- `--explore` takes the longer route for abort and burn. It follows the station through the windscreen during inertial flight, looks along the rails, inspects the loose water pouch and checklist, and stops to handle the equipment. It also includes a second rail launch, a partial turn and regrip on the illuminated crank, a closer encounter with G-03, a look at the spray and the plants, and a second approach to the cupola glass. Allow about six minutes for the flight. This option sets the pace of the full route and takes precedence over `--slow`.
- `--excursion` includes `--explore --record --audio` and keeps all the exploration checks. Allow about eight to nine minutes for a full flight. It opens the keyboard and gamepad controls, then sets mouse sensitivity to 2× in the temporary profile so the player can turn around within the mouse travel available. It uses the keyboard and mouse throughout. The recording requirements below apply.
- `--dist` hashes source and build files before testing, compares the served HTML, script and CSS bytes to the build, and checks for changes afterward. Enabled automatically on the preview port 5621.
- `--record` saves a 1280 × 720 Playwright video. The suite records the abort trip. This requires the Playwright ffmpeg executable. With the environment above, install it once via `node_modules/.bin/playwright install ffmpeg`.
- `--record --audio` also captures the game's own stereo mix when the sound system provides its monitor stream. The recorder starts on Start. Playback before then is silent. The local `ffmpeg` and `ffprobe` commands are required for stream copying and decode checks. Override their executable paths with `FFMPEG` and `FFPROBE`. The recording process never accesses a microphone.
- `--headed` optionally runs a visible Chrome window. The default is headless Chrome. Keep it in front for live animation.

For example, with the current build served locally and the recording dependencies installed, run

```sh
node checks/tour.mjs --case abort --port 5621 --dist --excursion --out records/excursion
node checks/tour.mjs --case abort --port 5621 --dist --record --audio --explore --out records/recording
node checks/tour.mjs --case burn --port 5621 --dist --gl --out records/fallback
```

## Evidence

Use a different output directory for each run. Open `result.json` for the verdict, check measurements, camera counters, Chrome version, backend, screen list and network observations. In suite mode each case gets a subdirectory. `flight.ndjson` has ordered samples, mouse and keyboard commands and check results. Numbered PNGs show each beat. When recording, review `playthrough.webm` from the title through the credits.

Each route starts at the menu. The driver presses real keys, moves the pointer and clicks through Playwright. Coordinates and orientations come from the read-only instrumented game snapshot. The driver uses these to time thruster bursts and braking, aim at world targets and observe consequences. It never assigns a pose, velocity, stage or saved state.

When testing a production build, both complete routes also check the cockpit video frames and loop count, gas consumed and restored, the recorder lamp material and its moving grip, the animated hand markers, and the rotating and sliding hatch parts. G-03 readings include drive and spray animation times, droplet count, and headlamp intensity and direction. The driver also checks the tablet countdown and acknowledgement, sky transition, and active Web Audio output in all eight flight stages. After the browser closes the capture, the driver decodes the sound to check levels and compares the first and last packet timestamps with the stereo recorder’s start and stop times. The title is silent until the player starts, and video capture continues briefly after the sound recorder stops.

For the exploration take, `03-extracted.png` shows the grip before the turn, `03-three.png` captures the middle of the light sequence, and `04-hatch.png` shows the first clockwise motion with the suit lamp on. `05-contact.png` and `05-mist.png` record separate parts of the greeting. `06-window.png` shows the room and `06-cupola.png` the closer view. `07-tablet.png` is taken as soon as the tablet rises. Review the continuous video for the timing between these frames.

The excursion adds a braking stop and lateral pass at Dock A, a look back down the transfer corridor and a push of the floating marker. The player checks the empty recorder socket with the suit lamp, inspects the hatch mechanism and moves closer to the crop labels. At the end of the aisle the player turns around and applies reverse thrust to watch G-03 follow. See `05-following.png` and the `watch-follow` measurement for that pass. At the cupola the player moves up to the pane to see the aurora and city lights before raising the tablet.

The frame rate samples compare presented frame counts to wall-clock time over roughly two seconds of uninterrupted play. Screenshots and menu changes restart the sampling interval. Video capture and GPU contention can lower these results. Measure performance separately without recording. A passing route cannot establish visual quality or replace watching the video and comparing the screenshots against the film.

## Additional release checks

The checkpoint driver uses a fresh profile and earns every chapter in order. With `--window` it also grabs an upright handle, refills, coasts toward the companion near the glass and waits for eye contact. Run it with the production preview active. The packaging check starts its own temporary static server on port 5652, loads the site under a subdirectory with automatic WebGL2 fallback and closes the server. Use the profile and cache environment above.

```sh
node checks/rejoin.mjs --window --port 5621 --out records/again-window
node checks/shipping.mjs
node --test buildtools/controller/pad.test.mjs
```

The packaging check writes to `records/shipping/`. Save a copy of the current evidence before running that check again.
