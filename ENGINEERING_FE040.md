# FE-040 / A03.37 — Combined quiet hub editing and mutation-level topology authority

## Baseline

Master predecessor: `af7c9f16d5a902f772f8520bc4f61c542796f3a1`.
GitHub Actions run 52650285066 passed both Ubuntu 24.04/GCC and
Windows 2022/MSVC, including the FE-038 portability recovery.

## Implementation

- Add native feature 247 (ABI 1), additive C API
  `df_step_hub_mutation_trace` and matching managed import.
  Retain the historical phase-only and other trace dialects unchanged.
- Wrap direct runtime structural stockpile insert, erase, and node
  extraction/insertion sites. Kind 20 receipts retain individual
  successful mutations in native order, including inversions and
  same-site remove/add sequences. Trace capacity is bounded; each
  phase reconciles the ordered mutations against actual membership.
  Candidate-only observation preserves atomic rejection and native saves.
- Command 32 permits the guarded quiet hub edit under combined authority,
  retaining exact item/energy/geology/occupancy checks and rejecting live
  native reservations. Reconcile existing access-path observations;
  no actor or item epoch is silently rewritten.
- Command 33 promotes combined topology to mutation authority; command 34
  advances it with strict access geometry and local geological merges.
  Persist a disjoint mutation marker (-536870911) alongside the geometry
  and topology markers; reject old phase tick and duplicate promotion
  even after cold-open. Existing command 31 handles environmental edits.
- Independent proof checks mutation order grammar, exact membership
  predecessors and endpoints, marker continuity, quiet actor epochs,
  and per-world covered membership even when another world executes
  legacy ticks. Native replay certifies the actual order.
- No extra ordinary push workflow. Existing scheduled/manual recovery
  includes the new native, independent and durable fixtures.

## Local qualification

- GCC C++17 Release -O1 -DNDEBUG with allocation injector. Separate
  GCC -O0 durable executable. CMake/CTest and MSVC unavailable locally.
- Actual falling-wall staging relocation at tick 11 phase 6:
  remove 1449, then insert 1428 (intentionally not site-sorted).
  Exact native checkpoint and archive replay; short-buffer rejection
  unchanged; three actual sampled allocation failures rejected atomically
  with exact retry (1495 measured allocations).
- Direct native set observer fixture explicitly removes/reinserts the
  same site within phase 6 and verifies both rows despite equal endpoints.
  This is an instrumented set-operation exercise, not a naturally occurring
  ephemeral hub lifecycle.
- Combined local geological merge: 3+2=5 basalt units, retired donor;
  guarded quiet removal after merge. Native production: 29 ticks,
  occupied/active rejection followed by quiet source hub removal.
- Persistent mutation/geometry/topology markers, exact post-seal tick and
  environmental edit, guarded add/remove, unrelated legacy-world tick,
  independent rehashed membership and marker-removal rejection. Native
  replay rejects a fully rehashed mutation-order swap preserving the net
  endpoint. A live re-admitted access reservation blocks a combined edit.
- FE-036/037/038/039 focused native and independent archive regressions
  passed. Workflow policy and 338-signature native/managed ABI audit pass.
- Durable promotion, post-merge and post-production quiet removal recover
  across six actual process exits (before/after CAS for each operation);
  immutable attempts, exact retry and conflict rejection.

## Outstanding and recommended next target

FE-041 / A03.38 — Transient native custody and topology authority
across connected worlds.

- Quiet combined edits deliberately require a quiet native world; active
  unrelated reservations are not permitted. Extend to affected-site
  guards with exact unchanged unrelated reservation witnesses.
- Capture and independently certify relative ordering across topology,
  actor and production events (coordinator currently groups topology
  receipts in a suffix, preserving order within that group).
- Qualify naturally occurring ephemeral hub membership rather than only
  the direct observer exercise, and actual emergency/corridor ephemeral
  admission/release (FE-036 separately qualifies replacement in all
  three profiles). Extend mutation observation through combined
  environmental commands, currently endpoint topology receipts.
- Independent membership verification is now per covered world, but
  segments containing transfers are conservatively excluded pending
  transfer-specific proof of unchanged membership. Expand multi-world
  transfers and durable mixed custody/cancellation qualification.
- Preserve cross-platform compatibility and the existing single ordinary
  push workflow. A03/GATE-2 remains open.
