# FortressEngine v0.35.8d.4d.2g.2d — Concurrent disaster qualification

## Baseline and production changes

Cumulative baseline: FortressEngine-0.35.8d.4d.2g.2c.3.zip, feature 81. The production change in `src/engine.cpp` replaces `pass(a)` with `walkable(a)` in the same-level geological emergency evacuation selection. Unsupported open volume is no longer an eligible evacuation destination in surface-navigation worlds. Legacy worlds retain prior semantics. Feature version is 82. ABI 1, combined save envelope 61, journal command 87 and all existing persistent data layouts remain unchanged. No new native or managed API is required.

## Executed native qualification

CMake Release, `-O1 -DNDEBUG`, Linux, separate target builds. The standalone `libFortressEngine.so` compiled, and the loaded exports returned ABI 1 and feature 82. The expanded `structural_hydrology_tests` executable contains 15 experiment branches: the eight retained branches and seven new branches. All passed in the final source configuration.

| New branch | Evidence |
|---|---|
| Incremental wet cascades | 16x16x8, four workers, three sites, six actual displacements, 21 water units conserved through 1000 ticks. |
| Full-scan wet cascades | Same three-site experiment with incremental mode, burial and structural evacuation disabled; six actual displacements and 21 water units conserved through 1000 ticks. |
| Geological evacuation | Direct controlled fixture with public floor excavation; unsupported exit rejected, supported exit selected. No journal replay asserted for this direct method invocation. |
| Cyclic flood stress | 32x32x16, 16 workers at initialization, ten flood/drain cycles, 210 water units added and drained, 1000 ticks, original pickaxe UID preserved. |
| Concurrent rescue | Seven workers, two actual simultaneously buried victims, two simultaneous persistent assignments, two flood interruptions and replacement assignments, both victims recovered at tick 12. Structural evacuation disabled for this scenario. |
| Concurrent industry | Four workers, two active multi-input transactions interrupted by support loss and flooded landing; six original input UIDs consumed, two masonry kits produced, both original orders completed at tick 141. |
| Deferred wet collapse | 16x16x8, one worker, localized deferred collapse, burial and structural evacuation disabled; public flood evacuation clears the blocked target without terrain edits; deferred retry moves rock into water, 28 units conserved, tick 4. |

All public-command branches verify final byte-identical checkpoint restoration and journal replay. The 1000-tick cascade branches audit resource ownership and conservation every tick and load a checkpoint every 100 ticks. The cyclic stress branch audits every tick and restores a checkpoint after every drainage cycle. Its verbose final branch run reported mean df_step duration 0.00602287 ms; this excludes setup, commands, audits, serialization, replay and other overhead. It is a small sparse-workload measurement, not a general large-world benchmark or proof of sustained survival of every worker.

## Final selected compatibility regression

11/11 passed, total CTest time 2.88 seconds: flood_hazard_tests, hydraulic_structure_tests, populated_fluid_tests, fluid_tests, structural_staircase_tests, structural_infrastructure_tests, structural_surface_gravity_tests, structural_gravity_safety_tests, structural_emergency_gravity_tests, structural_rescue_gravity_tests, structural_hydrology_tests. 107 registered tests overall; full suite not run. See `validation/ctest-wetnext-all-final.txt`, `validation/ctest-wetnext-deferred-retry.txt` and corresponding build logs.

## Qualification matrix

| Gate | Status |
|---|---|
| Actual cascading wet collapse and multiple failure sites | PASS |
| Three independent collapse execution paths | PASS |
| Repeated collapse water conservation | PASS |
| Simultaneous actual burial and concurrent rescue | PASS |
| Repeated rescue interruption and replacement | PASS |
| Concurrent industrial recovery and physical resource conservation | PASS |
| Repeated public flooding/drainage | PASS |
| 1000-tick combined qualification | PASS |
| Larger-world performance measurement | PASS, targeted sparse workload only |
| Ownership auditing, checkpoint restoration, journal replay | PASS, targeted public-command scenarios |
| Standalone native shared library build | PASS |
| Eleven prior selected compatibility suites | PASS |

Qualification: `CONCURRENT_DISASTER_AND_WET_CASCADE_TARGETED_VALIDATED`.

## Test iteration history and limitations

- Concurrent industrial test initially required all held reservations to disappear. This is not a valid global invariant when workers can immediately reserve unaffected inputs. The retry instead checks the fallen items are loose, have no ownership, are absent from held reservations, and any remaining held inputs have reachable destinations and active primary ownership. Final consumption of all six original UIDs and exactly two outputs is mandatory.
- A subsequent concurrent industrial attempt omitted persistent rescue activation, required by the existing public legacy staircase API. The fixture now enables rescue, pathfinding, concurrent and persistent modes before restoring staircase access.
- The initial deferred collapse fixture used an 8x8 world where a corridor-end wall could not be placed. The successful retry uses the established 16x16 corridor geometry.
- Failed test logs are retained. These fixture corrections do not alter production resource or persistence invariants.
- Geological evacuation safety has direct fixture coverage, not a dedicated public-command scenario forcing the competing supported and unsupported exits during an actual collapse.
- The two concurrent recovery cases are independent experiments, not one single scenario with simultaneous rescue and industrial interruption. Structural/hydraulic boundary and thermal integration remain outstanding; high-population, dense active logistics, full 107-suite regression, Windows compilation and Unity execution remain unqualified. Cross-version replay may differ in affected evacuation scenarios. Drainage and restoration of staircase access are explicit commands, not autonomous construction.
- Existing shared-library compiler warnings are retained in the build log; no warning-free claim is made.

## Reproduction

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DBUILD_TESTING=ON
cmake --build build --target FortressEngine
cmake --build build --target structural_hydrology_tests
```
Build each of the remaining ten selected targets individually before running:

```
ctest --test-dir build -R '^(flood_hazard|hydraulic_structure|populated_fluid|fluid|structural_(hydrology|staircase|infrastructure|surface_gravity|gravity_safety|emergency_gravity|rescue_gravity))_tests$' --output-on-failure
```

## Recommended next engineering target

v0.35.8d.4d.2g.3 — Foundation-connected structural supports. Introduce deterministic foundation connectivity for constructed surfaces and support columns; separate geological foundations from construction provenance; validate disconnected supports, load-path loss, cascading invalidation, gravity and resource ownership, restoration/reconstruction boundaries, persistence and deterministic replay. Preserve local bridge rules until validated generalized connectivity is enabled. Do not claim a mechanical load-bearing capacity solver until separately implemented and qualified. Retry the eleven selected suites and add support-specific native regressions.
