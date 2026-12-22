# LANTERN procedural workshop

## Functional parts

The kit provides repeatable fittings for the station, tug and pressure suit. Each placement has a mounting face. The local high points carry edge wear, recesses carry occlusion and designated hand contact areas use a separate touch parameter. A fitting belongs on an actual supported part of an assembly.

| Fitting | What it needs to do | Parts to model |
| --- | --- | --- |
| Fastener | Retain a removable cover and spread its load | Washer, projecting chamfered head, deep six-sided tool socket, dark base in the socket |
| Vent | Prevent debris entering the equipment and redirect air | Through-frame, recessed dark grille bed, inclined overlapping louvres, corner fixings |
| Loom | Follow the hull without sharp bends or loose ends | Jacket, tangent elbows, strain collars, retention bands and clasp tabs |
| Placard | Remain legible after maintenance and removal | Radiused plate with side thickness and polished chamfer, four fixings, raised type |
| Threshold | Warn of protrusions across a hatch or dock | Thin backing, separate clipped diagonal strips, surface wear |
| Display, stencils and title | Carry hand-drawn, meaningful information | Actual curves and characters with proportional width, cap height, variable weight and optional stencil bridges |
| Panel and hatch | Carry loads around an opening | Closed extrusions, smooth rounded corners, distinct bevel and aperture radii, inset surface and garnish as separate pieces |

Instantiate all related parts through one `Kit k(scene)`. It shares meshes across the shot. Rebuild the scene per frame with a fixed `KitRng` seed. Repeated rigid clusters can be recorded once with `k.begin()`, modelled in local space, captured by `auto parts=k.end()` and placed with `k.stamp(parts, transform)`. Animate any moving parts outside the fixed cluster.

## Coordinates and materials

Use metres, linear RGB, +X right, +Y up, a camera looking toward −Z and angles in radians. Position panels in local XY facing +Z, with `face(center,normal,up)` to orient them in world space. All box and panel sizes are full extents. Solids are centred on their given point. Fasteners, signs and vents use a mounting plane at local z=0 and extend toward +Z. Text uses the centre of cap height and extends forward from its baseline plane.

```cpp
#include "kit.h"
using namespace lantern;
void servicePanel(Kit& k,V position,V normal) {
    int ivory=k.paint({.64f,.62f,.56f}), ink=k.plain({.013f,.017f,.02f});
    int rim=k.metal({.27f,.31f,.33f}), amber=k.paint({.83f,.37f,.04f});
    k.push(face(position,normal));
    k.plate({0,0,-.009f},{.48f,.32f,.018f},.02f,ivory);
    k.vent({0,-.038f,0},.415f,.155f,9,rim);
    k.sign({0,.093f,0},.289f,.047f,"OXYGEN RETURN",amber,ink);
    k.screws({},.446f,.286f,.0055f);
    k.pop();
}
```

A child transform is applied before its parent. `push(local, delta, angular)` takes a displacement and a rotation vector **per frame** in parent axes. Child fittings inherit off-axis motion around a spinning parent. `world()` and `dir()` convert local position and direction to world space for light sources.

## Shop operations

- `box`, `beam`, `rod`, `cone`, `ring` and `plate` add a bevel automatically. Supply a bevel in metres for art direction. For repeated features, keep a stable size palette. Rounded boxes share unit geometry with quantised fillet ratios and exact outer dimensions.
- `frame(center, size, corner, border, material)` makes an aperture with its own side return. `ring(center, axis, outer, inner, depth, material)` takes radii. `torus` and `arc` take a centreline radius and tube radius. A zero-angle arc points along the X axis of `face(center,axis)`.
- `extrude` takes a simple XY outline and closes the two faces with ear clipping. Use a bevel smaller than the thinnest feature. `lathe` takes a radius and Z profile. Trace the outside from the bottom toward the top, then return down the inside, or use points on the axis for end caps.
- `pipe` accepts a polyline and optional elbow bend radius. `hose` accepts four cubic controls. `loft` transports elliptical sections around a bending path and accepts per-section wear and occlusion. `Shape::grid` uses a row-major grid with normal direction given by increasing column crossed with increasing row. Provide both sides and close boundary loops for thin sheets. Assign a triangle material when different parts of a custom mesh need different finishes.
- For many plants or other repeated assemblies, construct a small family once, capture each with `begin/end` or `make`, then vary each placement with `stamp` or `put`. A custom loft with a new centreline creates a new mesh. Reuse avoids unnecessary acceleration structures.

## Typography

`k.text(center, string, capHeight, material, tracking, stroke, widthScale, align, depth, stencil)` lays the full line in XY. The optional tracking, weight and thickness are fractions of cap height. The default alignment centres the line. Use −1 for a left origin or +1 to right-align numbers. Allow 1.48 cap heights per line. Digits occupy equal widths and the UTF-8 middle dot is supported. Use `textWidth(str, capHeight, tracking, stroke, widthScale)` to fit a label. The title compositor calls `lettering` to reuse the precise pen paths without the mesh extrusion. The code includes no binary font data.

## Verification

From the project root, the following builds and runs a geometry test without rendering.

```sh
nice -n 20 clang++ -std=c++20 -O1 -Isrc tests/kit_test.cpp src/kit.cpp -o /tmp/lantern-kit-test
nice -n 20 /tmp/lantern-kit-test
```

The test checks welded edge balance, signed volume, finite unit normals, per-vertex wear and occlusion, motion, mesh reuse, all printable ASCII glyphs and the display text. Visual review of the rendered props is separate.
