# v0.35.8d.4d.2g.3d.13 — Reusable component material index and hauling fairness

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.12.zip`, native feature 99. Candidate native feature 100, ABI 1, save envelope 72, journal activation command 98. GCC 14.2, C++17, Release `-O1 -DNDEBUG`.

## Production changes

- `df_enable_indexed_material_scheduling` requires component material scheduling and initial activation at tick zero. Activation is idempotent. The new mode is opt-in and wraps envelope 71 in envelope 72 with exact size, nested version and checksum validation. Native and managed declarations updated.
- Reusable per-material-type index of available item slots grouped by current navigation component. Reverse slot-to-component map permits incremental reservation removal. Insertion invalidates only its type; movement of available resources invalidates their type; connectivity reconstruction and incremental edge additions invalidate all material component indexes. Groups are lazily rebuilt, and worker-local rotating selection reuses the grouped material pool. Authoritative `materialAvailable` remains a set and all production insert/erase sites route through centralized helpers. Indexes and counters are derived and not serialized. Legacy scheduling stays unchanged when the mode is disabled.
- Ordinary hauling no longer probes only 16 loose items and 16 destinations. It finds the first compatible reachable destination for general or kitchen-crop traffic in existing rotating order, then chooses the first loose reachable item across eligible component groups in rotating slot order. This avoids the old nested bounded probe while retaining the existing kitchen eligibility and exclusive ownership transitions.
- Construction-site clearance examines all candidate blockers and free destinations in the new mode, instead of stopping at 16. Existing terrain, construction ownership and material eligibility conditions remain.

## Executable qualification

`structural_indexed_material_tests`:

| Fixture | Observed result |
| --- | --- |
| Mixed construction and three-input industrial production behind 288 inaccessible inputs | Both orders completed at tick 102; simultaneous reservations; all inaccessible inputs untouched; original input UIDs accounted for |
| Connectivity recovery | Previously inaccessible original stone consumed at tick 78, original/restored states identical through excavation and continuation |
| Ordinary hauling legacy control | No reservation of reachable item during 20 ticks |
| Indexed hauling | 96 inaccessible items and 24 inaccessible destinations, original UID 97 stored at tick 22; isolated items untouched |
| Warm material queries | Initial 97 examinations; 32 subsequent queries with zero extra pool examinations; incremental removal observed |
| Warm index component split and merge | Correct group membership after public wall and excavation commands; insertion invalidation verified |
| Construction clearance | Two original blockers stored past 24 isolated destinations; exact UID 3 embedded at tick 53 |
| Populated mixed workload | 512 workers alive; 32 walls plus 16 industrial orders all completed at tick 161; simultaneous active transactions; all 48 original inputs accounted for and 16 new outputs; material index visits 16, hits 15, incremental removals 16 |

Each fixture verifies final checkpoint round trip and deterministic command replay; mixed fixture verifies active transaction checkpoint continuation. Malformed envelope 72 with recomputed valid checksum (length and nested version) rejected. Per-tick logistics audits in active fixtures pass. Test source uses internal read-only counters and state inspection alongside public commands; no synthetic production state injection.

Six selected freshly compiled CTest suites passed (3.95 seconds): indexed material, component material, hauling, construction clearance, resource spatial, quantity crafting. 123 registered suites, 117 not executed in this increment. Actual compiled feature-99 and feature-100 native libraries replayed the mixed collapse, populated recovery and construction pressure historical journals to identical expected canonical bytes. 155 old `df_*` exports retained and one added. Logs: `validation/fe313-*`.

## Reproduce

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_indexed_material_tests -j1
ctest --test-dir build -R '^structural_indexed_material_tests$' --output-on-failure
```

## Limits and remaining engineering

This is a reusable lazy component index, not fully incremental insertion or localized component relabeling. Insertions invalidate a type; topology rebuilding invalidates all types. Material views can still copy a full reachable group. Ordinary stockpile destinations are scanned, not persistently indexed. Clearance blocker cap removal is implemented, but the clearance fixture stresses destination discovery (two blockers), not more than 16 blockers. The old hauling result is a bounded 20-tick control and not proof of indefinite starvation. No whole-engine timing speedup measured. Ready-workshop indexing and workshop capacity above 64 remain outstanding; nested save count validators were intentionally unchanged. 512-worker fixture uses 48 workshops, single-input industry alongside walls, and does not establish 512-worker disaster recovery or multi-input stress. Structural worklist timing optimization, underwater burial, nutrition search starvation, full native regression, Windows/MSVC and Unity runtime tests remain open. Existing compiler warnings remain. Targeted native qualification only.
