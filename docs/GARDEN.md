# Warm light, frames 1201–1560

## Construction plan

| Assembly | Loads, contact and access |
| --- | --- |
| Access gallery | Short, rounded transverse ribs support paired inset equipment panels between the avionics bay and the greenhouse. Covers have perimeter gaskets, lift handles, fixings and return grilles. Parallel utility lines run through collars behind grab rails with worn enamel and bracket feet. Guarded emergency lamps wash the rails. Removable tread panels sit on a steel subfloor with dark seams and non-slip inserts. |
| Greenhouse hatch | A rounded pressure frame surrounds the opening. A weather strip, low illuminated gap, sacrificial toe plate and painted warning tread mark the sill. A single reinforced door rides left on flanged trolley wheels carried by clamps above the stiffened door leaf. A fixed girder carries the trolley, an actuator, guide, stops and closing sockets. The access-side wall leaves clearance for the leaf. Gasketed service covers, screwed placards and cable glands allow inspection. |
| Release crank | A sealed boss and outer packing ring carry the shaft to the retractable locking dogs. A spoked wheel is keyed to its hub under a bolted cap. A swivel on one spoke carries a vertical handgrip, with a clear space behind it for fingers, a two-sided yoke, a stop and bearings. The worn hand contact stays vertical on its swivel during rotation. Colour bands and a direction arrow mark travel. The right suit glove grips the actual handle. |
| Growing aisle | Scuffed, deck-mounted steel runners between the racks form the crawler lane. Removable inspection plates, grilles, anti-slip gutters and access fasteners flank it. Wall piers and crown beams support overhead pipework and a guarded run of suspended inspection lamps with an electrical feed. The aft portal frames the entrance to the cupola. The misting robot, hydroponic channels, plants and glove use the shared assemblies in ROBOT.md, PLANTS.md and SUIT.md. Refracting drops use closed, gently deformed water volumes, with free particles moving independently of the rack-mounted dew. |

## Layout for the adjoining shots

Metres. Hatch at Z = 0. Finished deck Y = 0 with .066, .094, .108 slate paint, brushed steel near X = ±.5, headroom 2.80, inner hull width 4.16. Six pairs of racks at X = ±1.30 and Z = −1.60 − 2.12i, facing inward. The +X serial is 2i, −X is 2i+1. Power varies from .24 to 1.05 by bay, returning to 1 in the last pair. G-03 works at the second starboard rack. Aft portal Z = −13.37 with a clear opening 1.82 wide, 2.25 high, open to the deck. The cupola origin is Z = −16.06 in this space.

## Timing

The seam leads to a right-handed crank at 1250–1308. Release at 1309 precedes powered travel 1312–1364. Enter between the rows, closing the distance to G-03 as it turns during 1424–1451. It looks away at 1482 and waters the middle tier during 1502–1556. Examine frames 1463 and 1533 for the pause and the jet. The first independent review of the garden passed all five units. Updated views remain UNVERIFIED.

## Film and review manifest

The film entry point is `lantern::garden(Scene&,int)`. The camera makes a single continuous flight. Aim, focus, eye velocity and target velocity follow its Hermite path. The second starboard rack carries basil at the watering target. A dozen signed bays hold 504 plants of five species. Every bay has working visible diffusers. The first six bays use individual sampled shelf lights and the distant rows share the aisle lighting. The actual cupola end wall and a glimpse of the day side of Earth close the aisle. The full station mirror is outside this view. Smoke previews leave fine water highlights and the intensity of the overhead lights for higher-resolution review.

| Film frame | Inspect |
| ---: | --- |
| 1201 | Following the golden leak through the blue transfer gallery |
| 1250, 1278, 1308 | Hand on the shaft, passing the midpoint and meeting the stop |
| 1309–1312 | Pins clear the fixed sockets, interlock light changes |
| 1338 | Moving hatch edge, gallery to garden exposure transition |
| 1367 | Wide view of both banks and the uninterrupted crawler track |
| 1411, 1463 | Approach and held eye contact. Use 1463 as primary still |
| 1533 | Nozzle and spray in profile against the receiving leaves |

The diagnostic entry point `lantern::gardenDemo(Scene&,int)` is in `.local/garden_demo.cpp`. It includes `garden.cpp`, so link it in place of that translation unit, with cupola, station, plants, robot, suit and the kit. The selector table applies to both clay and color. The first independent review is recorded in `reports/rooms04/judge-h.md`. The revised geometry and lighting await a new pod review.

| Assembly | Face | Three-quarter | Detail | Additional views |
| --- | ---: | ---: | ---: | --- |
| Access gallery | 1 | 2 | 3 | 4 shows the full gallery |
| Sliding greenhouse hatch | 5 | 6 | 7 | 8 shows the trolley and drive housing |
| Release crank | 9 | 10 | 11 | 12 shows the gloved hand applying torque |
| Growing aisle | 13 | 14 | 15 | 16 shows the lamp, 17 the planted aisle and 18 a refracting water bead. Views 13–16 remove the racks for access |

## Local checks

Checked individual 320 × 180 CPU diagnostics, up to four samples per pixel, with the project renderer. Build the film diagnostic with `.local/link-one garden src/scenes/{garden,cupola,station,plants,robot,suit}.cpp` and run one sample pose with `.local/check-one garden 1463 4`. For the inspection fixture use `.local/link-one gardenDemo .local/garden_demo.cpp src/scenes/{cupola,station,plants,robot,suit}.cpp` and `.local/check-one gardenDemo 11 4`.

The first build of the set alone, including droplets, used 267 unique meshes across 4,891 placements. Geometry probes at 1201, 1268, 1316, 1339, 1463 and 1533 detected no non-finite transforms, failed unit normals, inverted triangle faces or collapsed triangles. The combined setup at 1411 used 772 meshes, 2,182,908 unique triangles and 26,836 placements, including the shared assets. The camera and wrist were measured over the pickup and release. The first approach pass penetrated the handle by about 9 mm. Adjusting the approach, extending the fork and closing the fingers later reduced nominal preload to .149 mm on the 21 mm radius shaft at the stop. This test uses vertices at frame centres, not continuous collision detection. The nearest free droplet centre stayed .131 m from the eye after the door started opening. The free drops drift in zero gravity without solving liquid collisions. The lit air at the sill and opening uses the renderer's finite beams timed to door travel.

## Gate 2 construction plan and changes after review

- Close the exposed corner behind the right access jamb with a folded liner. Carry a stationary, clipped skirting return under both fixed side panels and close the top and bottom of the sliding door pocket. Preserve the working clearance and luminous gap.
- Fit bolted bearing shoes where the canopy posts reach the deck. Seat each vertical return tube in a sealed flanged deck coupling. Give the removable center cover over the third nutrient feed a replacement finish, a service stencil and a screw-retained repair strap clear of the robot.
- Reduce uniform haze and overhead spill after the reveal. Vary shelf output by bay, with local warm pools on working crops, a tired inspection light, cool residual light behind the third row and grazing highlights at the shoulder and plant margins. Keep the original timing, approach, exposure and sightline.

### Large free water beads

The four largest free drops share a closed, dual-contoured liquid surface with a softly joined second lobe. The smaller surface is joined to the larger across a continuous neck, as if the drops have just met. Normalize the volume and center of mass, preserve the IOR, and transport the mesh with the existing translation and spin. Build the field, edge intersections, normal constraints, QEF and connectivity in C++.

Implemented the corner, foot, coupling, repair and light changes above. The base fill after the reveal is now cool, with warm illumination concentrated at the first two pairs and the fixed shelf lights. The air extinction falls from .022 to .0105 per metre as the camera clears the door. The second lamp adds an oblique key behind G-03 and a smaller light skims the edges of the front lettuce. The robot's lamp output is .84 of nominal. The camera and action have their original timings. Checked 1366 and 1463 as single-frame CPU previews of the lighting and inspection view 1 for the closed return.

The C++ field uses a polynomial smooth minimum over two spherical distances. A 44³ grid gives the sign-changing edges. Bisection and a centered gradient produce Hermite points and normals. One regularized quadratic error minimizer per crossed cell solves the tangent planes about the mean crossing, constrained to the cell interior. Each sign change connects the four incident cell vertices, oriented from water to air, with the shorter diagonal dividing each quad. The signed tetrahedral volume and first moment give the scale and pivot. The closed mesh is built once, then instanced on all four paths. The remaining small free drops still use ellipsoids.

The local topology probe found 5,720 vertices, 17,154 edges and 11,436 triangles, with Euler characteristic 2. All edges paired exactly twice in opposite directions, with no inverted faces or invalid normals. Signed volume in normalized coordinates was 4.265596870 against 4.265595981 for the original drop. The center of mass was within 0.00000029 of the origin. A 320 × 180 inspection of selector 18 showed the refracted aisle within the bead. This is a static coalescence shape carried by a rotating trajectory, without a free-surface dynamics solver.
