# FortressEngine v0.35.8d.4d.2g.3d.71 — Comprehensive native qualification and production feature freeze

## Release classification

**NATIVE_REGRESSION_VALIDATED / RETAINED_REPLAY_VALIDATED. Final 3d release remains conditional.**

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.70.zip`, SHA-256 `11e0bdc614043051e73bb881aa085cee12fc34a82775bbaee567502d750830f7`. ZIP integrity passed; all 3,196 original files preserved. The release is a qualification increment, not a new engine feature. Production `src/engine.cpp`, `include/fortress.h`, CMake configuration and all Unity bindings match the baseline byte for byte. Engine source SHA-256 `c2ad5c4eb1085ee014b3aa4aa2a7d28a2e10f411c4ab20412d0cbe08738a3eb8`. Native feature 157, ABI 1, highest envelope 112, latest journal command 143, 213 native exports unchanged. Fresh Linux Release build from the extracted archive, GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, `-O1 -DNDEBUG`. No binaries are included in the cumulative source archive.

## Comprehensive native gate

| Gate | Result |
|---|---|
| Configured executable targets (including 15 unregistered benchmarks/stress tools) | 186/186 compiled and linked |
| Registered executable targets | 171/171 built |
| Registered CTest entries | 307/307 passed in final aggregate |
| First execution results | 306 passed, 1 failed |
| Retry of corrected stale test | 1/1 passed |
| Final failed / skipped / not run | 0 / 0 / 0 |
| Final full build | Ninja no work to do, exit 0 |
| Retained replay triples, all 53 directories | 237/237 passed |
| Unique triples by content | 217 (20 duplicate copies) |
| Independent expected-state load, exact save and logistics ownership audit | 237/237 passed |
| Native ABI | 213/213 prior exports retained and resolved |

All 307 entries were executed in batches using the same freshly configured build directory and unchanged production source. Every executable target was freshly compiled in this increment. CTest used `-j2 --timeout 180` for grouped tests. The aggregate is not a single monolithic CTest invocation; one corrected test was recompiled and executed after the first failure. There were 308 registered test attempts, 307 final passing cases. Sum of final per-case JUnit durations = 544.157 s, not elapsed wall-clock time. The longest final recorded case was the scheduling-closure queue (67.793 s); all 64 jobs completed by tick 220, peak 64 exclusive reservations, 61-tick demolition phase, exit 0. The prior region evacuation queue also passed (22.58 s). No current-version test remains unexecuted within the registered CTest suite. The 15 extra executable targets were compiled but their unregistered benchmark modes were not all executed separately.

The full-target build was deliberately interrupted twice to link and execute smaller completed groups sooner; completed objects were retained in the same fresh build. All remaining targets subsequently compiled, with a final full build reporting no work. Original interrupted build logs are retained. Compiler warnings remain (including GCC `-Wstringop-overflow` diagnostics from optimized `std::vector` copying in several older stress harnesses); no warning-free, sanitizer, allocation-failure or exhaustive runtime guarantee is claimed.

## Single regression-harness correction

`tests/structural_local_readiness.cpp` failed at the legacy `initialVisits+15` assertion. The v3d.18 test expected seven readiness examinations on removal and eight on release, but the v3d.20 production improvement already documented recipe-local free-membership updates: removal directly erases one ordinal (zero re-examinations), and release dirties only that recipe. The existing `structural_feasibility_tests` passed independently with the exact same intended zero/eight counts.

The test-only patch changes the cumulative removal and release expectations to `initialVisits+8` and `initialVisits+16` and adds exact increments of `readyReservationUpdates` (+1 removal, +2 after release). The original ready-set membership assertions, same/cross-component movement checks, topology merge/split, ownership and persistence checks, and full 512-worker multi-site recovery remain intact. No engine behavior, acceptance threshold or authoritative data was changed. Patch: `validation/stage371-local-readiness-test.patch`. Initial failure: `stage371-group06-tests.log` and `stage371-group06-results.xml`. Recompiled retry: `stage371-local-readiness-retry-*`.

Retry output: readiness visits 72, local invalidations 5, irrelevant changes 1; topology split/merge, physical consumption and warm/cold canonical replay at tick 28; multi-site pickup tick 251, victims 161/171, 512 alive, zero pending, peak rescue jobs 2, two recovered at tick 447. Test exit 0.

## Full retained replay corpus

All 237 `.initial` / `.journal` / `.expected` triples in the delivered baseline, spanning stage318–stage370 (53 directories), were enumerated and executed, including the 110 archived triples outside the preceding 127-case selected replay set. There were no missing companions, timeouts, rejected replays, ownership audit failures, byte mismatches or noncanonical restored final states. Duplicate historical copies were executed, not silently deduplicated; 217 unique content triples. Each was replayed through the freshly built actual shared library with ABI 1 / feature 157, checked against its exact retained expected bytes, then independently loaded and saved with another ownership audit and exact byte comparison. Per-case timeout 120 s. `stage371-replay-all.py`, `stage371-replay-results.jsonl`, `stage371-replay-all.log`, `stage371-replay-all.exit` provide the evidence. Older historical textual logs without retained binary fixture triples are not independently recreated by this procedure.

## Native ABI and mode compatibility

Native exported `df_*` symbol set equals the v3d.70 list exactly (213). Independent ctypes consumer resolves all exports, checks feature/ABI and validates both populated structural -> populated thermal and populated thermal -> populated structural transitions. Both correctly reject with -2 and preserve journal and checkpoint; canonical restoration succeeds. These are deliberately minimal worlds without logistics audit activation: `df_audit_logistics` correctly returns -1 in them. The initial diagnostic incorrectly assumed that optional audit was active; its failed log is retained and the test corrected to explicitly check the documented guard rather than changing production. The 237 replay worlds do have enabled logistics auditing and all return 0. The actual mode incompatibility remains unresolved; its deferral is not assumed user-approved.

## Reproducible evidence

- `validation/stage371-test-register.csv`: all 307 registered cases, target, compiled status, final result, attempt count and exact evidence filename.
- `validation/stage371-test-attempts.json`: original and retry outcomes, including the single failure.
- `validation/stage371-summary.json` / `.log` / `.exit`: final aggregate acceptance gate; exit 0. `stage371-summary.py` checks registered case membership, all configured binaries and all retained replay results. The original batch runner records execution progress; its own completion exit is not the acceptance gate.
- `validation/stage371-*-results.xml`, paired build and execution logs, `stage371-native-exports.txt`, `stage371-executable-hashes.txt`, `stage371-native-audit.py`, `stage371-native-audit.log`.
- `validation/stage371-registered.json`, `stage371-test-inventory.json`, `stage371-target-classification.json` record the exact original registration and direct-source vs non-direct target grouping.

Fresh standalone reproduction from an extracted copy (not relying on archived JUnit evidence):

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' -DBUILD_TESTING=ON
cmake --build build -j4
ctest --test-dir build -j2 --timeout 180 --output-on-failure --output-junit "$PWD/native-fresh-results.xml"
python validation/stage371-replay-all.py build/libFortressEngine.so 120
```

For limited-memory machines reduce compilation parallelism or build individual targets separately. The archived batch runner `stage371-qualification.py` can resume a partially built environment from its existing JUnit evidence; for a fresh qualification use the standalone commands above. On Windows the shared-library filename and toolchain configuration differ; do not treat Linux testing as Windows qualification.

## Remaining release gates and scope decisions

1. Combined foundation-reconstruction-dependent victim recovery is still open: the existing passing staircase-dependent and actual fatal-foundation replacement cases are separate experiments, not proof of their combination. No new combined scenario is claimed.
2. Populated structural/thermal activation incompatibility is independently reproduced, not waived. Decide whether to integrate and qualify it or explicitly approve deferral to a later family. Dry evacuation remains qualified within current structural mode.
3. Windows/MSVC Release DLL compilation, Windows native consumer ABI, Unity runtime bridge and sustained simulation remain NOT_RUN here.
4. Persistent alternative-prefix search beyond existing indexed implementation, asynchronous geological destruction provenance, automatic salvage destination provisioning and universal starvation freedom remain outstanding; no silent scope expansion or closure is claimed.
5. Sanitizers, injected allocation failures and comprehensive stress/performance profiling beyond the registered suite and selected historical fixtures remain outstanding. Existing warnings have not been resolved.

The planned v3d.72 milestone is platform and Unity qualification, with residual release-blocking defects/scope decisions explicitly tracked. v3d.73 remains a proposed final cumulative release, conditional on those gates. This increment closes the registered Linux native regression and retained binary replay gates without a new production feature, not the entire 3d series.
