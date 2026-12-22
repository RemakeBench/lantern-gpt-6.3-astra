# The greenhouse tender

## Placement

Include `scenes/robot.h` and share the shot's Kit. Set `s.cam.eye` before building the robot so it can look the right way. The origin is between the treads at floor level, Y is up, +Z is forward. The optical head is centred on `robotHead` at (−.052, .800, .026) at rest. Allow at least .4 m each side on a flat track and .35 m clearance front and rear, plus room for the deployed arm. Face the robot toward the viewer or at a slight angle for the look. Its working side is local +X.

```cpp
T base=tr(.1f,0,-3.f), rack=tr(1.20f,0,-3.f)*ry(-pi/2);
gardenRobot(k,frame,base,rack*Hydroponics::mistTarget);
T stop=tr(.64f,0,-6)*ry(pi);
cupolaRobot(k,frame,stop,{0,1.55f,-9},2.4f);
```

Use one of these per shot. Garden takes a target near (.85, 1.04, 0) in body space. Place the target .77 to .96 m to the robot's right with fore-aft offset up to .14 m. Use the actual rack pose. At the cupola, supply the final floor pose and the window feature the robot will watch. The robot starts the specified travel distance back along local −Z, rolls ahead from 1665 to 1780 and stays at stop. Use `cupolaRobotPose(frame,stop,distance)` to predict the base if matching a camera move. A final optional lamp scale controls both the visible radiance and the light cast. 1 is nominal.

## Parts planned before fabrication

| Assembly | How the parts work together |
| --- | --- |
| Magnetic crawler | A braced inner frame beneath the body carries drive and return axles, bogie pivots and road wheels. Hub covers, lug nuts, rim flanges and roller tyres are accessible from the outer sides. Two reinforced belts carry cross pins, worn rubber cleats with water channels and metal shoes for adhesion to a steel deck. Service marks move with the belts. |
| Chassis and pump | Isolated mountings carry a stepped shell with split lines and a removable filter panel. Forward rub rails and buffers protect and identify the unit. A lower hitch can take a tow line. Bolted fenders keep the belts clear of hanging leaves. Accessible motor vents release heat. Edges and grips wear to primer and alloy. |
| Reservoir | A rear-mounted pressure canister sits in a saddle retained with straps. A gasketed fill cap has a gloved grip. The water line runs from a drain fitting through the metering pump and over the arm to its valve. A protected gauge and refill markings are visible during service. |
| Head and neck | A bolted slew base carries a sealed rotary column and tilt bearing, with a flexible power harness. A separate inspection lid, side fasteners and a drip hood protect the two lamps. Each has a screw-retained bezel, gasket, recessed reflector, light source and curved glass cover. A small rangefinder and cooling slots sit between and behind these assemblies. |
| Watering arm | A reinforced shoulder carries two rigid links joined by driven pivots with fixed-length spans. Each link has a channel web, fitted cover, pins and exposed fittings. A clamped hose and signal lead follow the links with extra length over flexing joints. The wrist turns a lipped atomiser with a strainer collar, valve and replaceable jet. Water beads leave its bore toward a real shelf. |

## Performance

Head first tracks the crop. The approach interrupts work at 1424. The robot lifts its gaze through 1451, pauses with a small sideways tilt and turns back starting 1482. The mist valve opens 1502–1556. At the cupola, the arm travels folded. Tracks, hubs and contact pads move with the measured distance.

The twin lamps have their own moving spot lights and short dust beams. Their head rides on a tilting spherical joint at (−.052, .673, .026), with the optics centred .127 m above the bearing in the neutral pose. Put the cupola stop to one side of the viewer so the robot can turn without looking directly behind itself. At 1710 the head begins to follow the viewer. It turns out to the window during 1792–1839. The drive accelerates over 23 frames, cruises for 69 and brakes over 23. For a 2.4 m move its top speed is .783 m/s. Use 1463 for the direct look, 1533 for the mist and 1769 for its arrival.

Water goes from a real rotary union at the shoulder along both spars and into the wrist journal. A two-link inverse kinematics solution extends the rigid 355 and 323 mm links. The nozzle is another 133 mm long. Its aim sweeps .125 m through the crop. Each packet travels forward independently from its birth position. Most drops use the transmissive WATER material. The fine spray uses a tapered volume with a few bright droplets catching the lamp. The packets slow and disappear in the plant canopy. There is no droplet impact solver. The flex lines interpolate across the joints each frame and only inherit rigid motion for the shutter.

## Review manifest

`lantern::robotDemo(Scene&,int)` in `.local/robot_demo.cpp` takes the selectors below, with the renderer's ordinary color and clay flags. It links against `src/scenes/robot.cpp` and the procedural kit. The floor is a diagnostic stage. Garden diagnostics use the middle shelf target without drawing the shelf.

| Selector | Film frame | Inspect |
| ---: | ---: | --- |
| 1 | 1463 | Front, complete unit looking up with arm paused |
| 2 | 1463 | Three-quarter view of housings, chassis and head |
| 3 | 1463 | Lens barrels, glass, ranging unit, canopy and neck |
| 4 | 1533 | Shoulder, elbow, water and control lines under load |
| 5 | 1826 | Port profile, filter, carry handle and return rollers |
| 6 | 1840 | Rear tank mounts, folded arm and status lamp |
| 7 | 1732 | Moving left track, pads, hubs and mounting hardware |
| 8 | 1533 | Whole unit misting the rack |
| 9 | 1769 | Cupola approach with arm folded and head turned |
| 10 | 1533 | Valve, union, jet and spray pattern |
| 11 | 1830 | Reservoir, filler and sight gauge |

**Local diagnostics, independent acceptance UNVERIFIED.** At 320 × 180 and 4 spp, selector 1 reported 329 meshes, 103,176 unique triangles and 1,325 placements including the stage. Selector 8 reported 331 meshes, 103,480 unique triangles, 1,501 placements, 336,616 expanded triangles and three beams. The CPU geometry checks used frames 1424, 1463, 1533, 1741 and 1811. After correcting a hose bend, the pump marking and the tread contact, these samples had finite transforms and normals, no inverted or collapsed triangles, balanced welded edges on the non-lettering meshes and a lowest Y of zero to four decimals. As in the kit tests, pen strokes are checked for normals and faces separately from edge balance. The folded envelope at 1741 was X −.287 to .340, Z −.337 to .305 and Y 0 to .940. The arm reaches about X .70 during the pause. Allow at least Y 1.20 through the mist. Camera occlusion, lighting, full-resolution label legibility and clearances to the actual racks still require the two shot reviews.
