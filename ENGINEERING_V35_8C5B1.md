# v0.35.8c.5b.1 — authoritative persistent rescue navigation

Opt-in feature 48, ABI 1; enable via `df_enable_persistent_rescue` after concurrent rescue. Journal command 64. Save envelope 38 wraps envelope 37, storing a count and ordered pairs of target tile and length-prefixed canonical frontier words. Size overhead 20 + sum(8 + 4 * word count). Existing envelope 37 remains accepted.

DFWorld owns a map of frontiers keyed by reserved excavation tile. Existing assignments resume BFS using the fair scheduler's cumulative expansion limit. Pending searches preserve reservation and suppress ordinary worker updates. Completed frontier results reconstruct the route, from which the worker advances one step; no additional BFS expansions are required while topology is unchanged. Topology additions/removals invalidate all frontiers; orphaned frontiers are removed before new assignments. The loader reconstructs canonical BFS state against the authoritative terrain and validates reservation ownership and current worker position. The new Unity wrapper enables this mode.

## Verified
Linux GCC Release CMake build; four targeted CTest suites passed (0.06 s). New authoritative fixture: two victims rescued in 14 ticks, peak 2 active frontiers and 2 jobs, peak 17 expansions/tick. Checkpoint byte equality and next-tick continuation each tick; command replay; checksum-valid invalid target rejected; excavation clears frontier cache. Standalone 6,000-node BFS test passes across two allocations.

## Limits
New assignment discovery still uses the old ephemeral BFS. Persistent navigation applies to active reservations. Route vectors are reconstructed from cached parents rather than stored with an explicit cursor. Topology invalidation is conservative/global. Same-level navigation only; large-world pending native search and starvation under load not exercised. BFS expansion budget excludes serialization, route reconstruction and other work. Full suite, older journal compatibility, Windows build and Unity runtime not tested. Deadline-aware assignment and physical resource recovery remain separate increments.
