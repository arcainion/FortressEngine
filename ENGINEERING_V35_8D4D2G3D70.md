# FortressEngine v0.35.8d.4d.2g.3d.70 — scheduling and performance closure

## Scope and provenance

Cumulative baseline `FortressEngine-0.35.8d.4d.2g.3d.69.zip`, SHA-256 `7c5d9f2a9d2e459a6c4a0912606450855476c6ff7b75c711f6b2c1c9c1fb1213`. Native feature 157, ABI 1, outer checkpoint envelope 112, activation journal command 143. This is a targeted release candidate, not a complete release or a claim of general starvation freedom. The proposed v3d.73 completion boundary remains contingent on release gates and outstanding scope decisions.

## Actual production changes

- `src/engine.cpp`: opt-in `schedulingClosure` mode requires existing impact recovery. On a rejected structural/operational demolition preview the worker releases its own failed job reservation (if any) and returns without attempting another preview in that tick. Successful previews already returned after movement/service/commit. Existing eight-preview global budget, rotating worker order, budget-deferred progress retention, and final safety checks are unchanged. This bounds rejection work per worker; it does not guarantee a fair route or service for unreachable jobs.
- Dependent hazard discovery now persists a tile-key cursor rather than deriving the starting offset solely from tick and queue size. Uses `upper_bound(last)` and wraps; removing the last target does not invalidate the cursor. At most eight targets per batch, cursor updated after the batch. Cursor may refer to a no-longer-queued tile. Empty queue retains cursor. No cursor mutation during snapshot capture.
- A hazard-discovery batch lazily serializes one canonical source checkpoint; every candidate is still loaded into a fresh isolated world before destructive preview. Individual immediate and commit-time previews do not share the snapshot (worker/terrain state may change). Existing preview failure handling and authoritative checks remain. Counters for attempted hazard previews and source checkpoint constructions are transient; they do not affect checkpoint bytes. A failed serialization does not publish a partial shared buffer.
- Envelope 112 extends 111's header with a four-byte cursor after the route count; UINT32_MAX means unset. Loader requires cursor in tile range or sentinel, fatal recovery and all existing egress prerequisites, valid inner envelope and checksum. All earlier formats retain their historic behavior.
- C ABI addition `df_enable_scheduling_closure(DFWorld*)`, managed native binding and `EnableSchedulingClosure()` guarded by feature >=157. All 212 prior exports retained (213 total). No existing record layout changed.

## Executable evidence

Five new registered tests in `tests/structural_scheduling_closure.cpp`:

| Mode | Result | Boundary |
|---|---|---|
| fairness | PASS: previous worker attempts 2 rejected previews, new worker attempts 1; safe wall commits tick 136, both occupied stairs remain | Physical constructions are real; positions, sleep and safe job progress four staged before initial checkpoint; direct helper comparison plus actual subsequent tick. Does not demonstrate all eight slots previously consumed by a single worker or global starvation freedom. |
| batch | PASS: 8 candidate clones, 8 vs 1 source checkpoint constructions; equal hazard sets; cursor survives restored checkpoint and cancellation of last inspected target; next batch starts at ordered successor | Ten physical walls constructed normally; nine queued; sleep staged for two stable queue ticks. Comparison uses aligned legacy tick to match candidate set; timings are isolated helper batches, not general simulation throughput. |
| hazard | PASS: two candidate clones, 2 vs 1 snapshots; identical nonempty hazard sets; dependent worker evacuated tick 146; three safe demolitions complete tick 163 | Physical floor, support and unrelated wall built normally; initial worker positions staged; later movement and removal autonomous. |
| queue | PASS: 65 physical walls, 64 admitted, 65th rejected with identical checkpoint/journal, peak 64 exclusive reservations, all 64 removed from tick 159 to 220 (61 ticks), unqueued wall retained, material identities conserved; per-tick bounds checked | Continuous public-only setup and completion; no staged workers, progress or needs. Initial combined CTest execution timed out after construction; bounded retry ran executable to completion and returned exit 0, including audit, canonical restoration and internal replay. |
| activation | PASS: prerequisite, null, idempotence, malformed cursor with valid checksum, malformed command 143, exact restoration and replay | No mode changes in older worlds. |

Batch timing: first run 270.632 vs 153.435 ms mean over five paired batches, final selected run 317.442 vs 188.903 ms (40.5% reduction, 1.68x speedup). Counts are eight fresh clones in both versions and eight versus one source checkpoint constructions (87.5% reduction). Both comparisons executed legacy/new mode in the same freshly compiled direct-source test process, not separate historical libraries. Legacy scan tick was aligned to match candidate set; timings include clone/load and preview work, are limited to this fixture and not an overall tick speedup. No timing threshold was used to establish correctness. Full queue 61 ticks matches the earlier v3d.61 workload count, not a direct same-mode wall-clock comparison. Current new mode remains expensive at full capacity.

## Compatibility and release gate

- GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, Release `-O1 -DNDEBUG`. Native shared library built successfully in a separate command. Five new tests (four via CTest, one direct executable retry), 17 freshly compiled previous direct-source tests (5 integrated disaster, 3 hazard evacuation, 9 scheduled/resilient demolition), 51 ABI-linked tests reused from build66 with explicit `LD_LIBRARY_PATH` and `ldd` verification of build70 library. Total 73/73 selected executable cases passed; 307 registered, 234 not run. The first direct-source compilation failed due nested `main` macro collision; replaced with the existing NO_MAIN helper pattern. Logs retained.
- All 127/127 selected native shared-library journal fixtures passed byte-identically (121 retained plus six new). Actual shared-library replay script `validation/stage370-native-replay.py`; six new fixtures include separate full queue admission and completion checkpoints. Final replay and ABI evidence recorded in `validation/stage370-native-replay-final.log`, `validation/stage370-scheduling-abi-final.log`, export list and test logs. ABI script checks all six new canonical expected checkpoints, prerequisites, idempotence, cursor sentinel and checksum-valid malformed cursor.
- No Windows/MSVC or Unity runtime compilation/execution in this Linux environment. Managed bindings are source updates only. No allocation failure rollback or comprehensive native gate claimed.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_scheduling_closure_tests -j1
mkdir -p validation/stage370-fixtures
FE_EXTENDED_HYDRAULIC_FIXTURES="$PWD/validation/stage370-fixtures" ctest --test-dir build -R '^structural_scheduling_closure_' -V
# If the execution harness terminates the full queue test, use a separate process
# with sufficient runtime and capture the exit code, not merely the progress log.
FE_EXTENDED_HYDRAULIC_FIXTURES="$PWD/validation/stage370-fixtures" ./build/structural_scheduling_closure_tests queue
cmake --build build --target structural_integrated_disaster_tests structural_hazard_evacuation_tests structural_scheduled_demolition_tests -j1
ctest --test-dir build -R '^(structural_integrated_disaster_|structural_hazard_evacuation_|structural_scheduled_demolition_)' --output-on-failure
python validation/stage370-native-replay.py build/libFortressEngine.so
python validation/stage370-scheduling-abi.py build/libFortressEngine.so
```

## Outstanding and feature-freeze decision

Implemented scheduling/preview closure, rotating hazard discovery and full-capacity natural qualification. Persistent alternative-prefix rescue discovery beyond the existing indexed implementation, asynchronous geological destruction provenance and the combined foundation-reconstruction-dependent rescue were not implemented or newly proven. The existing separate staircase-dependent rescue and fatal foundation replacement results are not substitutes for the combined dependency experiment. Large-population demolition stress is qualified for this scenario, not a combined large-population industrial and emergency disaster. Thermal integration remains blocked by structural/populated-thermal mode incompatibility; proposed deferral is not user-approved. Automatic salvage provisioning, general hazard-region evacuation coverage and all-mode performance remain limited.

Recommended next v3d.71: freeze feature expansion, systematically compile and execute all registered native tests, reproduce all retained fixture families, classify failures/timeouts and correct release-blocking defects. Carry the combined foundation dependency and thermal scope decision as explicit release gates rather than silently declaring them closed. v3d.72 Windows/Unity and v3d.73 final release remain conditional, not guaranteed.

## Independent release verification

The v3d.70 source candidate, build products and original qualification logs were recovered from the existing working environment. Before any documentation changes, every archived file matched the working tree, the baseline SHA-256 matched, and all 3,147 v3d.69 file names were present. An incremental build reported no work to do; this verification did not independently rebuild every executable from scratch.

Repeated execution: four focused CTest cases passed, the full queue executable returned exit 0 (65 constructed, 64 admitted and removed, peak 64 reservations, tick 220, 61-tick demolition phase), 17 previous direct-source tests passed, and 51 ABI-linked cases passed with explicit new-library resolution. Total 73/73 distinct selected cases, not additional tests counted twice. All 127 replay fixtures independently passed byte-for-byte; the six new expected snapshots passed native ABI load/audit. All 212 preceding native exports were retained (213 total). Independent logs are `validation/stage370-independent-*`.

Independent five-pair hazard helper benchmark: 278.798 ms legacy vs 160.881 ms closure (42.3% reduction, 1.73x). Eight isolated candidate clones in both cases; source checkpoint constructions eight vs one. This repeats the original isolated measurement, not an overall tick-throughput benchmark. Production code was not changed during this independent verification.
