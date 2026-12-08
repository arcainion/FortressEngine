# FortressEngine v0.17 — Renewable farming and production recovery

## Scope and design decisions

Cumulative source update based on the supplied v0.16 archive. Authoritative C++17 simulation remains at 10 Hz with single-thread ownership, existing budgeted navigation, C ABI 1, and Unity as presentation. This increment introduces the first renewable crop, not a complete nutritional economy. It deliberately retains automatic harvest at maturity (no separate harvesting worker), a single compile-time crop definition, one seed/item per entity, manually queued planting, and scenario/editor seed provisioning. Plots may be placed on dry, traversable, unoccupied material tiles; soil/fertility, season, light and moisture modelling are deferred. No new random terrain generation. Farming requires a designated stockpile to opt into the physical economy. The existing abstract food/drink system is unchanged. Crops are not edible yet.

## Runtime model

- New physical material IDs: 8 Crop seed, 9 Crop. The previous IDs 1–7 are unchanged. A static crop registry exposes crop kind 1 with one seed, 20 planting ticks, 120 growth ticks, and one crop plus one returned seed at maturity. Durations exclude travel, waiting and needs interruptions.
- Plot map keyed by logical tile index stores planted item index and remaining growth ticks. Plot snapshot state 0 empty, 1 planting queued/active, 2 growing or mature but awaiting item capacity. `item` is a one-based stable planted item ID, or 0. Farm plots do not appear in workshop snapshots.
- Internal build kind 5 uses the existing worker scheduler, one-item carrying inventory, material availability index and exclusive reservation. On planting completion, the seed occupies the farm tile in item state 8 (planted), unavailable to hauling or other recipes. Worker is released. Growth is processed before worker updates each tick. After exactly 120 further simulation ticks, the planted seed transforms into a loose crop with its original ID, and a new loose seed is created with a fresh ID. Both may be hauled. The new seed enables a subsequent planting order; orders must be requeued by the host.
- At the 100,000 lifetime item cap a mature plot waits with remaining=0, retaining its seed rather than losing it. New output creation rolls back its local index insertions on allocation exceptions, but allocation-failure behavior has not been fault-injection qualified and the whole tick is not transactional.
- Existing cancellation (`df_cancel_wall`) releases an active planting reservation and any carried seed; it does not remove farm plots or cancel planted growth. Worker death releases reserved/staged inputs via existing recovery paths.
- Farm tiles reject wall placement, wall designations, stockpile and workshop overlaps, and stair placement. Ordinary passability is unchanged. Planting is serviced from an adjacent accessible work face.

## C ABI and Unity

Additive ABI 1 functions: `df_designate_farm`, `df_supply_seed` (editor/scenario only), `df_queue_plant`, `df_get_crop`, `df_copy_farms`. Public recipe IDs 1–4 unchanged; crop registry separate from manufacturing recipes. Header declares `DFCrop` and `DFFarm`, seven signed 32-bit words each. Bulk snapshots use null output for count and reject short buffers. Feature version 17. C# bindings and `FortressSimulation` methods `DesignateFarm`, `SupplySeed`, `QueuePlant`, `TryGetCrop`, `CopyFarms` are included. `FortressEconomyView` displays plot state and growth, seed and crop item colours. Unity Editor and Windows x64 native build have not been tested here.

Example (choose valid traversable coordinates, after native world creation):

```csharp
int z = simulation.ViewLevel;
simulation.DesignateStockpile(1, 1, z);
simulation.DesignateFarm(10, 10, z);
simulation.SupplySeed(3, 3, z); // initial scenario supply only
simulation.QueuePlant(10, 10, z);
```

Check return codes (0 success; negative rejected/error). Once plot state is 0 after harvest, submit another planting order. SupplySeed must not be exposed as unrestricted gameplay resource generation.

## Persistence and replay

New save version 8 extends the previous physical economy format with a plot table: count followed by (tile, planted zero-based item index or UINT32_MAX, remaining growth ticks) triples. New material IDs and planted state are validated. Loader verifies farm/station/stockpile exclusivity, legal terrain, valid timer, unique planted item linkage, no job on a growing plot, and no orphan planted item. Crop metadata is static. Legacy versions 1–7 remain accepted; unchanged worlds retain their prior encoding. Journal command IDs 16 farm designation, 17 seed provisioning, 18 planting order. Existing cancellation command 9 works for planting. Same-version deterministic replay and restoration tested; cross-version replay equivalence is not guaranteed.

## Qualification results (Linux Release)

- `ctest`: 18/18 passed, including all 16 prior suites. The invalid material-ID assertion in metallurgy was moved from 8 to 10 because IDs 8/9 are now valid. See `validation/linux-v17.txt`.
- `farming_tests`: two competing plots, one supplied seed, two harvests, one renewable seed; no duplicate consumption; pending jobs with no seed; delivery cancellation; save/load during transport and during growth; exact 120-tick interval; malformed growth timer rejected even with recomputed checksum; identical continuation and replay; completion tick 410. Farm overlap and output-buffer checks included.
- `production_recovery_tests`: checkpoint with staged input, second reserved input, two competing masonry orders; inject fatal hunger/health into a saved fixture with a valid checksum, step once to cause actual death. Both blocks retained and no remaining ownership by deceased worker, one kit produced, second order correctly waits, deterministic continuation; tick 497 after an additional 100-tick wait. This is a targeted scenario, not proof of every worker-death phase or starvation freedom.
- `navigation_stress`: 1,000 dwarves / 1,000 initial jobs / 10,000 ticks, all mining done at tick 277, 505,960 operations, mean 0.095943 ms, p95 0.143582 ms, max 12.1829 ms.
- `economy_stress`: same population / 1,000 mining and hauling jobs, mining completed tick 348, deliveries first sampled complete tick 630; 4,060,485 operations, mean 0.254890 ms, p95 0.142390 ms, max 23.2114 ms. These are finite batches; whole-run metrics include idle ticks.
- `farming_stress`: 128x128x8 world, 1,000 dwarves, 100 spaced plots, 100 supplied seeds, 508 stockpile tiles, 10,000 ticks. Host requeues every completed plot immediately. The initial save fixture provisions 100,000 abstract food and drink each; not a survival test. 2,022 harvests, 2,122 total orders, minimum sampled living dwarves 1,000. At every 100-tick sample verified unique item IDs, exact seed count=100, crop count=completed harvests, total items=100+completed harvests. Mean 0.089444 ms, p95 0.151654 ms, max 2.5656 ms. Times include native tick execution only, not host snapshot/requeue, rendering, initialization or save I/O. At most 100 plot orders, not 1,000 simultaneously active agricultural workers. No sustained industrial manufacturing benchmark yet.

See raw validation logs in `validation/`. Run on Windows with `./Build-Windows.ps1` (build directory `build-win`, binaries `build-win/Release`). Or `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, `cmake --build build --parallel`, `ctest --test-dir build --output-on-failure` on Linux. Standalone benchmark targets `farming_stress`, `economy_stress`, `navigation_stress`. The archive contains source, not a Windows DLL.

## Remaining engineering work

Autonomous harvesting, automatic crop rotation/replant scheduling, physical consumption, prepared meals and brewing, differentiated crop types and soil/water/season requirements, storage filters, item stacking, consumed record reclamation, generalized arbitrary-length recipes, persistent independent job identifiers, industrial sustained throughput and broader worker-death fault injection. Existing global navigation memory and connectivity budgeting issues remain. Active physical inventory at least 10,000 has been exercised as a historical storage fixture, not sustained active manufacturing.

Next target v0.18: close the physical food/drink loop with autonomous harvest and food logistics, kitchen/brewery recipes and actual needs satisfaction from physical items. Add a migration policy that preserves legacy stock but prevents double-credit or infinite free nutrition. Qualify population survival using only renewable physical food/drink, cancellation/death conservation and deterministic continuation; keep legacy mode explicitly available. Concurrent industrial manufacturing qualification and item lifetime reclamation remain independent work.
