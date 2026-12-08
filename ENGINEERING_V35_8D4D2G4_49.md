# v0.35.8d.4d.2g.4.49 — Global staircase capacity reservation authority

## Production scope

This increment builds on v4.48. The engine still has a single executable autonomous terrain-access project. A new opt-in reservation authority combines its remaining vertical stages, physically installed natural staircase pairs, and explicitly admitted capacity-only owner claims. It does not create simultaneous excavating workers or grant material/terrain ownership to a capacity-only claimant.

Invariant at every externally observable committed state:

`installed natural pairs + active remaining vertical stages + sum(explicit owner claims) <= 16`.

Claims use 16 fixed owner slots (1..16), each 0..4 pairs, zero releases. Admission/resize is deterministic in the engine's existing serial command order; it includes the active route's pending capacity. Rejected commands do not mutate the checkpoint or append to the journal. Fixed-size claims are committed only after journal append succeeds. Claims must be explicitly released by the caller; no automatic expiry, worker ownership, footprint assignment, or authorization boundary is introduced. The world uses the same existing single-threaded command contract.

The active route reservation is derived from its persisted pending-stage geometry and direction mask, not duplicated in a second ledger. Horizontal stages consume zero. The route planner and live validation exclude the active route's old reservation from replacement admission so that replacement can reuse its own capacity without stealing external claims. Installed-pair eligibility and saturated horizontal search use installed plus explicit claims. Completing a vertical stage converts one pending pair to one installed pair; it does not create new free capacity. Cancellation releases pending capacity; geological loss/removal of installed pairs releases physical capacity according to the existing mechanisms.

Public C ABI additions: `df_enable_global_stair_reservations`, `df_set_natural_stair_reservation(world, owner, pairs)`, `df_get_natural_stair_available`. Activation requires fair-goal recovery and no active terrain project; feature 216, ABI 1, envelope 165, journal commands 199 (activation) and 200 (set/release). New envelope appends sixteen 32-bit capacity counts (64 bytes) after the fair-goal fields, before natural stairs. Loader rejects individual claims above four and aggregate overcommit including the active route. Old checkpoint envelopes remain unchanged. Unity wrapper additions match native signatures; no public structure layout changes.

## Executed qualification

All five new tests passed in Clang Release (`-O1 -DNDEBUG`), with four retained byte-identical replay fixtures. Existing controlled deep-descent/competing-goal initial checkpoints were reused. Their terrain/material preparation precedes recording; no new post-recording worker relocation. The test admits 2 + 2 claims on top of 12 physically valid natural pairs, rejects a third claim or oversize resize, and releases both before a four-stage physical descent. Three-stage physical recovery with a separate one-pair claim consumes all remaining capacity without altering the independent claim. An active route blocks oversubscription even if physical stairs are not yet installed. Cancellation releases its three pending pairs and another claimant immediately obtains them. A competing-goal hazard replacement preserves the original kit and the independent claim at full committed capacity. Allocation-failure tests reject activation, admission and release on the first fallible journal allocation; canonical bytes, journal count, logistics and same-world retry are checked. Malformed checksummed checkpoint and invalid/overcommitted journal commands are rejected.

| Event | Four-stage admission | Three-stage with independent claim | Hazard replacement with claim |
|---|---:|---:|---:|
| Publication | 509 | 509 | 509 |
| Replacement | — | — | 510 |
| First descent | 521 | 527 | 527 |
| Second descent | 534 | 540 | 540 |
| Third descent | 547 | 614 | 553 |
| Fourth descent | 669 | — | — |
| Original kit 4 installed | 722 | 663 | 669 |
| Final physical pairs | 16 | 15 | 15 |
| Final independent claims | 0 | 1 | 1 |
| Final free capacity | 0 | 0 | 0 |

The independent shared-library sweep passed all 97 selected fixtures (93 historical + 4 new), of 411 retained. Native ABI probe: all 279 exports, 100 checkpoint cycles, 20,000 paired ticks, 10,000 continuous ticks. Source audit: 39 structures, 274 managed fields. Synthetic platform auditor passes 14/14; Windows/MSVC and licensed Unity remain NOT_RUN. See `validation/stage454/` for actual logs and release gates.

## Remaining closure work

Capacity-only owner slots are groundwork, not concurrent physical projects. Next v4.50: worker-specific persistent terrain projects with deterministic admission against this authority, real simultaneous work, footprint exclusivity and material identity ownership, cancellation and replacement without losing another worker's claims. Dedicated allocation-failure sweeps of excavation/replacement while independent claims are active, arbitrary multi-goal fairness, large-world rollback memory/latency, full native/replay and actual Windows/Unity gates remain open. Keep the series open; no unrelated 5-series expansion.

Final targeted native qualification: 14/553 Release CTest passes (5 new, 4 historical fairness, 5 historical natural access); 539 not run. The historical feature-version assertion was updated to 216 before building the natural-access suite. Freeze inventory: 1,501 verified input hashes.
