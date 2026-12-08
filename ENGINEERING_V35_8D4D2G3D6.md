# v0.35.8d.4d.2g.3d.6 — Flooded debris impact and integrated rescue/industrial recovery

Baseline: FortressEngine-0.35.8d.4d.2g.3d.5.zip. Native feature 93, C ABI 1, optional save envelope 67, journal activation command 93. Native and Unity declarations extended additively. Linux GCC 14.2 Release -O1 -DNDEBUG; Windows and Unity were not compiled.

## Production change

`df_enable_flooded_debris_impact` requires debris impact and unrestricted hydrology and can first be activated only at tick zero. Activation is idempotent and journalled. The envelope 67 wrapper contains the envelope 66 payload and checks its length, checksum, nesting and activation prerequisites. Without activation prior dry-only semantics and save layouts remain unchanged.

A falling masonry kit at a wet landing now damages a living, unburied worker at that landing by up to 1000 health points, respecting the existing impact cooldown. As before, landing cells are deduplicated within a gravity resolution, and cargo lands before impacts are processed. An affected worker's rescue, hauling, nutrition, construction, and mining assignments are cancelled; fatal cargo interruption uses reason 4. No wet rubble voxel is created and no water is displaced or deleted by impact. Existing dry burial behavior is retained. This is a discrete, fixed-damage gameplay approximation, not a mechanical mass/fracture/underwater burial model. Multiple kits in the same landing cell do not accumulate damage within one resolution. Wet impacts do not require that the kit was structural salvage: ordinary falling stock can impact too.

## Executed qualification

New `structural_debris_disaster_tests` exercises six cases:
- Public support excavation, original masonry and cargo fall together, depth-7 water with new mode off: zero masonry damage, original items recovered at tick 17.
- Same at depth 7 with new mode on: exactly 1000 masonry damage, no burial or solid voxel, original cargo recovered at tick 17.
- Same at depth 3 with mode on: exactly 1000 masonry damage, original cargo recovered at tick 17. Wet cases check water accounting, logistics audit, byte-identical checkpoints, full journal replay and mode prerequisites. Enabled cases reject altered length with recomputed outer checksum.
- Geological burial of worker 4, autonomous assignment of worker 2 at tick 6, publicly supplied masonry above the actual assigned rescuer falls and buries worker 2; assignment interrupted, replacement observed, both workers recovered alive by tick 22. No injected burial/position. The interrupting kit is supplied stock, not released from a constructed surface.
- Active three-input recipe interrupted by dry debris burial of actual carrying worker. All held inputs released; rescue, three original input identities retired, one output created and original debris item retained by tick 98. Checkpoints and replay match, ownership audited.
- Fatal wet impact using a 600-health fixture, two kits fall at once, exactly one impact and death recorded, original cargo released with fatal reason and all three items retained; water and checkpoint pass. No journal replay claim for this health fixture.

Five freshly compiled CTest suites pass (0.13 s reported): new disaster suite, emergency gravity (retry of prior timeout), rescue gravity, graph recovery/hydrology, previous dry debris impact. Emergency gravity qualifies previously existing held input and reserved input gravity recovery, disconnected input recovery, malformed envelope 60 and replay. Native shared library compiled and loaded; ABI/feature and nine representative exports verified. See validation/build-debris6-*.txt, validation/ctest-debris6-selected.txt, validation/run-debris6-*.txt and validation/debris6-native-exports.txt. Only 5 of 116 registered tests executed in this increment; remaining 111 not qualified. Prior evidence retained, not counted as current results.

## Outstanding

Wall and directional staircase material provenance; reverse dependency indexing; wet rubble burial and mass-conserving mechanical fracture; released structural surface kit causing actual wet impact or second rescuer burial (new tests use supplied masonry); wet-specific interruption of an already assigned rescuer; representative populated-world profiling; full native regression suite; Windows/MSVC and Unity qualification. Historical cross-version journal equivalence is not exhaustive. Version allocation and opt-in fixed-damage wet policy are engineering decisions.
