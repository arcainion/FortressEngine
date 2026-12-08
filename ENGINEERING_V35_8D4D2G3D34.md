# FortressEngine 0.35.8d.4d.2g.3d.34 — Excavation safety dependencies and repeated structural recovery

Baseline: FortressEngine-0.35.8d.4d.2g.3d.33.zip, native feature 120. Candidate feature 121; C ABI 1, save envelope 82 and journal command 108 unchanged. The existing unarchived stage334 working tree was recovered, compared against a fresh extraction of the baseline, and extended with an independent differential regression. All final selected tests and native replay comparisons were rerun.

## Production changes

- `access_barrier_terrain` separates terrain-only checks from dynamic occupancy, ownership, item and construction registries. Only the former are cached, under existing dynamic-access activation. Both positive and negative terrain certificates record every chunk consulted, including vertical support chains and cross-chunk neighbors.
- `accessSafetyDependents` maps chunks to dependent barrier certificates; mutation revision checks invalidate affected certificates. Destruction-marker count changes conservatively clear the cache (the production marker set is append-only). Cache limit is 1,024 entries; at capacity, clear and rebuild. Allocation failure discards derived data and falls back to uncached terrain validation.
- All live barrier checks remain authoritative. No cache state is serialized. Checkpoint restoration starts with a cold cache. No new public API or format changes.

## Targeted qualification

`structural_access_safety_tests` checks 200 warm hits without additional builds; remote water edits preserve both certificates, cross-chunk deep foundation excavation invalidates one, repair restores it, overhead water toggles the negative certificate, and dynamic worker occupancy/items block a previously positive terrain certificate without requiring terrain re-evaluation. Final counters: 6 builds, 212 hits, 4 invalidations, 28 dependency chunk checks. Capacity scenario: 1,296 queries, 1,024 evicted, 272 remaining, unchanged canonical bytes.

Independent differential scenario freezes the original feature-120 safety predicate in the test and compares it to the cache-enabled predicate after 100 public water, foundation and barrier edits at 25 probe locations. 2,525 matched comparisons (500 positive, 2,025 negative), 2,181 hits, 344 builds, 319 invalidations, plus 250 comparisons after ten checkpoint restorations. No mismatch. These are operation counts, not whole-engine timing evidence.

## Integrated disaster tests

Single collapse: 512 workers; initial active excavation, eight held industrial inputs and active construction hauling at tick 84. Actual completed staircase foundation removed; its original kit falls into flooded landing and buries excavator. Distinct replacement, two rescued, four walls and four three-input production orders complete by tick 249. Twelve original industrial inputs consumed, three water units conserved, all workers alive.

Repeated collapse: 512 workers; two provenance-tracked staircases constructed, controlled initial worker locations captured in a valid checkpoint. First active excavator worker 3 interrupted at tick 191 after foundation failure; worker 2 reached the second staircase and had excavation progress at tick 192. Second public foundation removal collapses that structure at tick 193 and buries worker 2. A worker distinct from both takes over rescue of original victim. Three victims recovered; four walls and four industrial orders complete by tick 369. All 512 alive, all 12 industrial inputs consumed, both staircase kits retain original UIDs, six units of water conserved. Active post-collapse checkpoint restoration and continuation, ownership audits and journal replay pass. The construction and industrial transactions are concurrently active; the test does not establish that either was directly interrupted by the two collapses. Public commands initiate the collapse and flooding; rescue and production then proceed autonomously.

## Final evidence

GCC 14.2, Ninja, Release -O1 -DNDEBUG. `stage334-ctest-reverified.log`: 11/11 selected tests, 25.24 s, 161 total registered. Six previous dynamic-access and five new safety tests. `stage334-native-reverified.log`: 59 unique journals exactly match expected checkpoints on actual feature-120 and feature-121 native libraries; two additional historical extended-hydraulic comparisons and the active three-structure checkpoint pass. `stage334-{previous,native}-exports.txt`: identical 166 native df_ symbols. Initial repeated-fixture compilation failed on mixed integer types in swap, corrected before final build; log retained. Derived cache only; no new journal or envelope rejection format required.

## Remaining qualification

Fair reconsideration of saturated worker-candidate groups, full route-level reverse dependencies, actual simultaneous interruption of construction/industry/access, vertical tunnelling, hydraulic pressure model, fracture, fully incremental workshop ordinals, 150 unexecuted CTest entries, Windows/MSVC and Unity build/runtime remain open. Certificate invalidation still scans tracked dependency chunk keys on terrain mutations; dynamic occupancy and registry checks are live and not cached. No general wall-clock speedup is established. Source package, not prebuilt Windows binaries.
