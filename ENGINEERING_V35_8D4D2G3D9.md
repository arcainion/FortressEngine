# v0.35.8d.4d.2g.3d.9 — Live structural dependency certificates and integrated construction-debris recovery

Baseline: FortressEngine-0.35.8d.4d.2g.3d.8.zip. Native feature 96; ABI 1; maximum save envelope 69; latest journal command 95. Linux GCC 14.2 Release `-O1 -DNDEBUG`. No Windows/MSVC or Unity build executed.

## Production changes

- The existing foundation support search can now return its dependency chunks on both cache hits and misses. Surface anchor/adjacency searches and staircase support-chain checks also collect dependencies. Positive live-structure certificates record the recipe and the revisions of the supporting chunks; they are maintained separately from the bounded foundation-query cache.
- The new reverse lookup maps dependency chunks to live structure certificates for walls, columns, floors, platforms, bridges and directional staircases. Terrain/topology edits invalidate affected certificates, and destruction markers explicitly invalidate certificates even before a terrain revision changes. Revision checks also guard changes outside the eager invalidation path. Failed support is never cached. Existing destruction phases and ledger iteration order are retained; unaffected positive support queries can skip graph and vertical-chain traversal.
- The optimization is active under existing staircase support mode; no new activation command, serialized fields, native ABI structures or Unity bindings are necessary. Certificates and their counters are derived state, absent from checkpoints. The initial cache is empty after restore. Existing legacy support rules are unchanged when staircase support is disabled.

## Executed qualification

`structural_dependency_propagation_tests` comprises five public-command scenarios:

1. 32x16x8, three workers, four completed structures (wall, stair, floor, column). Excavation below the stair requires one fresh support evaluation and three certificate hits. One reverse entry visited; all three unrelated structures remain live. Warm and cold restored checkpoints match, reverse index membership audited in both directions, original staircase UID released, full journal replay passed.
2. 16x16x30, two workers, upward/downward physical stairs at z=15 and z=16 across the vertical chunk boundary. Remove z=14 support: both stairs collapse, their directional navigation edge disappears, both original kits land at z=14. Checkpoint/ownership audit and journal replay passed.
3. Actual constructed stair collapse onto a hauling worker, autonomous burial/rescue, original masonry and cargo recovered to stockpiles, exact original kit reused in a new physical stair without new supply; 79 ticks to completion. Audit on each tick, checkpoint and replay passed.
4. Actual constructed elevated wall loses its lateral support above a hauling worker, releases its original kit, buries worker; autonomous rescue, original items returned to stockpiles, exact wall kit reused in new wall without replacement supply; 77 ticks to completion. Audit on each tick, checkpoint and replay passed.
5. Three adjacent physical floors spanning horizontal chunks depend on a final foundation anchor, with an unrelated physical bridge. Removing the anchor destroys all three floors and releases each original kit; bridge remains live. Warm/cold checkpoint equivalence, reverse dependency membership and journal replay passed.

Freshly compiled and executed seven CTest suites: structural_dependency_propagation_tests, structural_stair_support_tests, structural_graph_cache_tests, structural_built_provenance_tests, structural_debris_disaster_tests, structural_emergency_gravity_tests, structural_graph_recovery_tests. All passed; 119 registered suites, 112 not run this increment. Native shared library dynamically loaded and ABI/feature version and nine representative symbols checked. Current raw evidence: validation/fe39-*.txt. Earlier qualification logs are retained as historical evidence only.

## Limitations / next actions

The reverse index now covers positive certificates for live structures, not an explicit graph of every structural edge. Ledger scans still occur and chunk revision validation is still required; no end-to-end throughput improvement or large-population benchmark is claimed. The four-structure fixture skips 3/4 support recomputations, not 3/4 total work. Further engineering should replace ledger scans with a deterministic candidate worklist, qualify large populated worlds and mixed structural failure chains, and compare against the existing ordered full scan. Underwater debris burial and mass-conserving mechanical fracture remain outstanding. Windows/MSVC, Unity, and exhaustive historical journal equivalence are unqualified. Version 96 and reuse of existing staircase support mode are implementation choices. The source package includes all prior baseline paths and new evidence, not native platform binaries.
