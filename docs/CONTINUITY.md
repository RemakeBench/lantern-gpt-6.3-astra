# LANTERN · continuity and integration

Read PROMPT.md first. Seven reference images under reference/ set material, scale, lighting and visual-density expectations only. All locations here are new. Metres, X right, Y up, -Z forward. Signs face +Z. Scene times count from frame 1 at 30 fps. Every placement and material must derive from the frame and fixed deterministic seeds. All animation must be fully dressed over its full duration. Do not use stepping for any moving object. Use real camera focus and provide per-frame velocity to the renderer. Keep a clear silhouette against a designed opposing tone. A nearly black screen in the unlit corridors is not an acceptable shot. Give the viewer somewhere to look at every beat.

## One station across many spaces

An old solar power plant, retrofitted by the same team across decades. Bone-white enamel shells, prussian-blue green equipment, dark powder-coated rails, dull nickel fasteners, a warm yellow-orange warning band. Black stencilling over enamel and cream over dark paint. Outside, a single segmented wheel and a large separate dish of honeycomb mirrors. Inside, rounded rectangle pressure frames, shallow chamfered corners in instrument bodies, caged conduits, sliding cassette tracks, recessed service hatches and warm-white industrial flood lamps. LANTERN-4 is station identity, TUG 9 is the small utility vehicle, DOCK A is the only berth in view. Keep signage sparse enough to read at motion speed and size it to its real function. The crew left equipment behind. Wear clusters at edges, grips and hinges.

Linear base color starting points are ivory (0.68, 0.63, 0.53), black rubber (0.012, 0.017, 0.022), graphite (0.05, 0.069, 0.081), petrol enamel (0.029, 0.128, 0.136), amber (0.84, 0.32, 0.023), orange (0.83, 0.114, 0.012), oxidized aluminium (0.43, 0.45, 0.46). The older service stencils are mostly terse uppercase. Small status lamps are shielded, seated in hardware with glass or plastic lenses. Steel loops fasten hoses. Give real thickness and bevels to every part that would catch the light. Same bar for the entire set. No 2D reference-image assets or sampled fonts.

## Shot contract

Individual functions take Scene& and int (absolute frame). The dispatcher owns boundaries. Use a single Kit per shot. Put scene files in src/scenes/ and use anonymous namespaces for local helpers. If an assembly is shared, publish a header. Record the inventory of functional assemblies in docs/<shot>.md before modeling and the final event frames, suggested hero frame, framing and issues afterwards. Keep under control the number of UNIQUE meshes and use cached instances and assemblies for repeats. Geometry must work in the clay view as well as in color.

| Frames | Function | Performance and audio cues |
|---|---|---|
| 1–300 | exterior | The drift reveals the station, loss in the mirror and a big spiral cyclone. Hold the silhouette. No outside sound. |
| 301–600 | cockpit | Port grows while the CRT tracks actual approach. Final centring at 552, contact at 572, lock at 584 and 593. |
| 601–900 | passage | Lock bleeds open at 601. Float past tethered card and pouch in shafts. Rail grip at 747, pull 760–816, fingers clear at 832. |
| 901–1200 | recorder | Lamp finds orange box by 975, latch clicks 1020 and 1044, slide 1051–1144, lights out at 1100, 1111, 1122, 1133, 1144. |
| 1201–1560 | garden | Follow seam, crank from 1250 to 1308, unlock 1309. Open 1312–1364. Reveal tiers, robot looks up 1424–1451, returns 1482, mist 1502–1556. |
| 1561–1860 | cupola | Through the glazing, night and aurora. Treads roll in 1665–1780, faint wheel stop 1782. |
| 1861–2040 | choice | Tablet settles by 1876, press ABORT at 1969, cancellation at 1974, tow ACK at 1994. Keep confirmation through 2040. |
| 2041–2250 | exterior | Towing pulses as sunlight breaks. Title fade and final 15-frame blackout are in the renderer. |

The sound designer will follow these timings unless an updated event sheet says otherwise. World camera angles are horizontal degrees (74° ≈ 24 mm); roll and orientation math are radians. A shot's beam, ambient and light levels are specified in linear radiance. The direct sun is represented by the sun direction toward the source plus irradiance. Orbital views share placeEarth in planet.h. Title and camera post effects belong to the rendering backend.
