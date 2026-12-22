# LANTERN · final01

[Watch in 4K](lantern_4k.mp4) · [1080p](lantern_1080p.mp4) · [25 frames at three-second intervals](contact_sheet.jpg) · [Build and render](README.md)

The master runs **75.000 seconds** at 30 frames per second. All 2,250 pictures were traced at **3840 × 2160**. The recording opens over a storm on the day side, stays with the technician from docking to the tow request, and cuts out to the tug at sunrise. The operator locked this version on 21 December while the last spans were running. The two movies are byte-for-byte copies of the files finished on the production host. No retakes or changes to rendered frames followed the lock.

## Production measurements

Each row averages the renderer's total frame time over that entire range on one RTX 5080. The trace column isolates the ray pass. Totals include scene preparation, denoising, post and the write to the encoder pipe. The comparison uses the same card type and sample settings in the earlier [20-frame trial](reports/GATE4.md).

| Shot | Frames | Samples/pixel | Trial s/frame | Trace s/frame | Final s/frame |
|---|---:|---:|---:|---:|---:|
| Day orbit | 1–300 | 192 | 3.0251 | 2.2595 | 2.3173 |
| Tug and dock | 301–600 | 224 | 9.1688 | 9.2988 | 9.4574 |
| Passage | 601–900 | 240 | 9.5306 | 9.5040 | 9.5989 |
| Flight recorder | 901–1200 | 224 | 5.2190 | 5.0938 | 5.1801 |
| Hatch and greenhouse | 1201–1560 | 320 | 9.1483 | 9.3556 | 9.5491 |
| Cupola | 1561–1860 | 240 | 7.2742 | 7.1580 | 7.3263 |
| Tablet | 1861–2040 | 224 | 7.4726 | 7.2919 | 7.5518 |
| Tow | 2041–2250 | 224 | 3.2215 | 3.1538 | 3.2244 |
| **Duration-weighted average** | **2,250** | | **6.9246** | | **6.9503** |

All 2,250 [frame records](reports/final01/roll.log) appear once in order. They sum to 15,638.13 s or **4.3439 GPU-hours**. The thirty 75-frame jobs took 4.383 hours together. The final machine was reserved for 4.440 hours including provisioning, compiling, assembly, transfer and deletion checks. The full roll averaged 97.79% [GPU utilization](reports/final01/utilization.csv). The [device](reports/final01/gpu.txt) cost $0.39 per hour for compute. The profile predicted 4.328 hours and $1.688 of frame compute. The measured frame time implies $1.694.

RunPod [billed all 23 film leases](reports/final01/billing.json) for **5.361222 GPU-hours and $2.428149**, including $0.024815 of ephemeral storage. Of that total, final01 used 4.439794 hours and cost $1.751149. The original ceiling from reservation to verified deletion was 5.375 GPU-hours and $2.446483. The [shared ledger](SPEND.md) links each charge to its deletion record and keeps the subsequent game costs separate. The last film pod [returned 404](reports/teardown-lantern-l4-261221-final01.json) at 15:20:24 UTC on 21 December with an empty project list.

## Quality and budget

There was no cut to duration, resolution, scene content or profiled samples for cost. The [final settings](reports/final01/film.settings) use four bounces, three sky samples and eight volume steps. The greenhouse gets the most samples because close layers of wet foliage scatter light. The custom RGB tracer uses OptiX traversal, direct light sampling, MIS, motion transforms and albedo and normal guides for the HDR denoiser. Finite depth and a bounded fog integration keep costs predictable. The atmospheric and surface models use approximations. Replay evidence is for a fixed build and device.

- [Bring-up](reports/GATE1.md) and [GPU comparison](reports/BENCHMARK.md)
- [Look development](reports/GATE2.md) with [color](lookdev/color/) and [clay](lookdev/clay/) studies, [visual review](reports/look02/film-review.md) and [source review](reports/source-audit.md)
- [Full animatic playback, text and cue checks](reports/GATE3.md) and [sound design](docs/AUDIO.md)
- [Build hashes](reports/final01/build.txt), [span receipts](reports/final01/secured.txt), [local verification](reports/final01/local_check.txt) and [master hashes](reports/final01/masters.sha256)

## Delivery checks

Both [UHD](reports/final01/lantern_4k.mp4.txt) and [HD](reports/final01/lantern_1080p.mp4.txt) streams are progressive H.264 High, 4:2:0, limited-range BT.709. Encoding used CRF 12 for UHD and CRF 15 for the Lanczos downscale. The stereo track is AAC-LC, nominally 256 kb/s. Both audio clocks span 3,600,000 pairs at 48 kHz. The synthesized PCM mix measures −20.55 LUFS integrated and −2.51 dBTP. The 4K file [played through with audio](reports/final01/playback.txt) in a scaled player window. The last sample showed a 17 ms A/V difference and zero dropped frames. The local stills cover one second intervals. The sheet uses frames 1, 91, …, 2161.

## Where the reference still leads

The clearest story beat is the cut from the living racks to a screen with no crew and 1,204 plants. The claw, hose, eye lights and return to work make the little machine's role understandable. The following gaps remain visible.

* Industrial wear repeats along the ring and service bays. The references have stronger local variation in rust, seams, stains and damage. The bright, evenly spaced lights make this passage look recently maintained.
* The gloves have separate fittings, finger plates and seams. The two grips are quite symmetrical and the fingers move in groups. The sleeves and recorder grip lack some of the weight, buckling and compression of cloth against a hand.
* The roller and nozzle read well against the leaves. The crop beds still show the underlying planting grid and the small water highlights can be hard to follow. The broad red fill softens the suit beam in the preceding shot.
* The storm eye reads from orbit, but the broken cloud edges lack the height variation of the reference. The aurora is a simplified curtain. The glints on thin members, reflective leaves and mirror edges can vary from frame to frame.
* Glass is relatively clear. Surface grease and fine scratches are quieter than in the reference, particularly around the canopy. The full tow acknowledgement has only about 1.6 seconds before the cut. The fan and suit air can be hard to separate in the mix.
