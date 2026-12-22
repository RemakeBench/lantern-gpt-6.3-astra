# LANTERN

A 75-second first-person short about a maintenance tech sent to recover the flight recorder of a solar power station. The film, from the cyclone through the last sound in the suit, lives in C++20 and CUDA C++ source.

[Watch in 4K](lantern_4k.mp4) · [Watch in 1080p](lantern_1080p.mp4) · [Contact sheet](contact_sheet.jpg) · [Color stills](lookdev/color/) · [Clay stills](lookdev/clay/)

## Reproduce the film

Use Linux x86-64 with an NVIDIA RTX card, the NVIDIA driver including libnvoptix, CUDA Toolkit 12.8, a C++20 compiler, CMake 3.21 or newer, libpng development headers, and FFmpeg with libx264, AAC and ffprobe on PATH. The production build uses NVIDIA's OptiX 8.0 headers. If no header directory is specified, CMake downloads the pinned headers from NVIDIA and verifies their SHA-256. For an offline build add `-DOPTIX_INCLUDE_DIR=/absolute/path/to/optix/include` to the configure step. No assets are downloaded. Keep the build directory at its original absolute path for the PTX loader.

Run from the root of this tree. The build command is

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel 4
```

Render with

```sh
./build/lantern_film --out film
```

This produces `film/lantern_4k.mp4`, `film/lantern_1080p.mp4`, `film/contact_sheet.jpg`, paired stills under `film/lookdev/`, the stereo mix, compressed video segments and one archival PNG per second. The delivered copies of the two films, the sheet and the look development pairs are in the project root. The program runs on the GPU of the machine where you invoke it. It neither provisions cloud resources nor reads cloud credentials. The supplied reference images are for human review only.

### Review and recovery

The frame numbers are one-based. Frame 1 starts at 0 s. The end of frame 2250 falls at exactly 75 s. From the same working directory, the optional commands below use [the production settings](src/film.settings).

| Command after `./build/lantern_film --out film` | Result |
|---|---|
| `--dry-run` | Print the pipeline without rendering |
| `--lookdev` | Render one color and one matching clay frame per shot |
| `--animatic --animatic-spp 16` | Reproduce the timed 960×540 review movie and synthesize its sound |
| `--profile` | Measure 20 full-quality frames, writing timing lines to stderr |
| `--audio` | Rebuild just the stereo WAV |
| `--segment 1 75` | Render and verify the first 75 frames in both delivery sizes |
| `--sheet` | Assemble 25 stills from the one-second archive, starting at frame 1 |
| `--finish` | Check the span records and mux both final movies without re-encoding video |

For a restart with the same sources and settings, keep the segment records, movie pairs and sparse PNGs together. A completed span has a matching `.done` record. Use a fresh output directory after changing scene code. See [the film driver](docs/FILM.md) for exact validation and replacement behavior.

## Production evidence

[Bring-up](reports/GATE1.md) · [GPU comparison](reports/BENCHMARK.md) · [Assembly reviews](reports/ASSEMBLIES.md) · [Look development](reports/GATE2.md) · [Animatic playback](reports/GATE3.md) · [Production profile](reports/GATE4.md) · [Final validation](REPORT.md)

## Find a shot

[Continuity](docs/CONTINUITY.md) sets the timeline and coordinate system. [Camera and renderer notes](docs/RENDER.md), [construction kit](docs/KIT.md), [planet](docs/PLANET.md) and [pressure suit](docs/SUIT.md) describe the shared systems. [Audio](docs/AUDIO.md) documents the sound sources and event timings.

| Frames | Location | Construction notes |
|---|---|---|
| 1–300 | LANTERN-4 in daylight | [Mirror, truss and ring](docs/STATION.md) |
| 301–600 | Tug 9 approach | [Flight deck](docs/COCKPIT.md) |
| 601–900 | Pressure lock and passage | [Corridor](docs/PASSAGE.md) |
| 901–1200 | Avionics | [Recorder and rack](docs/RECORDER.md) |
| 1201–1560 | Warm light | [Hatch](docs/GARDEN.md), [crops](docs/PLANTS.md), [robot](docs/ROBOT.md) |
| 1561–1860 | Night crossing | [Cupola](docs/CUPOLA.md) |
| 1861–2040 | Burn authorization | [Handheld](docs/CHOICE.md) |
| 2041–2250 | Tow into sunrise | [Tug and orbital motion](docs/STATION.md) |

[Production report](REPORT.md) covers measured performance, the visual review and limitations. [Work log](PROGRESS.md) and [lease ledger](SPEND.md) document the run. The production source set consists of CMakeLists.txt and src/ with optional tests/ and docs/. Only this source set is needed to build. No test fixture, image, movie, operational wrapper, key or precompiled object is a rendering input.
