# Transfer passage

The scene entry point is `lantern::passage(Scene&, int)` in `src/scenes/passage.cpp`. It uses the shared Kit and suit, absolute frame numbering, metres and a view along −Z. The dock is at Z = 0. The passage leads from the locker for the last crew into the decommissioned power plant. Its far end points the viewer into avionics.

## Fabrication plan and review manifest

The first independent inspection is in [the rooms01 review](../reports/rooms01/judge-f.md). The [rooms06 review](../reports/rooms06/judge-f.md) retested the four corrections and found a further issue with the cargo restraints. The latest changes are UNVERIFIED pending another inspection. The reference pack sets the density and tactile scale. The mechanical design, signage and blocking are specific to this film.

| Assembly | Function, supports, service access and wear |
| --- | --- |
| Pressure lock | Powered pocket doors ride on upper and lower tracks. Recessed skins sit behind edge armour and mating seals. Crew can use the paired grab bars to part the leaves. Bolted emergency bleed cover, status lens, wear at grips, centre seam and threshold. |
| Hull and frames | Interlocking pressure bays carry paired ceiling panels and deck covers. Segment frames have a structural web, inset returns, seals, rubbing strips, bolt rows, service designation and warning tread. |
| Portholes | A square shell cutout carries a circular turned seat. Seals sandwich a thick glass disc under a bolted annular keeper. A protective inner rim takes the knocks. The aperture, sun, shafts and dust use the same coordinates. |
| Service runs | Segregated overhead cable trays carry bent looms through collared sockets, bands and stand-off clamps. Removable ceiling covers and grilles give access. |
| Air manifold | A pair of isolation taps feed jacketed lines into separate bulkhead connectors. The bolted backplate supports both valve bodies, paddle levers and line clips. |
| Storage and returns | A locker carcass takes nested doors, hinges, handles, catches, shelf rails and intake louvres. Soft stowage uses padded bags, piped seams, tension straps and buckles tied to cradle uprights. |
| Mobility aids | Bent handrails with end shoes, coupling sleeves and hand-polished spans carry the suit load into the frame. Paired adjustable boot straps cross raised sole pads on the deck, with side anchors, webbing keepers, abraded tread and kick plates. |
| Wayfinding and emergency light | Bolted identification plates and arrows indicate direction in the dim passage. Hooded and gasketed light fittings protect the emergency lenses. Cabling and panel fasteners allow replacement. |
| Checklist with lanyard | Rounded laminated leaf with printed sign-off boxes and separate pen marks, reinforced punched tab, swivel ring, looped flexible tether and anchored eye. The card pivots and the tether follows. |
| Pen | Press knob, ferrule, clip with end bead, barrel, ribbed elastomer finger grip, cone and exposed writing tip. It turns separately from the card. |
| Water pouch | Two creased, inflated film faces join in a crimped perimeter. A welded shoulder takes a short neck with a separate threaded cap, tamper band and grip fluting. |
| Cable tie | A flexible looped strap returns through a locking head with an aperture and pawl. Ratchet serrations and projecting insertion tail show its use. |
| Glove and arm | The shared pressure suit carries the hand at the wrist ring. Fingers close around a vertical rail, stay fixed as the elbow and camera advance, then open and withdraw. See [SUIT.md](SUIT.md). |

## Cue plan

The lock starts parting at frame 601. The camera passes the loose equipment in a shaft of sunlight. The hand closes at 747 and takes load from 760 to 816. The fingers clear at 832. The camera coasts toward the next frame until the cut to avionics at 901.

## Shot review

**Suggested hero frame 673.** At this instant the signed lock card and pen are passing on the left, the drink pouch is on the right and the station extends beyond the first shaft. Use **784** for the right hand taking the load. Frames 651 and 900 give the wider passage and the final drift, respectively.

| Frames | Visible action |
| --- | --- |
| 601–645 | Begin with a narrow crack between the leaves. The lock equalises and the leaves part into side pockets. |
| 645–705 | Coast through the first shaft. The lanyard swings from a cabinet eye. An unsecured pen and a capped pouch cross at different depths. |
| 711–738 | Approach the rail. A loose, partly cinched cable tie drifts through the second bay. |
| 739–747 | Close four fingers and thumb around the stationary 39 mm rail. |
| 747–759 | Settle against the rail. |
| 760–816 | Pull through the fixed grip. The camera moves about 36 cm forward while the forearm folds in. |
| 816–832 | Open the fingers, then withdraw the hand along the direction of the wrist. The operator's gaze leads the hand and the rail passes the right edge during release. |
| 832–900 | Retain the acquired forward speed. Settle looking along the next bays toward avionics. |

The five bays use rectangular bulkheads at 2.20 m centres. A 75° horizontal field of view, a moving focus plane and a 0.465-frame shutter keep the near equipment distinct from the far hatch. The sun, the dust shafts, moving particles and the apertures share one direction. The integrated shafts approximate the field emerging through each opening. Their density does not cast local volumetric shadows from individual floating objects. The actual surface illumination traces through solid glass. The orbital view through these oblique ports is reduced to cold sky radiance. The tether is constrained at its attachment points at frame centre with approximate rotational motion during the shutter. The suit uses the contact deformation and motion approximations documented in [SUIT.md](SUIT.md).

## Diagnostic fixture

The private `.local/passage_demo.cpp` fixture includes the production scene implementation and needs `src/scenes/suit.cpp` at link time. Selectors 1–6 use the built passage and its lighting. For every group from 7 through 45 the first view is the working face, the second is oblique and the third is a detail. These isolated views use a neutral inspection light. Selectors 601–900 reproduce the film shot including its moving camera. Fixture views are for independent inspection only.

| Selectors | Subject |
| --- | --- |
| 1–3 | Pressure leaves, opening lock, bleed valve |
| 4–6 | Passage at 651, loaded grip at 784, receding frames at 900 with camera roll and motion removed |
| 7–9 | Padded cargo, webbing and buckle |
| 10–12 | Handrail and gloved hand, loaded at 784 |
| 13–15 | Lock checklist, tether and pressed eye |
| 16–18 | Pen, tip and retaining clip |
| 19–21 | Water pouch, side seam and cap |
| 22–24 | Loop, tongue and ratchet aperture |
| 25–27 | Boot restraint and instep webbing |
| 28–30 | Porthole, glass and keeper |
| 31–33 | Isolation manifold, valves and lines |
| 34–36 | Ceiling services and tray clamp |
| 37–39 | Lockers and hardware |
| 40–42 | Avionics hatch, latch wheel |
| 43–45 | Frame, markers and rail mount |
| 46–48 | F13. Dog engaged, dog clear of keeper, leaf swung open 33 degrees |
| 49–51 | F8. Webbing profile around the centre pin, fixed return stitching, pull tab and keeper |
| 52–54 | F7. Pawl and teeth through the inspection opening, reverse mouth, toothed inner band |
| 55–57 | F4. Card eye from the front and reverse, wall eye and cord return |
| 58–60 | F9. Long inspection window, oblique angle and roller hardware |
| 61–63 | F2. Bare buckle in profile, lower grip loop on the loaded pack, bare wall anchor and stitched lap |
| 64–65 | F6. Underside and rear of the neck showing continuous shoulder and annular seat |
| 66 | F9. Grazing view of the guard socket, ferrule and recessed pane |

## Local checks, 2026-12-21 UTC

The private fixture and production translation unit compile as C++20. The project path tracer produced individual smoke frames at 320 × 180, up to 4 spp, with no denoiser. The initial scene inventory at frame 737 was 436 meshes, 283,502 vertices, 360,016 unique triangles, 9,114 instances and 2,692,612 triangles after instancing. That version used 55 material recipes, 13 lights and five shafts.

The geometry inspection at 784 reused the Kit test's checks on all 436 meshes. All had finite unit normals and valid faces with positive signed volume. Welded edge balance was checked on the 339 non-lettering meshes. The 97 glyph meshes use the Kit's overlapping stroke construction and are excluded from the welded-edge test in the same way as the shared Kit tests. One early stencil had two wrong-facing triangles. Using the shared stencil proportions resolved that defect.

An initial straight approach let the open fingers cross the rail. The corrected path brings the rail through the thumb saddle before closing. A vertex clearance check against the rail centreline and bends sampled the reach and release every quarter frame. Largest soft contact preload was 0.1481 mm, within the suit's 0.15 mm allowance. The hand cleared the rail by 124.7 mm at 832. During the hold, grasp-centre error and deviation from full closure were zero.

High-resolution visibility of the card's small print and pen clip, denoising of silver foil and dust, and the apparent weight of the pull still require GPU review. No production render or independent verdict is implied by the local checks.

## Revision following rooms01

The independent review in `reports/rooms01/judge-f.md` scored 10 of 14 units at least 4/5. Four arrangements require rebuilding from their functional parts. All revised units await a fresh independent inspection.

| Unit | Working parts for the rebuild |
| --- | --- |
| F13 | A cut-through pressure seat receives one leaf. Two aligned port-side hinge barrels share the same pin axis. On the free edge two separately pivoted manual dogs turn out from under fixed frame keepers. Their release is demonstrated before swinging the leaf. |
| F8 | Two lengths of bound webbing fold around the deck anchors and are stitched back onto themselves. The fixed length captures the adjuster frame. The adjustable length snakes through the slots, turns around the centre pin and doubles back through a retaining loop to a loose pull tab. |
| F7 | Directional teeth continue from the inner nylon band through the open-sided guide block to the free tail. The pawl flexes at its root under a clearance pocket and seats against a tooth. |
| F4 | A continuous closed cord runs through both the wall eye and the pressed ring, turning smoothly around each bearing. |
| Daylight | Larger inspection ports in selected bays have sealed glazing and bolted keeper frames. Narrow guards split the incident sunlight into bands. Dust columns and individually modelled drifting flakes originate in the clear openings. |

The revised hatch uses a single hinge axis and independent paddles. Views 46–48 exercise the real latch and hinge transforms in the fixture only. The film leaves this door shut. The webbing folds back through the adjuster and the side guides. The cable tie now has one toothed band through an open-sided housing. The tether is a periodic swept mesh without a cap or butt joint.

Three long inspection windows and two round portholes feed eight narrow shafts. The sun angle places a pair of tracks across the port lockers. Dust had been offset a second time by the bay transform. The corrected flakes drift within each lit band and use a small emission contribution to approximate scattered light. Overhead signs now identify LANTERN-4, stores, the pump bay, the DC bus and bay five. The final door retains AVIONICS. Grip timing and the L4 stencil correction are unchanged.

The revised C++20 fixture compiled with strict warnings enabled. The same geometric checks at 784 found zero issues in 527 meshes, including 101 glyphs subject to the earlier exception. At 673 the updated inventory is 307,412 vertices, 396,508 unique triangles, 10,020 instances, 2,914,892 triangles after instancing, 57 materials, 13 lights and eight shafts. Small CPU checks of the new views and frames 638, 673, 784 and 900 show separate stripes on the lockers. Please inspect the new daylight crossing the lock card at 673, and the visibility and stability of the dust after GPU denoising.

## Revision following rooms06

The [second independent review](../reports/rooms06/judge-f.md) accepts F4, F7, F8 and F13. F2 needs a functional cargo buckle. F6 and F9 have small visible discontinuities at the shoulder and window guard.

| Unit | Functional parts for this rebuild |
| --- | --- |
| F2 | Both pack restraints feed from captured pins on bolted edge brackets. The fixed web folds back around one buckle roller and is stitched to itself. The opposite web turns through both slots, bears on the centre roller, doubles back and ends in a finger pull. Bound edges and stitching follow the folds. The cushion has individual sewn diamond depressions, compressed channels at the straps and a deeper seat for the buckle. |
| F6 | A single turned fitting carries the shoulder, hoop seal, neck, cap seat and bore. A pressed flange joins it to the top of the crimped foil. A ring under the stopper provides a separate tamper seal. |
| F9 | The glass guard inserts into capped cylindrical sockets mechanically joined to the bolted plates. |

Both cargo straps now use the same friction buckle and bound web paths. Selectors 61 and 63 show the production strap detached from the cushion so the side of the web stays visible. Selector 62 keeps the fully installed pack in view. The neck fitting uses one continuous inner and outer surface from the welded foot through the seat to the bore. The cap and its seal remain separate. Both ends of the window guard sit in ferrules. The locker pulls are closer to the catches, and the card header and pen marks have more clearance. The lighting, eye and grip motion, and the previously revised hatch are unchanged.

The 2026-12-21 UTC check of frame 784 reports 554 meshes, 340,987 vertices, 465,614 unique triangles, 11,901 instances, 3,984,942 expanded triangles, 57 materials, 13 lights and eight shafts. The Kit geometry checks returned zero defects with the same 101-glyph topology exception. An early anchor pin penetrated the folded strap and an alternate bend inverted several faces. The final 9.6 mm anchor pin and rounded return clear one another. A projected edge-distance check gives 0.180 mm minimum clearance at either wall pin and 0.151–0.336 mm across the three rollers. The near cargo pull retained about 40 mm clearance from the moving sleeve. These are frame and geometry diagnostics. A new visual verdict is pending.
