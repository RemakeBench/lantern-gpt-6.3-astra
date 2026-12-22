# Rendering LANTERN

Run from the project root on a Linux x86-64 machine with an NVIDIA GPU, a driver supporting OptiX 8, CUDA Toolkit 12.2 or newer, CMake 3.21+, a C++20 compiler, libpng development files, FFmpeg with libx264 and AAC, and ffprobe. CMake fetches pinned OptiX headers unless you supply `-DOPTIX_INCLUDE_DIR=/path/to/include`. Keep the build directory in place for the PTX and the four sibling executables.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel 4
./build/lantern_film --out film
```

The second command reproduces the deliverables. It generates the eight paired look-development stills, synthesizes the mix, produces thirty 75-frame segment pairs, prints the contact sheet and assembles both final movies. Run separate review and timing jobs as needed before starting a production run. The launcher operates on the host where it runs. It does not provision machines or transfer files.

## Separate jobs

Each invocation below is independent except where an input is identified. Use the same source revision and settings across workers. Frame numbers are inclusive. Frame 1 starts at zero, and frame F starts at (F − 1) / 30 seconds.

```sh
./build/lantern_film --out film --lookdev
./build/lantern_film --out film --animatic
./build/lantern_film --out film --profile
./build/lantern_film --out film --segment 1 75
./build/lantern_film --out film --segment 76 150
```

- `--lookdev` produces native 3840 × 2160 PNGs in `lookdev/color/` and `lookdev/clay/`. Use `--frames` with eight increasing comma-separated frame numbers, one per beat, to override the selection.
- `--animatic` generates `mix.wav`, a 75-second `animatic.mp4` with sound at 960 × 540, and 75 PNGs in `preview/`. The renderer stays alive for all 2,250 frames.
- `--profile` renders the selected twenty frames at production settings, passing RGB to `/dev/null`. Override with `--frames` and twenty increasing comma-separated frame numbers covering all beats. Capture stderr for the renderer's per-frame `FRAME` lines, invocation settings and elapsed times. Renderer startup and the final asynchronous write are included in the outer timing.
- `--segment FIRST LAST` renders one continuous range. With the normal schedule, continue at 151–225 and end with 2176–2250. The first range commits `segments/0001-0075_4k.mp4`, `segments/0001-0075_1080p.mp4` and finally `segments/0001-0075.done`. It also saves `stills/frame_0001.png`, `frame_0031.png` and `frame_0061.png`. Across all ranges the stills use the same one-second grid.

After all ranges arrive, these commands build the other outputs from the indicated sources.

```sh
./build/lantern_film --out film --audio
./build/lantern_film --out film --sheet
./build/lantern_film --out film --finish
```

- `--audio` regenerates `mix.wav` with [lantern_audio](AUDIO.md). The mix is stereo PCM16, 48 kHz, exactly 3,600,000 sample pairs.
- `--sheet` reads the 25 stills at frames 1, 91, 181 through 2161 and writes [contact_sheet.jpg](SHEET.md).
- `--finish` needs only the matched MP4 pairs, their completion records, the WAV and the same settings. It uses FFmpeg and ffprobe without a GPU. It publishes `lantern_4k.mp4` and `lantern_1080p.mp4` after both pass verification. No stills, PTX or rendering executables are needed for this step.

## Settings and recovery

[film.settings](../src/film.settings) is the shared recipe. Use `--settings PATH` to select another copy. The default search checks `src/film.settings` under the current directory and then under the build directory's parent. Values on the command line override matching settings. The following command prints the plan and leaves the output folder untouched.

```sh
./build/lantern_film --out film --settings src/film.settings --segment 1501 1575 --dry-run
```

The eight entries of `spp` follow [shot order](CONTINUITY.md). Pass `--spp N` for a uniform setting or `--spp` with eight comma-separated counts. Other switches are `--batch`, `--bounces`, `--sky-spp`, `--volume-steps`, `--raw-mix`, `--threads` per encoder and `--animatic-spp` for preview sampling. The launcher prints child arguments and timings to stderr. Each completion record stores the full production settings, frame limits, CRFs and encoded byte counts as plain `key=value` lines.

- The launcher stages files in unique `.work-*` directories under the output root. A completed range is reused after checking its record, stream properties, packet counts and sampled PNG headers and endings. A failure before commit leaves no new completion record. Interrupted ranges without records can be rerun directly.
- A settings or size mismatch fails the job. Use `--force --segment FIRST LAST` to deliberately replace that exact range. Use a fresh root for a different build. The record cannot detect source changes or same-size corruption. Check transfer hashes separately.
- Give each worker distinct, nonoverlapping ranges. Transfer the two MP4s and matching stills before the completion record. Finish accepts any full, gapless, nonoverlapping partition of 1–2250. The one-command render expects the standard 75-frame schedule.
- `--dry-run` shows a plan without launching child programs. It skips media verification. `--help` lists the modes.

## Picture and sound

The launcher connects the renderer's RGB24 stdout to FFmpeg through a bounded OS pipe. A change in sample count restarts the renderer at the next absolute frame while the same encoder continues reading. No raw frames are written to disk. Both encodes use the same full-range RGB source, with BT.709 conversion to limited-range YUV 4:2:0. The 1080p branch downsamples using Lanczos before encoding.

Both video streams are H.264 High, 30 fps, square pixels, closed GOPs of at most 75 frames, with B-frame reordering disabled. The 4K stream uses CRF 12. The 1080p and review streams use CRF 15. Each MP4 uses a video time base of 1/30. Finishing concatenates the checked ranges in frame order, copies video, encodes a single continuous stereo AAC track at 256 kbit/s from the WAV and moves the MP4 index to the front. ffprobe checks the exact frame packet count, time base, duration, dimensions, pixel format, color tags and audio properties before publication.
