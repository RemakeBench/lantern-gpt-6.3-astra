queue=(0001-0075 0076-0150 0151-0225 0226-0300 0301-0375 0376-0450 0451-0525 0526-0600 0601-0675 0676-0750 0751-0825 0826-0900 0901-0975 0976-1050 1051-1125 1126-1200 1201-1275 1276-1350 1351-1425 1426-1500 1501-1575 1576-1650 1651-1725 1726-1800 1801-1875 1876-1950 1951-2025 2026-2100 2101-2175 2176-2250)
whole=yes
# Driven by a frozen list of nonoverlapping render ranges from the coordinator.
set -euo pipefail
cd /root/l4
mkdir -p film/{segments,stills} sync
bash build-on-host.sh OFF build
sha256sum code.tgz build/{lantern,lantern_audio,lantern_film,lantern_trace.ptx,lantern_sheet} > build.txt
cp source/src/film.settings .
function runFilm(){
    ./build/lantern_film --out film --settings source/src/film.settings "$@"
}
function sampleSteady(){
    until grep -q '^FRAME ' roll.log; do
        sleep 1
        if test -f roll.done; then return 1; fi
    done
    env -u PYTHONPATH GPU_INDEX=0 GPU_UTIL_DURATION_SECONDS=30 GPU_UTIL_INTERVAL_SECONDS=0.5 GPU_UTIL_MIN_AVERAGE=90 GPU_UTIL_MIN_HIGH_FRACTION=0.8 bash gpu_util_gate.sh
}
function publishBundle(){
    local key=$1; shift
    (cd film
      sha256sum "$@" > "$key.sha256"
      tar cf "../sync/$key.tmp" "$@" "$key.sha256"
      mv "../sync/$key.tmp" "../sync/$key.tar"
    )
    echo "SYNC_READY $key $(date -u +%FT%TZ)"
}
# Transport integrity on the first, representative span is also the utilization test.
nvidia-smi --query-gpu=timestamp,utilization.gpu,memory.used,power.draw --format=csv,noheader,nounits -lms 1000 > utilization.csv &
monitor=$!
trap 'kill "$monitor" 2>/dev/null || true' EXIT
sampleSteady >steady.log 2>&1 & sampler=$!
date -u
started=0
for key in "${queue[@]}"; do
    lo=$((10#${key%-*}))
    hi=$((10#${key#*-}))
    runFilm --segment "$lo" "$hi"
    files=("segments/${key}_4k.mp4" "segments/${key}_1080p.mp4" "segments/$key.done")
    for ((i=lo;i<=hi;i++)); do
       if [ $(((i-1)%30)) = 0 ]; then files+=("$(printf 'stills/frame_%04d.png' "$i")"); fi
    done
    publishBundle "$key" "${files[@]}"
    if (( started == 0 )); then
        started=1
        wait "$sampler" || { cat steady.log; exit 32; }
        cat steady.log
    fi
done
kill "$monitor" || true
trap - EXIT
if [ "$whole" = yes ]; then
    runFilm --audio
    runFilm --sheet
    publishBundle supporting mix.wav contact_sheet.jpg
    runFilm --finish
    sha256sum film/lantern_4k.mp4 film/lantern_1080p.mp4
fi
date -u
