# Hydroponics

## Placement

Use one `Hydroponics bank(k)` after including `scenes/plants.h`. Call `bank.rack(pose, serial, power)` as many times as needed. The local floor centre is the origin, +Y is up and +Z faces down the service aisle. The frame is 2.0 m wide, 2.20 m high and .65 m deep. Allow an extra .08 m of leaf clearance on either face. Use 2.04 m or more between neighbouring centres and 2.4 m between opposing centres, e.g. `tr(1.2f,0,-3)*ry(-pi/2)` on the starboard side. Serial is a fixed integer shared by both shots for the same rack. Power defaults to 1 for an exposure near 1. It controls lamp luminance and area light radiance together. Pass false as the fourth argument to skip explicit sampling of distant shelves while retaining their bright diffusers. The caller supplies ambient fill and aisle lighting.

Each bay has 3 tiers with 2 rows of 7 plants per tier, 42 total. Use `pose * Hydroponics::mistTarget` for the robot's middle shelf target at (0,1.04,.255) or `pose * Hydroponics::lowerTarget` at (0,.385,.255). The approach is from positive Z. `bank.cluster(pose, Crop::Tomato, seed)` supplies an individual net pot. Its origin is the surface of the substrate. Seat the pot through a 46 mm radius opening with its ledge 10 mm below the substrate. The basket extends 75 mm below the substrate. Allow 110 mm for trailing rootlets. A single supported socket is available as `bank.socket(pose, net)`. With the trellis, use an unrotated vine at the same pose to keep its tendrils on the vertical guide. Other crops are `Crop::Basil`, `Crop::Vine`, `Crop::Lettuce` and `Crop::Chard`.

## Parts planned before fabrication

| Assembly | Construction and use |
|---|---|
| Bay | Four powder-coated posts, bolted shoes, stack pads, gussets, rear bracing and bolted crossbars supporting each pair of channels. Planted on the deck or the matching shoes of the frame below. A technician braces against worn handles while servicing the trays. |
| Root channels | Removable enamel troughs on saddles, sealed end caps, lift grips, a ledge and gasket under socketed covers. Pots have lifting flanges, tapered net struts, base webs, a retaining lip, damp plugs and pebbles. Root crowns seat inside the plug. |
| Water circuit | Deck-fed manifold with clamped risers, isolating valve wheels, stem glands, fittings, narrow drip lines and nozzles ending at the cups. A separate drain path with end fittings takes the fluid back to the deck. Contact edges and wet joints show age. |
| Lighting | Drivers and supply lead, mounting rails, heat fins, end caps, reflector lips, gasketed warm diffusers and retaining clips. A sampled rectangular light under each shelf provides direct illumination. |
| Training and records | Tension grid attached to rails, knots at crossings and gripping spirals on vines. Crop plates clipped to each tray identify the variety for a harvest or a plug change. |
| Butterhead and ruby chard | Short spiral rosettes, swollen crowns, tapered white or red petioles, furled hearts, cupped ruffled blades, raised coloured midribs and branching lateral veins. Attached water beads collect at blade edges. |
| Basil | Axillary shoots with swollen nodes, paired leaves crossing each successive pair, domed blades and terminal new growth. |
| Dwarf tomatoes | Forked stem, lobed leaflets on compound stalks, trusses, individual drooping pedicels, five-pointed calyxes and ribbed fruit with a ripening sequence. Star blossoms with projecting stamens on later trusses. |
| Trellis vines | Leaning runner, leaf stalks, lobed blades, trainable side shoots, tightly curled tendrils around grid wires. |

## Geometry and controls

The grower in `src/scenes/plants.cpp` expands a bracketed L-system in parallel. The apex produces an internode, a species-dependent sequence of leaves, branches, tendrils or flowers, and a successor apex. Each branch restores the parent node when finished. A short internode and 137.51° divergence generate the two rosettes. Opposing leaves turn 90° at each basil node. The cucumber tracks the trellis and coils around its vertical cords. The tomato develops compound leaves, a sympodial side branch and drooping trusses. The three ages vary node count, blade proportions and ripeness. The serial seed varies azimuth, scale and age within lanes, preserving trellis alignment. Serial 0 places ruby chard at the bottom, cherry tomatoes at the robot's middle target and lettuce at the top.

Leaf blades have two skins .20 mm apart across the face. The outer lip swells to as much as .82 mm and turns over a rounded section. The petiole and midrib share one continuous elliptical sweep. Secondary veins follow the triangular surface from one edge crossing to the next. A thin wet coat sits on the LEAF material. Fractional transmission in the renderer uses the thin-sheet model. Dew is a separate WATER instance per crop, with closed refracting droplets. All 15 growth meshes and their water meshes are shared across racks. Plant positions and droplet shapes stay attached during both shots. The moving spray belongs to the robot shot.

At `power=1` the three sampled rectangles each have linear radiance 6.4 times (1,.778,.436), with half-extents .825 × .164 m. Doors, floor fog and bounce light elsewhere are the shot's responsibility. Use the same sampled shelves for the whole shot to prevent illumination changes during camera moves. Frames 1364–1560 show the reveal and 1502–1556 the misting. Suggested hero frame is 1530, with a second angle in the cupola shot at 1630 if visible from there.

## Review manifest

The separate `lantern::plantsDemo(Scene&,int)` function in `.local/plants_demo.cpp` stages these diagnostics in the project renderer. Numbers below are local diagnostic selectors. The final film uses the shot dispatcher.

| Assembly | Face | Three-quarter | Detail | Feature to inspect |
|---|---:|---:|---:|---|
| Complete bay | 1 | 2 | 3 | Trays sitting on rails, working end of the water circuit, valve, harvest handle, hardware and light bars |
| Bibb lettuce | 4 | 5 | 6 | Cupped rosette and curled margins |
| Ruby chard | 7 | 8 | 9 | Flared red petioles, arching foliage and primary veins |
| Genovese basil | 10 | 11 | 12 | Opposite domed leaves and branching nodes |
| Cherry tomato | 13 | 14 | 15 | Drooping trusses, five-point calyxes and fruit at several stages |
| Mini cucumber | 16 | 17 | 18 | Twining runner, branching shoots and coils on the cord |
| Twelve-bay stress view | 19 | | | 504 plants, 36 sampled lights |
| Lifted pots | 20–24 | | | Lettuce, chard, basil, tomato and cucumber in that order. Pots raised 91 mm above their working height, rootlets trailing into the actual lid aperture |
| Cucumber cord mount | 25 | | | Rear corner of the middle tier. Pole shoe, bolts, horizontal wire sleeve, vertical cable and terminal collar |
| Return manifold | 26 | | | Swept brass elbow, coupling flats and tray seal |
| Lettuce heart | 27 | | | High oblique view of the nested leaves and the crown |

## Second construction pass

The first independent review gave the rack 4, the lettuce 2 and the other crops 3 each. These are the planned revisions before the second build.

- Support each leaf with one continuous tapered petiole and midrib growing out of its swollen node. Use rounded shoulders, folded side walls, a turned margin and secondary ribs which meet the main rib. Grow the lettuce on nested radial surfaces around a fleshy crown. Model the visible folds between veins of the chard and the domes of opposing basil leaves.
- Form smooth tomato shoulders around a depressed stem socket, with individually curled sepals. Bring the cucumber tendrils into contact with the cables. Mount the net cord in crimped terminations, with end poles captured by bracket feet.
- Include rootlets emerging through the perforated net-pot base, a retaining grid, the socket shoulder and plug. Show each crop being lifted for servicing. Provide a swept brass turn from the riser, with wrench flats and a removable union at the trough.


All revisions above are in the second pass. The lighting and camera angles in views 1–19 stay unchanged. The loose crops now sit in a single socket made with the production cover mesh, and the cucumber uses a short version of the actual rack trellis. The new service views show the same basket in its removal position. The five crops use distinct muted foliage colors. Their widths, heights and orientations vary independently within the rack, with mirrored tomato trusses and vertical-only scaling on trained vines.

## Clearances and timing

Substrate levels are .235, .890 and 1.545 m above the rack floor. The rack's bare hardware bounds are ±.995 m in X and 0–2.20 m in Y. Across serials 0 through 11 the dressed Z bounds were −.342 to +.378 m. Keep cameras, doors and the moving arm outside ±.41 m except for deliberate reach into the aisle-facing plants. This leaves 1.58 m clear between opposing rows on 2.4 m centers. The loose plant at unit scale reaches .176 m for lettuce, .188 m for chard, .295 m for basil, .403 m for tomato and .391 m for cucumber after the film pass. The middle mist target and the 1502–1556 spray window are unchanged. Camera and robot motion belong to the shot functions.

A geometry audit of the 15 plant meshes and 15 dew meshes found no open directed edges, degenerate triangles or invalid unit normals. The lowest fruit among the unit-scale plants cleared the substrate by .027 m. Leaves on neighboring plants can touch, with no solve for interpenetration. Before the film pass the single 320 × 180 CPU smoke at 4 spp for selector 19 reported 175 meshes, 1,012,988 vertices, 1,943,348 unique triangles, 20,304 placements and 76,246,364 expanded triangles. The scene took .051 s to construct and .446 s to accelerate. Those CPU measurements do not predict GPU film throughput.

## Film close-up, bay 2

The independent review in `reports/optics03/judge-bc.md` passed the six assemblies at 4/5 or better. The greenhouse camera in frame 1463 places the outer faces of the lettuce and misted basil in the right foreground. For this pass the existing roots, exposure, lamp rig, robot target and shelf dimensions stay fixed. The plan called for rising, irregular outer leaves, more puckering between the ribs, folded new basil growth and a wet coat with attached beads on both sides. Hardware work covered a gasketed bolted repair to the lower trough and removable caps and couplings at the ends of the drip headers.

The mature lettuce now has 22 transverse divisions on outer blades, with narrower lateral veins and a rolled margin. Each head leans by up to 4° about each lateral axis. The basil has closer terminal nodes and a pair of new leaves emerging at the tip. Both crops share their attached dew across instances. The middle shelf on serial 2 gets 11 additional water lenses on blade triangles facing the sprayer within .245 m of the target, in shelf coordinates. These remain in place throughout the shot as residue from previous cycles. The robot supplies the moving spray. The four-bolt service patch is on the front of the lower trough at local X −.314 m. All six headers per bay have locking supply collars and a hex flush cap at the opposite end.

Post-change 320 × 180, 4 spp CPU checks covered selectors 6, 12 and 19. The 504-plant aisle in 19 now uses 186 meshes, 1,035,024 vertices, 1,985,204 unique triangles, 20,826 placements and 77,785,416 expanded triangles. Construction took .063 s and acceleration took .449 s. The same 30 meshes passed the geometry audit again and rack clearances stayed unchanged. The GPU film close-ups at 1463 and 1530 are the useful checks for dew readability and wet highlights under the shot lighting.
