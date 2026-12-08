# v0.23 — isolated deterministic hydrology

## Scope and contract

Hydrology is opt-in through `df_enable_hydrology`, restricted to worlds configured with zero dwarves and no stockpiles. Existing dry worlds and their save formats are unchanged. The restriction is deliberate: existing worker, item and job persistence invariants assume traversable locations, and full flooding would violate them. Stockpile creation is rejected after activation. This is a controlled environmental test platform, not yet playable populated flooding.

Water uses the existing tile field, with integer depths 0–7. The ordered wet-cell set is derived from tile depths; at most 4096 source cells are selected per tick using a rotating cursor. Selection is frozen at tick start; transfer is sequential and in-place. Downward flow moves as much as fits into the open cell below; horizontal flow moves half the positive depth difference (integer truncation), with deterministic rotating direction preference. No upward pressure flow, momentum, evaporation, surface tension, continuous source/drain or physical SI calibration. Settled wet cells remain scheduled. Tile capacity and solid exclusion are enforced. Chunk revisions change for each depth change; crossing depth 7 dirties affected connectivity chunks, with lazy graph rebuild on a traversable connectivity query. Navigation stats can be stale until that query. There are no active dwarf paths in this mode.

`df_add_water` and `df_drain_water` explicitly add/remove one unit per successful command. `df_fluid_excavate` removes a solid, undesignated tile without yielding resources; editor only. Existing immediate wall placement rejects wet cells. All four commands are journaled (29 enable, 30 add, 31 drain, 32 excavate). Return codes: 0 success, -1 invalid argument, -2 incompatible mode/state, -3 internal failure. Allocation failure atomicity is not qualified.

Save envelope v13 stores generation profile, underlying canonical payload, cursor, 64-bit added/removed counters and checksum. The loader reconstructs wet cells and volume, validates capacity, solid exclusion, ledger and cursor. Last-tick probe count is diagnostic and resets on load. C ABI remains 1; feature version 23. Public telemetry: enabled, volume, wet_cells, probes, added, removed. Conservation equation: volume = added - removed. Existing geology profile v12 and earlier dry saves retained.

Unity C# wrappers and depth-dependent tile colour added. Unity and Windows execution not tested.

## Evidence (Linux Release)

See validation/fluid-v23.txt and validation/linux-v23.txt. 24/24 tests pass. Fluid test checks sealed reservoir, gravity following excavation, horizontal 7 -> 4+3 redistribution, explicit drain and refill, wet wall rejection, invalid command rejection, chunk revisions, 500 reference flood-fill pair comparisons and five component counts, save/load/replay, malformed ledger/cursor rejection with recomputed outer checksum, active flow continuation and budget cursor continuation. Geological profile envelope survives save/load.

Maximum world 256x256x64: 6400 shallow wet cells, 100 ticks, 4096 probes every tick, volume retained. P95 0.379320 ms, max 1.62269 ms. This mostly stationary workload is not a dense flooding stress test. Separate 64x64x8 cross-chunk workload starts with 11200 units, tests active save/load after first tick, then samples 100 ticks after 11 ticks of warmup/continuation; includes connectivity query, excludes audit scans. P95 0.192314 ms, max 1.11662 ms. Neither benchmark bounds worst-case connectivity rebuild cost on maximum-sized maps. Earlier long-horizon economy stress runs were not repeated; standard economy and sustainability recovery regressions pass. Existing GCC nutrition-test warning remains unresolved.

## Next increment: populated flood safety

Implement deterministic evacuation/stranding policy and job cancellation on flood, preserve physical items and stockpiles in inaccessible cells, extend loader invariants safely, ensure weighted navigation frontiers invalidated when depths change, qualify flood+drain with workers and production, and profile dense cross-chunk flooding with graph rebuild costs. Add persistent sources/drains with conservation accounting and generated sealed reservoirs only after these foundations are tested. Do not enable water by default until populated qualification passes.
