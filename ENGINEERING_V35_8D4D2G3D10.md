# v0.35.8d.4d.2g.3d.10 — Ordered structural failure worklists and comparative qualification

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.9.zip` (feature 96). Candidate feature 97, ABI 1, maximum save envelope 69, latest journal command 95. Native C++17 on Linux GCC 14.2, Release `-O1 -DNDEBUG`, Ninja. Existing public native headers and Unity bindings are unchanged.

## Production implementation

- Under the existing staircase support mode, the engine maintains a derived live-structure registry and three ordered candidate sets for built walls/stairs, columns, and surfaces (floors/platforms/bridges). Their ordering matches the previous full-scan phases: built target order followed by column and surface staging order. Construction completion registers the actual target and final staging tile; destruction retires the entry. Pending construction is not treated as a live structure. The older mode continues to use the previous full scans.
- Reverse support certificate invalidation enqueues only affected live structures. Explicit destruction markers invalidate dependencies before the corresponding terrain revision changes. At each topology callback a conservative chunk-revision sweep also catches changed chunks not explicitly named by that callback (including two-cell geological edits and fluid/thermal revision changes). Certificates refreshed at the current revision are not invalidated again merely because a revision snapshot was older. This avoids redundant per-phase revision sweeps.
- The ordered iterator re-queries by key after every action, allowing newly invalidated later keys and recursive topology callbacks to run in historical order. Earlier keys remain pending for the next historical pass. The column marking/batch release, wall clearing/topology callbacks, surface salvage, route invalidation and rescue invalidation are preserved. Full scans remain available internally as a differential reference and in legacy worlds.
- Worklist, reverse index, counters and observed revisions are derived, not serialized; a cold load rebuilds them on the first topology callback. Global invalidation intentionally rebuilds the live registry. No save format, journal command, C ABI or physical resource identity changes.

## Qualification

New `structural_failure_worklist_tests` contains three public-command scenarios:

1. Mixed cascade with six constructed structures: two connected wall/column anchors, upper stair and floor, unrelated platform and bridge. Removing the first foundation preserves the connected pair; removing the final foundation collapses the four dependents and releases their original four masonry kits. The unrelated platform and bridge survive. Compare every edit and ten following ticks against the ordered full-scan implementation using canonical save bytes and ownership/index audits.
2. Populated 64 x 32 x 8 world (16,384 tiles; eight chunks), 64 workers, 16 physical constructions covering all eight construction recipes, all completed at tick 220. Eight foundation edits visit 18 worklist candidates versus 378 full-scan ledger entries. No registry bootstrap takes place during the measured edits. Compare every edit and 20 subsequent ticks to the full-scan reference; all 64 workers remain alive, checkpoints match, and replay matches. This is a 95.24% reduction in candidate/ledger-entry visits, not a wall-time speedup. One recorded measurement of the eight public edits was 162,585 ns (worklist) vs 137,176 ns (reference), approximately 18.5% slower in the candidate. Timings vary; no performance acceleration is claimed.
3. Construction scheduling pressure: 24 simultaneously designated constructions with 24 supplied physical masonry kits, 64 workers, same world dimensions, 500 ticks. 16 completed, eight pending, all 64 alive, 16 kits embedded and eight loose, no reserved/carried/stored kits. Ownership and live worklist membership are valid; checkpoint and journal replay pass. The same journal replayed on feature 96 gives exactly the same final bytes. This is a demonstrated pre-existing throughput limitation under this fixture, not a diagnosed root cause or a successful completion of the 24-job target.

The existing `structural_dependency_propagation_tests` is updated to require one candidate visit and zero cached-certificate hits in its four-structure local edit (three unaffected structures are now skipped rather than visited). Its other four scenarios still cover cross-chunk vertical/horizontal collapse, actual wall and staircase debris burial, autonomous rescue, and exact salvaged kit reuse.

Nine freshly built CTest suites passed: structural_failure_worklist_tests, structural_dependency_propagation_tests, structural_stair_support_tests, structural_graph_cache_tests, structural_built_provenance_tests, structural_debris_disaster_tests, structural_emergency_gravity_tests, structural_graph_recovery_tests, structural_surface_debris_tests. CTest time 4.76 s; 120 registered suites, 111 not executed this increment. The candidate native library was built successfully; both libraries load with ABI 1, and the entire set of 153 exported `df_*` symbols is identical.

Actual compiled baseline feature 96 and candidate feature 97 replay comparison (not only an internal reference switch): mixed 47 commands / 291 ticks / 60,876 bytes; populated 67 commands / 240 ticks / 485,020 bytes; pressure 75 commands / 500 ticks / 485,388 bytes. Each baseline replay, candidate replay, and candidate live final checkpoint is byte-identical. Hashes and raw outputs are in `validation/fe310-cross-version.txt`. This establishes compatibility for these three journals only.

## Reproduce

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_failure_worklist_tests -j1
mkdir -p fixtures
FE_WORKLIST_FIXTURES=fixtures build/structural_failure_worklist_tests
python validation/fe310-compare-replay.py fixtures /path/to/feature96/libFortressEngine.so build/libFortressEngine.so
```

The optional fixture export is little-endian and records the initial checkpoint, journal and expected final checkpoint. Native C ABI replay is performed by the supplied Python verification script. Fresh logs are `validation/fe310-*`; earlier evidence retained in the cumulative package is historical.

## Remaining limitations and next engineering targets

- The failure-discovery hot path no longer globally traverses structure ledgers on ordinary initialized topology callbacks in staircase support mode. Other ledger scans remain (construction ownership, surface/column lookup, navigation, hauling and auditing); chunk-revision sweeping and cold/global bootstrap also remain. This is not elimination of all structural scanning or a complete explicit structural dependency graph.
- The measured edit-time fixture is small (16 structures, 64 workers) and shows a candidate-visit reduction but slower measured execution. Existing workshop capacity remains 64. Profile and optimize registry/certificate overhead and target-to-staging lookup; qualify larger populations, construction counts, and multi-chunk active disaster loads before claiming speed improvements.
- The 24-job batch did not complete within 500 ticks. Investigate job selection, material candidate probes, pathfinding budget and worker scheduling, with explicit fairness and completion criteria. No claim about its root cause is made.
- Underwater debris burial and mass-conserving mechanical fracture remain outstanding. Windows/MSVC, Unity consumer execution, 111 remaining registered native suites, and exhaustive historical journal compatibility remain unqualified. The new feature version and reuse of the staircase support activation are implementation choices.
