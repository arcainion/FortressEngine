# FortressEngine 0.35.8d.4d.2g.3d.37

Baseline: FortressEngine-0.35.8d.4d.2g.3d.36.zip. Native feature 124, ABI 1, envelope 84, journal command 110. No new public exports or managed bindings.

## Production changes

- `src/engine.cpp`: durable-mode frontier geometry masks now reuse the existing chunk mutation revision metadata. The conservative rectangle encloses every tile of the same-level search diamond. A cold restored frontier always compares current geometry before reuse. Local water edits can force recomputation without restarting; solid geometry changes retain the existing reset semantics.
- Incrementally index the earliest canonical settled candidate node per approach tile using a fixed bitmask and ordered list. Reconsideration still checks live workers, live terrain, ownership and route safety, and uses the same worker-identity ordering. Only newly settled nodes need indexing.
- Exhausted durable frontiers release the visited set and empty heap backing storage. Canonical nodes, parents and admission cursors remain available. Loading an exhausted envelope 84 frontier also compacts its obsolete generation state. This is memory reclamation, not a lower global frontier cap or measured total-memory bound.
- No serialized derived fields. Existing activation prerequisites remain unchanged.

## Qualification

`tests/structural_frontier_compaction.cpp`, three new registered tests:

1. Compaction/local geometry: 304 exhausted nodes and visited entries released; 176 unique approaches; one initial indexing pass, no warm index rebuild. 11 mask hits, 3 builds, 12 chunk revision examinations. Distant mutation preserves mask, local water edit does not reset, local solid edit resets. Cold restored frontier compacts and reproduces subsequent bytes. Completes tick 14.
2. Active route safety at next scheduling boundary: two active routes, public unsafe overhead mutation, affected route rejected without excavating barrier, independent route advances, both victims recover at tick 35. Checkpoint and journal exact. This is not immediate cancellation within a public mutation call.
3. Triple subsystem interruption: three actual constructed staircases, actual construction/industrial hauling and emergency excavation reservations. Controlled pre-disaster checkpoint positions two already carrying workers and matching original carried items on completed staircases; the access worker was positioned before emergency admission. No fabricated orders/reservations. Public foundation failure and flooding at all three sites, same tick interval. Tick 331 actual active assignments, tick 332 six victims (one original plus three targeted and two incidental). Held industrial inputs released, construction reservation released, different access worker replaces interrupted worker. All six recovered, four industrial orders and four initial walls complete tick 629; eight additional walls consume all remaining masonry by tick 790, including interrupted construction UID 12. All 512 alive; 12 original industrial inputs consumed, 12 completed walls, 24 item records accounted for, nine water units conserved. No replacement supplies. Active disaster checkpoint and replay exact. Initial unsuccessful alignment and overly narrow four-victim assertion logs retained.

GCC 14.2, Release -O1 -DNDEBUG. Selected test batches: new 3/3 (12.76 s); durable 5/5 (11.54 s); dynamic and safety 11/11 (26.34 s); industrial/clearance 2/2 (13.88 s). Total 21/21, 64.52 s combined. 173 registered, 152 not executed in this release. Windows/MSVC and Unity execution not performed.

Actual feature-123 versus feature-124 native libraries: 71 unique journal fixtures match expected bytes in both (68 historical, three new); two additional extended hydraulic activation comparisons match; active three-structure checkpoint restores identically. All 168 `df_` exported symbols unchanged. Five paired median native replay timings including audit and save: compaction 64.992 -> 66.517 ms (+2.35%); durable saturation 162.159 -> 149.725 ms (-7.67%); triple interruption 434.751 -> 429.356 ms (-1.24%). Small workloads and run variance prevent a general performance claim.

Evidence: `validation/stage337-*`, including native comparison and benchmark scripts, three fixture triples, compiler logs, CTest logs and initial failed assertions. Build using `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'`; then build targeted test executables separately and run corresponding CTest entries. The native comparison script takes feature-123 and feature-124 shared library paths.

## Remaining work

Immediate route cancellation at public mutation boundaries (would change simulation behavior), fully natural simultaneous pickup alignment without controlled initial positions, stronger global memory bounds and measured allocation peaks, vertical excavation, hydraulic pressure-gradient model, mass-conserving fracture, broader native release gate and Windows/Unity qualification. This is targeted native qualification, not a full production release gate.
