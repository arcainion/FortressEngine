# Current v0.35.8d.4d.2g.4.41 — Isolated upper-component recovery and downward natural-stair access

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 208, ABI 1, envelope 157, journal command 191; 269 exports. Fresh Linux CTest 45/520 (42 historical and three new; zero failures); independent replay 205/392 (179 previously qualified, 25 additional historical, one new). The slow geological failure now restores the original seven structural components in 450 recovery ticks. Footing 206 fails at tick 120, worker stranded at tile 386; replacement 374/470 selected at 149 and carved from upper face at 167; worker physically traverses 470→374 at 168. Worker final health 9909. Scoped publication and carve allocation sweeps pass 155 and 727 rejections; inherited geological phase sweep passes 590. Windows/Unity NOT_RUN. See `validation/stage446/release-gates.json`.

**Next:** v4.42 — Capacity-aware competing repair goals and bounded multi-stage downward access. Qualify alternative landing and alternate-route replan after post-publication hazards, full-capacity horizontal-only access, multiple workers, and broader native/replay and large-world rollback gates. Preserve opt-in historical replay and original physical identities.

---

## Production implementation

The new opt-in `df_enable_downward_terrain_recovery` requires geological degradation and no active terrain-access project. Idempotent activation journals command 191; nonzero command arguments are rejected. Envelope 157 uses the existing terrain-project payload (no ABI layout change). A downward project is distinguished by an empty staged route and a work face directly above its natural barrier; its far cell is a horizontal neighbour of the lower stair. Its physical goal is either an original deck repair kit in the disconnected lower component with a reachable upper repair stage, or a pair of disconnected spare kits. The existing single-survivor disaster policy is retained.

Search is deterministic and bounded by the shared 4096-operation budget (at most 2048 for downward search), Manhattan radius 16, and at most 64 accepted candidates per goal category. It prioritizes an original repair goal at each candidate before spare-pair goals. At full natural-stair capacity, no new downward staircase is planned. Each tick revalidates geometry, route, material availability, hazard-free work face and lower destination, ownership/footprint reservations, and continuous natural footing. Only the designated worker may occupy the upper carve face; all other occupancy exclusions remain. The upper cell, lower barrier, destination and natural footing are reserved. The scoped rollback operation installs both directional stairs together, updates topology, and preserves original resource identity. Movement is via ordinary navigation; no teleportation or artificial material supply.

## Executed qualification

- Baseline ZIP CRC and 1,434 frozen inputs verified, zero hash mismatches.
- Linux GCC Release `-O1 -DNDEBUG` shared library and native CTest targets compiled successfully. The direct Clang `-O0 -DNDEBUG` trial also passed.
- Five geological cases (three new, two historical), ten natural-access and mixed-frontier cases, and thirty linked core regressions passed. New case checks every checkpoint round trip, actual directional edge traversal, original material ownership, and byte-identical journal replay. Hot barrier and missing footing negative controls, malformed downward record, historical envelope rejection, invalid activation and malformed command rejection passed.
- 155 publication and 727 carve allocation rejections preserve checkpoint bytes and permit same-world retry; 590 geological phase allocation rejections rerun. Scope is individual transactions, not whole-tick rollback.
- 205 independent fixture triples replayed through the compiled shared library with exact bytes and logistics audit. 187 remain unexecuted. Native ABI smoke resolves all 269 exports and passes 100 checkpoint cycles, 20,000 paired ticks, and continuous 10,000 ticks. Source C/C# binding audit matches 269 signatures, 39 structs, 274 managed fields. Synthetic platform evidence auditor 14/14; no Windows or Unity runtime evidence.

## Limitations

The selected slow fixture retains pre-loss removal of two unrelated natural stair pairs and stockpile clearance, externally controlled heating to 1300 K and cooling. No explicit excavation, post-loss manual access clearance, worker relocation or new material is used. This is a conservative gameplay model, not a rock-mechanics law. The policy only supports one downward natural carve with an immediately adjacent lower approach. No globally optimized allocation across competing projects, multi-worker recovery, deeper downward route, full-capacity competing-goal fixture, or large-world rollback memory/latency qualification is claimed. Historical tests not rerun in this increment retain only their previous evidence. Full native regression, Windows/MSVC and licensed Unity qualification remain open.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE='-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine geological_recovery_tests natural_frontier_restore_tests natural_access_recovery_tests fortress_platform_probe -j1
ctest --test-dir build -R '^physical_bridge_geological_.*_tests$' --output-on-failure
ctest --test-dir build -R "$(cat validation/stage446/frontier.regex)" --output-on-failure
python validation/stage446/replay-batch.py --one build/libFortressEngine.so stage446/fixtures/downward_recovery.initial
build/fortress_platform_probe
```

Full Windows/Unity qualification uses `Qualify-WindowsUnity.ps1` with the stage446 frozen manifest (1,437 inputs) and complete 520-test, 392-fixture inventories. The release gates intentionally remain partial until those runs and all other outstanding cases pass.
