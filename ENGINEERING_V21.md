# v0.21: long-horizon economy and reusable physical item slots

## Implementation

Opt-in `df_enable_long_horizon` requires physical nutrition; it is irreversible. A version-10 or older save with physical nutrition can opt in after loading. Legacy worlds that do not opt in retain their previous simulation behavior and save encoding. Consumed records enter a deterministic lowest-slot-first free set. On creation a fresh monotonically increasing positive 32-bit public ID is assigned even when an internal slot is reused. Existing live item identities remain unchanged, including when an item is transformed by a recipe. Internal worker, farm and construction references continue to use slots. Public item, construction and farm snapshots translate slot indices to public IDs. The 100,000 allocated-slot cap remains, but no longer imposes a 100,000 lifetime allocation limit in this mode. Public ID issuance stops at INT32_MAX. Vector capacity and free-set allocation overhead are not separately capped. Allocation-failure atomicity is not established.

Automatic policy evaluation every 10 ticks suppresses new planting orders when available crops >= 8 times living population; cooking and brewing orders when their available product >= 2 times living population. Existing orders continue, so these are soft inventory targets, not hard inventory limits. Zero population suppresses automatic requeue. The v0.20 emergency brewing priority remains unchanged. No change to nutrient decay, recipe cost, crop yield, or growth time. No predictive model or dynamically optimized targets are claimed.

`df_get_economy_stats` reports allocated, live, retired, last_id, reused and cumulative harvest, food/drink consumption, and completion counters indexed by work-order kind (0 wall, 1 stone block, 2 kit, 3 smelting, 4 forging, 5 planting, 6 cooking, 7 brewing). Counters count events after enabling the mode, not historical totals; 32-bit counters have finite range. Save version 11 persists counters, next UID and all per-slot UIDs. Free slots reconstructed from consumed state. Loader rejects duplicate and out-of-range IDs and inconsistent issuance count. Replay command 28 enables mode. C ABI stays 1; feature version 21. Unity wrappers and fixed-field blittable C# telemetry provided; no Unity or Windows build was run.

## Qualification

Native Release build and 22 CTest suites passed. `item_lifecycle_tests` loads a generated legacy version-10 save after 2,500 ticks, enables the mode, verifies no retired public ID reappears at 10-tick samples, seed accounting, slot accounting, continued survival, version-11 serialization, duplicate-ID rejection with recalculated checksum, and byte-for-byte replay and continuation. It is a synthetic migration fixture produced by the backward-compatible save path, not a historical binary generated independently by v0.20.

`long_horizon_stress 3 42`, `3 43`, `3 44` run 50,000 ticks, with 1,000 dwarves, 1,000 plots and initial seeds, 50 cooking and 150 brewing stations, 3 meals and 3 drinks per dwarf at tick zero. Same geometry/layout, different seeds. No host requeue or post-start supplies. All 1,000 survive every run. Check conservation and uniqueness of live IDs every 100 ticks, plus counters compared against independently counted harvests and need restoration events. Seed 42 also runs `3 42 verify`: active save/load at tick 24,000, compare continuation at 24,100, full replay to 50,000; both exact. Logs under validation/.

| Seed | Harvests | Consumptions | Allocated slots | Live | Reused | Last ID | P95 ms | Max ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
|42|95171|90956|12026|11215|90145|102171|0.555401|15.8991|
|43|95232|90984|12074|11248|90158|102232|0.60262|7.74592|
|44|95069|90971|12084|11098|89985|102069|0.609911|6.80436|

Timings measure native steps only; seed 43/44 and verify ran concurrently, so not controlled performance comparisons. Verify run max 35.0768 ms. All observed below 100 ms. Existing v0.20 standard 10k sustainability regression passes unchanged. No fresh separate mining or hauling stress runs in this increment; existing regression tests passed. Capacity exhaustion not reached; no claim of indefinitely bounded live inventory, no testing at simultaneous 100,000 live records, no zero-provision recovery, no different-layout qualification, no worker-operated harvest, no stockpile filters, no full spatial index or navigation memory cap. No comprehensive allocation-failure or cross-platform testing. The legacy seed editor API remains able to provide seeds after startup; experiments did not invoke it.

## Next target

Procedural world generation and geological strata, opt-in generation profile retaining legacy seeded generation. Mineral vein and coal generation, caverns, connectivity and spawn safety, deterministic generation and migration, seed diversity and cross-layout sustainability checks. Keep item lifecycle and economics regression gates.
