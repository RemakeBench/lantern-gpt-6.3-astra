# Gate 4 · final-setting profile

Both devices rendered exactly the same 20 absolute frames at 3840×2160 with the [approved settings](../src/film.settings). See the complete timings on the [RTX 5080](profile02/profile.log) and [RTX 4090](profile01/profile.log). Both runs used the same source digest and PTX. The independently compiled host renderer binaries have different digests. This comparison measures frame cost. Replay on one build is checked separately in [Gate 2](GATE2.md).

| Shot | Length in frames | Profile frames | Samples | 5080 s/frame | 4090 s/frame | 5080 projected s |
|---|---:|---|---:|---:|---:|---:|
| Day orbit | 300 | 58, 247 | 192 | 3.0251 | 3.2499 | 907.5 |
| Docking | 300 | 339, 472, 588 | 224 | 9.1688 | 10.3784 | 2750.7 |
| Passage | 300 | 637, 743, 861 | 240 | 9.5306 | 10.8427 | 2859.2 |
| Recorder | 300 | 962, 1116 | 224 | 5.2190 | 5.1229 | 1565.7 |
| Greenhouse | 360 | 1227, 1356, 1512 | 320 | 9.1483 | 8.4235 | 3293.4 |
| Cupola | 300 | 1595, 1699, 1832 | 240 | 7.2742 | 7.8745 | 2182.3 |
| Choice | 180 | 1920, 1983 | 224 | 7.4726 | 6.6494 | 1345.1 |
| Sunrise | 210 | 2072, 2203 | 224 | 3.2215 | 2.4630 | 676.5 |
| **Weighted film** | **2,250** | **20** | | **6.9246** | **7.1054** | **15,580.3** |

Each row averages the renderer's total time, including scene construction, acceleration, tracing, guide-assisted HDR denoising, post and pipe write to a null sink. Multiply each row by its length before summing. Host setup, process starts, checkpoint PNGs, encoding and transfers incur additional cost.

| Rank | Host | USD/h | USD/frame | Hours for 2,250 | Compute USD |
|---|---|---:|---:|---:|---:|
| 1 | Community RTX 5080 | 0.39 | 0.00075016 | 4.3279 | 1.6879 |
| 2 | Secure RTX 4090 | 0.89 | 0.00175661 | 4.4409 | 3.9524 |

**Decision, 2026-12-21 10:53 UTC.** Retain 192–320 spp, four bounces, three sky samples, eight volume steps and the full duration. The 5080 wins on compute cost per frame, including on its slower shots. Prefer one healthy 5080 for uniform hardware, one build, 30 restartable 75-frame spans and on-host final muxing. Allow 25% for speed variability plus 30 minutes for overhead. At the measured rate plus a conservative disk allowance this projects about $2.34 for the roll and $3.03 overall including the $0.691 preflight ledger. A separate eight-hour lease cap would put total exposure below $3.88 even at full duration. The 4090 is a measured fallback if direct access or 5080 stock fails. The coordinator checks actual rate, current ledger, STOP, available credit delta and UTC again at launch.
