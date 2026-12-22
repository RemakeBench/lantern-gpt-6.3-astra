# LANTERN · Game production report

[Play locally](README.md) · [Uncut flight](playthrough.webm) · [Film and game comparisons](screens/index.html) · [Verification](PLAYTEST.md)

The technician flies the last 52.4 m to an uncrewed solar station, powers down its avionics and finds the one section still drawing current. Looking at the life support load changes the meaning of the recovery job. There is no dialogue, voice-over or music.

I built the game from scratch in this phase. The finished film supplied the visual and audio references. Its frames and delivered movies are unchanged. The entire static site occupies **99,323,411 bytes** across 61 files, including the auxiliary video and sound banks. The application code has a single runtime dependency, Three.js. It needs no online service or account to play. Nothing was published.

## Delivery

**Elapsed time was 2 hours 19 minutes (about 2.32 hours)** from 21:25 to 23:44 UTC on 21 December. The deadline was 09:25 UTC on 22 December. The delivered [8:35 playthrough](playthrough.webm) is an uninterrupted exploratory trip, with about 8:12 from clicking Start through the end of the recording. Both choices passed on WebGPU. At 1080p High the median was 60.05 fps during the tow route and 60.00 fps during deorbit. The full WebGL2 deorbit run measured 59.97 fps. See [measurements and limitations](PLAYTEST.md) for the test setup, frame windows and the blind attempts.

### Production milestones

All of these times are UTC on 21 December 2026. The phase clock began at 21:25.

| UTC | Work completed |
| --- | --- |
| 21:48:10 | Greybox route, both decisions, fault injections, camera and settings checks. The art was kept in a separate staging area until this gate passed. |
| 22:10:50 | One lighting bake recovered from the GPU pod and termination confirmed by the API. |
| 22:29:48 | Live docking, cabin, corridor, bay, sliding door, greenhouse, cupola, tablet and exterior scenes all had production geometry. |
| 22:34:32 | First full 1080p WebGPU deorbit test with the complete sound mix. |
| 22:57:36 | Feature freeze after the first blind test, grip and crank refinements, docking recess and cupola response. |
| 23:16:04 | Final build. The second pilot's handhold and clearance issues prompted the last two fixes. |
| 23:18:36 | All eight checkpoints and the cupola regression passed on the final files. |
| 23:29:37 | Both WebGPU branches, settings and fault injection passed. |
| 23:33:20 | WebGL2 deorbit passed. |
| 23:42:03 | Recorded WebGPU flight and A/V checks passed. |
| 23:44 | Compared all 16 pairs with the movie and checked release files, credits and delivery. |

## Higgsfield workflow

**846.5 credits for 68 jobs.** I counted the quoted price for each submitted job. All 68 completed. The [selection gallery](higgsfield/index.html) includes the candidates and the reasons behind the picks. The [receipt log](HIGGSFIELD.md) records every call in UTC, with job identifiers and full prompts. All generation used the Higgsfield MCP.

The starting images are nine frames from the finished LANTERN production. They show the wheel, bridge, transit corridor, recorder, compartment 05, horticultural unit, cupola, tablet and tow. The seven external reference stills stayed out of the asset pipeline. The style line connects the scenes through ivory enamel, aged petrol-blue fittings and marigold handholds.

### Hardware and characters

Nano Banana 3 produced the three-view sheets. I inspected and cropped a single informative view from each for Tripo P2 with UVs and detailed PBR textures. Each row costs 2 credits for the sheet and 37 for the textured mesh. For the two characters, Meshy rigging added 8 credits each and returned a skeleton with idle animation. Tripo's forward axes varied. Meshy initially bound some glove vertices to the torso. The game’s conversion scripts realign the axes, reweight the meshes and give the glove fingers and the robot’s mechanical parts their own joints. The runtime combines the idle animation with reach, grip and tracking.

| Subject | Nano Banana 3 · 2 | Tripo P2 · 37 | Meshy · 8 | Credits |
| --- | --- | --- | --- | ---: |
| Pressure suit | [suit.png](higgsfield/suit.png) | [suit3.glb](higgsfield/suit3.glb) | [suitBones.glb](higgsfield/suitBones.glb) | 47 |
| Recorder | [salvage.png](higgsfield/salvage.png) | [salvage3.glb](higgsfield/salvage3.glb) | — | 39 |
| Hatch 05 | [gate.png](higgsfield/gate.png) | [gate3.glb](higgsfield/gate3.glb) | — | 39 |
| Tug 9 | [towboat.png](higgsfield/towboat.png) | [towboat3.glb](higgsfield/towboat3.glb) | — | 39 |
| Dock A | [berth.png](higgsfield/berth.png) | [berth3.glb](higgsfield/berth3.glb) | — | 39 |
| Corridor lockers | [passage.png](higgsfield/passage.png) | [passage3.glb](higgsfield/passage3.glb) | — | 39 |
| Avionics bays | [current.png](higgsfield/current.png) | [current3.glb](higgsfield/current3.glb) | — | 39 |
| Hydroponic rack | [greens.png](higgsfield/greens.png) | [greens3.glb](higgsfield/greens3.glb) | — | 39 |
| Tomatoes | [harvest.png](higgsfield/harvest.png) | [harvest3.glb](higgsfield/harvest3.glb) | — | 39 |
| G-03 | [keeper.png](higgsfield/keeper.png) | [keeper3.glb](higgsfield/keeper3.glb) | [keeperBones.glb](higgsfield/keeperBones.glb) | 47 |
| Release crank | [wheel.png](higgsfield/wheel.png) | [wheel3.glb](higgsfield/wheel3.glb) | — | 39 |
| Tablet | [pilot.png](higgsfield/pilot.png) | [pilot3.glb](higgsfield/pilot3.glb) | — | 39 |
| Station spine | [fuselage.png](higgsfield/fuselage.png) | [fuselage3.glb](higgsfield/fuselage3.glb) | — | 39 |
| Habitat wheel | [halo.png](higgsfield/halo.png) | [halo3.glb](higgsfield/halo3.glb) | — | 39 |
| Cockpit CRT | [console.png](higgsfield/console.png) | [console3.glb](higgsfield/console3.glb) | — | 39 |
| Cockpit sticks | [stick.png](higgsfield/stick.png) | [stick3.glb](higgsfield/stick3.glb) | — | 39 |
| Pressure frames | [rib.png](higgsfield/rib.png) | [rib3.glb](higgsfield/rib3.glb) | — | 39 |
| Water pouch | [bottle.png](higgsfield/bottle.png) | [bottle3.glb](higgsfield/bottle3.glb) | — | 39 |

The 18 reconstructions and two skeletons cost **718 credits** including their source sheets. Browser payloads retain the original textured geometry with Meshopt compression and WebP maps. [Mesh packer checks](studio/STATIC.md) cover orientation and indexed triangles. [Character notes](studio/motion.md) cover the fitted rigs.

### Planet, interiors and typography

Nano Banana 3 supplied 21 additional images at 2 credits each, **42 credits**. Text and numbers that depend on the simulation are drawn at runtime. The planet maps supply surface detail. The station, atmosphere and camera move independently of them.

| Game use | Selected result | Credits |
| --- | --- | ---: |
| Daylight Earth | [pelagic.png](higgsfield/pelagic.png) | 2 |
| Night Earth | [sodium.png](higgsfield/sodium.png) | 2 |
| Aurora | [crown.png](higgsfield/crown.png) | 2 |
| Collector mirror | [prism.png](higgsfield/prism.png) | 2 |
| Solar panels | [array.png](higgsfield/array.png) | 2 |
| Transfer deck | [tread.png](higgsfield/tread.png) | 2 |
| Ceiling trays | [sill.png](higgsfield/sill.png) | 2 |
| Enamel lining | [liner.png](higgsfield/liner.png) | 2 |
| Growing deck | [roverDeck.png](higgsfield/roverDeck.png) | 2 |
| Bay conduits | [bus.png](higgsfield/bus.png) | 2 |
| Cockpit controls | [control.png](higgsfield/control.png) | 2 |
| Canopy struts | [cameraShell.png](higgsfield/cameraShell.png) | 2 |
| Wordmark | [ident.png](higgsfield/ident.png) | 2 |
| Mission patch | [badge.png](higgsfield/badge.png) | 2 |
| Lock check | [inventory.png](higgsfield/inventory.png) | 2 |
| Wayfinding | [labels.png](higgsfield/labels.png) | 2 |
| Insulation | [flax.png](higgsfield/flax.png) | 2 |
| Handrails | [gasket.png](higgsfield/gasket.png) | 2 |
| Visor dust | [visor.png](higgsfield/visor.png) | 2 |
| Row signs | [plants.png](higgsfield/plants.png) | 2 |
| Basil | [flux.png](higgsfield/flux.png) | 2 |

### Motion and sound

Seedance 2.6 animated the original opening shot for the tug’s auxiliary monitor. The moving title and the two endings use the live scene. Mirelo supplied short contact, fluid and motor sounds. The combined cost was **86.5 credits**.

| Model | Use | Selected result | Credits |
| --- | --- | --- | ---: |
| Seedance 2.6 | Tug video monitor | [glasswake.mp4](higgsfield/glasswake.mp4) | 80 |
| Mirelo | Docking ring | [collar.mp3](higgsfield/collar.mp3) | 0.75 |
| Mirelo | Recorder latch | [isolator.mp3](higgsfield/isolator.mp3) | 0.5 |
| Mirelo | Release crank | [spool.mp3](higgsfield/spool.mp3) | 1 |
| Mirelo | Hatch 05 | [breach.mp3](higgsfield/breach.mp3) | 1 |
| Mirelo | G-03 | [irrigate.mp3](higgsfield/irrigate.mp3) | 0.75 |
| Mirelo | G-03 | [track.mp3](higgsfield/track.mp3) | 1.5 |
| Mirelo | G-03 | [nod.mp3](higgsfield/nod.mp3) | 0.5 |
| Mirelo | Handrails | [mitt.mp3](higgsfield/mitt.mp3) | 0.5 |

## How the station works

Three.js 0.188.0 runs a single player camera. The flight solver integrates translation at steps no longer than 1/120 s, with local rotations, momentum, impulse transfer and contact limits. There are no scene buttons or chapter jumps in the interface. The tug has a displaced lens centre so the pilot can sight the berth through the upper glass. Each hand reaches a moving grip on the physical controls. During EVA the same viewpoint carries the inspection lamp.

The CRT is a live texture. Its aiming mark, range and speed come from the solver. The right-hand screen plays the 5.04-second Seedance loop during the approach. The loop is illustrative and stays on its own track as the pilot steers. The main view is always live geometry. Tow and deorbit use two different camera paths. The first takes the film’s exterior observing position, while the second keeps the viewer inside the tug.

### Lighting

One game pod ran the [C++ path tracer](buildtools/lumen/README.md) with the film’s lighting tables. I used a simplified occlusion model of the pressurised rooms, trays and console. The bake traces static surfaces at 128 samples per texel and probes at 256 samples. The [five fields](buildtools/lumen/MAPPING.md) hold permanent and switched light, ambient visibility, direct fractions and the cockpit volume. All five transfers passed SHA-256 verification before termination. The compressed radiance values are decoded in TSL. Directional highlights and light spill across the opening door are approximations in the runtime shader.

The planet combines the day and night maps with a moving atmosphere and aurora. The gold reflector uses individual facets. A moving sun, visor lamp, task lights and switched cabin circuits change the illumination as events unfold. High and Medium use AgX and a bloom pass. Low draws directly to the screen with AgX at reduced resolution. The live light volumes approximate scattering through suspended dust.

### Audio

The [sound exporter](buildtools/audio/README.md) calls the original C++ voices in isolation. Four banks contain 58 clips, including the room response. The eight Mirelo recordings supply mechanical details, from a glove striking a rail to G-03’s tracks, servos and mist. All twelve files together occupy 8,757,067 bytes. Web Audio positions cabin sources relative to the player with HRTF panning. The suit stays at the listener. Activity changes the breathing intervals. The exterior mix carries breathing and vibrations conducted through the tug.

## What changed from the film

- **Flight and time.** The film compresses the approach into ten seconds. The game starts off centre, teaches all six axes and lets the pilot coast, brake or miss. The suit has limited gas. Its small emergency accumulator can recover up to 12% at rest so a player cannot strand themselves. Reaching a rail restores the whole reserve. Docking transfers directly into the corridor. There is no playable airlock cycling sequence.
- **Hands and hardware.** Tripo supplied the surfaces. The suit shows just the first-person sleeves and gloves. The conversion and joint controls correct a human rig that did not fit the mechanical crawler or the hand grips. The runtime drops 292 detached sleeve triangles. The finger poses approximate contact and can still intersect a grip or bezel. Recorder removal and the rotating valve use constrained motion, with some tolerance for aiming. The display gives a percentage on the valve so the player can release and grip again.
- **Rooms and plants.** The pressure frames repeat, and the same racks, plant sheets and 3D vines recur along the aisle. The 1,204 plants are the station manifest. The scene instantiates representative crops, without an individual simulation for each plant. Fine labels on distant reconstruction textures blur. The major stencils, numbers and screens are rendered separately.
- **Light and movement.** The movie has authored views and full path tracing. The game uses the traced room fields, dynamic shading and additive volumes. High adds half-resolution, 12-sample screen-space contact shadows, with a 29 cm sampling radius. Small gaps, glare and near-screen edges can look softer or shimmer as the player turns. The planet and aurora use mapped layers. The smaller auxiliary monitor loops the same shot regardless of how the tug manoeuvres.
- **Pilot decisions.** The tablet counts down from the film’s 14:22:07 in hours, minutes and seconds while in use. A checkpoint restores the start of a beat, including a new tablet countdown. It does not replay previous inputs. Each ending has a short guided camera move. The pilot gets control back through the title menu. I omitted a separate flight briefing and used the title objective and in-flight guidance. The only Seedance display is the starboard monitor.

## Compute and asset budget

The only game pod was `lantern-game2-7366369932`, an RTX 4090. The [deletion receipt](records/pod/lantern-game2-7366369932/receipt.json) includes the follow-up 404 and the empty list. The [billing-time listing](records/pod/lantern-game2-7366369932/list.json) and [final sweep at 23:43:07](records/pod/lantern-game2-7366369932/final.json) both returned zero game pods. [RunPod billing](records/pod/lantern-game2-7366369932/billing.json) posted 0.477283 minutes at a total of **$0.007080** including disk, rounded to six decimals. With the $2.680005 carry-forward the [shared ledger](../SPEND.md) ends at **$2.687085** out of $10. No further GPU work is pending.

The separate Higgsfield budget used **846.5 of 900 credits** and stopped below 850. I verified the 68 unique job IDs against the gallery, receipt log and local originals. Forty-eight jobs accepted text prompts and all include the same style line. The 18 image-to-mesh and two rigging steps accept their source files directly without a text prompt.

### Play length and scope

Both independent first-time test agents docked, extracted the recorder and chose to protect the plants. They took **6:29** and **7:25** respectively from Start. Both beat the lower end of the intended 8–15 minutes. The 8:39 pre-release recording included inspecting controls, trying a second approach, pushing loose equipment, looking into the planting trays and watching the robot follow. I kept time under the player's control. The original reason the crew left and the contents of the recorder remain unexplained, as in the film.

One late test informed the handhold and clearance fixes. The short grips by the window now recharge the suit, and G-03 moves aside as the pilot closes the last metre. Their geometry is unchanged. At maximum reach the animated arm can look stretched. Controller support uses the browser standard mapping. Testing covered simulated pad readings and the help screens. I could not test a physical pad. The game targets desktop input and has no touch interface.

## Visual review

I compared [all nine scenes and seven additional views](screens/index.html) to the original film frames. The silhouette of the mirror, white wheel and spine survives the shift to real time. The wider cockpit field of view makes the central CRT smaller, and the extra live monitor competes with the main window. The corridor light shafts are more conspicuous, while the loose effects take longer to reach the player. The recorder and wheel have recognisable grips and wear. They lack some of the film's sharp etched detail.

The largest differences are in the greenhouse and at the window. The game uses greener, more repetitive trays and fewer distinct fruits. G-03’s beams flare more strongly and briefly wash out its face. At night, the game has brighter city networks, a larger expanse of lights under the station and a less sharply defined sunburst. The tablet has an extra command and a physical Enter label so either choice can be made. The full HUD remains visible in the captures. The alternate view is original to the game.
