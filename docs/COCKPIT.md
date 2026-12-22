# Tug 9 flight deck

## Shot contract

`void lantern::cockpit(Scene&, int frame)` in `src/scenes/cockpit.cpp` builds frames 301–600. Link with `station.cpp` and `suit.cpp`. One Kit owns the flight deck, both hands and the complete moving `stationPlant`. Seat coordinates are in metres, +X to starboard, +Y up, −Z forward. The pilot's nominal eye lies 220 mm above the optical axis and 3.95 m aft of the mating face. The CRT reads the remaining travel along the docking axis. Its target cross measures the lateral error perpendicular to this axis.

## Fabrication plan before modelling

| Assembly | Functional parts |
| --- | --- |
| Forward frame | Raked three-light windshield with clear pilot sightlines. Tapered load-bearing mullions sit in sill shoes and carry an overhead brow. Sealing strips, compression covers, splices, doubler plates, lock bolts and clips retain the openings. Harnesses climb the webs to the lamp trays. Sill and dashboard top have removable access panels, anti-glare pads, demist outlets, and an accessible fastening lip. Wear follows the exposed rails and screws. |
| Overhead bus | A deep header on the windshield carries the switched cabin work lights and the capture annunciator. A recess, a stepped retaining rim, dividers, legends, a protected light source and removable corner screws identify each instrument. The warm work lamps shine down through protective grids. Power enters through side glands. |
| Approach instrument | A large dark umber instrument case sits on a central crossmember with a deep socket, bolted bezel, cold rolled lip, sunshade, pressure gasket, protective glass and inset phosphor. The prominent identification line and two large numeric channels accompany an independently moving alignment target, a centre datum, radial calibration, closure marks and latch feedback. Brightness, display mode and test controls are below. Extraction screws and rubbed corners show how it comes out. |
| Console wings | Angled bolted equipment shelves flank the centre box. The replaceable piloting panels carry distinct labelled selector banks, differential trim wheels with tactile flutes and graduated scales, toggles with threaded bushes and boots, a guarded release lever on a transverse fulcrum, air returns, status lenses and restrained power cables. Fixed guards carry a different coating from handled keys. |
| Twin flight controllers | Each stick stands on a bolted deck socket, with pivot yoke, perpendicular trunnions, collar, flexible dust boot and ferrule. A cylindrical grip sleeve covers the shaft between two flares. A pinned trigger, weather cap, recessed thumb key and witness lamp distinguish the bias and rate sticks. Scuffs concentrate on gripping surfaces and rings. Pilot fingers close around the bare grip section. Each complete pressure glove from `suitGrip` follows the shaft axes. The elbows stay aft, with articulated sleeves, orange bands, cuff bearings and service connectors. |

The station supplies the lock mechanism, lamps, hazard paint, tunnel, doors, ring, spine and solar dish. See [STATION.md](STATION.md) and [SUIT.md](SUIT.md). Inspect the earliest approach, the transition from the large axial DOCK A plate to the outboard plates, final centring at 552, soft contact at 572 and each captured jaw pair at 584 and 593. The target remains the same physical lock throughout the shot.

Review status for every assembly is **UNVERIFIED** pending independent GPU colour and clay inspection. The pinned material and detail references are 2, 3 and 6.

## Camera and inspection notes

**Suggested hero frame 407.** The pilot looks toward the optical director before leaning forward to watch the tunnel lights. The camera uses a 78° horizontal field of view and a 0.435 mm aperture radius. A faint visor and a small breathing motion travel with the head. The three window lights are closed parallel panes with a low effective reflection coefficient over their viewing areas. The CRT has its own parallel cover. Effective indices of 1.0075 and 1.035 respectively approximate anti-reflection treatment at modest sampling rates. This sacrifices the brighter secondary reflections of uncoated glass. The deck, sleeves and brow leave much of the lower console and the side controls naturally occluded. The overhead DOCK A plate travels behind the brow during approach. At contact look to starboard for the second plate, clear of the windshield web.

The entire station moves continuously in the pilot's local frame. With `u = max(0, (572 - frame) / 271)`, the flange distance in metres is `22.96 u² + 1.36 u`. The displayed closing speed is its negative derivative per second until contact. The terminal speed is 0.15 m/s just before the seat takes the load. Eye and target velocities are sampled over the shutter. In-plane error follows a damped steering correction ending at 552. The display uses 36 mm of phosphor per metre of lateral error, with 0.5 and 1 m calibration rings. Grip pivots are 422 mm apart and 577 mm ahead of the eye. Each stick has 173 mm of travel radius and a 42 mm diameter grip.

| Frame | Range (m) | Closing (m/s) | Action |
| --- | ---: | ---: | --- |
| 301 | 24.32 | 5.23 | Port to starboard and high, hands making independent small corrections |
| 407 | 9.34 | 3.25 | Both sticks and pilot display in view against the approaching berth |
| 420 | 7.99 | 3.00 | Main placard approaching the brow |
| 552 | 0.23 | 0.53 | Cross centred, guide light green |
| 571 | 0.01 | 0.17 | Last frame before seating |
| 572 | 0 | 0 | Seat light, CONTACT, slight decaying head motion |
| 584 | 0 | 0 | First jaw pair seated and indicated, small rebound |
| 593 | 0 | 0 | Second pair and SECURE, hold to 600 |

### Reproduce individual diagnostics

From the root, run a single local diagnostic at a time. For example,

```sh
.local/link-one cockpit src/scenes/{cockpit,station,suit}.cpp
.local/check-one cockpit 407 4
.local/check-one cockpit 572 4
.local/link-one cockpitDemo .local/cockpit_demo.cpp src/scenes/{station,suit}.cpp
.local/check-one cockpitDemo 407 4 --clay
.local/check-one cockpitDemo 6 4
```

The fixture includes `cockpit.cpp` directly. Selectors 301–600 preserve the exact camera, lighting and timeline, including shutter velocities. The lower fixture numbers use the set pose at film frame 426 with a static inspection camera and no visor. For a dedicated GPU close-up job the reviewer can call `lantern::cockpitDemo(Scene&,int)` from a private dispatcher and omit the separate cockpit translation unit. Film renders should always call `cockpit` directly.

| Assembly | Demo selectors for inspection |
| --- | --- |
| CRT, hood, seals, extraction hardware and lower keys | 1 face, 10 oblique, 13 across the deck, 14 apron |
| Pressure frame and structural webs | 8 full deck, 9 upper splice, 301 approach |
| Header, work lamps, annunciators and side bus | 5 overhead view, 9 oblique, 593 fully captured |
| Console wings, rotary trim, toggles, air meter, release and status strip | 6 starboard, 7 port, 8 both wings |
| Twin control columns and pressure gloves | 2 inboard grip, 3 starboard, 4 port, 11 dust boot, 12 index and trigger |

Local CPU evidence at 320 × 180, 4 spp, 2026-12-21 UTC includes `.local/cockpit/frame_0407.png` and its matching clay `.local/cockpitDemo/frame_0407.png`. The full scene at 407 had 986 meshes, 623,608 vertices, 738,880 source triangles, 13,959 instances, 6,302,728 expanded triangles, 81 material recipes, 7 sampled lights and an enabled planet. Geometry counts include the complete station and both suit arms. Earlier seat checks covered 301, 420, 552, 572, 584, 593 and 600. Close-ups revealed a switch-bank interference with a service lid, corrected by raising the lid and changing the wing rake. The widened outer panes keep the side DOCK A stencil legible at contact. A cooling return closes the previously open gap at the bottom of the key apron. CPU diagnostics use the project renderer without denoising. Final legibility, motion, noise and clay verdicts await GPU assessment.

## E2 glazing revision after Rooms 01

The [independent review](../reports/rooms01/judge-de.md) scored E1 at 5, E2 at 3, E3 at 5 and E4 at 4. E2 needs a visible continuous junction between the sloping uprights and sill. The previously fitted full-width sheet hid its edge and the lower trim behind the dashboard.

### Parts and assembly plan

- Give the centre and both side lights independent 17 mm thick glazing with parallel broad faces and a polished step down to a thinner perimeter. Preserve the anti-reflection treatment across the optical field.
- Machine a continuous radiused channel into each opening between the tapered uprights. A deep outer shoe transfers pressure into the header, posts and sill. The seat turns around each lower corner in a single piece. A weather lip and compression seals bear on the edges of the pane.
- Screw a separate inner retaining rail into the seat where its bolts clear the perimeter of the glass. Show its return at the posts, the paired outer shoulder, a projecting gasket edge and the polished glass step together. Distinguish contact wear on the metal and handled fasteners from the protected seal.
- Keep the original film camera and flight director. Make new close views inside, grazing along the sill and from outside the same side window. One fixture should put a contrasting surface behind the glazed opening in clay.

### Revised asset and selectors

The three rounded apertures now use independent stepped panes. Their 17 mm clear thickness tapers to a 12 mm bearing edge. Each broad optical face retains the original low-reflection prescription. Only the polished perimeter bevels use the full 1.46 glass index. The inset carrier, separate forward shoulder, two sealing lips, aft retainer and a narrow metal bearing strip all use the same radius and post angles. The retaining bolt axes sit 7 mm outside the glass. The 54 mm sill datum brings the clamping edge up into the pilot's side view.

| Cockpit demo selector | Subject and camera |
| --- | --- |
| 15 | Starboard lower inboard corner viewed from the cabin, showing the sloping wired post, sill, return and bolts. |
| 16 | An oblique line along the same sill toward the outboard post, with a physical striped test light behind the glazing to reveal the polished step in neutral clay. |
| 17 | Starboard exterior looking back across the shoulder and both lower corners into the flight deck. |

These three fixture cameras use inspection lights. Neither those lights nor the striped fixture appear in the film. The film's camera, director, controller motion and lighting are unchanged. Run `.local/check-one cockpitDemo 15 4 --clay` after linking the fixture, substituting 16 and 17 in separate checks. The equivalent Rooms plate IDs are 0815, 0816 and 0817 if the renderer maps the fixture from 0801.

The revised canopy compiled and a 320 × 180 contact check retained the DOCK A label and CRT at 572. Its complete shot inventory included 1,308 meshes, 15,792 instances, 9,466,308 expanded triangles and 7 lights after intervening station changes. The first fixture clay checks revealed that the inner sill was poorly illuminated. The inspection lights and sight lines were revised afterwards. An ongoing renderer API edit prevented a second local link, so the revised inspection views and E2 score are **UNVERIFIED** pending the coordinator's next render.

## Rooms 05 recovery plan

The [second independent review](../reports/rooms05/judge-e.md) scored E1 at 5, E2 at 3, E3 at 4 and E4 at 4. It recognized the pressure panes and traced the lips, seals and glazing. The separate space between each post foot and the curvature outside the centre flange still needs support.

- Fit twelve pressure webs to the outside of the three curved aperture channels. Each web follows its own corner radius, runs back to the intersection of the adjoining structural members, and laps under both the channel flange and the adjoining post. Add fastening bosses where the acute corners leave room for a socket.
- Seat each sloping post on a separate splayed shoe bearing against the sill. Put its fixing bolts on the accessible side.
- For E3, fit the air meter with a numbered pressure scale, a marked operating sector and a pointer that leaves the numerals legible. The gauge reads cabin pressure in kPa.
- Preserve selectors 1–17. Add close inspection views of both jamb feet and a view of the full pressure wall for renewed independent assessment. Glove and sleeve feedback goes to the suit asset owner.

The same inspection found a separate view of Earth under the port air return in fixture 7. Close both side wings with a pressure-wall return below the vent cassette. Support each cassette from that return and give each duct access plate a gasket, stiffening lip and accessible screws. A continuous rear skirt closes the space between the two returns below the footwell.

### Fitted returns and review views

The twelve fitted webs have a 42 mm section. The concave edge follows the outer pressure-seat profile, lapping the carrier by 7 mm. Straight legs reach under the neighbouring straight members. The acute corners also have through fasteners. Flared shoes meet the sill and rise above the anti-glare pads, with socket heads on the cabin side. The pressure dial now reads **100 kPa**, with 5 kPa increments from 60 to 120 and green operation from 90 to 110. The pointer ends inside the numbered track.

| Fixture | Camera |
| --- | --- |
| 18 | Port foot, cabin side. Check the two accessible screws on the shoe and the closure behind the corner between the post and inboard window. |
| 19 | Starboard foot, cabin side. Compare the opposite closure from a mirrored position. |
| 20 | Full three-light assembly from outside with a continuous inspection light behind all twelve corners. Any direct path beside the flanges would show the same light as the apertures. |

The new inspection lights are confined to the fixture. Selectors 1–17 and the film camera retain their poses. Individual CPU checks at 320 × 180 and 4 spp covered selectors 6, 7, 18–20, and film frames 301, 370 and 552. No direct view through the jamb feet was apparent in the local checks, including the backlit assembly. The separate lower panel closes the Earth sightline in 7. Frame 301 had 1,343 meshes, 753,118 vertices, 860,260 source triangles and 15,860 instances for 9,486,796 expanded triangles including station and arms. Fine text, seams and the revised verdict await independent GPU review.
