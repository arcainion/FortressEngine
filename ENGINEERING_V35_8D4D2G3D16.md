# v0.35.8d.4d.2g.3d.16 — Component readiness, nutrition and mixed disaster recovery

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.15.zip`, feature 102. Candidate: feature 103, ABI 1, envelope 74, journal activation command 100. Native C++17 GCC 14.2, Release `-O1 -DNDEBUG`.

## Production changes

- `df_enable_component_readiness_scheduling` is opt-in at tick zero, requires scalable workshop scheduling and structural nutrition reservations, and is idempotent. Unity declaration and managed method added. Envelope 74 wraps envelope 73 with strict length, version, prerequisites and checksum checks. Command 100 replays only with zero arguments. Old mode remains unchanged.
- Derive component groups of free workshop ordinals from the per-tick pending snapshot. Preserve cyclic order over original pending ordinals, then filter by navigation root. Update warm groups on reservation/release and order completion; rebuild upon connectivity or snapshot changes. Authoritative quantity, clearance, terrain, support, order and ownership checks remain. No derived groups serialized.
- Remote structural nutrition discovers all reachable provisions using the existing component material index, excluding disconnected pools; nearest reachable candidate by Manhattan distance with deterministic rotating slot order for ties. Drink/meal/raw-food priority, exclusive reservations, route budget, consumption and interruption logic remain. This removes the global 32-entry probe cap only in the new mode; safe-route failure can still release a reservation.
- Incrementally insert ordinary free stockpile destinations in a warm clean-connectivity group. Material relocation updates the derived old/new component membership without removing the authoritative availability entry. Dirty connectivity and allocation failures conservatively invalidate caches.

## Executable evidence

See `validation/stage316-new-test.txt`, `stage316-ctest.txt`, `stage316-cross-version.txt`, `stage316-abi.txt` and build logs. `structural_component_readiness.cpp` contains all new assertions, including release-independent CHECK macros.

| Fixture | Verified result |
|---|---|
| Nutrition adversarial pool | Legacy control has no reservation at tick 1; new mode reserves two different reachable drinks at tick 1; four original food/drink items consumed at tick 8, 192 inaccessible items preserved. Six indexed candidate visits total. Active reservation restore and replay match. |
| Component workshops | 24 disconnected and one local workshop; 32 repeated queries without extra group-build visits, reservation removal, split/merge, original input consumed at tick 32; checkpoint and journal replay pass. |
| Stockpile insertion | 24 incremental public designations; no extra destination-pool scans. |
| Material relocation | Two direct internal movements within a warm component, original slot unchanged, no extra material-pool scans; move back to initial tile before checkpoint/replay. Does not represent a public-command movement or cross-component gravity benchmark. |
| 512-worker mixed disaster | 32 wall orders and 16 three-input industrial orders. At tick 42 an active hauling worker with two held inputs was selected after all original wall kits were reserved or embedded. Public supply of falling masonry triggered burial on next tick. Interrupted reservation and held inputs released, autonomous rescue assigned and successful. All 512 workers alive, all 48 orders complete at tick 183; all 32 original wall kit UIDs embedded, all 48 original industrial input UIDs consumed, 16 new outputs, supplied debris UID preserved. Active disaster checkpoint continuation, periodic ownership audits, replay and final bytes pass. This is falling publicly supplied masonry, NOT actual failure of a second construction. |
| Blocked-workshop comparison | 128 workers / 128 pending workshops, 127 disconnected, no materials, 20 ticks. Feature-103 legacy vs enabled mode: 65,536 vs 512 candidate visits, plus 2,560 group-build visits in new mode (registry snapshot visits excluded). Inner authoritative checkpoint bytes match. Single-run simulation+audit timings 6.34408 vs 2.11622 ms; not a general speedup or a statistically robust benchmark. |
| Envelope 74 | Malformed inner length and nested version rejected with valid recomputed outer checksums. |
| Native compatibility | Six feature-102 vs feature-103 historical journal replays match expected bytes in three trials per version. Old mode retained. 157/157 prior df_* symbols retained, one addition. |

Initial large-disaster fixture failed to find an eligible carried-input worker after waiting for all walls to finish. Revised fixture uses nonlocal inputs and selects a worker once wall kits are reserved or embedded. Failed fixture output preserved separately. Initial worker placement and hunger values in adversarial fixtures are controlled directly before checkpoint creation. No synthetic burial injection in mixed-disaster fixture.

CTest: 4/4 freshly built suites passed, 5.14 seconds: component readiness, nutrition reservations, ready workshops, debris disaster. 126 registered suites, full suite not run. Native library rebuilt and loaded through C ABI. Windows/MSVC and Unity runtime were not tested.

## Remaining limitations

Pending snapshot and component groups are rebuilt each queried tick; this is not a fully persistent readiness/blocked-order index. Material quantities and construction feasibility are still checked per candidate. Movement is isolated internal same-component qualification; no dedicated cross-component movement test. Nutrition checks all accessible items and may be expensive for huge accessible pools; route-budget starvation and longer-horizon nutrition performance remain open. The paired timing covers only one blocked workload; historical replay timing varies and is not a new-mode comparison. Simultaneous multi-victim structural collapse in a populated world, actual released-construction debris interrupting active industry, underwater burial, structural worklist optimization, full native and Unity release gates remain open.
