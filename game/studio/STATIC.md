# Static models for LANTERN

The 16 packed models use **49.12 MB** (49,120,160 bytes), down from 272.69 MB. The GLBs retain 537,541 indexed triangles and 612,494 vertices, including splits at UV seams. Each contains one static mesh, one opaque material and three embedded images.

## How to place them

Source transforms are intact. The source nodes have identity transforms. Apply the listed right-handed roll around Z, followed by yaw around Y, to orient the working side toward +Z in a Y-up scene. The fuselage alone needs a roll. Then translate or scale an outer group. Dimensions below are width × height × depth after the rotation.

[static.json](static.json) contains all descriptors indexed by model ID. Each descriptor records the original bounds, rotated bounds, roll and yaw in radians, material, vertex attributes and placement anchors. Anchor coordinates are in the rotated model frame before translation, centering or scaling. Points on small controls are measured estimates. Check alignment against the assembled scene.

| GLB | Role | MB | Vertices | Triangles | Z roll / Y yaw | Facing dimensions | Two-sided |
|---|---|---:|---:|---:|---:|---|---|
| [berth3](payload/berth3.glb) | Dock A collar | 3.90 | 58,732 | 43,495 | 0° / -90° | 0.9995 × 0.9917 × 0.6606 | yes |
| [bottle3](payload/bottle3.glb) | Water pouch | 1.55 | 9,739 | 15,080 | 0° / -90° | 0.6353 × 0.9995 × 0.2417 | no |
| [console3](payload/console3.glb) | Docking console | 2.16 | 21,310 | 31,010 | 0° / -90° | 0.8931 × 0.7739 × 0.9995 | no |
| [current3](payload/current3.glb) | Avionics cabinet | 2.60 | 24,577 | 33,515 | 0° / -90° | 0.4380 × 0.9995 × 0.4116 | no |
| [fuselage3](payload/fuselage3.glb) | Vertical station spine | 4.15 | 67,858 | 50,579 | 39.1° / 0° | 0.2438 × 1.2214 × 0.2505 | yes |
| [gate3](payload/gate3.glb) | Hatch 05 | 3.82 | 42,376 | 35,186 | 0° / -90° | 0.9409 × 0.9995 × 0.3667 | yes |
| [greens3](payload/greens3.glb) | Hydroponic rack | 3.93 | 60,240 | 42,042 | 0° / -90° | 0.7876 × 0.9995 × 0.3550 | yes |
| [halo3](payload/halo3.glb) | Habitat ring | 3.93 | 67,794 | 44,234 | 0° / 0° | 0.9995 × 0.9995 × 0.2036 | yes |
| [harvest3](payload/harvest3.glb) | Tomato plant | 2.64 | 24,902 | 31,147 | 0° / -66° | 0.6670 × 0.9995 × 0.6647 | no |
| [passage3](payload/passage3.glb) | Transfer lockers | 3.12 | 44,090 | 33,303 | 0° / -90° | 0.5659 × 0.9995 × 0.2925 | yes |
| [pilot3](payload/pilot3.glb) | Operations tablet | 2.80 | 40,529 | 32,781 | 0° / -90° | 0.9995 × 0.6401 × 0.2222 | yes |
| [rib3](payload/rib3.glb) | Transfer portal | 2.27 | 22,811 | 18,165 | 0° / -90° | 0.9995 × 0.9761 × 0.3423 | yes |
| [salvage3](payload/salvage3.glb) | Flight recorder | 2.17 | 22,251 | 34,573 | 0° / -90° | 0.9995 × 0.5010 × 0.9468 | no |
| [stick3](payload/stick3.glb) | Pilot control stick | 2.90 | 24,497 | 22,382 | 0° / -90° | 0.5366 × 0.9995 × 0.5835 | yes |
| [towboat3](payload/towboat3.glb) | Tug 9 | 3.69 | 43,650 | 34,855 | 0° / -50° | 0.7461 × 0.7886 × 1.0408 | yes |
| [wheel3](payload/wheel3.glb) | Hatch crank | 3.48 | 37,138 | 35,194 | 0° / -90° | 0.8315 × 0.9995 × 0.6880 | yes |

## Geometry and maps

Three.js GLTFLoader needs MeshoptDecoder. Each asset uses EXT_meshopt_compression, KHR_mesh_quantization and EXT_texture_webp. The source attributes are float32 position, normal and UV0 with a normalized signed-byte tangent and no vertex colors. The UVs stay in [0, 1]. Meshoptimizer reorders vertices and faces for transmission. It preserves the source position, normal and UV precision.

The source maps are 4096 × 4096. Base color is sRGB JPEG at 2048 × 2048 with full chroma resolution. Tangent-space normal and metallic-roughness are linear 1024 × 1024 maps encoded as lossless WebP after resampling. Most metallic-roughness textures use seven effective bits for roughness in green and metalness in blue. For the distant spine and habitat ring, the metallic-roughness textures use six effective bits and normal textures use seven. The unused red channel is white. No source supplies an occlusion texture. The material retains white base color, unit roughness, metalness and normal scale.

The conversion keeps the original 412 zero-area faces to preserve connectivity. harvest3 had 2 zero-length normals on collinear triangles. Their normal and tangent frames now use the adjacent vertices.

## Checks and limits

A CPU readback parsed the packed GLBs with the Three.js loader and its bundled Meshopt decoder. Sharp decoded the image bytes in place of a browser bitmap decoder. Every triangle matched the original positions, UVs and winding. The check also measured normal and tangent lengths and orthogonality, verified tangent handedness and checked the bitmap dimensions and color spaces. These checks do not measure frame rate or visual quality.

**Visual acceptance remains UNVERIFIED for this inventory.** No clay acceptance renders were made during conversion. The descriptions below name the expected functional parts from the source sheets. Orientation estimates use mesh bounds, triangle normals, face locations and samples of the original atlas.

| Descriptor | Functional parts to inspect | Orientation evidence and placement limits |
|---|---|---|
| [berth3](static/berth3.json) | Pressure tunnel, stepped collar, lamp housings and outer clamps. | The gold sign and the deep inner rim face positive X in the source. The tunnel has a closed back. Keep the contact plane in front of the lip. |
| [bottle3](static/bottle3.json) | Crimped pouch, folded foil body, neck and cap. | The blue water label faces positive X in the source. The pouch has depth. Center it on the loose-item collider. |
| [console3](static/console3.json) | Recessed tube, bezel, grab loops, vent panels, switches and knobs. | The curved dark CRT and yellow switch face positive X in the source. The forward surface of the convex glass reaches about Z = 0.383. A flat overlay needs clearance over the center. |
| [current3](static/current3.json) | Upright case, front card banks, connector blocks and vented sides. | The recessed sockets and gold tabs cluster on the positive X side. Deep case. Allow the back to sit in the wall cavity so the rail remains accessible. |
| [fuselage3](static/fuselage3.json) | End collars, central frame, longitudinal rails, module banks and tanks. | The high end cap is toward positive X and Y. Rotate about Z to bring the long axis upright. The source mesh runs diagonally in XY. Apply the roll before aligning to the station axis. |
| [gate3](static/gate3.json) | Rounded pressure slab, projecting grab rail, center spindle socket and hinge pockets. | The protruding yellow handle is to the left of the front spindle. The crank is a separate asset. Mount its hub on the socket. |
| [greens3](static/greens3.json) | Vertical supports, three growing trays, upper frame and canopy clusters. | The wide aisle face is parallel to the YZ plane. Both long sides have detail. Trays, supports and plants share a mesh. Avoid applying a global sway to the frame. |
| [halo3](static/halo3.json) | Outer panel belt, inner service deck, segmented rims and access bays. | The aperture already points along +Z. No triangle intersects the axial centerline. Inner fittings reduce the guaranteed centered circular clearance to radius 0.367 in model units. |
| [harvest3](static/harvest3.json) | Planter, lower fittings, stalk, branches, leaves and fruit. | The planter has nearly radial symmetry. The azimuth is an estimate from its base normals. One rigid mesh. Use the upper vertices for sway and keep the pot stationary. |
| [passage3](static/passage3.json) | Raised cabinet frame, small doors, vent grilles, handles and a stowed pouch. | The yellow latch marks and dark handle insets face positive X in the source. One rigid mesh. Door lettering is in the supplied texture. |
| [pilot3](static/pilot3.json) | Raised bezel, recessed display, corner guards, side controls and orange thumb key. | Two wide triangles form the dark recessed LCD. The orange key projects to its right. The LCD surface is at Z = 0.04565. Place display content slightly ahead of the screen within the bezel. |
| [rib3](static/rib3.json) | Outer shell, recessed sill, vertical side panels, fittings and lamps. | A rotation from +X to +Z clears the axial centerline through the square opening. The opening is slightly off center. Allow clearance for the inner lip. |
| [salvage3](static/salvage3.json) | Orange case, end fittings, side hinge, projecting grip and five instrument lenses. | The handle is to the right. Five raised circular lens sockets form a row near the lower edge. Grip extends well beyond the lens plane. Align the grip and lenses independently. Latch levers are not separate nodes. |
| [stick3](static/stick3.json) | Mounting flange, bellows, molded grip, red trigger and lamp. | The pale upper indicator faces positive X in the source. The trigger sits to its left. The mounting flange is wider than the grip. Rotate around the base. |
| [towboat3](static/towboat3.json) | Pressure pod, forward collar, canopy, reinforcing hoop and four aft engine bells. | The small forward collar sits below the cockpit. The four aft bells form two rows. The tow axis is slightly inclined. The forward collar is below the box center. |
| [wheel3](static/wheel3.json) | Hub, ring, radial spokes, grip bracket and offset handgrip. | The black grip projects toward positive X in the source. The spindle is below the box center. Use the spindle as the pivot. Centering on the full bounds produces an eccentric rotation. |

## Reproduction

Run from the game directory after installing the locked dependencies. Replace gate3 with any static ID in the inventory. Each invocation packs one asset. After packing all assets, the last two commands validate the payload and regenerate the combined descriptor and this report.

~~~sh
node buildtools/pack-static.mjs gate3
node buildtools/pack-verify.mjs
node buildtools/pack-report.mjs
~~~

For numeric inspection run node buildtools/pack-axis.mjs gate3 -90 to see area-weighted face and color distributions. Run node buildtools/pack-clearance.mjs rib3 -90 to measure intersections along the proposed through axis.
