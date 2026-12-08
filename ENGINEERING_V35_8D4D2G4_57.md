# v0.35.8d.4d.2g.4.57 — Medium-world canonical rollback and native regression convergence

Status: `TARGETED_VALIDATED_MEDIUM_CANONICAL_NATIVE_CONVERGENCE_SERIES_OPEN`. Qualification-only increment: production engine and public ABI source unchanged. Fresh Clang Release `-O1 -DNDEBUG` shared library compiled successfully; its SHA-256 differs from the preceding build, so historical replay receipts remain historical. Baseline ZIP CRC and all 1,575 frozen input hashes passed before modification. Current freeze includes 1,576 inputs.

## Canonical rollback extension

The production terrain-commit profiling harness now supports bounded one-shot canonical modes at 64 x 64 x 16 (25 workers), 128 x 128 x 32 (100 workers), and 256 x 256 x 64 (1,000 workers). Each mode attempts one successful measured carve and injection at the first and final allocation positions. The first two modes passed direct execution and CTest with clean exits. They validate canonical initial and post-carve restoration, unchanged canonical checkpoint after rejection, audit and retry equivalence. The maximum-world attempt timed out after barrier preparation; no canonical assertion or mutation result is credited. The test geometry is a prepared local carve, not an admitted concurrent bridge recovery project. No acceptance ceiling is inferred from the measurements.

| Cells | Workers | Direct sample latency | Peak requested bytes | Allocation calls | Fault positions | Result |
|---:|---:|---:|---:|---:|---|---|
| 65,536 | 25 | 0.066939 ms | 2,314,976 | 65 | 0, 64 | PASS |
| 524,288 | 100 | 0.161729 ms | 4,897,600 | 164 | 0, 163 | PASS |
| 4,194,304 | 1,000 | — | — | — | — | INTERRUPTED |

See `validation/stage462/canonical-*.log`. These are single direct measurements, not statistical or complete-tick bounds. Two new registered cases; maximum-world mode is manual only. Existing five-sample/copy modes remain available. Run `ctest --test-dir build -R '^terrain_commit_resource_(intermediate|medium)_canonical_tests$' -V`. Manual maximum retry: `build/large_world_terrain_commit_profile 5` (or the corresponding Windows executable).

## Mutual topology diagnostic

`tests/mutual_topology_probe.cpp` enumerates bounded single-horizontal-stage candidates from the existing dual-project starting checkpoint, then inspects an unmodified trajectory using separate in-memory diagnostic copies. No eligible one-stage candidates were found at the starting snapshot. On the actual trajectory: 45 dual-active ticks, two ticks both commit-ready, 16 secondary guard deferrals, zero primary guard deferrals and zero mutual-ready deferrals. Both kits install by tick 675. The guard checks use an independent bounded budget and are not a proof of all scheduler interleavings. No mutual deadlock was reproduced, and no arbitration or unsafe bypass was introduced. Reproduce with `clang++ -std=c++17 -O1 -DNDEBUG -DDF_BUILD -Iinclude tests/mutual_topology_probe.cpp -o mutual_topology_probe` and `./mutual_topology_probe validation/stage456/fixtures/topology_control.expected`.

## Release qualification

Fresh optimized shared library, 107 linked native tests (45 + 62), two canonical tests, 109/589 total fresh native passes, zero final failures. The initial grouped build was interrupted; the remaining linked targets were subsequently built and passed. Fresh native consumer: all 284 exports, 100 canonical checkpoint cycles, 20,000 paired and 10,000 continuous ticks. Source audit: 284 signatures, 39 structures, 274 managed fields. Six selected fresh independent replays pass (two liveness and four hazard fixtures) with clean receipts. Previous 433 assertion passes and 432 clean receipts are retained as historical evidence from the prior binary, not credited to the new binary. The isolated `closure_full_queue` retry timed out before emitting output. The updated Windows auditor passes 14/14 synthetic cases; neither Windows nor licensed Unity executed. Test inventory and freeze pins updated. No ABI, feature, envelope, journal or fixture-count change.

## Remaining closure gates

Reproduce genuine mutually blocked commit-ready projects or obtain an explicit scoped acceptance of the conservative policy; no speculative relaxation. Complete actual large-world active-project canonical rollback, maximum-world canonical restoration, full native and fresh replay suites (including clean closure_full_queue receipt), and Windows/MSVC plus Unity qualification. The next increment should focus on native test batching, reproducible conflict fixture and complete active-project resource qualification rather than adding gameplay features.
