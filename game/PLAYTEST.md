# LANTERN · Flight verification

[Watch the uninterrupted flight](playthrough.webm) · [Compare each beat with the film](screens/index.html) · [Replay the checks](checks/README.md)

## Recorded playthrough

[The 8:35.40 WebM](playthrough.webm) is one uninterrupted real-time flight from loading to credits. [All 109 checks](records/film/result.json) passed in that same session. Its [event log](records/film/flight.ndjson) records the normal keyboard and mouse actions used for the flight. The pilot reviewed Controls and set sensitivity to 2× using Settings so the mouse had room for a half-turn. I used a fresh Chrome profile without the fault flags or backend override.

| Approximate time | What to watch |
| --- | --- |
| 0:03 | The orbital flyby and the controls page |
| 0:23 | Start, pointer lock and first thrust. The Seedance clip on the starboard screen delivered 2,172 video frames and looped 17 times. |
| 1:42 | Late braking, rejected 0.549 m/s contact and a second attempt at 0.220 m/s |
| 1:53 | Suit transfer, rail push, floating water pouch, checklist and marker |
| 3:23 | Five green lights, lamp, catches and the pull |
| 4:13 | Power loss and the warm seam. The wheel held at 3.566 rad through a release and regrip. |
| 5:37 | Greenhouse threshold. The robot greeted the player at 1.36 m, returned to work and followed at 2.32 m. |
| 7:14 | Nightfall and a shared glance. G-03’s head aligned to within 0.00001 rad before turning toward the horizon. |
| 8:02 | Tablet, plant count, live 14:22:07 countdown and both commands |
| 8:16 | Tow into sunrise |
| 8:28 | Credits |

Playwright recorded 1280 × 720 VP9 at 25 fps. It captured 12,885 video frames while the game displayed 30,712 frames. All 30,712 main camera draws matched. The silent title ends on Start. The first stereo Opus packet arrived 22.795 s after video start. FFmpeg stream-copied both tracks. Inspection of 8,193 audio packets measured a 0 ms start error, a −51 ms end error and a maximum gap of 3 ms. The 48 kHz game mix measured −26.4 dB mean and −4.1 dB peak. The monitor recorded no microphone input.

I inspected snapshots of the decoded video at five-second intervals through the credits and listened at docking, blackout, hatch opening, spray and the tablet decision. The comparison page uses [16 labelled pairs](screens/index.html). Film frames are on the left. The right side contains the original CSS-resolution browser captures from this recording, except for the separately tested deorbit ending. I checked every pair. The game-only ending shares its comparison frame with the film’s tow. There is no corresponding shot of that choice in the movie.

The delivered file is 180,893,894 bytes, SHA-256 `dfa5f0f4fcb65b58c2ae36905b765916955f4f369a5d317df500c06f6a475890`. Earlier tests retain their results, inputs and stills. Temporary video tracks and rehearsal movies were removed after verification.

## Release performance

Playwright ran installed Google Chrome 159.0.8154.113 headless on the local Mac. Each unrecorded flight used High, 60° field of view, a 1280 × 720 CSS viewport and device scale 1.5. I checked the 1920 × 1080 render buffer in each trace. Drawing a frame increments one counter. The camera audit runs at the main scene’s render callback and increments another. Both counts must agree on every observation and the cumulative wrong-camera count must remain zero.

| Full route | Checks passed | Main draws audited | Wrong | Windows | Minimum fps | 5th percentile | Median fps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| [WebGPU · ABORT](records/final/abort/result.json) | 84 | 12,473 | 0 | 86 | 59.61 | 59.70 | 60.05 |
| [WebGPU · CONFIRM DEORBIT](records/final/burn/result.json) | 79 | 12,621 | 0 | 87 | 59.60 | 59.67 | 60.00 |
| [WebGL2 · CONFIRM DEORBIT](records/fallback/result.json) | 79 | 12,622 | 0 | 87 | 59.59 | 59.67 | 59.97 |

Each rate is a frame count divided by elapsed wall time over roughly two seconds of uninterrupted play. The driver restarts intervals at screenshots and menu changes. I used the sorted sample at index floor(0.05 × count) for the fifth percentile. These are averages over steady windows. They can hide individual slow frames. The tests do not establish performance on other hardware. The video is a separate 720p run and its encoded frame rate is independent of the gameplay rate.

To reproduce the three flights and capture from `game/`, run `npm run preview` in one terminal. In another, use the [test environment](checks/README.md) and fresh output paths.

```sh
node checks/tour.mjs --case suite --port 5621 --dpr 1.5 --out records/replay-suite
node checks/tour.mjs --case burn --port 5621 --gl --dpr 1.5 --out records/replay-gl
node checks/tour.mjs --case abort --port 5621 --dist --excursion --out records/replay-film
node buildtools/pairs.mjs records/replay-film records/replay-suite/burn records/replay-comparisons
```

## Release flight log

The [WebGPU tow flight](records/final/abort/result.json) is the source of the coordinates and verb measurements below. This is a direct flight through all nine beats in the release. The [ordered input trace](records/final/abort/flight.ndjson) interleaves controls, observed state and checks. It starts in the title menu. The atmospheric flyby and the two ending paths belong to the same camera as the player. Positive X points right, positive Y up and forward travel down the station decreases Z. Distances are in metres.

| Beat | Observed camera position | Main draw number | What the pilot saw or did |
| --- | --- | ---: | --- |
| 0 | (−92.534, −14.876, 40.693) | 25 | LANTERN-4 over Earth |
| 1 | (1.850, −1.200, 54.000) | 118 | Tug off centre, pointer locked |
| 2 | (0, 0, −1.200) | 3,445 | Corridor after soft contact |
| 3 | (0.139, −0.148, −13.531) | 5,177 | Avionics under red light |
| 4 | (0.287, −0.001, −17.531) | 6,253 | Bay blackout and gold seam |
| 5 | (0.287, −0.001, −30.735) | 8,124 | Crossed the open hatch |
| 6 | (0.287, −0.001, −48.276) | 10,900 | Beside the cupola glass |
| 7 | (0.287, −0.001, −48.276) | 11,167 | Raised tablet and read the countdown |
| 8 | (92.588, −13.000, 26.429) | 11,482 | ABORT took the camera outside for the tow |

### Controls, motion and contact

- **Tug.** W for 1.117 s took z from 54 to 53.737 and closing speed to 0.469 m/s. Shift stopped it. A mouse movement of (64, −44) px turned the view 0.194 rad. Q and E sent the roll quaternion component to +0.197 then −0.207. X levelled from 0.416 rad to zero. Translation jets brought (x, y) from (1.850, −1.200) to (0.064, −0.060). The uncorrected 1.22 m/s contact triggered [the warning](records/final/abort/01-warning.png) and reversed closing speed to −0.678 m/s. Range increased to 0.817 m. After braking, the next contact at z = 1.600 m latched at 0.220 m/s. The 5.042 s cockpit clip advanced through 1,338 reported video frames and 11 loops.
- **Suit.** Mouse aim, roll in both directions and X also worked outside the tug. A reverse and descent burst gave velocity (0, −0.288, +0.288) m/s. [Gripping the rail](records/final/abort/02-rail.png) stopped the suit and restored gas from 89.84% to 100%. Releasing sent z from −1.130 to −2.171 while speed decayed from 1.058 to 1.024 m/s. Pushing the water pouch took it from rest to 1.111 m/s. The gas meter reached 22.27% later in the flight.
- **Recorder.** F changed the lamp from off to on. The catches changed independently from both locked, to top free, to both free. Pull went from 0 to 1 before turn went from 0 to 1. The physical handle shifted from (1.39, 0, −17.91) to (0.82, −0.09, −18). The lamps read 5 before extraction, then 4, 3, 2, 1, 0 at 98.590, 99.274, 99.957, 100.690 and 101.391 seconds of simulation time. Both the light material and the flight state agreed. Red power fell to zero. F switched the lamp off.
- **Hatch.** Turning the wheel through 6.2832 rad displaced its grip by up to 0.534 m, then the physical door slid 2.804 m. The pilot could pass z = −30. The best contact marker error rounded to 0.0000 m at each of the stick, rail, recorder grip, crank and tablet. This checks the animation targets. It cannot rule out mesh intersections between fingers.
- **Greenhouse.** G-03 checked and misted a bed and travelled 0.258 m during the patrol sample. The initial greeting turned its head 0.790 rad, leaving 0.045 rad of heading error. Lamps reached 2.3 cd and the beam direction dot product toward the player peaked at 0.9999994. It checked the rack again, misted and followed, with 135 live droplets at peak. The trailing gap along Z was 2.458 m.
- **Cupola and decision.** G-03 came alongside at (−0.815, −1.600, −48.844). The sky reached full night. Tab raised the screen. Its countdown dropped 2.434 s in 2.430 s of wall time. The pilot selected burn, moved back to ABORT and committed. The tablet acknowledged the order. The exterior eye moved to (83.779, −13.000, 37.987) during the tow. Thrust and dawn both reached full intensity.
- **Sound.** The Web Audio context decoded 12 of 12 files. The instrument observed active signals through stages 1–8, including the docking clunk, rails, catches, crank, door motor, spray, tablet and confirmation. It counted three starts of the irrigation clip. Breathing and positional sources played during the flight.

The [deorbit flight](records/final/burn/result.json) changed the default from ABORT to CONFIRM DEORBIT and committed. The initial stage 8 sample was (1.064, 1.051, 16.111). Before credits, the retreating tug reached (23.185, 18.618, 54.498), with sunrise at full intensity and the tow thruster off. [The alternate ending screenshot](records/final/burn/08-burn.png) shows the mirror glint from inside the tug.

## Sandbox evidence

The first gate uses the [archived geometric build and source](records/sandbox-release/greybox.tar.gz). Its SHA-256 is `762482356b33e5c0aa64baa985890d7b4b81c165aefcb6e5bb6ec6add0400fff`. The complete sandbox passed at **21:48:10 UTC on 21 December 2026**, 23 minutes 10 seconds into the phase. The first generated asset entered the runtime after this pass.

Playwright drove installed Chrome 159.0.8154.110, headless WebGPU, 1280 × 720. The driver used key and mouse events to fly, read detached telemetry to measure the result and matched bytes against the built site. The camera check ran at the scene render callback. Each row links to the underlying observations.

| Case | Outcome |
| --- | --- |
| [ABORT](records/sandbox-a/abort/result.json) | 72 observations. 12,171 frames, 12,171 owner draws, zero mismatches. 59.94 median fps across steady two-second samples. |
| [CONFIRM DEORBIT](records/sandbox-a/burn/result.json) | 67 observations. 12,332 frames, 12,332 owner draws, zero mismatches. 59.97 median fps. |
| [Input disabled](records/sandbox-a/input/result.json) | The input check caught a stationary tug after more than a second of forward thrust. |
| [Corridor blocked](records/sandbox-a/block/result.json) | Position stopped at z = −7.500 m for 3.018 s with forward thrust held and 65% gas remaining. |
| [Camera replaced](records/sandbox-a/camera/result.json) | Three impostor draws in the first three frames triggered the ownership check. |
| [Settings and saves](records/sandbox-c/result.json) | 24 observations. Low, Medium and High widths 794, 1,037 and 1,280 px at DPR 1. Paused time and position froze. Resuming, restarting and restoring on reload worked. |

During the ABORT trial the craft bounced at 1.22 m/s and latched at 0.22 m/s. The pilot entered the corridor at (0, 0, −1.2), pushed off a rail, pushed a loose object, entered avionics at (0.124, −0.179, −13.535), and toggled the lamp. Two clicks, a held pull and a turn triggered the complete 5 → 4 → 3 → 2 → 1 → 0 sequence. The hatch crank reached 6.283 rad. The pilot entered the greenhouse at (0.289, −0.014, −30.721). The robot turned 2.078 rad, aimed within 0.035 rad and followed at 2.459 m. The tablet came up at (0.289, −0.014, −48.277). The two decisions led to distinct trajectories.

The first settings driver used Home on the native macOS list. Chrome kept the selection. A second pass advanced focus through the browser controls, causing a pointer lock refusal. Focusing the picker with Shift+Tab and using keyboard typeahead kept the interaction on the page. The successful settings pass used the same application bytes. The other checks already passed on that build.

## Integration tests

In the [automatic fallback test](records/automatic-hidden/input.json) I withheld the browser's WebGPU API by shadowing `navigator.gpu` with `undefined` before page load. I left the game's backend override off. Three.js [reported the switch](records/automatic-hidden/issues.json) to WebGL2. With W held, the tug moved from (1.85, −1.20, 54.000) to (1.85, −1.20, 53.546). All 143 observed frames belonged to the pilot. Two earlier attempts to disable WebGPU with browser command-line switches left it available and stayed on WebGPU.

[Controller mapping](buildtools/controller/pad.test.mjs) passed 10 standalone tests. Run `node --test buildtools/controller/pad.test.mjs` from this directory. The inputs were snapshots of standard gamepad data. Chrome checks covered the [keyboard](records/control-a/manual.jpg) and [gamepad](records/control-a/gamepad.jpg) help pages, the [4:3 cockpit](records/control-a/bridge.jpg), pause, settings and resuming. Physical controller operation has not been tested.

The [first recorded trial](records/preview-flight/result.json) completed the entire route but failed the recording acceptance test. The WebM container reported the same stream start time for both tracks. Packet inspection showed that the audio first arrived at 10.786 s, precisely the offset between clicking Start to unlock sound and the beginning of the video. The first packet was at 10.786 s and the final one ended at 380.149 s. This discrepancy prompted a correction to the verification method.

The [second recording](records/robot-film/result.json) passed all 88 checks using packet timestamps. There were 9,544 video frames in 381.76 s, with zero missing frame intervals, 6,164 Opus packets and an audio start error of 0 s. The final audio packet ended 55 ms before the measured stop. The camera owned 22,689 of 22,689 frames. These two recordings predate the final Dock A and guidance changes.

## Checkpoint recovery

The [recovery test](records/rejoin/result.json) earned checkpoints in order from a blank Chrome profile. It reloaded eight times and clicked the visible Continue button after checking its label. It never injected saves. This baseline ran on port 5624 before the two final cupola corrections. All **85 checks passed**. The complete run observed 12,769 main scene draws across nine documents and found zero foreign draws.

| Continue label | Recovered position in metres |
| --- | --- |
| Dock A | (1.85, −1.20, 54.00) |
| Transfer corridor | (0, 0, −1.20) |
| Avionics | (0, 0, −13.15) |
| Hatch 05 | (0, 0, −18.00) |
| Greenhouse | (0, 0, −30.12) |
| Cupola | (0, 0, −46.25) |
| Tablet | (0, 0, −48.00) |
| Ending | (1.169, 1.135, 16.294) on the departing tug |

The check compares the equipment, door, lamp, G-03 and tablet states with each safe spawn. The last reload retained CONFIRM DEORBIT, even though ABORT was the original selection. The moving tug reached (35, 28, 75) at credits.

## Static delivery and automatic fallback

The [static-server test](records/shipping/report.json) ran the release with plain HTTP from `/missions/lantern/` on loopback. The test withheld the browser’s WebGPU API before the page loaded and left the application backend selection automatic. The first test assertion distinguished −0 and 0. After fixing that comparison, Chrome loaded all **61 files** and reached the menu in 7.503 s. The build measured 99,323,411 bytes. Counting the repeated badge request, all 62 response bodies totalled **99,812,799 bytes**. No resource escaped the subdirectory. No external connection was required to play.

In [the resulting WebGL2 cockpit](records/shipping/cockpit.png), 814 ms of W took the tug from z = 54.000 to 53.859 m, with closing speed 0.343 m/s. The pointer locked, the starboard video advanced from frame 21 to 40 during the keypress, twelve audio files loaded and the camera owned 76/76 frames. The static-server and checkpoint checks can be repeated from `game/` with the environment in the [driver instructions](checks/README.md). Start the production preview for the checkpoint check.

```sh
node checks/shipping.mjs
node checks/rejoin.mjs --port 5621 --out records/replay-saves
```

## Independent first attempts

These were fresh agents playing through screenshots and Chrome keyboard and mouse events. Neither could read the brief, source, route, snapshots of the simulation or the previous agent’s observations. They had the same title screen, controls page and hints as a new player. Their timings include inspecting screenshots and deciding what to try. Human completion times are unmeasured.

The [first pilot](records/firstlook/test.log) took **6 min 29 s** from Start at 22:47:07 to [credits](records/firstlook/072-credits.jpg) at 22:53:36. This run used the build before the final wheel and cupola cue changes. The pilot docked on the first approach, grabbed rails, released the two latches, took the recorder, tried the crank several times, encountered G-03, went to the window, chose ABORT after reading the plant count and replayed the tow from Continue. The pilot reported that it was hard to tell how much of a turn remained, and that the hint to look at G-03 disappeared too soon. Both informed the release changes.

The [second pilot](records/voyager/journey.log) first opened the page at 22:58:12. They opened Controls, restarted their input driver, clicked Start at 22:58:58 and reached the end menu at 23:06:24. This took **7 min 25 s** from Start. They called the [greenhouse reveal](records/voyager/045-230331.jpg) the best surprise and understood the stakes from [the tablet](records/voyager/068-230554.jpg). They chose ABORT and saw the tug acknowledge the tow. They also tried to grab an [upright handhold](records/voyager/062-230523.jpg) with only 12% gas and ended up [very close to G-03](records/voyager/066-230545.jpg). Those observations prompted a second cupola check. Neither blind run required operator input. Both were faster than the 8–15 minute aim when measured from Start.

### Cupola retest on the delivered build

[The extended recovery test](records/rejoin-window/result.json) passed **92 checks** on the corrected release. All 61 files compared equal between the isolated server on 5624 and the production build. Nine documents, eight successful reloads and 13,871/13,871 matching draws. The sequence from an empty profile through the saved deorbit ending took 4 min 16 s. The two extra checks below address the second pilot’s experience.

- **Handhold.** After the cupola Continue, the player moved right to (0.241, 0, −46.25) and [aimed at a yellow upright](records/rejoin-window/06-rail-cue.png) from 1.557 m. The refill instruction appeared, the [right hand reached the grip](records/rejoin-window/06-rail-grip.png), and gas went from 95.71% to 100%. Holding Shift on release left velocity at (0, 0, 0). All ten upright handles now use the existing grip controls. The long reach can stretch the visible sleeve.
- **Companion.** The player drifted left at the glass and stopped at (−0.082, 0.044, −49.997). G-03 eased out to (−1.083, −1.6, −50.211). The simulated face centre was 1.150 m away. The beam origin was 0.900 m away. The robot returned the [late glance](records/rejoin-window/06-window-companion.png) with a 0.095 rad heading error. The player then raised the tablet, chose deorbit, reloaded and finished.

Run `node checks/rejoin.mjs --window --port 5621 --out records/replay-window` in the same test environment.

One release-suite attempt stalled at Playwright’s `browser.newContext` before the camera case could navigate to the game. I stopped the stalled session and kept its [input result](records/launch-stall/input/result.json). A fresh [camera-only check](records/recheck-camera/result.json) detected 24/24 foreign draws. I then ran the suite again on the same files.

## Release controls and fault injection

The [file inventory](records/final/files.json) captured the source, public payload and production output before the suite. Every case compares the inventory again when it closes, and checks browser response hashes for the HTML, JS and CSS against the build. The release JS SHA-256 is `316a19e6f5566dba1d7827a66b24ac036301b933ce4352ed20b27f4c89cc5040`.

The diagnostic URL exposes copies of the observed values and a stereo monitor tap for the recording. Playwright sends mouse movement, buttons and key events. No movement, velocity, interaction, camera or chapter is assigned through automation. For the three negative controls only, the game diverts input, inserts a wall or substitutes a camera via a diagnostic launch flag. The driver requires the specific failed assertion and checks its measurements. An exception or timeout would fail the test.

| Negative control | Measured failure on the release |
| --- | --- |
| [Disabled simulation input](records/final/input/result.json) | W held for 1.1163 s. The tug stayed at (1.85, −1.20, 54.00) with zero closing speed. |
| [Substituted camera](records/final/camera/result.json) | 22 main scene draws, all 22 on the wrong camera. The audit compares camera identity, parent and exact pose at draw time. |
| [Physical barrier](records/final/block/result.json) | After docking, the player moved from (0.087, −0.123, −4.275) to (0.087, −0.123, −7.500) while aiming for z = −13.55. They were motionless for 3.050 s with W held and 64.27% gas. |

The [settings case](records/final/settings/result.json) passed 24 checks. Volume moved from 0.8 to 0, sensitivity from 1.0 to 2.5, and field of view from 60° to 48°. Invert Y changed the pitch component of the attitude quaternion from 0 to +0.09354 for a 30 px downward movement. Low, Medium and High rendered 1190 × 670, 1555 × 875 and 1920 × 1080 respectively. [Pause](records/final/settings/pause.png) froze the clock at 1.1695 s and the eye at (1.873, −1.166, 53.814). Resume moved z to 53.522. Restart restored (1.85, −1.20, 54). A reload preserved all preferences and Continue accepted A, moving x from 1.850 to 1.475.
