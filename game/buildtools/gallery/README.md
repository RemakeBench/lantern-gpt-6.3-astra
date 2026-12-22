# Local Higgsfield gallery

Open `higgsfield/index.html` from disk alongside the other files in its folder. JavaScript must be enabled. Click a thumbnail or **Job details** to see the original prompt, source links and dispatch record. Use the left and right arrows to move between results. Press Escape to close a result or / to search.

## Rebuild or verify

Run from `game/` with the project dependencies installed and Chrome available. The usual rebuild keeps the existing thumbnail files.

```sh
node buildtools/gallery/assemble.mjs
node buildtools/gallery/test.mjs
```

The assembler uses `records/selected.json` and the measured audio and video metadata in `buildtools/gallery/media.json`. The test opens the finished HTML directly in offline Chrome. It checks all jobs against the selection register, verifies the preview files decode, exercises local playback and checks widths between 320 and 1280 CSS pixels. Run `node buildtools/gallery/check-layout.mjs` for screenshots in `buildtools/gallery/checks/`.

## Reproduce the previews

The delivered originals remain unchanged. The commands below refresh thumbnail copies, the audio waveform samples and the video poster. Run each separately in a short batch.

```sh
node buildtools/gallery/images.mjs 0
node buildtools/gallery/images.mjs 10
node buildtools/gallery/images.mjs 20
node buildtools/gallery/images.mjs 30
node buildtools/gallery/capture.mjs media
```

Each 3D still is a screenshot of a real-time Three.js turntable in Chrome. The capture tool opens a temporary Vite studio on loopback port 5633 and closes it after each batch. The studio uses the source GLB in its rest pose. The additional view of each rig shows the source joints before any adjustments in the game. The offsets below refer to GLBs in dispatch order.

```sh
node buildtools/gallery/capture.mjs stills 0 4
node buildtools/gallery/capture.mjs stills 4 4
node buildtools/gallery/capture.mjs stills 8 3
node buildtools/gallery/capture.mjs stills 11 3
node buildtools/gallery/capture.mjs stills 14 3
node buildtools/gallery/capture.mjs stills 17 3
node buildtools/gallery/review.mjs
```

Run the assembler and offline test again after changing media.
