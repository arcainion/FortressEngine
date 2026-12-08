# FortressEngine 0.35.8d.4d.2g.4.15 — Bounded autonomous clearance-stockpile lifecycle

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 185, ABI 1, 245 exports, checkpoint envelope 134, journal command 167. Enable `df_enable_clearance_lifecycle` after `df_enable_access_reassignment`. Existing modes are unchanged when disabled.

## Production
- Persist sorted autonomous stockpile membership in envelope 134; cap at 32. Validate count, order, bounds, ordinary stockpile membership and exclusion of construction, workshop, kitchen and bridge footprint. Existing stockpiles are never silently adopted by the engine.
- Publish ownership and ordinary stockpile/free-destination indexes transactionally. User designation of an existing autonomous cell is journaled adoption through command 68; explicit removal clears ownership. Reject new bridge registration over a still-autonomous cell.
- Retire at most one empty temporary destination per scheduler pass, after ordinary bridge scheduling. No active access project, unfinished registered span, occupant, living worker, construction, rescue or active source/destination reservation is allowed. Retirement performs nonallocating authoritative erasures and invalidates derived indexes. No items or workers are moved by retirement.

## Executable qualification
- Two actual combined-collapse scenarios with all seven original support/deck kits restored, two original stair components, peak two temporary cells. Existing clearance capacity was saturated before a second cell was published. Structural scenario adopted one cell and retired the other at tick 651; industry scenario produced iron UID 12 from ore UID 10 and coal UID 11 and retired both temporary cells by tick 730. Byte-identical checkpoints and journal replay.
- Scoped publication: 38 injected allocation rejections, unchanged checkpoint and journal, same-world retry; malformed ownership index/count with valid checksum rejected. Adoption: one injected journal allocation rejection and successful replay. Nonallocating retirement probe protected a loose occupant and a checkpoint-valid synthetic incoming carrier reservation.
- Fresh native 136/455 PASS (132 previous + 4 new), 319 not run. Replay 32/346 PASS (2 new + 30 historical), 314 not rerun. ABI source audit 245 signatures, 39 layouts, 274 fields; native exports 245, 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Additional native target build timed out; no new test verdict for those eight targets. See stage420 logs and release gates. Windows/Unity NOT_RUN.

## Limitations
- 32-cell cap and one publication per scheduler pass; no-candidate and exact-cap saturation not independently exercised. Existing pre-activation piles are ordinary user-owned by default.
- Global conservative retirement waits for all registered bridge spans to be reconstructed and no active access project; an incomplete unrelated span can delay retirement. Occupied cells are not forcibly drained; no generalized reclaim-under-demand policy.
- Retirement checks occupants, workers and active item states; isolated incoming haul guard is qualified with a checkpoint-valid synthetic reservation fixture, not a complete independent industrial reservation stress test. Initial fixture had an idle worker standing on the target; fixture repositioned it one safe tile away to isolate the guard.
- Publication and adoption allocation failure rollback tested; retirement itself allocates nothing in the scoped probe. No whole-tick rollback guarantee.
- Replacement-worker reservation atomicity, source-reserved upper retargeting, no-alternate fallback, generalized multilevel access, excavation and large-world rollback memory/latency remain open.
- Additional 8 historical logistics target build timed out before test executables were produced. Windows/MSVC and licensed Unity not executed.

## Recommended v4.16 — Saturation exhaustion, per-project clearance reclamation and remaining reassignment atomicity
Qualify the exact 32-cell cap and no-candidate path, prevent unrelated incomplete spans from pinning empty temporary stockpiles, provide safe occupied-cell draining/retirement without consuming reserved industrial inputs, and independently test source-reserved upper retargeting and actual replacement reservation atomicity/fallback. Measure scoped large-world live rollback memory and latency. Retry outstanding native and replay gates. Generalized multi-level access and excavation remain subsequent increments.
