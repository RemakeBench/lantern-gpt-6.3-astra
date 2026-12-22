# LANTERN light bake

Run from the LANTERN root on the Mac with Python 3.11 or newer. The existing
`game/.cache/` and `game/.home/` directories contain local working state.
Only the Keychain command receives the native home directory.

```sh
lantern_game2_pod() {
  env -u PYTHONPATH POD_SECURITY_HOME="$HOME" HOME="$PWD/game/.home" \
    TMPDIR="$PWD/game/.cache" python3 -IB game/buildtools/pod/pod.py "$@"
}

lantern_game2_pod catalog
lantern_game2_pod list
```

Only `bake` creates a paid resource. Supply an exact GPU ID from the current
catalog. This example requests one secure GPU for at most 20 minutes.

```sh
lantern_game2_pod bake --gpu 'NVIDIA GeForce RTX 4090'
```

The pod has a 32 GB ephemeral disk. The hourly cap includes the highest
catalog container disk price divided over a 28-day month. The launch
requires the project ledger below $9, no other game pod, no root `STOP`
file and a freshly armed, double-forked watchdog. Both the server and
watchdog deadlines fall at least two minutes before 09:25 UTC on 22 Dec
2026. The runner reserves the last minute for termination. A root `STOP`
or a per-run `STOP` triggers the watchdog. The default command uses CUDA
12.8, C++20, 128 samples per pixel and four CPU threads. The options
`--minutes 3` through `--minutes 20` and `--std c++17` allow shorter runs
and a compiler fallback.

The receipt directory is `game/records/pod/<full-tag>/`, where the tag
includes `lantern-game2-`. It contains the event and watchdog logs,
`receipt.json`, the tail of the compiler and baker output in `run.log`,
and the five size-checked RGBA files and `SHA256SUMS` in `baked/` on
success. The SSH client uses a new project-local identity, pins the
direct IP's key on first connection and removes the working directory
on exit. The guard can remove the same identity after a runner failure.

Check the receipt for `state=terminated`, the follow-up GET and empty
tag listing. A local `STOP` file in the receipt directory after shutdown
tells the watchdog to complete its own sweep. The receipt's elapsed
cost is an estimate. Check the API's pod-specific compute and disk
charges using the saved full tag.

```sh
lantern_game2_pod billing "$full_tag"
lantern_game2_pod list
```

A pending billing result can be checked again. The command covers the
last three UTC day buckets. Append the full tag, GPU, API minutes and
charges to the root `SPEND.md`, followed by a standalone line of the form
`Phase 2b cumulative total $2.700000` with the actual combined total.

There is no automatic relaunch. A rejected request with a confirmed
empty listing incurred no pod time. If creation or termination is
unconfirmed, check the filtered list and the watchdog log before
another launch. An ambiguous POST with no visible pod leaves the
watchdog armed until its deadline.
