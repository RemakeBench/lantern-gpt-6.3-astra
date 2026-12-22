# LANTERN pressure gloves and forearms

## Fabrication plan

The pair belongs to the same repair suit. The thumb and back of the hand face different lights in each shot. The reference for silhouette, material weight and scale is the operator in frames 2, 3 and 5 of the pinned reference pack.

| Assembly | Functional parts and attachment |
| --- | --- |
| Pressure glove | A gathered wrist joins the pressure seal, widens through the heel of the hand and narrows at the finger webs. The sculpted palm has a thumb mound, ulnar pad and saddle, a soft dorsal panel with flex folds, sewn-on abrasion guard and articulated knuckle shields. A welt follows each joining seam. |
| Fourchettes and fingertips | Four differently proportioned fingers flex at the base, middle and distal joints, with tapered tips, gussets, raised knuckle guards, stitched edge seams and tacky reinforcement at the contact faces. A separately opposed thumb is rooted in the palm, bends over the stick or tablet, and touches the key with a rubber pad. Wear concentrates on grip surfaces and exposed knuckles. |
| Quick-disconnect cuff | Both fabric ends tuck under retaining lips on either side of a stepped metal bearing. Rubber seals close the split. A blue lock ring rides on the bearing. The over-centre lever closes on a keeper and turns on a pin between cheeks. Fasteners retain the assembly for service. Witness marks identify lock alignment. |
| Wrist service fitting | Screw-mounted flange on the bearing, jacket and gland around a recessed connector, knurled collar and protective stop, capped for use in vacuum. Hardware shows handling at the moving and service points. |
| Pressure sleeve | A thick gusseted sleeve carries pressure loads from the elbow into the cuff. Oblique folds and local compression build up at the wrist and elbow. Longitudinal bound seams and visible thread close the pattern. A separate orange identification tape follows the folds, with turned hems, two stitched rows and a lapped end. |

### Review revision

The [pilot](../reports/optics03/judge-bc.md) and [cockpit](../reports/rooms05/judge-e.md) reviews scored the earlier suit 4/5. Their detail plates identify three construction changes. Carry the opposed thumb into a flared, sewn saddle over the heel of the palm. Shape the compressed pads around the handle and turn the seams under the fingertip caps. Cut the identification tape with an integral lap and gather its edges over the folded sleeve. Keep the coupling hardware, trigger clearance and the tablet's moving key contact in place.

The [full-shot review](../reports/look01/film-review.md) adds three framing checks. Expose the bridge from the tablet thumb to the heel of the hand, stagger the fingertips on the recorder from the operator's sight line, and vary each sleeve's bias cut, seam position and tension at the coupling.

## Placement

Include `scenes/suit.h`. Coordinates are in metres in the Kit's current space. Keep the elbow off camera, typically 0.35–0.55 m behind the grip. Pass the same transforms and velocities as the prop. A rigidly parented hand inherits its parent's motion.

```cpp
// Right stick and left vertical rail. The two shafts are supplied by the scene.
suitGrip(k,true,  {.31f,-.32f,-.04f}, {.20f,-.13f,-.48f}, {0,1,0},.022f);
suitGrip(k,false, {-.35f,-.28f,-.02f},railPoint,{0,1,0},.019f,close,{0,0,1},motion);
// Inside the tablet node. Half-width w, thickness d. Thumb pad moves with the key.
suitTablet(k,true,elbow,{w,-.023f,0},{0,0,1},{0,1,0},d,{w-.035f,.006f,d*.5f+keyHeight},motion);
```

For a vertical grip the index is uppermost and the right palm is on +X. Leave a clear section of about 126 mm centred on the hand. Animate the centre in from the wrist side for pickup and away for release. A reach instead anchors the extended index tip and curls its neighbours. The tablet grip uses an edge with a flat back face and an exact thumb target. The key top and any deliberate air gap are part of the target position.

## Review manifest

| Item | Primary observation | Status |
| --- | --- | --- |
| Pressure glove and cuff | [Grip](../evidence/rooms05/plates/assets/beauty/frame_0812.png), [palm](../evidence/rooms05/plates/assets/beauty/frame_0802.png), [thumb on key](../evidence/optics03/plates/assets/beauty/frame_0503.png) | Earlier B1 and E4 versions passed at 4/5. The revised gusset and pads await independent pod review. |
| Sleeve and identification band | [Band](../evidence/rooms05/plates/assets/beauty/frame_0803.png), [docking view](../evidence/rooms05/plates/film/beauty/frame_0407.png) | Earlier B2 version passed at 4/5. The revised band and gathers await independent pod review. |

## Animation and inspection

Use `SuitMotion.velocity` at the grip centre, palm-side tablet edge or reaching tip and `angular` about that same point. Supply the elbow's own velocity in `rootVelocity`. For an animated reach or release, set `curlDelta` to the next frame's closure minus the current closure. `thumbDelta` is the pad's residual displacement after subtracting the tablet's rigid motion. All directions and deltas are in the current Kit parent. Placing both prop and hand in a moving Kit node already transports both through the shutter.

Each finger has a continuous surface from web to padded tip. The mesh deforms from the pose at frame centre. During the shutter, each whole finger tracks its distal joint as a rigid piece, and the sleeve tracks a rigid tilt about the cuff. The model allows up to 0.15 mm of soft-pad preload on the nominal shaft or case at mesh vertices. It assumes a smooth grip and flat tablet back. Keep raised trim, wider collars and obstructions clear of the hand. There is no arbitrary-prop collision solver. Changing the elbow angle and grip centre also changes how much sleeve is visible, so check poses against finished set geometry.

| Film frames | Action to inspect |
| --- | --- |
| 301–600 | Both stick grips, cuff and ID tape. Check the pre-contact framing around 552. |
| 747, 760–816, 832 | Rail closure, loaded pull and release. Suggested primary grip frame 784. |
| 1020, 1044, 1051–1144 | Latch positions and recorder travel. |
| 1250–1308 | Wrist rotation on the crank. |
| 1969, 1974, 1994 | Thumb pad touching the ABORT key and clearing the acknowledgement. |

The private review fixture is `.local/suit_demo.cpp`, entry point `suitDemo`. Frame IDs in this fixture are separate from film timing. Suggested face, reverse, detail and clay checks use IDs 1, 2, 3, 6 and 10. The fixture is temporary and is not a film dependency.

| Fixture frame | View |
| --- | --- |
| 1 | Three-quarter view of grasp and sleeve, including the wrist clamp and tape overlap |
| 2 | Working side of the 18 mm rail grip, four curled fingertips, gussets and thumb |
| 3, 4 | Key down and thumb hovering 18 mm above the same target |
| 5 | Open approach without a shaft |
| 6 | Back of hand and folded wrist in profile |
| 7 | Tablet rear with the four flat gripping pads |
| 8 | Extended index reach |
| 9, 10 | Oblique key contact and view down the shaft into the thumb saddle |
| 11–14 | Thumb gusset, double-stitched lap, grip beside the trigger, and sleeve gathers on a 21 mm cockpit stick |
| 15–18 | Narrowed operator sight lines for the recorder grip, the right thumb at rest and on the key, and the left thumb rest |

## Local checks

One arm accounts for 45 unique meshes, 88 instances and 21 material recipes. Each revised grip has 158,870 triangles after instancing. Seven custom garment meshes carry the palm, five articulated digits and sleeve. The rest carry the machined hardware, legend and press stud. Hardware geometry is shared across arms through the scene Kit.

The 2026-12-21 UTC build compiled with Clang C++20. The scratch geometry fixture checked 62 poses, spanning left and right, 18/21/24 mm shafts at four closure levels, 18/24/36 mm tablet cases, reach poses and offset elbows. No non-finite vertices or velocities, collapsed triangles, inconsistent face directions, unbalanced welded edges or non-positive mesh volumes were detected. Largest measured thumb-target discrepancy was below 0.000003 mm in the fixture's local space. The target follows the commanded point at frame centre.

Inspected individual diagnostic frames with the project's own CPU path tracer, at 320 × 180, 4 spp, one at a time. Commands used `.local/link-one suitDemo .local/suit_demo.cpp src/scenes/suit.cpp` and `.local/check-one suitDemo FRAME 4`, with `--clay` for the dorsal profile. These are low-resolution diagnostics only. High-resolution clay and colour verdicts remain with the independent review.

### Follow-up at 09:59 UTC

The thumb's new flared gusset is drafted from the moving palm surface and blends tangentially into the thumb. A curved binding and thread trace the transition. A separate tablet thumb path retains the exact key contact. On the grip, each pad spreads sideways and flattens as it takes load, with the middle fingertip reaching furthest. The seam ends turn under the cap. The band has one continuous raised lap with two rows of stitches, and both sleeve and band gather at the load points.

The 62 geometry checks passed again. The 21 mm cockpit test uses the same spoon outline and the nominal elbow offset from the controller. All index vertices clear the lower spoon edge's plane by at least 5.754 mm, and the upper section starts 7.15 mm above the highest index vertex. The diagnostic views 11–13 are for comparison with the original cockpit plates. Capture new high-resolution frames before awarding any change in score.

### Full-shot changes at 10:26 UTC

The tablet wrist fans outward by 15 mm and the thumb leaves the hand through a wider curved section. A stitched facing continues across the bridge to the distal joint. The rubber contact point still follows the moving key and the rest. On a shaft the distal finger sections now roll individually, with the middle finger reaching farther down the far side of the grip and the little finger tapering sooner. The left wrist settles slightly lower than the right. The sleeves use opposite bias angles, staggered tape and different lines of tension into their cuff locks.

The 62-pose geometry suite passed after the changes. A second geometry run sampled all 66 right-thumb targets at frames 1940–2005 using the tablet pose and a fixed representative elbow. Largest contact discrepancy was below 0.000006 mm. The lower trigger-plane clearance remained 5.754 mm. Diagnostic frames 15–18 use simplified props and narrower fields of view to inspect the projected shape at 320 × 180. Final shot verification remains with the GPU review.
