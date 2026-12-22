# LANTERN sound

The shipped banks and cue index are ready to use. To refresh them, run these commands from `game/` with a C++20 compiler.

```sh
mkdir -p .cache src/sound
nice -n 20 c++ -std=c++20 -O2 -Wall -Wextra -o .cache/sound_export buildtools/audio/export.cpp
nice -n 20 .cache/sound_export > src/sound/stems.ts
```

The exporter includes the immutable film source `../src/audio.cpp` with its entry point renamed. It calls the component voices, takes two isolated pulses from `tow`, and feeds a stereo impulse through `Mix::reflections`. It never builds the film mix. Four 24 kHz PCM16 banks hold 58 clips including the room response. Material has antialias filtering, dither and constant-power seams for loops. The index gives frame offsets and gain calibrated to the loudest 40 ms of each clip.

The original eight Mirelo MP3s are copied from `higgsfield/` unchanged. `src/sound/clips.ts` selects and levels their usable windows at the device rate. Collar supports soft docking, mitt supports rail contact, isolator accompanies the recorder catches, spool tracks handwheel travel and breach strikes the door stop. G-03 uses track for its treads, nod for head movement and irrigate for the initial spray.

`src/sound/score.ts` reads flight events, relative velocities, fuel, pressure-door travel and power each frame. `mixer.ts` places world sources relative to the six-axis pilot using Web Audio HRTF panners and the film's room response. Breathing, the recirculator and structure-borne thrust stay attached to the listener. A soft ceiling precedes the live volume control. Exterior passages carry only suit and structural sounds.

Start or resume unlocks audio. Pause fades down and suspends the context. With `?instrument=1&soundtap=1`, check `orbit().audio` after Start for 12 decoded files, error list, voice counts and the highest sampled output peak. `tap()` supplies the post-volume stereo MediaStream after the gesture.
