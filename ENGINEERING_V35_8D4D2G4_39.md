# Current v0.35.8d.4d.2g.4.39 — Generalized original repair frontier and post-footing-loss access restoration

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 206, ABI 1, envelope 155, journal activation 189; 267 exports. Fresh native 178/515 (173 previous, five new, two historical timeouts, 335 not run); independent replay 158/390 (131 historical reruns, 25 additional historical, two new). Actual footing excavation at tile 206 destroys 302/398 at recovery tick 102; ordinary scheduler selects replacement 374/470 at 109, carves at 125 and completes the original seven structural components at 505. Controlled mixed route 375→374/470 selected at tick 1, horizontal carve at 10, upward carve at 21, ascent at 95, reconstruction complete at 402. Three scoped fault sweeps pass 391+684+699 allocation failures; old envelope and duplicate route rejected. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_39.md` and `validation/stage444/release-gates.json`.

**Next:** v4.40 — Conservative opt-in geological degradation specification and actual environmental foundation failure; autonomous recovery after spontaneous support loss, multi-goal capacity allocation, full-capacity horizontal-frontier qualification, remaining native/replay gates and large-world transaction latency/memory. Preserve physical identities and historical replay semantics.

---

## Implementation and evidence

A new opt-in generalized frontier mode extends the existing original-kit sentinel record to staged route shapes and permits direct frontier planning below 14 installed pairs. The fallback searches for reachable original repair materials and safely connected inaccessible construction stages, consuming a bounded portion of the remaining planning budget; the legacy spare-kit search remains available. Every planned stage uses existing structural and physical safety predicates, capacity preflight and explicit work-face persistence. Frontier mixed-route live preflight now revalidates interstage transit. The footing-loss fixture uses actual public excavation after first stair completion, before worker ascent; replacement selection requires no post-loss user intervention except established cooling. See stage444 logs for all failed preparation attempts, successful reconstruction and scoped fault sweeps.

## Limitations

- Opt-in generalized frontier still requires one living worker and an accessible original deck kit. Direct search remains radius 16, with at most half the caller budget (up to 2048 expansions); mixed fallback receives half the remaining budget and uses the existing staged radius-eight, four-stage and four-step/64-cell interstage limits. Horizontal-only at full stair capacity is implemented in the fallback but not separately qualified.
- Footing-loss test uses existing capacity-release checkpoint; removes two unrelated staircase pairs and clears one empty stockpile before initial route publication. Footing 206 is explicitly excavated after initial carve; no post-loss clearance, relocation or extra material, with established cooling policy. Not spontaneous geological degradation.
- Mixed fixture advances the existing capacity checkpoint 88 ticks, inserts a natural soil barrier at 375, heats landing 471, and places the worker within its existing connected component before journaling; subsequent selection, both carves and reconstruction are entirely simulated. No added masonry kits.
- Allocation sweeps qualify scoped mixed publication and two carves, not environmental failure or whole-tick rollback. Initial combined sweep interrupted after all three sweeps and ascent; split registered cases pass individually.
- Shared library and probe compiled Release -O1 -DNDEBUG; directly compiled recovery/atomic/staircase tests use Clang -O0 -DNDEBUG. Historical exclusive terrain and staged atomic tests hit 25-second CTest timeouts; no assertion failure observed before timeout.
- Original final-barrier no-clearance scenario remains unresolved. Geological degradation, recovery from spontaneous environmental foundation loss, excavation-produced construction materials, large-world memory and latency qualification remain outstanding. Windows and licensed Unity NOT_RUN.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine natural_frontier_restore_tests -j1
ctest --test-dir build -R "^physical_bridge_(footing_restore|mixed_frontier.*)_tests$" --output-on-failure
python validation/stage444/replay-batch.py --one build/libFortressEngine.so stage444/fixtures/footing_restore.initial
python validation/stage444/replay-batch.py --one build/libFortressEngine.so stage444/fixtures/mixed_frontier.initial
```

Linux direct-test fallback used `clang++ -std=c++17 -O0 -DNDEBUG -DDF_BUILD -Iinclude tests/natural_frontier_restore.cpp -o build/natural_frontier_restore_tests`. Run each fault case separately to avoid the execution environment limit.
