# Flat art

These 21 WebP files occupy **15.05 MB** (15,054,198 bytes) from 526.31 MB of source PNGs. Each decoded successfully in Sharp. All maps retain their original top-to-bottom order and sRGB color encoding.

| WebP | Pixels | MB | Quality | Alpha |
|---|---:|---:|---:|---|
| [pelagic](payload/pelagic.webp) | 4096 × 4096 | 4.23 | 89 | no |
| [sodium](payload/sodium.webp) | 4096 × 4096 | 2.72 | 91 | no |
| [prism](payload/prism.webp) | 2048 × 2048 | 0.46 | 88 | no |
| [crown](payload/crown.webp) | 2048 × 512 | 0.05 | 96 | no |
| [array](payload/array.webp) | 2048 × 2048 | 0.60 | 89 | no |
| [cameraShell](payload/cameraShell.webp) | 2048 × 2048 | 0.49 | 87 | no |
| [control](payload/control.webp) | 2048 × 2048 | 0.70 | 92 | no |
| [liner](payload/liner.webp) | 2048 × 2048 | 0.13 | 86 | no |
| [sill](payload/sill.webp) | 2048 × 2048 | 0.37 | 88 | no |
| [tread](payload/tread.webp) | 1024 × 1024 | 0.07 | 86 | no |
| [bus](payload/bus.webp) | 2048 × 2048 | 0.88 | 87 | no |
| [roverDeck](payload/roverDeck.webp) | 2048 × 2048 | 0.39 | 86 | no |
| [inventory](payload/inventory.webp) | 1152 × 1536 | 0.18 | 93 | no |
| [labels](payload/labels.webp) | 2048 × 2048 | 0.48 | 94 | no |
| [plants](payload/plants.webp) | 2048 × 2048 | 0.68 | 94 | no |
| [badge](payload/badge.webp) | 1024 × 1024 | 0.49 | 94 | yes |
| [ident](payload/ident.webp) | 4096 × 512 | 0.28 | lossless | yes |
| [flax](payload/flax.webp) | 1024 × 1024 | 0.31 | 90 | no |
| [gasket](payload/gasket.webp) | 1024 × 1024 | 0.04 | 89 | no |
| [visor](payload/visor.webp) | 2048 × 1152 | 0.62 | lossless | no |
| [flux](payload/flux.webp) | 2048 × 2048 | 0.87 | 88 | no |

The title is a centered crop of the original wordmark. Its grayscale values are the alpha channel, with white text color. A byte comparison checked every alpha value against the crop. The badge uses a circular mask inside the stitched rim. The visor and aurora retain their black fields for additive composition.

## Sign rows

Both atlases preserve all eight signs. The converter isolates the rows at measured source boundaries and fits each complete strip to 2048 × 256 pixels. Row 0 is the top of each image. The V ranges below use the default Three.js TextureLoader setting flipY = true. U spans 0 to 1. With flipY disabled, use V from i/8 to (i+1)/8.

| i | Labels | Plants | V min | V max |
|---:|---|---|---:|---:|
| 0 | DOCK A | GENOVESE BASIL | 0.875 | 1.000 |
| 1 | STORES | CHERRY TOMATO | 0.750 | 0.875 |
| 2 | PUMP BAY | LITTLE GEM | 0.625 | 0.750 |
| 3 | AVIONICS | CHARD | 0.500 | 0.625 |
| 4 | HATCH 05 | SWEET PEPPER | 0.375 | 0.500 |
| 5 | HORTICULTURE | ROMA TOMATO | 0.250 | 0.375 |
| 6 | CUPOLA | MINT | 0.125 | 0.250 |
| 7 | EGRESS | DWARF PEA | 0.000 | 0.125 |

For two pixels of bleed protection, use the per-row offset and repeat values in [flat.json](flat.json). Equivalent Three.js settings for a separate texture view of row i are

~~~ts
const pad = 2 / 2048
view.offset.set(pad, (7 - i) / 8 + pad)
view.repeat.set(1 - 2 * pad, 1 / 8 - 2 * pad)
~~~

## Reproduction

Run the batches separately from the game directory after installing the locked dependencies.

~~~sh
node buildtools/flat.mjs orbit
node buildtools/flat.mjs cabin
node buildtools/flat.mjs marks
node buildtools/flat.mjs detail
node buildtools/flat.mjs report
~~~
