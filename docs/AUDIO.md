# LANTERN · sound

The listener travels with the maintenance technician, including during the two wide shots. The nearest sounds come through the mask and the wrist seals. The approach brings the pressure hull into contact with a much bigger structure. Small sounds can reach us through the cabin air once inside, first in the dead equipment galleries and then in the running greenhouse. There is no score, spoken track or external sample library.

## Reproduction

The [audio program](../src/audio.cpp) uses C++20 and its standard library. From the configured project root on the production host, run

```sh
cmake --build build --target lantern_audio
./build/lantern_audio film/mix.wav
```

The film driver also calls this executable. For the standalone diagnostic, `./build/lantern_audio --audition test.wav` makes one two-second helmet inhalation with a separate level target. No film or mix is needed for that check.

The delivery master is little-endian, two-channel PCM16 at 48,000 Hz. It contains **3,600,000 sample pairs** and a 44-byte RIFF header, or 14,400,044 bytes total. One frame spans 1,600 pairs. The first sample of frame `f` is `1600 * (f - 1)`, with no pre-roll. The program writes a temporary sibling, checks the length, then renames it into place. Repeating the same command on the same build uses the same seeds, including the final dither. The film driver handles AAC encoding and sync verification.

## Performance and acoustics

* The technician takes 14 individually timed breaths. Each intake and release drives changing throat, mouth, nasal and helmet resonances with fresh turbulence. The seal has a small pressure transient. Tiny delayed returns stay close to the head. Listen for the pause before capture, the second pause when G-03 looks up, then the long release after the tow reply.
* The pack circulator continues across cuts. Larger fan assemblies combine changing shaft speed, blade passage, bearing noise and air moving through resonant ducts. The two sides of the grow aisle become audible separately as the hatch moves.
* Contacts excite six damped, unevenly spaced modes plus a much shorter strike at the contact patch. Body, rim, travel stop and secondary catches have different timings. Friction has a stream of small slips with changing force and spacing. A motor couples the shaft, commutator, teeth and bearings to one speed curve.
* The garden spray has a valve transient, the pressure envelope of the jet and small delayed wet impacts. A fast upward frequency sweep models the bubble released at a wet surface. Free droplets are silent.
* Each source has independent gain, azimuth, head shadow, interaural delay and room send. Interior sends encounter five early wall returns, then an eight-line diffusion network with high-frequency damping and a nominal 0.62 s low-frequency decay. The direct mask and tow vibrations bypass these walls. This is an acoustic approximation. The renderer does not ray-trace sound.
* The tablet switch is on the right. The little sounder behind the lower left grille gives one short cancellation signal and a separated double receipt signal. The two tones use the same model of the diaphragm.

## Frame cues

| Frames | Action and sound |
| --- | --- |
| 1–300 | Pack air and breathing with small folds of suit fabric. The exterior environment is silent. |
| 301–552 | Demisters, column boots and control-valve chatter. Short optical-director indication on centring at 552. |
| 572, 575–584, 584–593 | Rubber seat and hull load at 572. Two short jaw drives, opposing latch pairs at 584 and 593 with a little recoil. |
| 601–645 | Bleed at the cut. Twin pocket doors part in stereo and seat at 645. |
| 671, 698 | Movement in the checklist swivel, then a more distant flex in the frame. |
| 723–747, 760–816, 816–832 | Right sleeve approaches. Grip at 747, loaded rail and elbow fold through the pull, slide off and withdraw. |
| 901–1009 | Cooling racks come closer. Turn of the helmet, reach and rubber grip. |
| 1020, 1044 | Detent lift, spindle friction, open stop. |
| 1051–1144 | Take up the slide, run on its nested races, pay out ribbon to the left. Spring contacts open at 1100, 1111, 1122, 1133 and 1144. Power and travel end together. |
| 1201–1309 | Quieter gallery. Reach, crank over 1250–1308, locking dogs clear at 1309. Tooth spacing follows the angle of the 169° sweep. |
| 1312–1364 | Gasket release, trolley travel to the left, end stop. Ventilation and irrigation come through the opening. |
| 1424–1458 | Head slew from 1424, lift from 1429, delayed tilt from 1442. Hold the look without drive noise. |
| 1480–1559 | Arm advances, head returns from 1482. Valve opens at 1502, closes at 1556, pressure tails off by 1559. |
| 1561–1664 | Float past the grilles to the window. A slow structural creak. |
| 1665–1782 | Crawler arrives on the right. Pad timing follows the 34 shoes per belt, 2.13 m of travel and 23-frame ramps. Gaze from 1710, brake at 1780 and faint stop at 1782. |
| 1792–1839 | Return of the head toward the window, quieter than the first look. |
| 1861–1876, 1940–1964 | Raise the terminal. A pause for reading, then a thumb moves to the key. |
| 1969, 1974, 1981, 1994 | ABORT bottoms out, cancellation tone, spring returns, acknowledgement pair. Release the held breath. |
| 2041–2250 | Five muffled structural vibrations at 2046, 2085, 2129, 2178 and 2216. Each follows the six-frame rise, cutoff at +24 and nine-frame decay of the tow pulse. Fade over the last 15 frames. |

## Mastering and checks

Each voice is calibrated against its loudest 40 ms. A 27 Hz high-pass filter, gentle edge fades and stereo-linked lookahead control protect the delivery headroom. The program targets **−20.5 LUFS** before peak control, with an estimated **−2.3 dBTP ceiling** before conversion. It measures K-weighted integrated loudness in 400 ms windows with a 100 ms hop and two gates. Peak estimates use the original samples and three phases of windowed sinc interpolation. The final samples receive independent triangular dither tapered to digital silence at the ends.

The program meters the quantized samples it writes. Standard error includes integrated level, sample and interpolated peaks, RMS and channel means, plus per-shot RMS, peak and stereo correlation. A nonfinite signal, PCM overflow, estimated peak above −2.1 dBTP or failed file operation exits with an error.

Two brief diagnostic runs of the single inhalation agreed byte for byte under AddressSanitizer and UndefinedBehaviorSanitizer. The diagnostic was 96,000 stereo pairs and 384,044 bytes, with a measured −24.00 LUFS and −12.69 dBTP. It exercises the mask, master and file writer.

### Draft levels from the first integration

The [test01 pod log](../reports/test01/testfilm.log) records the first 75 s mix. The driver verified 3,600,000 stereo pairs and completed the audio task in 2.83 seconds. The PCM measured **−20.55 LUFS**, **−2.55 dBFS sample peak**, **−2.52 dBTP estimated peak** and **−24.14 dBFS RMS**. Left and right channel means were −165.33 and −180.85 dBFS. The strongest brief gain reduction was 4.94 dB.

| Shot | RMS (dBFS) | Peak (dBFS) | L/R correlation |
| --- | ---: | ---: | ---: |
| Station | −31.72 | −15.51 | 0.85 |
| Docking | −23.79 | −2.85 | 0.63 |
| Passage | −23.40 | −2.84 | 0.63 |
| Avionics | −23.85 | −2.82 | 0.69 |
| Greenhouse | −22.08 | −2.77 | 0.55 |
| Cupola | −23.36 | −5.25 | 0.68 |
| Choice | −24.99 | −2.55 | 0.76 |
| Tow | −26.89 | −11.25 | 0.96 |

This draft predates a change to breath pressure and colour, removal of the pack fan's station-room send and the move of the tablet confirmation to the lower left grille. Use the Gate 3 animatic log to check the revised levels. The measurements above describe the draft PCM before AAC encoding.
