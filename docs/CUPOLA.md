# Cupola

## Shared set

Include `scenes/cupola.h` and use the same Kit for all placements. The glass is centred on (0,1.40,0) facing +Z. The aisle runs toward −Z. The deck is at Y = 0, clear height 2.80 m, width 4.16 m. The last pair of hydroponic bays is centred at Z = 3.86 on either side of an open bulkhead at Z = 2.69. Serial 10 is on the right and 11 on the left. In the garden, `k.push(tr(0,0,-16.06f))`, `cupolaWindow(k,frame)`, then `k.pop()` places the same end wall at the back of the set. The garden supplies its own background and lighting.

For the handheld shot, start from `s.cam = cupolaCamera(1860)`. Adjust for the handheld, then call `cupolaBackdrop(k,frame)` once, at identity. This includes the robot at its stop, the mirror, night Earth, practicals, atmosphere and ambient. It leaves the camera alone. No suit geometry is included. Link cupola, robot, station, plants and kit. At the cut the eye is approximately (−.2,1.14,2), looking slightly down and right with a 74 degree horizontal field. A handheld centred up to .75 m ahead has clear space. G-03 stops near (.48,0,.82). The warm spill is from above and aft. The Earth provides a cool rim. Start near exposure 1.45, ambient (.018,.03,.047), and add the screen light.

## Functional inventory before fabrication

1. **Pressure window and restraint rails.** A rounded rectangular aperture cut through the insulated end bulkhead has a load-bearing collar, dark reveal, stepped outer seat, compressed seals, thick transparent pressure light, and a replaceable retainer with socket-head compression hardware. External and internal returns catch opposing light. Bolted shoes and crimp collars take the worn curved handrails into the frames. Clearances allow gloved hands behind each rail. A service tag identifies the seal. A perimeter return for dry air discourages condensation, with bolted louvre beds in the sill. Contact abrasion clusters on the grips and sill.
2. **Observation bay and approach.** Insulated pressure shell panels on corner stringers tie the forward collar back to an open bulkhead with a clear floor passage. Removable deck covers rest on a grid of support rails with perimeter lips, bolted access margins and paired steel magnetic runs under the crawler. Aft warning bands draw attention to the transition. Wear follows treads and boot traffic. A bolted location plaque and contrasting handholds identify the opening from the grow aisle. Channels under the deck carry the plant feeds.
3. **Wall services and lighting.** A pair of side return assemblies marries intake grilles, hinged and dogged filter covers, and clipped power conduits terminating at gland fittings. Grip lugs open the covers. A protected strip lamp sits in the overhead cross member. Its rear casting, rail, end blocks, inset luminous diffuser, clips, fasteners, feed connection and guards allow a technician to reach and change the lamp. Removable edges, handle roots and cable clips get local grime and wear.

The foliage and grow fixtures are the same assemblies described in PLANTS.md. The articulated guest is in ROBOT.md. The collector's optical cassettes and armature come from STATION.md. PLANET.md describes the atmospheric layers, lit river basins and aurora.

## Blocking and timing

The scene begins between the last pair of racks at frame 1561. The camera clears the opening, floating to the pressure window as the terminator crosses the visible land. A sun glint climbs the tilted dish and leaves its rim during the turn to the right. Frame **1643** is the suggested wide hero. The two aurora veils and clusters of city lights are computed by the shared planet model. The same collector and service optics as in the exterior are placed with the centre at (−37,5,−83) and axis turned through 81 degrees, pitched by 4 degrees. This is a shot-local pose, with the other station parts outside the field. The compressed twilight lasts through 1704. Terrain, atmospheric filaments and stars keep drifting as the direct key goes dark.

The tender rolls 2.13 m from frame 1665, approaching first from behind the operator on the right. It appears around 1715. Check the moving shoes at 1731, the shared look at **1773**, the stop at 1780 with the mechanical sound at 1782, and the turn back to the window over 1792–1839. G-03 has the lower right of the closing view at 1860. The eye and target both have per-frame velocity. Peak estimated camera speed is .93 m/s with a 55.38 degree/s turn at the briskest point.

At 1860, the eye is (−.21771,1.14222,2.03240). Unit view is (.08159,−.12707,−.98853), roll .004947 radians, field 74 degrees, exposure 1.45, ambient (.018,.03,.047). The two warm strips are supplemented by a cooler wall fixture just above the port-side handrail. The pressure viewport uses one closed 42 mm solid with a low effective boundary contrast for the antireflection coating. The plate and its two seals are fixed. The glass model does not calculate a multilayer optical stack.

## Review manifest

`lantern::cupolaDemo(Scene&,int)` lives in `.local/cupola_demo.cpp`. It includes the production cupola.cpp for access to its private assemblies. Link that fixture against station.cpp, robot.cpp and plants.cpp with the shared kit. Selectors at 1561 or higher call the film view directly. The first 19 views are for the independent clay and colour review.

| Assembly | Face | Angled | Join or operation |
| --- | --- | --- | --- |
| Pressure window | 1 | 2 | 3. Compression flange, socket and handrail foot |
| Open portal | 4 | 5 | 6. Return side grip, jamb and collar |
| Deck and magnetic lane | 7 | 8 | 9. Recessed bail, pivot and guards |
| Filter return | 10 | 11 | 12. Overlapping hinge leaves and pin |
| Service light | 13 | 14 | 15. Diffuser keeper and feed gland |
| Wall, headliner and looms | 16 | 17 | 18. Cable clamp and corner joint |

Selector 19 puts the assemblies together at the portal, looking into the bay. The complete new architecture there has 174 meshes, 69,700 vertices, 82,624 unique triangles, 1,729 placements and 513,664 expanded triangles. The film views at 1643, 1773 and 1860 had 1,013 meshes, 1,288,010 vertices, 2,244,900 unique triangles, 10,439 placements, 16,704,416 expanded triangles, 158 materials, 13 lights and two headlamp beams.

## Local checks

The C++20 shot and fixture passed warning-enabled syntax checks. All 19 diagnostic selections built with finite nonsingular transforms. The kit geometry checks on selector 19 found no collapsed or inverted triangles, invalid vertex data, nonpositive volumes or unmatched edges on non-lettering meshes. A first audit caught two inverted triangles in a stencilled leading zero, which was removed from the PORT 4 sign. All 300 camera samples had finite transforms. The one-frame 320 × 180 CPU diagnostics under `.local/cupola/` are `frame_1643.png`, `frame_1773.png` and `frame_1860.png`. At four samples the mirror reflections, warm edge light and dark floor have visible unfiltered noise. The 4K denoised glint, readable stencils, camera timing and physical clearances still need independent review. **UNVERIFIED** until that review.
