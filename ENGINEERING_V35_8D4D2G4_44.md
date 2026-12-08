# Current v0.35.8d.4d.2g.4.44 — Full-capacity horizontal original-material recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 211, ABI 1, envelope 160, journal command 194, 272 exports. Fresh Linux CTest 56/531 (40 Clang Release `-O1 -DNDEBUG`, 16 separately rebuilt Clang `-O0 -DNDEBUG`), independent replay 44/398. Complete seven-kit bridge reconstruction via one- and two-barrier horizontal routes at unchanged 16/16 natural staircase capacity; post-first-descent hazard replacement of original kit 4; scoped rollback. Windows/MSVC and licensed Unity NOT_RUN. See `validation/stage449/release-gates.json`.

## Production implementation

`df_enable_saturated_horizontal_recovery` is opt-in and idempotent, requires the existing multi-stage downward mode and no active terrain-access project. Journal command 194 has zero arguments. Envelope 160 stores the activation through its version, without changing payload size or public ABI layouts. Unity exposes `EnableSaturatedHorizontalRecovery()`. Existing envelopes and behavior when disabled are preserved.

At 16/16 installed natural pairs, a dedicated bounded original repair goal search precedes spare-material fallback. Eligible goals have precisely one of the original material and its reconstruction stage connected to the worker. The search checks safe access to that local endpoint and then uses the existing persistent horizontal staged route record, eliminating impossible vertical carves. Unlike the historical same-elevation start search, the saturated pass examines connected work faces within a Manhattan radius of 16 and at most four levels above/below the worker, using existing physical stairs for actual access. It shares the 4,096-operation scheduler budget and reserves part for final live checks. The earlier generalized search is skipped at saturation after the dedicated pass, avoiding duplicate original-goal work. It remains bounded rather than exhaustive, single-worker and single-project, with existing footprint, hazard, ownership and capacity checks.

## Executed qualification

- Baseline ZIP CRC and all 1,447 frozen input hashes match.
- Controlled fixture derived from retained `stage441/fixtures/capacity_resume.expected` at absolute tick 464. The fixture initially contains 16 physically valid natural stair pairs, a living recovery worker and four uninstalled original deck kits. Before recording, four natural supporting cells 363–366 and a soil barrier at 460 are prepared in a safe bank corridor; the second fixture also prepares barrier 459. No material identity or worker is manually moved; no stair is created, removed or relocated. No post-recording manual terrain edits or material supply. The worker moves to an existing lower stair component before publication, so a cross-level work-face search is necessary. Both tests assert exact unchanged staircase identity set, validity, logistics audit and canonical checkpoint restoration every tick, all seven original installed physical identities, and complete span reconstruction.
- Single barrier: publication 529, carve 548, physical traverse 550, original kit 3 reinstalled 621, complete seven-kit span 860 (396 ticks after fixture checkpoint), health 9909. Two barriers: publication 529, first carve 548, first crossing 549, second crossing 560, kit 3 reinstalled 632, all seven installed 870 (406 ticks). Both replay byte-identically. The terrain fixture is controlled, not an unmodified naturally occurring full-capacity disaster.
- Scoped new saturation allocation-failure sweeps: 750 publication and 655 excavation rejections, unchanged canonical checkpoint, logistics audit and same-world retry pass. Not a whole-tick or large-world memory guarantee.
- Added separate `afterhazard` regression to the earlier multi-stage fixture. Heat injected through journaled commands at tick 527 after the first physical descent 470→374; alternate lower barrier 269 published at 528, physical second descent at 589, original kit 4 installed at 675. Preserved goal in this controlled fixture, not a general guarantee for multiple competing goals. This qualifies behavior of the previously implemented downward recovery policy, not a new generalized mixed-direction planner. The fixture relocates kit 4 and prepares eligible rock before recording, as in 4.43.
- Release compilation and 40 CTest passes including 10 new/affected saturation and downward tests plus 30 linked tests. Separately rebuilt Clang O0 historical geological, natural access and natural frontier 16 cases pass. Grouped runs for downward, linked and geological interrupted; uncompleted cases retried separately. Natural access initially failed a stale exact feature-version assertion (210); updated to 211 and rebuilt/retried successfully. Initial failure retained in log. 475 native tests not freshly run; no unresolved failures in executed cases.
- 44 independent shared-library fixture replays pass (41 selected historical and three new triples); 354 not run. Native probe resolves 272 exports, 100 checkpoint cycles, 20,000 paired ticks and 10,000 continuous ticks. C/C# source audit 272 signatures, 39 sequential records, 274 fields; platform evidence synthetic audit only. Windows/MSVC and licensed Unity not executed.

## Outstanding / next

v4.45 — Generalized persistent mixed-direction terrain access: explicitly encode downward, horizontal and upward operations per stage with historical envelope compatibility, validate independent supports/remaining vertical capacity/footprints and physically traverse a mixed route. Then qualify three/four downward stages and original-goal preservation under genuinely competing goals after a completed stage. Global multi-project capacity, multi-worker recovery, large-world rollback memory/latency, broader native and replay suites and platform execution remain open. Do not close the 4-series.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS_RELEASE='-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine saturated_horizontal_tests multistage_downward_tests fortress_platform_probe -j1
ctest --test-dir build -R '^physical_bridge_(saturated_horizontal|multistage_downward)' --output-on-failure
python validation/stage449/replay-batch.py build/libFortressEngine.so validation/stage449/replay-inputs.txt
build/fortress_platform_probe
```
