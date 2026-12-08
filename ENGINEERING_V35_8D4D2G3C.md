# FortressEngine v0.35.8d.4d.2g.3c — Graph-enabled recovery and dependency caching

Baseline: FortressEngine-0.35.8d.4d.2g.3b.zip. Feature 86; ABI 1; save envelope 63; last journal command 89. No new authoritative persistence fields. Registered CTest suites: 112.

## Production changes

`DFWorld::graph_grounded_reference` retains the previous deterministic horizontal/downward search, with optional dependency collection. `graph_grounded` memoizes up to 256 queries. Cache dependencies are terrain chunk revisions for all examined cells, including empty frontier neighbors. This covers both positive and negative reachability results. A query validates only its recorded revisions and lazily recomputes stale entries. Destruction-marker cardinality changes clear the entire cache because markers may be inserted before terrain revisions change. This relies on the production destroyed-column set being append-only during the world's lifetime; loaded worlds initialize new derived caches. Cache eviction is deterministic (lowest tile key), not LRU. Chunk revisions include non-structural edits, so invalidation is conservative. This is not a reverse-dependency index or localized navigation graph rebuild. Cached results and counters are derived and excluded from save/journal bytes.

`df_get_column_kit_accounting` returns two counts: current completed column construction records and the subset marked destroyed. Each recipe 14 completion represents nominally one masonry kit. These are record-based kit equivalents, not a lifetime material mass ledger, not recoverable debris, and not a link to specific consumed kit UIDs. The API rejects disabled graph support, null arguments and aliased outputs. Additive C ABI declaration and Unity P/Invoke/wrapper included, feature gate 86. Native ABI remains 1. Unity compilation not executed.

## Executed qualification

CMake Release `-O1 -DNDEBUG`, Linux. Build directory outside source archive: /tmp/graphcachebuild.

`structural_graph_cache_tests` (test 111), final four branches:
- 32x32x8 world: repeated queries, unaffected-chunk hit, negative cache result invalidated by construction across a chunk boundary, removal invalidates new positive result, eight support removal/restoration cycles and 7,744 cached/reference comparisons. Cache size bounded, query-only state serialization unchanged, ownership audit, checkpoint restoration and journal replay. 1,384 hits; 6,486 misses; 517 stale-entry invalidations. These counters describe the test workload, not measured production speedup.
- Dry and wet physical column/platform failure, worker and original item falling, malformed envelope 63 with valid checksum rejected, checkpoint/replay, 132 ticks each. Both include nominal column kit accounting before/after failure and after load.
- Actual graph-induced industrial interruption: physical column and platform constructed, held secondary input on platform, final anchors removed, original held item falls into public-command floodwater, drainage and adjacent staircase access restored via public commands. Original three industrial inputs consumed, exactly one output kit produced, seven water units added and drained, accounting and audit passed, checkpoint/replay, 148 ticks.

`structural_graph_recovery_tests` (test 112): existing hydrology scenarios compiled with `DF_TEST_SUPPORT_GRAPH`, activating foundation and graph support before hydrology. Actual public-command falling rescuer replacement (20 ticks), flooded rescuer replacement (20), two simultaneous actual burials with repeated rescue interruption (12), two concurrent industrial transactions consume original six inputs and produce two kits (141). These tests establish graph-enabled recovery, not graph-induced burial. The graph-induced industrial case separately establishes causal column/platform failure and resumed production.

`validation/ctest-graphcache-all-final.txt`: 16/16 selected suites passed, total CTest time 3.03 s, including all 14 previous selected suites. `validation/graphcache-native-exports.txt`: native shared library compiled and loaded, ABI 1, feature 86, accounting export present. An initial combined build timed out during structural_foundation_tests; separate retry succeeded. Logs retained.

## Remaining qualification

- Actual geological burial caused by graph-induced column destruction, followed by emergency rescue, remains untested. Graph-enabled emergency rescue and graph-induced industrial recovery pass separately.
- Column material record accounting is partial, not physical mass conservation. Recoverable debris and original kit identity provenance are not implemented. Existing destroyed targets and reconstruction semantics are unchanged.
- Cache invalidation is localized at chunk dependency level on demand; no reverse index, no localized worker navigation invalidation, no full surface-component cache, and no measured reference-versus-cache performance speedup. The reference comparison validates caching against the original solver, not an independent mechanical model. No multithreaded access qualification.
- Generalized structural support is connectivity-only, not a mechanical solver. Span limits and load capacity are not implemented.
- Full 112-suite execution, Windows compilation, Unity runtime and cross-version replay equivalence have not been qualified.

Qualification: GRAPH_CACHE_AND_GRAPH_INDUCED_INDUSTRIAL_RECOVERY_TARGETED_VALIDATED — PARTIAL_RESCUE_CAUSALITY_AND_MATERIAL_ACCOUNTING.

## Reproduction

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DBUILD_TESTING=ON
cmake --build build --target FortressEngine structural_graph_cache_tests structural_graph_recovery_tests
ctest --test-dir build -R '^structural_graph_(cache|recovery)_tests$' --output-on-failure
```

Build other compatibility targets separately if necessary. See final CTest log for the selected suite names.
