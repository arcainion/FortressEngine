#!/usr/bin/env bash
# Run from any directory; retain distinct build/run exit receipts.
set -euo pipefail
cd "$(dirname "$0")/../.."
out="${1:?fresh evidence directory required}"
case "${2:-}" in 32|64|128|256) side="$2";; *) echo "side must be 32, 64, 128 or 256" >&2; exit 2;; esac
slot="${3:-0}"
case "$slot" in 0|1) ;; *) exit 2;; esac
limit="${4:-900}"
[[ "$limit" =~ ^[1-9][0-9]*$ ]] || exit 2
mkdir "$out"
out="$(realpath "$out")"
compiler="${CXX:-clang++}"
fixture=validation/stage456/fixtures/topology_control.expected
git rev-parse HEAD >"$out/commit.txt"
"$compiler" --version >"$out/compiler.txt"
sha256sum src/engine.cpp include/*.h tests/large_world_terrain_commit_profile.cpp validation/stage472/scaled-autonomous-probe.cpp "$fixture" >"$out/inputs.sha256"
flags=(-std=c++17 -DDF_BUILD -Iinclude -O1 -DNDEBUG -w -fno-inline-functions -fno-vectorize -fno-slp-vectorize)
printf '%q ' "$compiler" "${flags[@]}" validation/stage472/scaled-autonomous-probe.cpp -o "$out/probe" >"$out/build-command.txt"
printf '\n' >>"$out/build-command.txt"
set +e
timeout --kill-after=15s 1200s "$compiler" "${flags[@]}" validation/stage472/scaled-autonomous-probe.cpp -o "$out/probe" >"$out/build.log" 2>&1
rc=$?
set -e
printf '%s\n' "$rc" >"$out/build.exit"
if ((rc != 0)); then cat "$out/build.log"; exit "$rc"; fi
sha256sum "$out/probe" >"$out/executable.sha256"
printf '%q ' "$out/probe" "$fixture" "$side" "$slot" >"$out/run-command.txt"
printf '\n' >>"$out/run-command.txt"
set +e
timeout --kill-after=15s "${limit}s" "$out/probe" "$fixture" "$side" "$slot" >"$out/run.log" 2>&1
rc=$?
set -e
printf '%s\n' "$rc" >"$out/run.exit"
sha256sum -c "$out/inputs.sha256" >"$out/input-verification.log"
sha256sum -c "$out/executable.sha256" >"$out/executable-verification.log"
cat "$out/run.log"
# A log marker alone is not a clean execution receipt.
if ((rc != 0)); then exit "$rc"; fi
grep -Fxq 'PASS scaled autonomous reconstruction after canonical prepared admission' "$out/run.log"
