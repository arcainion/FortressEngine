# v0.35.8d.4d.2g.3d.12 — Component-aware material discovery and mixed workshop qualification

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.11.zip` (native feature 98). Feature 99, ABI 1, save envelope 71, journal command 97. Linux GCC 14.2, C++17, Release `-O1 -DNDEBUG`.

## Production implementation

`df_enable_component_material_scheduling` is idempotent, requires fair construction scheduling and tick zero for initial activation, and records command 97 with zero arguments. It is opt-in to avoid changing the meaning of historical journals. Envelope 71 wraps envelope 70 with exact length, checksum, and required nested version validation. Native header and Unity P/Invoke/managed activation method updated.

The old shared workshop scheduler probes at most 16 available inputs per material type, even if all are unreachable. The new mode first rejects a workshop outside the worker's navigation component. It lazily builds a worker-local view of reachable available items per requested material type by examining the full authoritative material pool once in the existing rotating item order. Failed workshop candidates can reuse the view; a successful reservation exits the workshop selection loop. Existing local staging preference, atomic multi-input acquisition, stored-input transitions, exclusive ownership, and transaction release rules remain. The view is transient and cannot persist through topology changes or checkpoint loading. Connected-component membership is the engine's existing `connected` predicate, not proof of a successful budget-limited route. No universal starvation freedom is claimed.

## Executable evidence

`structural_component_material_tests`: public commands construct a solid partition in a 32 x 16 x 8 world with two workers. Supply 96 inaccessible items of each type (masonry, stone blocks, iron), then four reachable original inputs (one masonry, two blocks, one iron). A wall and a three-input masonry workshop are designated on the workers' side. Control mode (feature-98 scheduling) has no reservation or completed work at 20 ticks. New mode finishes both jobs at tick 102, observes simultaneous live construction and multi-input reservations, preserves all 288 unreachable items and their positions/UIDs, embeds original UID 289 in the wall, consumes UIDs 290–292 in the industrial recipe, and produces exactly one masonry output (UID 293). Every tick audited; active checkpoint restoration with five matched continuation ticks, final checkpoint and journal replay, and malformed envelope 71 length/nested-version rejection with recomputed checksum all passed.

A separate public-command connectivity fixture leaves one stone input unreachable for 20 ticks. Opening the partition via excavation enables autonomous reservation and conversion of that same UID into a stone block. Both original and restored worlds match through the topology change and subsequent ticks. Completion at tick 78; final checkpoint and replay match. No synthetic item or worker state mutations in either fixture.

Four freshly compiled CTest suites passed: `structural_component_material_tests`, `structural_construction_scheduling_tests`, `structural_quantity_crafting_tests`, `structural_industrial_reconciliation_tests`. Total 7.60 seconds. 122 suites registered, 118 not executed here. Actual feature-98 and feature-99 libraries replayed the mixed, populated and pressure historical feature-97 fixtures to identical expected canonical bytes. All 154 old `df_*` exports retained; one new export added. Logs in `validation/fe312-*`.

## Reproduction

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_component_material_tests -j1
ctest --test-dir build -R '^structural_component_material_tests$' --output-on-failure
```

## Remaining scope

This is a worker-local reachable-material view, not a maintained world-wide component index. Full material-pool scans can increase worst-case work for large pools; no timing speedup established. Workshop capacity remains 64 because multiple nested save validators and public designation limits depend on that capacity. Global pending/ready registry, non-production hauling probe starvation, structural worklist execution-time optimization, large-population mixed/disaster stress, underwater burial, Windows and Unity execution, and full regression qualification remain outstanding. Legacy control is a bounded 20-tick observation rather than proof of indefinite starvation. Existing compiler warnings remain. Unity bindings were not executed. No claim of full production qualification.
