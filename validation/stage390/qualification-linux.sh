#!/usr/bin/env bash
# Full native and replay qualification; do not mark series closed on failure.
set -euo pipefail
build="${1:-build-closure}"
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build "$build" --parallel "${FE_JOBS:-2}"
ctest_rc=0; replay_rc=0
ctest --test-dir "$build" --output-on-failure --no-tests=error --timeout 900 --parallel "${FE_JOBS:-2}" || ctest_rc=$?
"$build/fortress_platform_probe" --fixtures validation || replay_rc=$?
if ((ctest_rc || replay_rc)); then exit 1; fi
