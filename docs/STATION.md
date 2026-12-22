# LANTERN-4 exterior

## Set coordinates

All positions are metres. Include `scenes/station.h` and call `stationPlant(k,frame)` inside the existing Kit in the cockpit. This includes the hardware at every distance, including the lock. `stationDock(k,frame)` is the lock assembly alone for close inspection. Place the planet and lighting in the caller. The port has its own recessed work lights and docking beacons.

* The centre of the moving pilot's approach target is (0,0,0). The launch approaches along −Z, with +X to pilot's right, +Y up. The eye at contact is (0,.22,3.95), so when the screen reports range D, place the eye at Z = D + 3.95. For example, a cockpit centred on its eye can use `k.push(tr(-dx,-.22f-dy,-dockEyeZ-range),{-vx,-vy,-vz})`, then `stationPlant(k,frame)` and `k.pop()`. The tug exterior appears in the finale only. The canopy looks between the tug's four outboard capture feet.
* The capture ring has a 3.1 m clear diameter, a 3.8 m mating flange, projecting catches up to Z = .51 m and a 6.6 m wide protective shroud. The tunnel runs to a closed pressure door 3.3 m inside. The large DOCK A stencil is above the opening, with additional identification on the pilot's right. Lock pairs close at frames 584 and 593. Start around 22 to 30 m range to see both the spoked ring and the adjoining service platforms through a 74° lens. Elevate the distant target a little in the canopy by aiming slightly down.
* The main spine extends to −110 m. A single habitat wheel about 57 m across surrounds Z = −35. The concentrating dish is about 64 m across and supported on a tilting yoke at the far end. For the greenhouse cupola call `stationMirror(k,frame)` under a transform locating the dish centre in the window view. Local +Z faces the viewer, with the receiver roughly 26 m in front of the centre. For example, `tr(-48,10,-83)*ry(rad(62))` shows a grazing portion in the left of a 74° window. Rotate as needed to catch the last sunlight. The caller can use `stationMirrorPose()` to convert from the local mirror basis into dock coordinates.

## Functional inventory before construction

### A. Habitat and wheel
The pressure volume sits behind curved segmented thermal cassettes. Each cassette has edge returns, compression gaskets, retaining pins, and a removable outer face. Recessed galleries provide inspection windows with frames, dark wells, ventilation grilles, replaceable electrical bays, access steps, safety rails and shielded marker lamps. Circumferential deep ribs transfer load at joints. Piping and cable trays cross the gap between shell rails. Paired lattice spokes run back to pinned slippers on a sleeve bearing around the spine. Local wear follows the edges of removed covers, rail grips and joints.

### B. Power bus and spine
Four longitudinal chords run through keyed nodes joined by Warren diagonals and hoop braces. A shielded crew passage runs out of the airlock through the forward bay to the hub. Trunnion mountings, retaining bands, saddle brackets, capped pressure modules, batteries, heat exchangers, deployable cooling panels with exposed hinge plumbing, and mast stays each have a supporting hardpoint. Foil tank blankets have relief, expansion seams, retaining bands, end bosses, shutoffs and feed tubes. Along the service side, a bridge with grating, rails and caged looms joins the forward lock to the bus. Maintenance access, grip positions, chipped panel edges and insulation folds make the machinery readable.

### C. Solar concentrator
A turntable and a braced rear hub carry an open lattice basket. Each removable hexagon has its own rigid substrate, dark gasket, bevelled optical face, rear ribs, trunnion and adjuster assembly. The focus follows a paraboloid. Optical coatings vary by service batch. A damaged swath exposes empty mounting pads and split mirrors with jagged edges. Chord beams and a rim cable hold the basket together. The raised focus vessel is carried by long triangulated struts and has a shield, thermal insulation, heat capture throat and return pipes. Access comes from the hub via the service rungs and exposed pads.

### D. Dock A
Concentric pressure flanges, compressed seals, segmented protective armour and index marks surround a recessed pressure tunnel. Four guided clamps ride on pinned rams in opposing pairs, catching the tug feet. Guiding lights, chevrons, a raised DOCK A identification plate and worn striped zones mark the approach. Reinforced reveals, ribs, handholds, restrained cables and light housings line the passage. At the back a dogged pressure door has its own seals, pivots, release handle, inspection glass and protected status lamps. The outer barrel is tied into the triangulated bridge at the forward bulkhead. Contact wear is highest on locking noses, grab rails, gasket shoulders and fastener rims.

### E. Tug 9
A four-foot capture frame and shock struts transfer thrust into a stubby pressure body. Reinforced glazing sits inside a brow and seals. Grab handles, a side service hatch, battery boxes and suit clearance are accessible from the outboard catwalk. Saddles carry exposed reserve tanks. Paired main engine pods on lateral pylons contain feed lines, gimbals, heat-darkened converging throats, ribbed expansion bells and vector-control jets. Small pulses illuminate their nozzles and nearby metal, with colder outer exhaust. Abrasion clusters on the feet, hatch, handles and service points.

## First build record and review manifest

The implementation is in [station.cpp](../src/scenes/station.cpp) with shared declarations in [station.h](../src/scenes/station.h). `stationTug(k,frame)` adds a latched tug at the same origin as `stationPlant`. Its main propulsion pods are dorsal and ventral. This lets the pilot see sideways and separates the two exhaust trails in the final shot.

The temporary review entry is `lantern::stationDemo(Scene&,int)` in `.local/station_demo.cpp`. These are review camera IDs, independent of the film frame numbers. The coordinator owns the GPU outputs and independent review. The three close cameras and the wide shot for each group use the same geometry. The review lights preserve the practical fixtures and add a broad key. The first GPU evidence is in [Optics 01](../evidence/optics01/review/manifest.md) and the independent findings are in [review A](../reports/optics01/judge-a.md).

| Assembly | Face | Angled | Working detail | Context | Parts to inspect |
| --- | --- | --- | --- | --- | --- |
| D. Dock | 101 | 102 | 103 | 104 | DOCK A, diagonal travelling hook, pressure door and gasket, barrel and flood brackets |
| C. Concentrator | 111 | 112 | 113 | 114 | Split facets and empty cells, adjusters under the tiles, collector throat, basket silhouette |
| A. Wheel | 121 | 122 | 123 | 124 | End caps and seams, outer service run, inspection gallery, spoke trusses |
| B. Power bus | 131 | 132 | 133 | 134 | Paired pressure bottles, truss node, bridge rails and grating, radiator wings and bus |
| E. Tug 9 | 141 | 142 | 143 | 144 | Flight windows, engine expansion bell, capture foot and shock, vehicle and exhaust |

## Operating sequence

* Frames 1–300 use a 48° horizontal field, a crossing flyby toward the nightward side of the wheel and a full view of the storm. The day hero is **147**. Hard light comes from the planet model. A cool source outside the frame approximates reflected Earth light. The ring is 56.96 m in diameter and about 9.95 m wide, with 36 major bays and six paired truss spokes. The mirror has 414 mounting sites over a 64 m aperture. There are 343 intact hexagons, 33 broken into 128 separate shards and 38 empty. The focal length is 25.7 m.
* The docking scene can use the same plant. Four hooks form opposite pairs. The first pair moves in frames 575–584 and the second in 584–593. Guide lamps change state continuously as each pair seats. The protective shroud is 6.6 m across. Allow 8.7 m overall width including the two inspection lamps on outboard arms.
* Frames 2041–2250 look back across the station from the other side, with a 59° horizontal field. The crew vehicle is held by all four keepers. Each canted tractor nozzle has a bright core inside a fading blue plume. Each pulse rises for six frames from 2046, 2085, 2129, 2178 and 2216. Decay starts 24 frames after ignition and ends 33 frames after ignition. Double integration of these thrust curves moves the combined vehicle 7.199 m by frame 2250. The camera tracks the departure. Glare and starburst belong to the shared sky. The warm direct key follows the visible fraction of the sun. **2157** shows a burn, disk and title. The lower centre is clear for the title and credit.

## First build local evidence and limits

Only single-frame CPU diagnostics were used for composition. The 320×180 images for 145 and 2141 are in `.local/exterior/frame_0145.png` and `.local/exterior/frame_2141.png`. Geometry counts after the tank blanket correction follow.

| Frame | Unique meshes | Vertices | Triangles | Instances | Expanded triangles | Materials | Lights | Volumes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 145 | 565 | 342858 | 392016 | 11714 | 5498724 | 34 | 3 | 0 |
| 2141 | 665 | 389854 | 450364 | 12434 | 5757212 | 36 | 8 | 4 |

All twenty review IDs built. Checks found zero degenerate triangles, nonpositive mesh volumes, nonunit vertex normals or singular placement transforms. A first test found foldovers in the tank blanket sweep. Moving the creases to its section radii instead of the centreline removed those foldovers. Six small triangles in two generated number glyphs still have geometric normals opposed to their interpolated normals. The renderer reconciles their orientations when shading. Review lettering at full size. Four-sample smoke frames also show fine specular noise on the mirror and against the dark sky. Assess sparkle and the narrow details on the tug during the denoised GPU review.

## Rebuild queue after Optics 01

The independent A review scored A1 at 5, A2 at 3, A3 at 4, A4 at 4, A5 at 3 and the orbit composition at 4. A2 and A5 failed. The first pass and its images stay in the record.

* **A2** needs a cavity with separate baffles around a recessed absorber, a retained front face, manifold, bolted annular flange, gusseted support shoes, clevis ears, pins, cable anchors and threaded return couplings. The exposed sides of the facet jacks need actual pivots and sliding joint hardware. Broken tiles need individual impact sites, jagged branches, variable shard height, severed rails and torn retainers near the strike.
* **A5** needs a restoring force when the tug pulls away. Four reinforced keeper lugs on the docking plate will receive load across transverse hinge pins, with the ship's fork tips engaging behind them. Keyed jaw receivers, closure stops, captive pins, cylinder links and backstays will connect each foot to the transfer chassis. The stowed boarding tube needs a functional hatch. Dedicated outboard tractor nozzles, fed from the main pods and braced to them, will empty clear of the docking port and the ring. Only those canted outlets should emit during a tow.
* **A3** needs restrained shell covers at selected maintenance stations. Paired captive recesses, handles, strap cleats bolted into the edge rails, accessible hinge knuckles and localized seam contamination will distinguish the service panels from the quiet insulated fields.
* **A1 and A4** need clear lettering and plumbing connections. The oblique lamps will move off the plates. Flanged elbow fittings will close the tank outlet runs into the adjacent service pipes.

## Rebuild record

The staged changes are **UNVERIFIED** pending a second independent GPU review. The original cameras are retained. The inspection lamp for 113, 116 and 117 is below the collector to clear the dish's shadow. Local checks use single 320×180 diagnostic frames. Current examples are `.local/exterior/frame_0147.png`, `frame_2157.png` and `frame_2230.png`.

| Demo | GPU ID | Subject |
| --- | --- | --- |
| 115 | 0415 | Removable single cassette, three jack assemblies and pivot seen without the basket |
| 116 | 0416 | Open cavity, light traps, copper channel ends and retainer ring |
| 117 | 0417 | Tripod foot, pin and coupled return manifold |
| 125 | 0425 | Vent cover, two captive turn tabs, hinge knuckles, bilateral ties to the seam |
| 145 | 0445 | Both wedges behind the bearing and the secondary keeper on the fork saddle |
| 146 | 0446 | Load path into the cabin past the telescoping strut |
| 147 | 0447 | Paired active tractor nozzles clearing the dock, cold transit bells |
| 148 | 0448 | Same view as 145 with a 334 mm gap and the forks open |

### Mechanical changes

* A1's marker pairs have moved clear of the upper DOCK A and lower LANTERN-4 plates. Exposed pins on paired bearing cheeks are centred at radial distance 1.695 m and Z = .24 m in each diagonal keeper sector.
* A2 has three nested light traps, heat exchange channels, bolted shield and spreader plates, three fork shoes with cross-pins, and an annular manifold with threaded unions at the trusses. Impacts use individual fracture sites and branches through the coating. Retained pieces have distinct thickness and a dark bed. Gaps expose truncated rods and displaced lines. The coatings follow maintenance zones.
* A3 has removable vent leaves and lift panels on selected bays. Both latch faces sit within protective raised lips. Retainers span from cover edges to fixed seam strips, with short bolted bridges between neighboring leaves. Local projection of wear into the plane of each face removes the earlier grazing-angle stretch. Seams receive extra occlusion at uneven intervals. A4 has saddle tees, union nuts and flanged returns connecting the exposed tank pipes.
* A5's two fork tines enter around each transverse pin. Two driven wedges seat behind the pin before the secondary dock keeper closes over the central saddle. The primary path under tension runs from the rod's crosshead through the fork and wedges into the pin and twin bearing supports. The three mechanical interfaces are visible in 0431, 0445 and 0448 for plumbing, lock and approach respectively. Extra hatch, brow and piston-root fittings establish access and support on the tug.

### Tow and numerical checks

The dorsal and ventral nozzles point 48° away from dock −Z, toward opposite Y directions. Their transverse components cancel. The summed jet direction is (0, 0, −1.33826), and the combined assembly accelerates along +Z toward the tug. Both the motion vectors and displacement use the integrated pulse envelope. Extending the widest visible plume conservatively to the collar and wheel planes leaves 2.15 m beyond the 4.36 m dock envelope at Z = 0 and 5.20 m beyond a 28.65 m wheel radius at Z = −30 m. These are geometric margins for the depicted cone. The calculation omits fluid dynamics and plume impingement.

All 28 selectors built. Checks of the two rebuilt film views found positive signed mesh volumes, finite unit normals, no degenerate triangles and balanced edges on every optical shard. The six small sign glyph normal differences remain. Independent review should check that the interaction between pin, tines and sliding wedge is readable at the selected scale.

| Frame | Unique meshes | Vertices | Triangles | Instances | Expanded triangles | Materials | Lights | Volumes |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 147 | 870 | 444462 | 487216 | 13326 | 8575208 | 35 | 3 | 0 |
| 2157 | 1012 | 502978 | 558824 | 14356 | 8929224 | 38 | 8 | 8 |

## Sunrise lighting after Look 01

The original four widening volumes left bands with flat ends. Four unequal layers now narrow along each jet. The short white core cools through cyan to blue as the luminous cross section shrinks. Two softer volumes share a 1.04 m radius at 39.2% of the way along the axis. They spread the blue glow around the core and taper it toward the tip. A faint seventh layer preserves the original expansion envelope. Both nozzles keep the existing directions, pulse curve and maximum jet length of 15.29 m.

A narrow amber area source just below the sunward edge of the set catches the wheel, braces and outer jackets. Its radiance scales with the exposed fraction of the solar disk. The cool reflected light, wider amber bounce, direct sun, exposure, trajectory, geometry, camera and title placement are unchanged.

At 2157 the scene still has 14,356 instances and 8,929,224 expanded triangles. It now has nine lights and **14 volumes at most**. At zero thrust the code omits all 14. The 320×180 four-sample CPU checks were the production view at `.local/exterior/frame_2157.png` and a side view at full thrust in `.local/stationDemo/frame_0147.png`. The side view uses its own inspection light. Assess fine edges and the amount of warm rim light in the denoised production frame.

As a separate numerical check, a transverse integration through one jet at 2157 gave the following linear blue intensities. This isolates the axial fade before noise, occlusion, camera exposure and lens effects. Both jets were coaxial with their respective nozzles at full and partial power. Frames 2041, 2162 and 2250 contained no exhaust volumes.

| Distance along jet | 1% | 20% | 40% | 50% | 60% | 80% | 90% | 95% | 100% |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Linear blue intensity | 9.079 | 5.805 | 2.284 | 1.537 | .769 | .218 | .110 | .030 | 0 |
