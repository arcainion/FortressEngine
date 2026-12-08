# v0.35.8d.4d.2g.3d.4 — Foundation certificates and remote navigation/rescue invalidation

Baseline: FortressEngine-0.35.8d.4d.2g.3d.3.zip. Native feature 91, ABI 1, save envelope 65 and last journal command 91 unchanged. No API additions or serialization layout changes. The cumulative source, Unity bindings and prior validation records are retained.

## Production modifications

- On a cache miss, `graph_grounded` first tries a continuous downward solid path to z=0, excluding destroyed columns. A successful path is a constructive proof; only chunks containing that path enter the cache dependency certificate. When the path is interrupted the unchanged generalized reference traversal supplies the result and complete examined frontier dependencies. The existing 256-entry cap, revision checks and destruction-marker invalidation remain intact.
- In graph mode, topology edits also invalidate rescue frontiers whose discovered nodes intersect the affected upper walking neighborhood. Newly destroyed remote surfaces invalidate their own rescue neighborhoods, not only that of the original terrain edit. Unrelated adaptive rescue frontiers remain eligible for retention. All routes still receive the prior conservative invalidation; no reverse dependency index introduced.

## Executed evidence

Linux CMake Release with `-O1 -DNDEBUG`, separate target build commands, shared library loaded using ctypes (ABI 1, feature 91 and representative exports). All 18 previously selected tests rebuilt and passed; CTest runtime 5.07 s. See `validation/ctest-debris4-all.txt` and `validation/debris4-native-exports.txt`.

`structural_graph_cache_tests` adds two cases:

1. Public construction of three physical floors x=15,16,17 across a chunk boundary, public excavation of underlying anchors, final anchor loss, three destruction records, two chunks rebuilt, three original kit UIDs released, audit and byte-identical save/load/replay. The incremental and fresh full-rebuild navigation partitions match via bijection of component IDs for every walkable cell (equivalent to comparison of all cell pairs). Synthetic in-memory adaptive rescue frontiers, one at x=17 beyond the direct edit neighborhood and one unrelated, confirm affected invalidation and unrelated retention. Synthetic flags and frontiers are cleared before the subsequent step/checkpoint; this is a targeted cache fixture, not evidence of an assigned rescuer or a causal rescue outcome.
2. A 32x32x32 seeded terrain benchmark with 256 distinct cold-cache queries on a continuous solid layer. Reference 166742 us; optimized 124 us (~1345x on this workload). All 256 positive results checked and each cache certificate spans one chunk. The reference has no cache; both passes run in the same process; this is a synthetic query benchmark and not a simulation throughput claim. Existing graph fallback, negative cache, invalidation, dry/wet collapse and flooded industrial recovery tests pass. Detailed output `validation/run-debris4-cache.txt`.

## Remaining work and qualifications

Actual debris-induced impact/burial and autonomous rescue under graph failure are not implemented or qualified. Wall/staircase provenance, bridge-specific reuse, mechanical loading/fracture, reverse dependency indexing, representative populated-world performance, and full 114-suite regression remain outstanding. No Windows/MSVC or Unity build was performed. Old envelope layout is unchanged, but historical journals containing now-corrected stale rescue states have not been exhaustively checked for identical outcomes across engine versions; same-version replay tested. Release warnings are preserved in build logs. No claim of whole-engine release qualification. Version allocation .3d.4 is an engineering choice for this increment.
