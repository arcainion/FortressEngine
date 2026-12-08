# v0.35.8d.4d.2g.4.30 — Bounded turning terrain-access projects

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN**

Feature 200, C ABI 1, 260 exports, envelope 149, journal command 182. Cumulative baseline: v4.29, verified against its 1,371 frozen input hashes in the supplied archive.

## Production changes

`df_enable_turning_terrain_recovery` is opt-in after `df_enable_corridor_terrain_recovery`. A fixed array of four pending barrier indices augments the existing persisted terrain-access record. The bounded deterministic search can turn through same-level natural barriers and optionally end in a natural upward carve. Existing single-wall, straight-corridor and direct vertical alternatives retain priority. Each pending barrier is checked for adjacency, duplicate or invalid indices, and terrain/foundation/occupancy/thermal/provenance/reservation safety. The production worker advances the work face and shifts the remaining sequence after each scoped excavation commit. User edits invalidating safety cancel the pending project; already committed excavation is retained. This is not a generalized arbitrary multi-level route or exclusive footprint lock. No new materials, artificial connectivity or teleportation. Unity C# declarations and simulation wrapper are updated; no actual Windows/Unity runtime qualification.

## Executed qualification

- Four-barrier controlled turning pocket: original spare kit UIDs 8 and 9 placed in pocket 380 before journal start; user stockpile above tile 379 blocks the direct approach. The old planner finds no route in its bounded search. New normal simulation publishes face 342 and barriers 343, 344, 356, 368 at recovery tick 89; all barriers removed at 135. Worker 2 restores all original seven structural components in 519 ticks, health 9909, no extra masonry kit supply. Every checkpoint and final journal replay match. A valid-checksum duplicate route index and invalid activation command are rejected.
- Protecting a future barrier cancels the route without excavating it. Protecting first barrier 343 in a separate branch permits automatic replanning to 355, 356, 368 in 10 ticks, physical material access restored in 48 ticks. Protecting final barrier 368 cancelled safely but alternative access did not materialize in 300 ticks in the earlier diagnostic. The alternative branch qualifies access recovery, not independent complete reconstruction.
- Turning publication sweep: 717 injected allocation rejections, unchanged checkpoint and same-world retry. First turning-wall commit sweep: 572 further rejections, unchanged checkpoint and retry. Total 1,289 scoped rejection cases. Not whole-tick rollback or every later wall commit.
- Controlled mixed horizontal/vertical plan: production search helper selects a two-stage route from a controlled work-face selection; the plan is persisted before journal start (normal autonomous selection of a mixed project is not yet independently qualified). Face 290, first barrier 289, natural staircase pair 288/384. Horizontal carve at tick 28; final vertical carve at tick 39; actual ascent, all seven original components restored at 423 ticks, health 9909. Original spare kits were not relocated or augmented. Every checkpoint and replay match.
- Native 158/496 fresh passes (156 prior + 2 new), zero registered final failures; 338 not executed. Of the prior cases 106 dynamically linked unchanged tests used the new library, 49 atomic cases used rebuilt executable, one staircase case rebuilt. Independent shared-library replay 55/373 (53 prior + 2 new). Remaining 318 not rerun. Public ABI smoke: all 260 exports, 20,000 paired and 10,000 continuous ticks, 100 checkpoint cycles; source-level 260 C/C# signatures, 39 structures and 274 managed fields. Synthetic auditor 14/14; not Windows evidence. Frozen input inventory 1,377 hashes verified.

## Remaining gates

Exclusive persistent footprint ownership, autonomous mixed-route selection and multi-level/intermediate vertical stages, broader replanning fairness, support-loss rollback, all later-turn commit fault sweeps, excavation-produced material accounting, large-world transaction memory/latency, full native and replay sweeps, Windows and licensed Unity remain open. Both end-to-end fixtures retain physical provisions and cooling; worker-unavailability is controlled. The four-wall route is bounded, not a proof of completeness. The failed final-barrier replanning log is retained.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe structural_staircase_tests
ctest --test-dir build -R '^physical_bridge_(turning_terrain|mixed_terrain)_tests$' --output-on-failure
build/fortress_platform_probe
python validation/stage435/replay-batch.py build/libFortressEngine.so validation/stage435/replay-inputs.txt
```

See `validation/stage435/release-gates.json`, `turning-final.log`, `mixed-final.log`, `turning-extended.log` (failed diagnostic), and the new fixture triples and source patch.

## Next increment

v4.31 — Exclusive terrain-project footprint ownership and autonomous multi-stage route selection. Add authoritative reservations over remaining excavation and landing footprints, protect them across competing scheduling and user changes, qualify cancellation/release/replanning and per-stage atomicity. Extend the bounded planner to multiple vertical transitions only where independently supported; qualify natural stair support-loss rollback and further regression coverage.
