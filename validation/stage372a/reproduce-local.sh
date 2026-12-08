#!/usr/bin/env bash
# Run from extracted FortressEngine root. Does not change the Windows gate.
set -euo pipefail
B=${1:-build-portability-linux}
cmake -S . -B "$B" -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build "$B" --target FortressEngine fortress_platform_probe -j2
cmake --build "$B" --target structural_rescue_capacity_tests structural_rescue_adaptive_tests structural_rescue_deadline_tests structural_rescue_ablation_tests structural_construction_scheduling_tests structural_scalable_workshop_tests -j3
ctest --test-dir "$B" -R '^structural_(rescue_(capacity_[0-9]+|adaptive_tests|deadline_tests|ablation_tests)|construction_scheduling_tests|scalable_workshop_tests)$' --output-on-failure --no-tests=error -j2 --timeout 900
cmake --build "$B" --target construction_tests metallurgy_tests manufacturing_tests production_recovery_tests structural_operational_safety_tests structural_production_safety_tests structural_egress_safety_tests structural_scheduling_closure_tests -j3
ctest --test-dir "$B" -R '^(construction_tests|metallurgy_tests|manufacturing_tests|production_recovery_tests|structural_(operational_safety|production_safety|egress_safety|scheduling_closure)_.*_tests)$' --output-on-failure --no-tests=error -j3 --timeout 900
cmake --build "$B" --target $(cat validation/stage362-abi-targets.txt) -j3
ctest --test-dir "$B" -R "$(cat validation/stage357-abi-linked.regex)" --output-on-failure --no-tests=error -j3 --timeout 900
"$B/fortress_platform_probe" --fixtures "$PWD/validation"
python3 validation/platform/audit_bindings.py
