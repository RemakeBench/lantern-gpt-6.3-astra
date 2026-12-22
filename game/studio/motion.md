# LANTERN actor preparation

The source models came from the game's own Higgsfield generation jobs. Preserve the original base colour, roughness, metallic, occlusion and normal detail when weighting them. Use glTF transforms only. The project forbids Blender and renders on this Mac. See [the flight verification](../PLAYTEST.md) and [comparison stills](../screens/index.html) for in-game checks.

## Functional parts to preserve

| Part | Suit | G-03 |
| --- | --- | --- |
| Joints | Stitched sleeve, rotating wrist seal, cuff ring and glove | Swivel above the bellows, hinged boom, articulated outlet and hose |
| Support | A padded elbow and a pressurised sleeve carry the hand | Twin tracked bogies support a service chassis |
| Motion | Wrist bends and separate digits close around a grip | Head pans and tilts, the arm lifts, the sprayer sweeps and the tracks drive |
| Contact | Glove pads wrap the rail, crank, handle and sticks | Headlamp pair aims at the technician, nozzle points at foliage |
| Fastening | Hard cuff and sewn seam hold flexible layers under tension | Axles drive the bogies, pins secure the links and fasteners secure the cover |
| Wear | Knuckles, exposed fingertips and cuff edges | Tread pads, visor lip, bumper corners and nozzle collar |
| Maintenance | Replaceable seals, control ports and orange sleeve band | Front access housing, indicator, vents and feed line |

## Reproduce the game payloads

Run these commands from game/ after installing the project dependencies.

```sh
nice -n 20 node buildtools/motion-build.mjs
nice -n 20 node buildtools/motion-check.mjs
```

The build reads each actor's Higgsfield Tripo P2 mesh and its Higgsfield Meshy rigged GLB. Meshy returned the same textured geometry in different units, with a human 24-joint template and a 4.03333 s Idle action. Both actors needed rebinding. Tripo gave the suit a +X facing axis, which placed the automatic armature across its chest and assigned hand vertices to the spine and hips. The crawler acquired human hip, leg and toe assignments. Each repair keeps its own Meshy joint nodes and reorients the rest pose. The build converts 121 samples of each used rotation channel to relative motion, removes end drift, attenuates the motion and retargets the affected axes. Game-specific poses, digit controls and tread actions supplement those clips.

| Runtime GLB | Bytes | Triangles | Joints | Texture sizes |
| --- | ---: | ---: | ---: | --- |
| payload/suitRig.glb | 867,416 | 7,654 | 44 | 1536² colour, normal and ORM |
| payload/keeperRig.glb | 1,832,880 | 48,195 | 99 | 2048² colour and normal, 1536² ORM |

Both are single-draw skinned meshes with WebP images and required EXT_meshopt_compression. The original map bytes are checked against the rigging output before processing. The suit uses a packed atlas with 65 original arm UV islands translated by integer texels to preserve full density. Its source mesh ends at the upper sleeves, which should stay behind the visible field. No helmet, face or torso enters the first-person view.

### Suit controls and coordinates

Metres in camera space, +Y up, extending down −Z. LeftMount and RightMount are wrist-centred controls. At bind the right wrist is (0.23, 0, 0), elbow (0.23, 0, 0.24552) and right grip (0.18997, 0.00476, −0.10083). Left mirrors X. Grip markers represent the centres of closed grasps. IndexPad and ThumbPad are attached to terminal phalanges. The clips GripLeft, GripRight, PointLeft and PointRight animate 15 joints per hand with 0.49 s of travel. Their first and last samples are the open and target poses. Idle drives both shoulder, upper-arm, forearm and hand chains. The measured right index pad moves from (0.16878, 0.02859, −0.17399) to (0.16155, 0.06345, −0.10286) on GripRight. The avatar is a skinned original scene and must be cloned with SkeletonUtils.

### Crawler controls and coordinates

Metres in chassis space, origin on the floor between tracks, +Z forward. Place the root at the simulation's robot position. Rotate Gaze about local Y for relative yaw and X for pitch. The head pivot is (−0.0459, 0.918, −0.03519), LensLeft is (0.09333, 1.11078, 0.21879), LensRight is (−0.18207, 1.13832, 0.21573) and Spray is (0.76806, 1.51929, −0.12393) with +Z pointing out of the nozzle. Idle moves the head, boom, forearm and nozzle. Mist animates the three linkage pivots over 3.2 s. DriveLeft and DriveRight each advance 36 weighted track links, two main sprockets and five idlers around independent closed paths. Left is +X on the machine. At 0.65 m/s the two loops take 2.99363 and 2.98422 s. Their slight difference follows the measured chassis geometry.

### Verification scope

The numerical check decodes the actual shipped-format files and verifies normalized weights, joint references, animation samples, map slots, bind agreement, action displacement and loop closure. Maximum static bind discrepancies were below one ten-millionth of a metre on both bodies. At sampled frames the suit Idle displaced vertices by up to 0.01635 m and the hand poses by about 0.10 m. The crawler Idle displaced vertices by up to 0.07807 m, Mist by 0.15915 m, and the drives by more than 0.86 m. These measurements do not establish visual quality or contact cleanliness.

### Live actor integration

Run makeActors(ctx).update(dt) after the workstation and interactive hardware have provided any ctx.goals.left and ctx.goals.right in world metres. The suit is parented to the one gameplay camera. Its arm mounts solve from the current animated marker to the desired contact. Idle, pointed touches, rail grabs, recorder extraction, crank turns, stick grips and tablet presses share this rig. The distal glove stays at the chosen scale while sleeve depth compensates for the game's generous reach distance. That extension can look long from extreme angles. The two braced poses instead use a fixed scale of 0.80 at the default field of view. The intended pilot grips are (±0.205, −0.185, −0.57) in camera metres. The tablet grips are near (±0.204, −0.064, −0.46).

The crawler consumes the simulation's pose, absolute head yaw, nod and tending phase. Track clip time follows signed track displacement including differential steering. Gaze drives two emissive lenses, short translucent cones and one unshadowed shared inspection light up to 2.3 cd. The outlet writes ctx.goals.emitter and spawns coasting droplets at its animated world position. The particles remain in the air after the outlet has moved. The actuator reduces extension when turning next to racks. The body, lens and nozzle positions, active mist count, individual motion times, and hand goals are available through the existing diagnostic actor inspection.

The gameplay views of cockpit arms in records/arms-a/launch.jpg and records/arms-a/move.jpg prompted a mirrored left-thumb correction and a braced sleeve pose adjustment. They are pre-adjustment views, not final geometry acceptance. No independent offline clay renders were made.

### Integrated revisions

At the hatch, a fragment of the suit crossed the handwheel even though both grip markers were accurate. A component check identified disconnected patches between the two sleeves. The game omits 292 triangles from the suit's draw index and retains all original vertices, weights, cuffs and clips. The robot reverses its tracks along one side of the aisle so the spray arm can keep facing the same bank. The wrist follows the crop target. When the droplets reach the bed the nearby plants move. At the window the head turns toward the pilot before turning back to the planet.
