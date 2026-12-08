# FortressEngine v0.35.8d.4d.2g.3d.47 — bounded offset-stair emergency access and recovery

Cumulative baseline: v0.35.8d.4d.2g.3d.46 (feature 133). Native feature 134; ABI 1; opt-in save envelope 93; journal activation 119; 208 registered CTest entries. Status: TARGETED_VALIDATED and selected COMPATIBILITY_VALIDATED, not FULLY_QUALIFIED.

## Production implementation

- `df_enable_mixed_level_access` is a tick-zero, idempotent opt-in requiring stacked access. The prior feature-132 and feature-133 modes remain unchanged. Added C header, C# P/Invoke, and guarded managed wrapper.
- The durable victim-level geometry frontier supplies candidate endpoints. In mixed mode, eligible nearby workers are considered in rotating durable worker-ID order. Deterministic breadth-first prefix discovery follows dry, walkable, structurally safe directed stair edges toward the victim level and up to two horizontal open steps above or below that level. Each remaining route uses the existing eight-step limit, up to three monotonic vertical edges and at most three victim-level excavation barriers. Intermediate excavation and vertical detours are excluded. Prefix discovery avoids live route reservations; every admitted route is revalidated by the authoritative geometry, dynamic safety, ownership and survival checks. Each movement consumes a simulation tick. Candidate prefixes can feed the existing safety-filtered alternative excavation search.
- Each attempted prefix neighbor is charged to the existing 4,096 counted discovery-operation ceiling, with up to 256 prefix probes per worker and 128 worker attempts per victim per tick. Existing alternative search probes share the global ceiling. Spatial candidate group scanning, sorting, dynamic safety checks and worker-wake footprint scanning are not charged as individual probes; this is not a wall-clock CPU bound. Prefix queues are temporary and recomputed, not persisted across ticks; deterministic worker cursor and victim frontier remain persistent. The first canonical prefix to a tile is retained; unrestricted alternate-prefix completeness is not guaranteed.
- Mixed-mode worker arrival wake uses a conservative distance footprint rather than requiring a straight stair column. Actual wake-to-recovery after natural cooldown is not independently tested in feature 134. Public edits and internal safety boundaries still cancel invalid routes; delayed stair repair and immediate public flood/drain recovery are qualified below.
- Envelope 93 uses the same record layout as envelope 92 (cross-level reservations over nested envelope 91), but enables the mixed geometry validator before loading those records. Existing same-level reservations use the legacy parser. Mixed geometry is not accepted under envelope 92. New activation journal command 119 requires zero payload. No existing ABI signature or legacy save layout changes.

## Executable qualification

GCC 14.2.0 / Ninja, Release `-O1 -DNDEBUG`; separately compiled actual native shared library and three selected source-included regression executables. Compiler warnings are present in the retained native build log; no compile or link failure in final build.

| Scenario | Observed result |
| --- | --- |
| Offset staircase ascent | PASS, recovery tick 15, two vertical moves and intermediate horizontal step |
| Offset staircase descent | PASS, recovery tick 15, two vertical moves and intermediate horizontal step |
| Stair removal, two intervening ticks, public repair | PASS, recovery tick 17 |
| Public flood cancellation and immediate explicit drain | PASS, recovery tick 15 |
| 1,000 workers, eight simultaneous emergencies | PASS, all eight active route slots used, eight recoveries tick 15, sixteen vertical moves, all 1,000 workers alive, eight original kit UIDs preserved, peak 1,200 counted discovery operations |

All new scenarios used public burial-triggering structural impacts, actual ticks and controlled initial worker positions, and checked logistics ownership, checkpoint byte equality and deterministic journal replay. The four two-worker cases also rejected malformed mixed route geometry under envelope 92, invalid route tile with recomputed checksum and malformed activation. The 1,000-worker test has eight simultaneous emergency assignments, not 1,000; it reaches the configured eight-route cap, not 64-frontier eviction saturation. The flood case drains at the same tick as addition, so delayed drainage and prolonged flood exposure are still open. Stairs are primitive public stair placements, not newly physically constructed multilevel directional structures.

Nine selected previous vertical/stacked CTest entries passed (5 vertical, 4 stacked). Total selected CTest: 14/14 passed, 208 registered. Actual shared-library replay: 18/18 byte-identical against retained expected checkpoints (7 feature-132 vertical, 5 feature-133 stacked, 6 feature-134 mixed). Includes the retained 790-tick triple-disaster journal. The shared library exports all 176 baseline `df_` symbols plus the new activation (177 total); ABI 1 verified. Historical bytes are retained evidence, not a freshly rebuilt baseline binary. No full 208-test execution, full historical corpus, MSVC, or Unity runtime consumer qualification was performed.

Evidence: `validation/stage347-configure.log`, `stage347-native-build.log`, `stage347-test-build*.log`, `stage347-stacked-build.log`, `stage347-vertical-build.log`, `stage347-ctest-new.log`, `stage347-ctest-stacked.log`, `stage347-ctest-vertical.log`, `stage347-native-replay.py`, `stage347-native-replay.log`, `stage347-fixtures/`, `stage347-exports.txt`.

## Remaining engineering targets

1. Actual stacked/mixed-level cooldown eviction, ordinary worker arrival wake, renewed admission and victim recovery in a single replayable scenario. Delayed flood drainage, replacement rescuer after failure, and independently qualified physical multilevel directional staircase construction.
2. Generalized mixed-level search with persistent bounded prefix frontiers, multiple alternative prefixes, precise dependency invalidation and fair resumption under global budget exhaustion; safe vertical excavation remains a separate design target.
3. More than eight simultaneous emergencies (queue contention), 64-frontier saturation, timing/memory profiling and combined infrastructure/industrial disasters under the new mode.
4. Complete cumulative regression and historical journal corpus; Windows/MSVC DLL and Unity runtime consumer. Structural bridge/load, construction lifecycle, agriculture and economy roadmap gaps remain.
