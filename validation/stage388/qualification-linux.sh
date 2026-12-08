#!/usr/bin/env bash
# Run all native and retained replay gates, fail closed. Run from repository root.
set -euo pipefail
build="${1:-build-closure}"
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build "$build" --parallel "${FE_JOBS:-2}"
ctest --test-dir "$build" --output-on-failure --no-tests=error --timeout 900 --parallel "${FE_JOBS:-2}"
"$build/fortress_platform_probe" --fixtures validation
