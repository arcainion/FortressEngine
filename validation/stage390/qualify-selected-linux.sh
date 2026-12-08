#!/usr/bin/env bash
# Reproduce closure-specific tests and the historical selected coupled-phase batch.
set -euo pipefail
build="${1:-build-closure-selected}"
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build "$build" --parallel "${FE_JOBS:-2}" --target FortressEngine fortress_platform_probe structural_closure_qualification_tests structural_closure_disaster_tests structural_closure_integrated_tests structural_basalt_logistics_tests structural_basalt_recovery_tests structural_basalt_provenance_tests structural_thermal_egress_tests structural_thermal_scale_tests structural_thermal_safety_tests structural_phase_atomic_tests structural_egress_safety_tests structural_thermal_coupling_tests structural_phase_coupling_tests structural_magma_coupling_tests structural_strength_coupling_tests structural_item_enthalpy_tests structural_access_safety_tests
ctest --test-dir "$build" --output-on-failure --no-tests=error --timeout 900 --parallel "${FE_JOBS:-2}" -R '^structural_(closure_|basalt_(logistics|recovery|provenance)_|thermal_(egress|scale|safety|coupling)_|phase_(atomic|coupling)_|magma_coupling_|strength_coupling_|item_enthalpy_|egress_safety_|access_safety|fair_access_repeated_tests|durable_access_repeated_tests)'
"$build/fortress_platform_probe" --fixtures validation
