# Gate 1 · renderer bring-up
Verified 2026-12-21 08:16 UTC. The [GPU probe](../evidence/gate1/gpu.txt), [detached build log](boot02/bench.log), [material test](../evidence/gate1/material/frame_0001.png), [Earth test](../evidence/gate1/earth/frame_0001.png) and [timing samples](boot02/timings/util.csv) were retrieved from the secure 4090 host. Both images are 3840 × 2160 RGB. The code archive's SHA-256 before upload and on the pod was `fd93c6ab2d6f2070d580372d089c3e89ced3d68afa9a92da40456f57627aaaec`. Its isolated tests target excludes in-progress shot builders.

```
GPU 0: NVIDIA GeForce RTX 4090 (UUID: GPU-cce9af84-1e22-787b-2cb4-9c158143ba2e)
DEVICE backend=OptiX sdk=80000 device=0 name="NVIDIA GeForce RTX 4090" sm=8.9 memory_mib=24082 free_mib=21715 denoiser=HDR+albedo+normal width=3840 height=2160 startup=1.4972s
```

The first-test optical bench includes 485 instances, 150,316 triangles after instancing, 19 materials and three direct light sources. Both tests used 16 samples, up to four scattering events and two primary sky samples. Denoising preserved the phosphor type, calibration scale, gold highlights, chipped enamel and cable weave. The foil reads soft and some abrasion patterns look large. At orbital scale the cloud bands wrap cleanly around the eye. Peripheral high cloud is still streakier and the ocean more uniformly blue than in the supplied quality reference.

An additional six-frame test repeated each scene at 24 samples. Reported frame render time excludes process launch. The simple scenes finish far too rapidly to characterize a production shot or a 30-second utilization interval. Review the full-scene warm-up, calibration and final-shot logs for allocation decisions.
