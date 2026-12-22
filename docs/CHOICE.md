# LANTERN handheld terminal

## Integration

The film calls `lantern::choice(Scene&, int)` at frames 1861–2040. The shot uses one Kit. The last cupola pose anchors the eye, the view tips toward the hands and the cupola set stays in world space. The screen, switch and pressure gloves share a moving frame. The detached review fixture in `.local/choice_demo.cpp` includes the film source, so link it in place of `choice.cpp` when selecting `lantern::choiceDemo(Scene&, int)`. Both entries depend on the cupola, station, robot, plants and suit modules.

## Functional inventory before modelling

| Assembly | How it is built and used |
| --- | --- |
| Portable command terminal | Split die-cast enclosure closed over a thin seal. Replaceable impact boots wrap the corners. Screws retain the boots outside the pressure glove grip. A recessed grip on each side keeps the fingers clear of the battery door and the thumbs clear of the glass. A bolted battery cover, sprung catch and charging pads face the cradle. A pinned eye accepts a tether. Edge wear collects at the feet, top moulding, catch, and thumb rests. |
| Protected display | Socket screws hold the display retainer into the case. A compression lip and elastomer seal seat the thick transparent cover over a recessed luminous panel. Hand-drawn characters, status rules and an indicator diagram are physical geometry under the cover. A fixed equipment strip identifies the station. A shielded status lamp and a sounder grille sit outside the reading area. |
| Glove controls | The left thumb rests below two tactile brightness keys. The right thumb crosses a gap from a textured landing to a large illuminated ABORT key. A raised guard protects the key during handling. A collar guides the moving plunger and translucent cap. The key bottoms out under the thumb pad, the warning light extinguishes, then the cap returns as the thumb clears it. The key and socket carry handling wear. |
| Pressure gloves and sleeves | Shared assemblies from SUIT.md. Four gripping fingers on each hand curl round the edge and bear on the flat back. The thumbs oppose the grip at the front. The wrists and sleeves move with the hands while the elbows stay near the body. |

## Performance plan

The terminal settles by 1876. The right thumb bottoms the key at 1969, the burn cancels at 1974 and the tug acknowledges at 1994. The confirmation remains on the display until the hard cut at 2041. The clock is the fixed time specified for the decision screen.

## Shot and timing

The case measures 390 × 212 × 30 mm between the guards. The display faces the wearer at about 33 cm through a separate 2 mm low-reflection cover. The 74° eye shares the end pose of the cupola, tips down toward the readout and tracks the right thumb with a small lag. The final still selection should include **1910** for the warning, **1969** for the press and **2008** for the reply.

| Film frames | Visible action |
| --- | --- |
| 1861–1876 | The lower edge of the terminal enters from below the frame. Night lights and aurora remain behind it. |
| 1876–1939 | The left thumb bears on the ribbed landing. The operator reads the warning and the plant count. |
| 1940–1964 | The right thumb lifts from its own landing, crosses above the switch bezel and touches the cap. |
| 1964–1969 | The cap travels 5.2 mm. ABORT dims and ARM goes out on frame 1969. |
| 1974 | The display changes to the cancellation and dispatched tow request. The thumb is still down. |
| 1976–1981 | The key returns under the glove. |
| 1981–2005 | The thumb moves clear. The RX pilot and final acknowledgement appear together at 1994. |
| 2005–2040 | The operator holds the confirmation in view. |

## Inspection manifest

The private fixture uses its own frame IDs. Render both clay and colour for independent review. These assemblies share the terminal and the inspection views.

| Assembly | Face | Three-quarter | Detail | Additional | Verdict |
| --- | --- | --- | --- | --- | --- |
| Portable command terminal | 1 | 2 | 5, tether | 4, battery and cradle | UNVERIFIED pending pod review |
| Display, retainer and lamps | 1 | 10 | 14, character bed | 12, receipt | UNVERIFIED pending pod review |
| Thumb controls | 1 | 2 | 3, stop and switch | 13, brightness controls | UNVERIFIED pending pod review |
| Grip and articulated thumb | 6 | 7 | 8, key down | 9, approach and 11, rear | UNVERIFIED pending pod review |

## Local diagnostic evidence

At the warning pose the device alone uses 149 unique meshes, 357 instances and 118,860 triangles after instancing. The shared scene at 1910 has 1,202 unique meshes and 10,972 instances in the checked build.

- The scene and fixture both compiled with Clang C++20. The geometry fixture checked the terminal at 1910, 1969, 1974 and 1994 for finite vertices, normals, face orientation and volume. It checked welded edge balance on solid parts, with stroke lettering excluded from that topology check as in `tests/kit_test.cpp`.
- A private clearance test sampled all 180 poses. It checked glove vertices against the case, control and guard bounds with a 0.25 mm soft-contact allowance. The left grip moved 6 mm up after the first check. The largest measured distance from the commanded contact point to the nearest thumb pad vertex during key travel was below 0.000005 mm. This checks frame centres and uses bounds for the fittings. It is not full swept collision detection.
- Projecting the text into the 960 × 540 camera from 1876 through 2040 gives minimum cap heights of 22.5 pixels for the warning labels, 38.4 for the plant count, 19.3 for the acknowledgement and 20.1 for ABORT. This estimate excludes refraction and motion blur.
- Individual CPU diagnostics at 320 × 180, 4 spp used `.local/link-one` and `.local/check-one`. The latest integrated frames are `.local/choice/frame_1910.png`, `.local/choice/frame_1969.png` and `.local/choice/frame_2008.png`. Low-sample reflections of the grow lights speckle the display. Check glass noise, the small physical labels and the separate amber and mint lamp transitions on the pod and in playback.
