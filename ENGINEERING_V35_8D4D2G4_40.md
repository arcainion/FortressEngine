# Current v0.35.8d.4d.2g.4.40 — Opt-in geological footing degradation and environmental recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 207, ABI 1, envelope 156, journal command 190; 268 exports. Fresh native 178/517 (176 historical, two new, two timeouts, two interrupted, 335 not run); independent replay 179/391 (158 previous, 20 newly qualified historical and one new). With controlled high-temperature exposure, natural footing 206 fails through ordinary simulation processing at recovery tick 108, with no explicit excavation command. Automatic replacement 374/470 selected at 109, carved at 125, ascended at 193, all seven original structural components restored at 505. Scoped geological phase passes 590 allocation failures; malformed damage and invalid activation rejected. Slower exposure fails after worker ascent at 120 and no reconstruction after 1400 ticks. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_40.md` and `validation/stage445/release-gates.json`.

**Next:** v4.41 — Isolated upper-component disaster recovery and safe downward-access planning; reproduce slower failure, physical return route, complete reconstruction, capacity-aware competing goals, geological phase expansion and remaining qualification gates. Preserve opt-in history and physical material identities.

---

## Model and implementation

The new opt-in `df_enable_geological_degradation` requires generalized frontier recovery and coupled thermal phase simulation. For an eligible immediate natural stair footing, each geological phase reads its post-thermal temperature T in kelvin. If T > 650 K, accumulate integer exposure `1 + (T - 650)/50`; at a threshold of 100 remove the footing through normal topology/support invalidation and cancel the active terrain project. Otherwise no damage accrues and stored dose is preserved. At most one failure per tick in deterministic tile order; other threshold crossings are clamped to 99 until another exposure phase. The record is bound to the natural stair pair and removed with it. The outer checkpoint adds sorted unique positive dose entries smaller than 100, each belonging to an installed pair. The failure transaction uses a scoped rollback image; no whole-tick atomicity guarantee. No ore, manufactured material, phase-rock or newly created construction kit is consumed or fabricated by the operation. This is a simplified gameplay destruction rule, not a rock mechanics or mass-conserving erosion model.

## Limitations

- Opt-in gameplay model, not a calibrated geological constitutive law. Only immediate natural stair footings (plain natural solid without ore or phase-rock, excluding designations, manufactured or reserved construction, storage, hydraulic and bridge footprint sites) can accumulate exposure. At most 16 stair records and one failure per tick; any active terrain-access project is conservatively cleared on failure. Damage persists during cooling and is discarded when the pair is pruned. Other natural terrain, moisture, cyclic stress, debris production and environmental degradation of deep foundation columns remain unmodeled.
- The successful controlled fixture uses explicit heat-add commands to bring the footing to at least 2300 K before thermal processing, and cooling after failure, plus inherited cooling and pre-loss stockpile clearance and removal of two unrelated natural stair pairs. No explicit excavation command, post-loss access clearance or new material is used. The model causes foundation removal during ordinary ticks; not self-generated heat or experimentally validated rock fracture.
- The slower exposure (1300 K target) causes failure after ascent, at tile 386; no replacement project after 1400 recovery ticks, worker health 1449. Active cooling does not solve the isolated upper-component problem. Reproduce by passing slow to the test executable; expected nonzero result is a diagnostic, not a registered test.
- Fault injection qualifies the geological phase from a controlled pre-failure state (590 rejected allocations) including pruning and topology, not whole tick, and not all simultaneous failures. Disabled-mode and cooled partial-damage phase controls passed.
- Release -O1 -DNDEBUG shared library and ABI probe; direct tests compiled Clang -O0 -DNDEBUG. Two historical corridor/turning tests timed out at 25 seconds on retry; two old exclusive/staged tests interrupted by tool limit. Capacity-frontier test initially asserted feature 206; updated to 207 and rerun successfully.
- Multi-goal capacity optimization, horizontal-only repair at full capacity, original no-clearance final-barrier obstruction, downward excavation, large-world rollback latency and memory, Windows and licensed Unity remain outstanding.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine geological_recovery_tests fortress_platform_probe -j1
ctest --test-dir build -R '^physical_bridge_geological_(recovery|atomic)_tests$' --output-on-failure
python validation/stage445/replay-batch.py --one build/libFortressEngine.so stage445/fixtures/geological_recovery.initial
# Expected nonzero: slower thermal failure after worker ascends.
build/geological_recovery_tests validation/stage441/fixtures/capacity_release.expected slow
```
Direct-test fallback: `clang++ -std=c++17 -O0 -DNDEBUG -DDF_BUILD -Iinclude tests/geological_recovery.cpp -o build/geological_recovery_tests`. Scope of all fresh tests and interruptions is recorded in stage445.
