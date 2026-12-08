# FortressEngine v0.35.8d.4d.2g.3d.46 — persistent stacked staircase emergency access

Cumulative baseline: v0.35.8d.4d.2g.3d.45 (feature 132). Candidate native feature 133; ABI 1; opt-in save envelope 92; journal command 118; 203 registered CTest entries. Qualification status: TARGETED_VALIDATED and selected COMPATIBILITY_VALIDATED, not FULLY_QUALIFIED.

## Production changes

- `df_enable_stacked_access` enables a bounded straight staircase column of up to three directed vertical transitions, followed by the existing victim-level excavation route. Requires feature 132 vertical access and tick-zero activation; idempotent. Unity native and managed declarations added. The eight-step total route limit, existing wall limit and survival calculation remain. No vertical excavation or arbitrary mixed-level search graph is introduced.
- Each vertical step consumes one actual simulation tick. Remaining cross-level route is a real authoritative reservation, not a teleport or a derived search cache. Each stair pair must be dry, open, walkable and directionally connected; revalidated before movement and at public/internal safety boundaries. Stair removal or flooding cancels unsafe reservations; repair permits rediscovery. Existing ownership release and route-conflict mechanisms remain.
- Candidate discovery traverses up to three staircase edges at each indexed victim-level origin, preserving durable worker-ID ordering; alternative safety-filtered search shares the same vertical prefix. The previous one-step mode remains available. Discovery's existing 4096 counted operations and 128 candidate-attempt limits remain; stair-prefix probes are not individually charged, and no total-CPU bound is implied.
- Cooldown wake logic now recognizes reachable origins up to three levels away and changed eligible arrivals within the footprint in stacked mode. Conservative upper terrain wake range extends accordingly. These are production changes; stacked-specific cooldown recovery is not independently qualified by this stage.
- Save envelope 92 stores only still-cross-level reservations above envelope 91. The existing envelope 79 continues to store same-level routes. Load validates nested checksum/length, bounded route counts, ordered victim IDs, geometry, live safety and the combined authoritative ownership audit. Active cross-level records are not loaded through the legacy same-level route parser. No legacy save format changed. New journal activation 118 rejects nonzero payload.

## Executable evidence

GCC 14.2.0, Ninja, Release `-O1 -DNDEBUG`; production shared library and both selected regression executables built in separate non-streaming commands. Initial new-test compile error due to nested `main` macro was corrected with explicit guard; initial log retained.

| New test | Result |
|---|---|
| Three-level ascent | PASS; actual burial, one vertical move per tick, recovered tick 15, original kit UID 1 |
| Three-level descent | PASS; recovered tick 15, three vertical moves, original kit UID 1 |
| Mid-route stair removal and repair | PASS; actual public cancellation, re-admission and recovery tick 15 |
| 1,000-worker mixed-level workload | PASS; two actual burials, two opposite three-level approaches, six vertical steps, two recoveries tick 15, all 1,000 workers alive, both original kit UIDs preserved |

All four tests also validate active cross-level checkpoint round trips and tick-by-tick byte equality after restoration, journal replay, logistics audit, malformed envelope records with recomputed checksum, and rejection of malformed activation. Disposable clones demonstrate public water addition cancels the affected route without cancelling unrelated route in the mixed fixture. Flooded recovery after drainage is not independently tested. Controlled pre-disaster starting positions, primitive stairs, and public burial-triggering commands are used; 998 unrelated workers in the 1,000-worker case are not simultaneously performing emergency work. No claim of saturation or performance improvement.

Five previous vertical CTest entries pass (ascent, descent, physical directional stairs, mixed 512, wake). Total selected native CTest entries 9/9, 203 registered. The independent actual shared-library replay script reproduces seven retained feature-132 vertical fixtures (including 790-tick triple disaster) and five new feature-133 fixtures byte-identically, 12/12. Compared against retained expected bytes, not a freshly rebuilt feature-132 binary. The current library retains all 175 prior documented `df_` exports and adds only `df_enable_stacked_access` (176 exports total); ABI 1 checked by native consumer. No Windows/MSVC/Unity runtime test was executed. Full historical replay corpus and full CTest suite not rerun.

Evidence: `validation/stage346-configure.log`, `stage346-native-build.log`, `stage346-stacked-build*.log`, `stage346-vertical-build.log`, `stage346-ctest-new.log`, `stage346-ctest-vertical.log`, `stage346-native-replay.py`, `stage346-native-replay.log`, `stage346-fixtures/`, `stage346-*-exports.txt` and `stage346-exports.txt`.

## Remaining next engineering targets

1. Actual stacked-level cooldown wake followed by successful autonomous rescue; validate real ordinary work movement and subsequent admission.
2. Delayed or flooded multi-step route repair, replacement rescuer, constructed directional multi-level stairs and multi-transition approaches with horizontal steps on intermediate levels; vertical excavation requires additional safe terrain design.
3. Exact evicted-frontier dependencies, bounded accounting for vertical candidate checks and genuine concurrent 1,000-worker rescue load; measure memory and latency.
4. Complete cumulative native suite and all historical journals; Windows/MSVC and licensed Unity consumer smoke test. Retain independent structural and economic roadmap gaps (bridges, loads, lifecycle, concurrent projects, agriculture and economic closure).
