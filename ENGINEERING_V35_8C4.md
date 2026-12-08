# v0.35.8c.4 — concurrent rescue

Opt-in authoritative RescueReservations integration, feature 47, ABI 1, save envelope 37 and journal command 63. Enable after rescue pathfinding, with no active legacy assignment. Up to eight active reservations; shared 4096 BFS expansions per tick. Existing reservations are processed in tile order, new assignments use existing health priority. Workers performing rescue skip their normal update. External excavation cancels the associated reservation. The existing recovered counter remains cumulative; query the new active count separately. Save overhead is 24 + 16 bytes per reservation.

Validation: Linux Release CMake build and six rescue/burial tests pass. New fixture: 8x8x8, five dwarves, two concurrent reservations, two recovered victims in 14 ticks, peak 17 expansions, worker 5 health 8350, checkpoint roundtrip each tick and exact journal replay. See validation logs.

Limitations: same-level navigation, no persistent BFS frontier, deterministic tile ordering is not a proof of starvation freedom. A failed search may cancel a reservation, including budget exhaustion. No dedicated external cancellation, malformed envelope, large population or resource accounting regression yet. Full engine suite, Windows and Unity runtime not executed. Existing excavation removes material using legacy semantics. No concurrent threads are introduced.
