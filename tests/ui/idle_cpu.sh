#!/bin/bash
# Idle CPU of the desktop shell (#401). Opens a file, waits for analysis to settle and reads the
# process's CPU time over ten seconds. The loop that drew every frame used over 80% of a core on
# a software renderer; an idle one builds four frames a second and submits none.
# usage: idle_cpu.sh <donkey> <binary> <max percent of one core>
set -eu
config=$(mktemp -d)
trap 'kill "$pid" 2>/dev/null || true; rm -rf "$config"' EXIT
"$1" --renderer software --no-vsync --config-dir "$config" "$2" >/dev/null 2>&1 &
pid=$!
ticks() { awk '{ print $14 + $15 }' "/proc/$pid/stat"; }
sleep 20
before=$(ticks)
sleep 10
after=$(ticks)
percent=$(( (after - before) * 10 / $(getconf CLK_TCK) ))
echo "idle CPU: ${percent}% of one core (limit $3%)"
test "$percent" -le "$3"
