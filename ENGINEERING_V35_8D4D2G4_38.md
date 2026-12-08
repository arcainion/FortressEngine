# Current v0.35.8d.4d.2g.4.38 — Capacity-aware original repair frontier

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 205, ABI 1, envelope 154, command 188; 266 exports. Fresh native 173/510 (113 prior v4.37, one new, 59 recovered historical direct cases); independent replay 131/388. The original capacity-release failure is resolved in 495 ticks with 7/7 original kits, a single natural staircase 374→470, and 15/16 slots occupied. New opt-in mode prioritises a direct natural stair to a reachable original kit's inaccessible deck-repair frontier when capacity is scarce. Publication at tick 89, carve at 108, actual ascent at 183. Fault sweeps pass 162+649 rejections; checksum-valid unrelated-kit record rejected; invalid command 188 rejected. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_38.md` and `validation/stage443/release-gates.json`.

**Next:** v4.39 — Autonomous vertical-route restoration after actual footing loss, capacity-aware mixed repair-frontier goals, environmental degradation specification and qualification, broader rollback-scale and regression/replay coverage. Preserve original physical materials and fail closed under impossible topology.

---

## Implementation and evidence

The original capacity-release checkpoint was exercised without relocation or added kits. Baseline stall topology in `validation/stage443/baseline-topology.log` shows isolated bank 386 and restored columns but all four destroyed decks. A direct candidate at 302 was protected; the valid alternate lower/upper 374/470 reaches the bank. Existing two-spare planning fills both slots without connecting the bank. New mode stores a frontier goal using original deck kit ID and kit2=-1 in envelope 154; prior formats reject that sentinel. The stage must be an existing legal bridge repair stage, safely connected to the proposed landing; the original kit must be available to the worker. Scope is single vertical carve, with no artificial connectivity.

## Limitations

- Frontier route is limited to a single upward carve when 14 or 15 natural stair pairs are installed, with one living worker, an accessible original deck kit and an inaccessible grounded repair stage. Search radius 16, up to 2048 expansions, within the existing shared budget.
- Original capacity-release checkpoint unchanged; pre-existing 14 natural stair pairs prepared in historical controlled fixture. Existing cooling policy retained.
- Publication and carve fault sweeps qualify scoped transactions, not whole-tick rollback.
- Optimized standalone test compilation interrupted; direct tests rebuilt using Clang -O0 -DNDEBUG; shared library and linked tests built Release -O1 -DNDEBUG. Two lengthy directly compiled cases not completed after retries.
- Spontaneous geological degradation and autonomous post-footing-loss access restoration not implemented or qualified. Original unchanged final-barrier topology remains unresolved.
- Windows and licensed Unity not run; large-world rollback memory and latency not run.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine natural_access_recovery_tests -j1
ctest --test-dir build -R "^physical_bridge_capacity_frontier_tests$" --output-on-failure
python validation/stage443/replay-batch.py --one build/libFortressEngine.so stage443/fixtures/capacity_frontier.initial
```
