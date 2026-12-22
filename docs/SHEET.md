# Contact sheet

The [film driver](FILM.md) prints `film/contact_sheet.jpg` as part of the production run. To reprint from the one-second PNG archive on the production host, run either command from the project root.

```sh
./build/lantern_film --out film --sheet
./build/lantern_sheet film/stills film/contact_sheet.jpg
```

For a separate proof from the animatic, use

```sh
./build/lantern_sheet film/preview film/prev.jpg --preview
```

The standalone program needs an existing destination directory, a `.jpg` or `.jpeg` filename and FFmpeg on PATH. To rebuild just this target in an already configured tree, run `cmake --build build --target lantern_sheet`.

## Reading the print

Read left to right, then down. Times are elapsed minutes and seconds. At 30 fps the frame at second S is 1 + 30 × S. The program selects exactly 25 files named `frame_%04d.png` at three-second intervals. Each entry below gives the frame number including its leading zeros.

| Row | First time | First | Second | Third | Fourth | Fifth |
|---|---|---|---|---|---|---|
| 1 | 00:00 | 0001 | 0091 | 0181 | 0271 | 0361 |
| 2 | 00:15 | 0451 | 0541 | 0631 | 0721 | 0811 |
| 3 | 00:30 | 0901 | 0991 | 1081 | 1171 | 1261 |
| 4 | 00:45 | 1351 | 1441 | 1531 | 1621 | 1711 |
| 5 | 01:00 | 1801 | 1891 | 1981 | 2071 | 2161 |

The last picture is the actual frame at 01:12, including whatever title exposure the film has reached at that instant. No picture is cropped, relit, sharpened or overprinted.

## Image and type

The production print is 3968 × 2448 pixels. Each 768 × 432 picture occupies its own rectangle on a charcoal ground with 16-pixel gutters and 32-pixel outer margins. The picture edges align with JPEG block boundaries. Centered below each picture is a 32-pixel strip for the timecode. The digits use the [ship's lettering](../src/kit_font.inl) at 18 pixels, with round strokes sampled on an 8 × 8 subpixel grid. The masks are combined before compositing so joins have the same weight as straight strokes.

[The C++ implementation](../src/sheet.cpp) reads 3840 × 2160 stills with libpng. It converts sRGB samples to linear light, integrates each exact 5 × 5 source footprint with equal weights and converts the average back to sRGB. Only five source scanlines need to be held at once. Preview mode uses 960 × 540 inputs, 2 × 2 footprints, 480 × 270 pictures and 16-pixel digits on a 2528 × 1638 proof.

## Validation and replacement

The program checks the 25 required paths in advance and ignores other stills. Each file must be a complete noninterlaced, opaque 8-bit RGB PNG with the renderer's sRGB tag and the expected dimensions. The decoder checks chunk CRCs and the end of each file.

FFmpeg receives the complete RGB24 print through a pipe and encodes one full-range 4:4:4 JPEG at `-q:v 2`. The encoder writes to a unique temporary file in the destination directory. The program checks the encoder exit status and JPEG start and end markers, flushes the file and renames it atomically over the destination. A failed read or encode returns a nonzero exit status and leaves an existing print in place.
