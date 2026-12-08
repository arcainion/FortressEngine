# FortressEngine 0.35.8d.4d.2g.3d.38 — compact emergency frontier storage and admission

Baseline: complete 0.35.8d.4d.2g.3d.37 source. Native feature 125 (was 124), ABI 1, save envelope 84, latest journal command 110; no API or save-format change.

## Production changes

- Compact `AccessNode` to eight bytes (32-bit tile, signed 16-bit parent, 8-bit depth and wall count). The persistent search has at most 724 states; the bounded alternative search is also far below the signed parent limit. Static assertions enforce persistent node and route field bounds. The canonical insertion order is unchanged.
- Replace persistent frontier's `std::set<pair<int,unsigned>>` with a local geometry-indexed visited bitmap. Four wall-count planes of twelve 32-bit words each cover the entire radius-nine geometry. Explicit geometry bit validation guards the search boundary. The bitmap allocates 192 bytes of word storage when used and releases it upon durable frontier exhaustion. Occupancy counts, heap order and canonical parent selection are unchanged. No serialized bitmap is trusted; loading reconstructs it from canonical geometry and expansions as before.
- Replace durable admission's per-worker tree map and redundant attempted-worker set with a sorted contiguous candidate vector. Candidate origins are unique by tile and each worker belongs to exactly one spatial group, so the vector contains each candidate worker once and sorting reproduces ascending-ID traversal and cursor wrap. Existing 128-attempt and 4,096-probe limits are retained. This removes tree-node allocations, not all candidate examination costs.

## Independent qualification

`structural_frontier_bitmap_differential_tests` compares every priority-queue top, node insertion order, parent, depth, wall count, visited count and membership against a tree-set reference in 80 deterministic geometry masks across interior, corner and edge locations. 11,973 expansions match; peak 572 nodes. See `validation/stage338-bitmap-differential.log`.

The 36-victim durable saturation scenario measures 32 simultaneous frontiers and 1,664 nodes at the 4,096-probe boundary. Logical node record bytes: 13,312 versus 26,624 at the previous record size. Actual new vector node capacity: 16,384 bytes; visited bitmap word capacity: 6,144 bytes. These are component payload measurements, not process RSS, allocator overhead or complete frontier memory. On tick 2 all 32 frontiers resume at 4,093 probes; deferred reachable victim 36 is rescued at tick 13. The other 35 are deliberately inaccessible. Exhausted and reset admission controls also pass. See `validation/stage338-storage-stress.log`.

## Build and regression gate

GCC 14.2, Ninja, native Release `-O1 -DNDEBUG`. Native and three selected executable targets compiled separately. Final CTest: 14/14 of 174 registered tests passed (12.24 + 15.03 = 27.27 seconds in two batches). This includes the new bitmap reference test, three previous frontier tests (compaction, safety boundary, actual 512-worker triple interruption), six dynamic-access tests and four durable-access tests (exhausted, reset, events, saturation). Triple interruption requalifies six rescued victims, all 512 workers alive, four industrial orders, twelve walls including follow-on work, all 24 physical records accounted for, 9 water units conserved, final tick 790. Controlled pre-disaster hauler positions remain part of that historical fixture. No new natural-placement scenario is claimed.

Baseline feature 124 library compiled directly from the original source with equivalent native build options. Actual feature 125 shared library preserves all 168 df_ exports. `stage338-native-compare.py` verifies 71 unique historical journals byte-identically against both libraries and expected bytes, including a newly rerun copy of the triple interruption fixture. Both extended hydraulic comparisons and historical active three-structure checkpoint restoration pass. No new unique journal format/fixture is required by the derived-state optimization.

Five paired native replay trials including save and ownership audit, median milliseconds (feature 124 -> 125): frontier compaction 60.058 -> 58.562; durable saturation 141.330 -> 138.685; triple interruption 401.745 -> 402.123. Raw trial values retained. Differences are small; no universal runtime speedup established.

## Remaining limitations and decisions

Immediate route cancellation inside public mutation commands would change authoritative scheduling behavior; this release deliberately preserves boundary semantics and requalifies the existing active-route safety boundary. No new global eviction/admission cap, vertical tunnelling, natural simultaneous production pickup alignment, pressure-gradient hydraulic model or mass-conserving fracture is implemented. Compact storage improves global aggregate memory costs but does not bound total RSS; no maximum-population RSS measurement was performed. Complete native suite, Windows/MSVC and Unity integration remain unqualified. The 160 other registered tests were not executed for this release. Initial compile emitted a narrowing warning from compact depth arithmetic; explicit unsigned conversion corrected it before final native/test rebuild. An initial attempt to use streaming compilation was rejected by the environment; all actual compilation used separate non-streaming commands. Source package, not compiled deployment binaries.

Next priorities: opt-in immediate mutation-triggered cancellation with journal/save compatibility; bounded global frontier eviction retaining fairness; vertical access planning and structural dependencies; fully naturally aligned multi-subsystem interruption; broader native and Windows/Unity gates.
