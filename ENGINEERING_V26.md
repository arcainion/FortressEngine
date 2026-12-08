# FortressEngine v0.26 — Unrestricted flooding and environmental hazard persistence

## Scope and design decisions

Extends the cumulative v0.25 source package. Existing dry-world, isolated hydrology and protected populated hydrology behaviour remains opt-in and compatible. New unrestricted mode permits water depths 0–7 on all open cells, independent of entity occupancy. Solid terrain and closed liquid-only barriers still exclude water; this is not a pressure or CFD model.

- Persistence occupancy is distinct from ordinary navigation: entities, stockpiles, workshops and farm plots may occupy open cells at depth 7, but ordinary pathfinding cannot enter such cells.
- When a water command or solver update invalidates a reserved item, work site or worker position, release the corresponding reservation before returning control. Retain physical items and their IDs. Manufacturing restarts from zero progress after release. Wet planting orders wait and already planted crops pause their growth until completely dry; no crop mortality is simulated.
- A fully submerged living dwarf loses 100 health units per tick (in addition to ordinary needs processing, whose healing/damage can change net loss). Drowning does not depend on an external random draw. An escape-only BFS may cross fully flooded open tiles (vertical movement still requires stairs); seek a tile at depth <5. Search bound: 256 queued nodes and 4096 global BFS expansions/tick, one step per tick. There is no persistent escape route, explicit swimming skill, oxygen reserve or rescue command. Existing local evacuation remains for depths 5–6.
- Full-depth tile transitions invalidate ordinary route caches and update derived material indexes. Only changed-tile item memberships are modified, but the implementation still scans the item vector on threshold changes. Fully flooded items are excluded from loose/material availability indexes and automatically re-enter when accessible. Storage occupancy remains tracked even when flooded; free flooded stockpiles are skipped by connectivity checks.
- New save envelope 16 with mode 2 preserves the previous payload layout and hydraulic ledger. Older envelopes retain their mode restrictions. Loader validates physical occupancy independently of passability, rejects submerged active reservations, reconstructs available-material indexes, and checks the water ledger. No new persistent per-worker counters are required. Version 14 to 16 migration is covered by the regression test. Journal command 40 enables unrestricted mode. Mode 2 cannot be disabled; isolated mode cannot be upgraded. Natural geological reservoirs must be seeded in protected mode before upgrading, at tick zero.

## Native ABI and Unity

C ABI remains 1; feature version is 26. New functions: `df_enable_unrestricted_hydrology(DFWorld*)` and `df_get_flood_stats(const DFWorld*, DFFloodStats*)`. Seven uint32 fields: enabled, endangered (living workers depth >=5), submerged (living workers depth 7), submerged_items (all live physical items depth 7), wet_farms (depth >0), flooded_workshops (depth 7), flooded_stockpiles (depth 7). These are snapshots, not cumulative events. The C# wrapper contains version-guarded `EnableUnrestrictedHydrology()` and `TryGetFloodStats(out Native.FloodStats)`.

```cpp
// Optional natural reservoirs: do this before enabling unrestricted hydrology.
// df_enable_populated_hydrology(world);
// df_seed_geological_reservoirs(world);
if (df_enable_unrestricted_hydrology(world) != 0) { /* handle failure */ }
DFFloodStats stats{};
df_get_flood_stats(world, &stats);
```

## Reproducible validation

Linux Release, GCC/CMake; no Windows/Unity execution. `flood_hazard_tests` tests submerged carried-item cancellation, exact save/load/replay, 20 submerged ticks (10000 -> 8000 health in fixture), deterministic drowning and corpse persistence, multi-cell escape, wet growth pause, flooded workshop persistence and active manufacturing cancellation/resumption, submerged nutritional reservation release and availability reconstruction, drainage recovery, invalid envelope mode and ledger rejection, protected save migration. All 27 native CTest suites pass in the final build. Existing compiler vector-copy warnings from stress/test code remain recorded; not independently resolved.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/flood_hazard_tests
./build/flood_hazard_stress 3 42 verify
./build/flood_hazard_stress 3 42 verify dense
```

Stress harness uses geological 128 x 128 x 8, 1000 dwarves, 1000 farms, 200 workshops, 3 meals and 3 drinks per dwarf, natural reservoirs, source/drain, lift pump and liquid barrier. In dense mode add 256 boundaries in a 16 x 16 surface production-area patch. Sources begin after ticks 2000, 5000 and 8000; switch to drains after ticks 2500, 5500 and 8500. All other scenario settings remain equal. Verify mode tests save at tick 4000, continuation to 4100 and full command replay to 10000. Independent full-world water audits every 1000 ticks; economic ledger, unique IDs, water ledger and peak hazard snapshots every 100 ticks. Timed steps exclude host commands, snapshots and audits. Exit code 2 indicates survival loss (not necessarily a conservation or determinism failure). Death causes are not separately instrumented.

Retained intermediate evidence: first dense run hit tool execution limit during replay; later completed runs before final loader fix recorded 983 survivors and exact accounting. A dedicated flooded nutritional test revealed an index-reconstruction bug after save/load; corrected loader rebuilds accessibility indexes. See final logs and intermediate logs separately.

## Limits and next increment

Unrestricted mode intentionally makes floods harmful; it does not guarantee survival. Depth-dependent health loss is a simplified gameplay model, not oxygen transport. No crop damage, item corrosion or buoyancy, hydrostatic pressure, temperature, magma, manufactured floodgates, pump power, active-frontier sleeping, full incremental spatial index, persistent stranded-worker classification or rescue orders. The wet-cell budget remains 4096; settled cells still consume probes. Full maximum-size dense flooding and arbitrary layouts remain unqualified. The population survival and performance target applies to benchmarked workloads only. Full Windows native compilation and Unity runtime testing remain open.

Next: v0.27 thermal simulation and magma, initially in an isolated opt-in environment. Establish integer temperature/energy representation, conservative diffusion/transport, separate magma and water mass ledgers, deterministic solidification/steam conversion, material heat properties, hazardous contact rules, persistence/replay and measured budgets; qualify before coupling with populated economy. Continue to profile flood scheduling, and test dense flooding across more seeds/layouts and longer durations.

## Final corrected-build measurements

| Metric | Localized hydraulic activity | Cyclic production-area flood |
|---|---:|---:|
| Ticks | 10000 | 10000 |
| Starting population | 1000 | 1000 |
| Survivors | 1000 | 983 |
| First death tick | None | 2737 |
| Harvests | 22749 | 22227 |
| Physical consumption events | 18000 | 17846 |
| Water added (including reservoirs) | 27822 | 35874 |
| Water removed | 9996 | 17160 |
| Final water volume | 17826 | 18714 |
| Sampled peak wet cells | 2550 | 3250 |
| Sampled peak endangered workers | 0 | 66 |
| Sampled peak submerged living workers | 0 | 0 |
| Sampled peak wet farms | 0 | 340 |
| Sampled peak submerged items | 0 | 1754 |
| Mean tick, ms | 0.924397 | 2.71716 |
| P95 tick, ms | 1.71142 | 6.22177 |
| Max tick, ms | 12.0402 | 17.9494 |
| Sampled water and economic accounting | PASS | PASS |
| Continuation and full replay | PASS | PASS |
| Full survival | PASS | FAIL |
| Process exit code | 0 | 2 |

Both runs were concurrent; latency is not a controlled comparison. The cyclic experiment is an active flood in a production area crossing chunk boundaries, not a maximum-size dense flood; its 17 deaths cannot be attributed specifically to drowning. No submerged living workers were observed at 100-tick sampling checkpoints; transient submersion is not ruled out. The targeted hazard tests separately establish drowning and escape. No physical resources were unintentionally lost under the sampled aggregate accounting checks. The cyclic scenario's 98.3% survival is explicitly not a full-survival pass.
