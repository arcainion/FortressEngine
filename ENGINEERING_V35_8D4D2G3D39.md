# FortressEngine v0.35.8d.4d.2g.3d.39

Baseline: v0.35.8d.4d.2g.3d.38 (feature 125). Native feature 126, C ABI 1.

## Production changes

* Compact persistent search settled and candidate-origin ordinals to uint16_t and heap entries to pairs of uint16_t. The existing 724-node limit and maximum weighted cost fit; compile-time assertions enforce bounds and 4-byte heap-entry layout. No serialized record changes for legacy modes. The reference differential uses the previous wide priority queue independently.
* New opt-in `df_enable_immediate_access` requires durable access and tick zero for first activation; idempotent thereafter. Journal command 111, outer save envelope 85 (16-byte wrapper around envelope 84). Header and Unity declaration/managed activation added. Public place-wall, fluid-excavate, set/remove-stairs, add/drain-water operations revalidate up to eight active routes after the mutation, cancelling unsafe ones before returning. The check ignores transient previous-tick rescueWorked and self-conflict but retains geometry, authoritative safety, worker/resource occupancy, and survival deadline checks. Cancelled reservations cannot be resurrected by a same-tick repair. Reassignment takes place at the normal scheduling boundary. Internal simulation mutations retain the existing scheduling-boundary checks. This is a bounded active-route scan, not a new reverse active-route callback index.

## Qualification

GCC 14.2 Release -O1 -DNDEBUG. Separate native and regression compilations. 17/177 CTest entries executed successfully (5 frontier/immediate, 8 dynamic/saturation/triple, 1 immediate triple, 3 durable); successful CTest durations 10.86 + 20.50 + 7.86 + 2.37 = 41.59 seconds. No full-suite, Windows/MSVC or Unity executable qualification.

* Independent bitmap/priority queue reference: 80 cases, 11,973 expansions (previous baseline test, rerun with wide reference queue).
* 36-victim saturation: 32 frontiers, 1,664 nodes, 1,888 settled/origin records and 640 heap records. Previous logical ordinal/heap storage on 64-bit layout 25,344 bytes; current 6,336 bytes (75% smaller). Index vector capacity 4,096 bytes; node capacity 16,384 bytes; visited bitmap capacity 6,144 bytes. This is not total heap or process memory. Tick 1 exactly 4096 charged probes; 32 frontiers resumed at tick 2; reachable victim 36 recovered tick 13; remaining victims deliberately inaccessible.
* Wall mutation immediately cancels one active route, preserves independent route progress; both victims recovered tick 35. Same-tick flood/drain cancels without resurrecting progress. Byte-identical continuation and journal replay. Malformed envelope length/nested tag with recomputed checksum and malformed activation command rejected.
* Existing triple structural interruption passes with immediate mode enabled and disabled: actual three completed stairs collapse tick 332; 6 victims recovered, 4 industrial orders, initial 4 walls complete tick 629; 12 walls complete tick 790, all 24 physical items accounted for, 9 water units conserved, all 512 workers alive. Controlled pre-disaster active hauler positions as in baseline. No new naturally aligned scenario.
* Native libraries feature 125/126: 71 historical cross-version journals exactly reproduce expected bytes; 3 immediate-mode fixtures exact on 126 and rejected on 125. Two extended hydraulic comparisons and historical active three-structure checkpoint restored. All 168 previous df_ exports retained; 1 new export.

## Remaining work

Deterministic global frontier eviction and budget policy, fairness across eviction, maximum-population total memory profiling, immediate cancellation for internal simulation mutations, vertical emergency access planning, natural simultaneous production interruption, broader regression coverage, fully incremental workshop ordinals, hydraulic pressure-gradient modelling and mass-conserving fracture. No whole-engine speedup claimed. Build logs retain inherited compiler warnings. Source package only.
