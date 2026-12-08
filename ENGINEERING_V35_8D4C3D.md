# v0.35.8d.4c.3d — Quantity-aware crafting

Native feature 63, ABI 1, recipe 6: two stone blocks and one iron bar produce one masonry kit after 30 processing ticks. This balancing recipe is an engineering default. Existing APIs and journal commands 76/77 remain unchanged. The registry supports configurable quantities of two distinct types, not arbitrary numbers of distinct types. Selection probes at most 16 candidates per type per workshop (16 workshops per assignment attempt). This bound is not a global per-tick bound or measured latency guarantee.

A multimap replaces the single held-item slot. The complete set is selected before physical state is changed; transaction nodes are allocated before inventory ownership changes. Held items remain state 13, with stored-origin occupancy retained until actual pickup. Sequential hauling stages the inputs; cancellation releases every held item and preserves accessible/stored status. Output is created before inputs are retired. Save envelope 52 is used for worlds designating recipe 6; the record framing is unchanged (20 bytes plus 8 per held item), with repeated workshop keys permitted and unique item slots required. Previous two-input worlds retain envelope 51.

## Qualification (Linux Release)
- `structural_quantity_crafting_tests`: PASS, 1.04 s (first execution). Three-input transaction and contention, actual workshop collapse, recovery, checkpoint/replay, 88 ticks. Output capacity exhaustion was injected via `nextUid`; no actual allocator exception was injected. The second experiment continuously converts one ore plus two coal to one pickaxe, 177 ticks, all four consumed input/intermediate records retired, checkpoint and replay equality.
- `structural_forge_tests`: PASS, 0.26 s in compatibility run. Quantity test also passed again, 2.07 s.
- Compatibility build timed out compiling smelting. Smelting, kitchen, workshops and stored crafting executables were absent and CTest recorded Not Run. Full regression, shared library, Windows and Unity not qualified.
- Larger quantity recipes, more than two distinct material types, malformed envelope 52 mutation tests, large-inventory timing, stored three-item collection, rescue reassignment, and actual allocation failure injection remain outstanding.

Reproduce: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON`, `cmake --build build --target structural_quantity_crafting_tests structural_forge_tests`, `ctest --test-dir build -R '^structural_(quantity_crafting|forge)_tests$' --output-on-failure`.
