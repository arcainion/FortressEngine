# FortressEngine v0.35.8d.4d.2g.3d.68 — dependent hazard evacuation and persistent routes

## Release classification
TARGETED_VALIDATED; selected COMPATIBILITY_VALIDATED. Not a complete 3d release gate.

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.67.zip`, SHA-256 `9eee0afddaeb040c59157394f0b05b2f4583a6b548346d74b4f7f8df67a1af71`. Baseline ZIP integrity passed; all 3,068 baseline files retained. This continuation recovered an in-progress stage368 working tree and inspected its actual source, test binaries, logs and fixtures, recompiled the stage367 emergency suite, repeated the stage368 regressions and native replay corpus, and audited the package. No new baseline was substituted.

## Production implementation
- Opt-in `df_enable_hazard_evacuation` (requires egress demolition), command 141, feature 155, ABI 1. Earlier modes retain behavior. Activation is idempotent.
- Derive direct and dependent demolition hazards from the queue and up to eight rotating structural previews per tick. Include dependent structure coordinates and original affected worker coordinates. Failed previews do not authorize removal; direct targets remain hazardous and the existing authoritative commit guard remains mandatory.
- Idle workers on hazardous tiles may traverse a connected hazardous region to a safe non-hazardous tile. Deterministic BFS, at most 256 discovered nodes, shared existing 4,096-expansion escape budget. Existing rescue, hauling, construction, nutrition and physiological priority remain intact. Move one valid edge per tick, persist the remaining route (including current tile), revalidate every remaining edge and destination before using it; discard/replan invalid paths. Idle wandering avoids known hazard tiles, as does demolition work-face selection. Active work is not preempted. End-of-tick reconciliation discards routes whose owners are dead, displaced, newly reserved for other work or whose demolition queue is empty.
- Dry route checks reject any water, require structural walkability and overhead clearance, and use the existing unsafe_heat predicate. Populated thermal and structural modes cannot currently be combined; actual hot-route integration is NOT QUALIFIED. No claim of complete thermal protection or safe movement from a flooded starting tile.
- Envelope 110: magic, version, inner length, count, sorted worker IDs and bounded route tile arrays, exact inner envelope 108 or 109, checksum. Loader checks count, increasing IDs, bounds, distinct path tiles, neighbor adjacency and exact payload length; live traversability is revalidated at service time, not assumed by loader. Derived hazard set not serialized.
- Read-only `df_copy_evacuation_route(const DFWorld*, uint32_t worker, DFPoint*, int32_t cap)` returns remaining path length (null buffer and zero cap), exact path, zero if absent, negative error for invalid input/insufficient capacity. No partial copy. DFPoint remains 12 bytes. Unity P/Invoke and managed feature-gated methods updated.
- Existing operational demolition preview still runs at service admission and final commit; dependent floor destruction remains forbidden even after its worker is evacuated. No new automatic dependent demolition designation.

## Executable results
| Test | Evidence |
|---|---|
| Corridor evacuation | Two physical staircase targets, initial worker occupancy staged. Starting tick 81; at 82 moves to second queued staircase, two-node remaining route persisted; exits tick 83; both demolished at 94, two physical items retained. Checkpoint continuation exact. Independent restored path blocked with public wall edit, worker does not enter blocked exit. A separate depth-one water fixture calls route service before hydrology, verifies rejection (helper qualification, not full dynamic flood scenario). |
| Dependent floor | Physical column and floor built. Staged idle occupant on dependent floor, public queue for column only. Detailed preview predicts one dependent loss and one affected worker; actual evacuation tick 92; worker exposure becomes zero while dependent loss stays one. Column retained until floor explicitly queued and safely removed; both demolished tick 109, two physical items retained. |
| Activation | prerequisites, idempotence, malformed command and checksum-valid malformed route records, canonical checkpoint; populated thermal activation rejected. |
| Previous emergency closure | Three freshly compiled tests passed: fatal replacement/rescue/reconstruction, staircase reconstruction-dependent rescue, activation. No new combined foundation-reconstruction-dependent rescue claim. |
| Previous region evacuation | Two freshly compiled tests passed, including natural 64-site queue in previous mode. Queue test was rerun separately after initial combined run did not complete; 22.50 s. |
| ABI-linked compatibility | 51/51 earlier ABI-linked executables loading feature-155 library, linkage verified; not freshly compiled in this increment. |

Total selected: 59/59 (3 new, 5 previous direct-source, 51 ABI-linked); 297 registered CTest entries, 238 not run. Five new replay fixtures: `hazard_route_midpoint`, `hazard_route_invalidated`, `hazard_route_complete`, `hazard_dependent_floor`, `hazard_evacuation_activation`. Native shared-library replay 116/116 byte-identical (111 previous +5 new), repeated after fixture regeneration. All 209 prior exports retained, 211 total. Independent ctypes route inspection confirms exact points [(8,7,4),(9,7,4)], 12-byte ABI, short-buffer rejection, invalid worker handling, activation idempotence and canonical bytes.

## Build / reproducibility
GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1; Linux Release `-O1 -DNDEBUG`. From source root:
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_hazard_evacuation_tests -j1
cmake --build build --target structural_region_evacuation_tests -j1
cmake --build build --target structural_emergency_closure_tests -j1
FE_EXTENDED_HYDRAULIC_FIXTURES="$PWD/validation/stage368-fixtures" ctest --test-dir build -R '^structural_hazard_evacuation_' -V
ctest --test-dir build -R '^structural_region_evacuation_' --output-on-failure
ctest --test-dir build -R '^structural_emergency_closure_' --output-on-failure
python validation/stage368-native-replay.py build/libFortressEngine.so
python validation/stage368-route-abi.py build/libFortressEngine.so
nm -D --defined-only build/libFortressEngine.so | awk '$3 ~ /^df_/ {print $3}' | sort
```
Logs `validation/stage368-*` include earlier exploratory C/C++ linkage compilation error (corrected) and initial blocked-exit fixture failure (public wall placement was invalid; corrected fixture), final builds and tests, repeat replay, ABI/linkage and export checks. No Windows/MSVC or Unity runtime execution. Reused compatibility executable evidence in `stage368-abi-tests.log`, actual library linkage in `stage368-abi-link.txt`; build66 selected regex retained from stage357. A streaming compile invocation was unavailable in continuation; separate non-streaming build succeeded.

## Remaining gates and decisions
Persistent routes and dry dependent evacuation are qualified from controlled occupancy, not generalized evacuation of arbitrary disaster regions. Derived hazard discovery is capped and rotating; no claim that every dependent hazard is known on every tick. Ordinary idle movement/work-face selection are restricted but not every active route is excluded. Cached routes can become stale and are checked at service time; no persistent partial BFS frontier. No large-scale performance profile for additional hazard previews. Actual thermal-safe structural evacuation blocked by incompatible existing mode activations (do not silently enable thermal in the structural mode). Combined rescue specifically requiring foundation reconstruction, integrated industrial disaster recovery, fatal impact demolition replacement, adversarial scheduling and full regression/platform gates remain open. Existing opt-in historical behavior and physical UIDs preserved. Maintain fixed v3d.73 target subject to actual release gates; do not broaden scope indefinitely.

Next v3d.69: integrated disaster resilience, combined foundation-reconstruction-dependent rescue retry, actual impact-induced demolition worker replacement, combined industrial recovery, and resolve or explicitly defer thermal compatibility according to release requirements. Then v3d.70 scheduling/performance/provenance, v3d.71 complete native qualification, v3d.72 platform/Unity, v3d.73 final release only on acceptance.
