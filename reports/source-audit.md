# LANTERN source and CLI review

Reviewed 2026-12-21 at 10:31 UTC, during camera and greenhouse revisions. This was a static review of the source, build rules and documented commands. It did not exercise the GPU, measure speed, compare repeated renders or judge playback.

**One open geometry item.** PROMPT.md lines 109–112 list signed distance fields meshed by dual contouring or marching cubes. The reviewed kit uses parametric shapes, sweeps, lofts and instancing (src/kit.cpp lines 165–198, 539–670). The crops use a branching L-system (src/scenes/plants.cpp lines 260–303). I found no signed distance surface mesher. The coordinator assigned dual contouring for the floating water drops, which were ellipsoids in src/scenes/garden.cpp lines 569–586 at review time.

**Production checks.** I found no other issue likely to block the film.

- README.md lines 7–21 match the C++20 build and driver. CMakeLists.txt lines 1–22 and 28–82 use libpng, system threading, CUDA C++20 and pinned OptiX headers. The renderer uses its own stroke alphabet and title fade (src/kit_font.inl lines 1–115, src/main.cpp lines 107–139).
- The RGB path integrator samples lights and BSDFs with MIS, integrates bounded fog and varying dust, and seeds each pixel and sample independently of frame order (src/render_integrate.h lines 15–161, 188–289). GGX, coat, leaf transmission and Fresnel are in src/render_surface.h lines 280–370. OptiX uses motion transforms and both denoising guides (src/render_gpu.cpp lines 203–231, 282–309). Exact agreement across GPU models remains untested.
- All eight beats dispatch by absolute frame (src/scenes/dispatch.cpp lines 5–14). Docking telemetry and the port use the same trajectory (cockpit.cpp lines 24–35, 189–205, 912–914). The cancellation and tow acknowledgement match the audio cues at frames 1974 and 1994 (choice.cpp lines 241–245, 282–309 and src/audio.cpp lines 625–632).
- The driver streams RGB, saves every 30th frame from frame 1, and checks contiguous coverage before copying video and muxing 48 kHz stereo AAC at 256 kb/s. FFmpeg encodes H.264 High 4:2:0 at CRF 12 for UHD and downsamples the sharing copy at CRF 15 (src/film.cpp lines 303–388, 457–482, 546–583). The sheet selects 25 frames spaced 90 frames apart (src/sheet.cpp lines 208–227).

## Resolution, 2026-12-21 10:33 UTC

The revised source in src/scenes/garden.cpp at the smooth-union field and pearl() now constructs a closed dual-contoured water surface. Each cell uses Hermite crossings and fits the vertex to local tangent planes. Four suspended beads instantiate this mesh. The geometry probe reported 5,720 vertices, 17,154 edges, 11,436 triangles and Euler characteristic 2, with no open edges, orientation errors or failed normals. Signed volume was 4.265596870 in normalized coordinates against 4.265595981 intended. This addresses the missing technique in the reviewed snapshot. The measurements are recorded in the greenhouse track's notes.
