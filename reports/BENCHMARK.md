# Candidate comparison · 2026-12-21 08:34 UTC

Two direct-SSH GPU hosts ran the same native 3840×2160 RGB path tracing workload at 64 pixel samples, four bounces and two sky samples with OptiX 8 HDR denoising. Source archive SHA-256 was 105377a63d1e9e9372f5aa5c928c3bd67d15e800092971be3419da610fed6285. Both generated PTX files hashed to a5d0afa7c6f694a132b73b5db41d657f47d94b0401e0d7433f9aa12cf8e88278.

Frame 1 warms up device code and caches. The next 15 renders cover two exterior story frames and thirteen test views of real hardware, glove poses and plant assemblies, ending with 504 plants in 12 bays. IDs are 126, 2181, 401, 411, 422, 433, 442, 501, 502, 503, 506, 510, 602, 613 and 619 in the test program. The paired images in evidence/optics01/review use a **separate** comparison at 1344×756 and 48 samples. Re-rendering two of those poses in reverse order yielded identical PNG files, see replay.txt.

| Rank | GPU | Compute USD/h | Warm-up s | Next 15 s | Mean s/frame | Compute USD/frame |
|---|---|---:|---:|---:|---:|---:|
| 1 | RTX 5080 community | 0.39 | 1.9993 | 10.4564 | 0.69709 | 0.00007552 |
| 2 | RTX 4090 secure | 0.89 | 0.7762 | 10.3576 | 0.69051 | 0.00017071 |

Mean uses the sum of the renderer's per-frame totals including scene generation, acceleration structures, transport, denoising, post and raw stream output to /dev/null. The ranking uses the actual allocation price times mean seconds divided by 3,600. Disk, startup, transfers and video encoding are accounted for in rental usage separately. Find the logs, GPU identification, 250 ms utilisation samples and build checksums under [4090](optics01/timingA/) and [5080](optics02/timingA/). The 5080 is preferred while direct-SSH stock is available. A 4090 at the lower community rate would also be competitive. The first such host exposed only a proxy. The production profile will measure the fully lit interiors and final sample choices separately.

Two further RTX 5090 attempts produced no valid timings. The first (optics04) exited unsuccessfully following compilation. The second (optics05) never presented a usable runtime and ports in just over two minutes. Both were terminated and excluded from this ranking. Card power limits, storage and transfer speeds can vary even within the same model. The production profile and the actual chunk times therefore take precedence for the final decision.
