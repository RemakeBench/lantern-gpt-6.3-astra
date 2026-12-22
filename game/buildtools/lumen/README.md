# Lumen

LANTERN's standalone C++ diffuse baker. The station and tug light tables in `lumen.cpp` cite their origins in the team's film C++ sources. This tool has no dependency on those files at execution time. It builds an occlusion scene matching the game's pressure tube, locker and tray positions, moving-part clearances and room scale.

## Use on the authorised RunPod

The project pod controller owns metering, guard, deadline, STOP checks, checksum verification, detached execution, result retrieval and termination. Run the commands below inside its managed job on the pod. Only `lumen.cpp` needs to be transferred. The baker itself has no network access code. Mac builds reject `--bake`.

CUDA 12 or newer, with the pod's GPU visible at compile time, is preferred.

```sh
nvcc -O3 -std=c++20 -arch=native -x cu -Xcompiler=-pthread lumen.cpp -o lumen
./lumen --check
./lumen --bake baked --spp 128 --threads 4
```

The same source supports four CPU workers if CUDA compilation is unavailable.

```sh
g++ -O3 -march=native -std=c++20 -pthread lumen.cpp -o lumen
./lumen --check
./lumen --bake baked --spp 16 --threads 4
```

The source uses a C++17-compatible subset if the toolchain needs `-std=c++17`. The GPU backend uses four host threads for filtering by default. Both backends print elapsed seconds, progress, per-zone means, ambient visibility, clipping counts and file sizes to stderr. Samples per hull texel can range from 1 through 1024. Probe grids receive twice that many samples, capped at 1024. Runtime depends on pod hardware and load. These presets are initial budgets pending a timed pod run.

Use an empty output directory per run. The process writes each output as a temporary file and renames it after a successful close. `manifest.json` is written last. Check the process exit code and transfer checksums as well as the manifest. A malformed argument, failed calculation or write error exits nonzero.

## Validation and packaging

For a local geometry and addressing check only, compile the ordinary C++ source and run `./lumen --check`. No rendering is needed. `./lumen --manifest` prints the expected layout without baking. The adjacent `manifest.json` is its checked-in output.

From the game directory, verify the retrieved data with Node, substituting the actual retrieval path for `baked`.

```sh
node buildtools/lumen/convert.mjs baked
```

The five headerless files total 19,279,872 bytes. Load them as data textures using [MAPPING.md](./MAPPING.md). No conversion is needed for runtime use. For optional lossless PNGs, supply a second destination directory. This uses the game's existing sharp build dependency and checks the decoded bytes.

```sh
node buildtools/lumen/convert.mjs baked png-output
```

Probe PNGs stack successive depth slices vertically. They require a lossless byte decoder before upload as 3D textures. Browser canvas alpha handling can corrupt independent data channels.

## Transport and limits

- A deterministic Halton sequence with a per-texel shift drives three-vertex diffuse paths. A surface-area BVH accelerates visibility, including contact shadows, blind slits and rail occlusion. A grid of alias tables proposes emitters using local projected size and brightness. Multiple importance sampling combines rectangular emitter samples and diffuse continuation samples, following the film's virtual light convention.
- A finite sun disk passes through the six transfer apertures. The cockpit leaves the orbital sun to the game. The area's direct and bounced radiance remain separate through spatial filtering. The shell's controlled field is reduced 2× per axis in linear space before packing. Irradiance excludes receiver albedo. Ambient visibility uses weighted short-range path lengths.
- The scene provides proxy shadowing and colour bleeding. The station field is an omnidirectional mean with ambient visibility. Specular, normal-detail response, moving occluders, volumetric effects, the suit lamp and dynamic lights belong in the runtime shader. A closed hatch prevents spurious garden spill during the approach. The open doorway needs live spill in the game.
- The second layer shares one texture among spatially separated circuits, with receiver falloff near boundaries. This saves samples and bandwidth at the expense of independent control over distant cross-room light. Dark-bay permanent fill is deliberately lower than the film's powered state. RGB responses above 4 are clipped after filtering. Pod output reports the number affected.

