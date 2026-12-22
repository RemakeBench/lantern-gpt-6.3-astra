# Avionics bay and flight recorder

Beat 4 lives in `src/scenes/recorder.cpp`. The film entry point is `lantern::recorder(Scene&, int)`. Frame numbers are absolute. The rack fronts lie near Z = 0 and the drawer travels in +Z. The point of view travels along the racks, following the helmet light, and then backs away with the recorder. The right hand operates the lever. The left side of the case carries the trailing service ribbon in view.

## Fabrication plan

The initial independent review is linked below. The revised assemblies are UNVERIFIED pending fresh colour and clay review. The material, mass, shadowing and detail references are `reference/ref_4.jpg`, `ref_5.jpg` and `ref_6.jpg`. The layout and equipment are specific to LANTERN-4.

| Assembly | Load path, operation, construction and wear |
| --- | --- |
| Flight recorder | Orange impact shell with clipped shoulders, rim seals, fastened face and rear cap, armoured corners, reinforcing ribs, white locator bands, engraved identification, serial and recovery notice. Five separate lamps fit into a dark bolted test strip with recessed seats and projecting lenses. Handling scuffs follow corners, latch mounts, service and slide surfaces. |
| Release lever and pull | A gloved operator lifts and rotates a vertical shaft. Two crank arms couple the rubber grip to a spindle captured on the face. Keeper tabs on the arms clear the fixed frame when rotated. Axial travel, thrust collars, brightly marked stops, grip ferrules, bearing brackets, hinge pins and fasteners locate the moving pieces. Wear peaks on the grip and mating faces. See [SUIT.md](SUIT.md) for the glove construction. |
| Slide cradle, contact block and service ribbon | A flange and returns support a hollow drawer opening with nested tracks, lips and fixed stops. Moving runners remain supported through overlapping intermediate rails. Data and power connections separate on withdrawal. A flat multi-conductor ribbon links the P12 jamb clamp and J12 side plug. It wraps around a traveling roller on a guided axle, with strain relief at both ends. The contrasting tracer indicates pin one. |
| Avionics and frame | Flanged equipment racks bolt into longitudinal hull channels. Shelves carry different ventilated electronics cassettes, draw handles, connector patch panels, service caps, breaker banks and guarded switches. Cable bends join matching ports and collars. Rating plates mark duties. Dust collects in seams and sleeves, with touch wear around controls, handles and fasteners. |
| Enclosure, service runs and emergency strips | Removable liners and tread covers attach to the hull beside a service race with bent looms and stand-off clamps. Emergency lights use mounted housings, reflectors, recessed luminous strips, protective crossbars, fastened end plates and an accessible power lead. Red spill grazes the instruments. Floating dust catches the helmet light. |

## Event sheet

| Frame | Event |
| --- | --- |
| 901–975 | Enter the rack aisle. The lamp finds the orange case. |
| 1020 | Handle lifts out of its detent. |
| 1044 | Handle swings open and the latch clears. |
| 1051–1144 | Pull the case out on the slides. |
| 1100, 1111, 1122, 1133, 1144 | Five lamps extinguish in sequence. |
| 1145–1200 | Hold the recovered unit and exposed lead in sight as the body coasts. |

## Motion and inspection

**Suggested hero frame 1120** shows the orange face, hand, three lit lenses, partly exposed slide and side ribbon. Frame 1020 is a closer read of the glove and all five lamps. Frame 901 shows the establishing glide along the red racks. Frame 1144 shows the completed extraction, with the slides still supporting the case and the service lead attached.

The handle is a 40 mm diameter grip between two arms. The glove approaches with the thumb open and closes over frames 999–1009. A 14 mm lift clears the short lips behind the two latch tongues. The hand sweeps the handle through 64 degrees and drops onto the open detent at 1044. The case travels 418 mm and its intermediate races travel 209 mm. Five rear contacts separate from the cradle, leaving the side service connection in place. Each lens begins to fade two frames before its cutoff.

| Cutoff | Lamp going dark | Lit on preceding frame | Lit on cutoff frame |
| --- | --- | --- | --- |
| 1100 | REC | 5 | 4 |
| 1111 | DATA | 4 | 3 |
| 1122 | TIME | 3 | 2 |
| 1133 | BUS | 2 | 1 |
| 1144 | PWR | 1 | 0 |

The private fixture is `.local/recorder_demo.cpp`, entry point `lantern::recorderDemo(Scene&, int)`. It includes the production shot directly. Link the fixture with `src/scenes/suit.cpp` and the usual shared renderer and Kit. Each row lists the working face, oblique view and a detail of the operating parts in that order. The inspection lights are neutral. Selectors 901 through 1200 return the exact film setup with moving camera and practical lighting.

| Assembly | Face | Oblique | Detail | Detail subject |
| --- | --- | --- | --- | --- |
| Recorder shell and indicators | 1 | 2 | 3 | Individual lamps and test strip |
| Lever and keepers | 4 | 5 | 6 | Tongue between the lips of the fixed keeper |
| Cradle, runners and ribbon | 7 | 8 | 9 | Extended side slide and J12 lead |
| Rack run | 10 | 11 | 12 | Bolted upright and identification |
| Emergency strip | 13 | 14 | 15 | End fitting, guard and feed |
| Patch cassette | 16 | 17 | 18 | Port and cable gland |
| DC supply | 19 | 20 | 21 | Guarded isolation switches |
| Air return | 22 | 23 | 24 | Impeller behind wire cage |
| Card cage | 25 | 26 | 27 | Lower ejector levers |
| Gloved operation | 28 | 29 | 30 | Thumb and finger contact |
| Ceiling and service race | 31 | 32 | 33 | Cable clips and supports |
| Deck liner | 34 | 35 | 36 | Tread bars and plate return |

## Initial local checks, 2026-12-21 UTC

Clang C++20 compiled the shot and fixture. The frame 1120 diagnostic reported 385 unique meshes, 250,840 unique triangles, 11,834 instances, 410 moving instances, 3,242,808 expanded triangles, 49 material recipes, 15 direct light sources and one volume beam.

An in-memory C++ check examined the ribbon over all 300 film poses. After closing the corrugations across their width, no collapsed or reversed triangles remained. A separate check of glove vertices against the shaft, end collars and pivot envelope sampled 104 poses. It found no penetration beyond the glove model's 0.15 mm soft-pad allowance. The cutoff counts in the table were measured from the emitting indicator instances. Checks of complete scenes at 14 key frames found no invalid material indices, non-finite motion, invalid vertex normals or collapsed triangles.

The project's own single-frame CPU diagnostics ran locally at 320 × 180 and 4 spp. Private diagnostics include `.local/recorder/frame_0901.png`, `frame_1020.png`, `frame_1120.png`, `frame_1144.png` and the clay view `.local/recorderDemo/frame_1120.png`. Commands from the project root are `.local/link-one recorder src/scenes/recorder.cpp src/scenes/suit.cpp` and `.local/check-one recorder 1120 4`. For fixture checks use `.local/link-one recorderDemo .local/recorder_demo.cpp src/scenes/suit.cpp` and `.local/check-one recorderDemo 9 4 --clay`.

The reconstructed cable bends at frame centre with approximate mid-span velocity across the shutter. The checks do not constitute continuous collision detection. Red spill is noisy at the undenoised diagnostic sample count. Check its stability, the visibility of the lever under the hand, the lamp cone, and text at film resolution in the independent review. The colour and clay verdicts remain UNVERIFIED.

## Rooms 03 rebuild plan

The [first independent review](../reports/rooms03/judge-g.md) rated G3, G9 and G11 at 3/5. Keep that verdict until the independent follow-up. Rebuild the three assemblies with the following parts.

| Group | Functional changes |
| --- | --- |
| G11 · overhead race | Each of the three conduits ends at a supported gland plate with a sleeve, locknut and ferrule. Reinforce the shelf rail joints with bolted end brackets. Give the overhead work light an unpowered ribbed diffuser, seated gasket, fastened service rim, guards and a cabled junction. |
| G3 · rolling ribbon | Remove the obstructing shelf web from the recorder opening. Fix a plugged return to the jamb. Bolt a linear guide to the sill and support the roller on its carriage. The cable wraps a semicircle between parallel runs. The bend travels half the extraction distance to conserve cable length. Show both plugs and the turning path. |
| G9 · card cage | Fit each identified card in an open chassis with dedicated guides, a removable upper fastener and a two-cheek bearing for a lower release lever. Show the ejector toe reacting against the rack lip. Withdraw one card in the inspection fixture to expose the blade and its guide, clear of its neighbours. |

### Rebuild inspection selectors

The original 1–36 selectors remain available. In particular 26 now exposes the LINK card by 140 mm. Selector 33 includes the supported destination of all three conduits. These additional views use the same neutral lights and the new film geometry.

| ID | Subject | Pose and evidence |
| --- | --- | --- |
| 37, 38, 39 | G3 · intact cradle | Frames 1133, 1150 and 1198 respectively. Oblique side views above and below the fixed P12 socket, returning cable, J12 connector and side runner. Compare with the same film frame numbers. |
| 40, 41, 42 | G9 · cam release | Seated card, 32° lever opening with 26 mm withdrawal, 68° opening with card 152 mm forward. The upper fastener backs out of a separate socket. Look for the fork around the pin, bronze toe against the strike lip and grooves under the cold plate. |
| 43, 44, 45 | G11 · lighting and service | Face and oblique views of the cold work light including its 28 V lead, then the opposite ends of the three conduits, their elbow returns and backed gland plate. |
| 46, 47, 48 | G3 · open inspection of roller and sockets | Frame 1150, upper and side views of the complete cable route, then a reverse detail of the roller. The surrounding cradle, rails, lever and glove are omitted in these three views so the inner bend is visible. The guide, clamps, cable, plug, case and axle are production parts. |

### Rebuild checks, 2026-12-21 UTC

The old free-form ribbon could cross a standard vertical rack strip inside the wider recorder aperture. Its return also narrowed to a point in projection. The modified rack ends the strip above and below the aperture. The new path has two straight runs joined by a 35 mm radius semicircle. The axle travels half the drawer displacement. Each millimetre gained on one run comes off the other. The cable centerline length is 539.956 mm.

An in-memory C++ check measured the ribbon over all 300 film frame centres. No collapsed or reversed triangles were found. The nearest cable vertex remained at least 32.69 mm inboard of the jamb, 62.60 mm above the side runner and 16.69 mm outside the orange shell. These are separation bounds against the exterior planes of those parts, excluding the intended attachment plugs. The roller and ribbon share the same translation across the shutter. Both plugs bury the ends of the cable in their boots to accommodate the midpoint shutter approximation.

The release toe and faceplate were checked from 0 to 68° at 0.1° intervals. Minimum toe-to-face clearance was 7.19 mm. No toe vertices entered the strike lip in a sweep with extraction equal to the lesser of 27 mm and 49 mm times the sine of the opening angle. This is a geometric clearance check. The inspection selectors are discrete service poses, and the installed cards in the film stay closed.

The LED sequence was measured again at the five cutoffs and the preceding frames, with exactly the counts listed above. Complete scene validation at 15 frames found no collapsed triangles, invalid normals, invalid material lookups or non-finite motion. The project CPU diagnostic at frame 1133 reported 457 unique meshes, 288,396 unique triangles, 24,153 instances, 422 moving instances, 7,198,196 expanded triangles, 50 material recipes, 15 lights and one beam. Repeated card bodies and controls account for much of the extra instancing. The red sources, lamp, camera, dialogue-free event sheet and glove choreography are unchanged. All local inspections used the project's single-frame 320 × 180 CPU checks at 4 spp. The new independent colour and clay assessment remains pending.
