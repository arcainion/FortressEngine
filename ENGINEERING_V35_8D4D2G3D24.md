# FortressEngine v0.35.8d.4d.2g.3d.24 — Bounded hydraulic displacement and competing debris impacts

Baseline: v0.35.8d.4d.2g.3d.23. Native feature 111, ABI 1, envelope 76 and latest command 102 unchanged. No new native exports or managed bindings required.

## Production changes

- Extract a pure hydraulic displacement planner with transfer entries, remaining volume, visited count, probe count and admission-limit indicator. Only a fully feasible plan is committed by the existing burial path. The existing preconditions, deterministic neighbor order and authoritative commit order are preserved.
- Use hash membership for visited cells, never hash iteration for ordering. The frontier is an ordered FIFO vector. Stop when the 4096th cell has been admitted and evaluated instead of scanning the rest of the frontier. No authoritative counters or new serialization data are added. Legacy immediate-neighbor search is retained.

## Executable evidence

GCC 14.2 Release `-O1 -DNDEBUG`; compile each target independently. CTest 6/6 selected freshly compiled suites passed in 2.48 seconds, 134 registered tests. See `validation/ctest-stage324.log`.

- `structural_hydraulic_budget_tests`: controlled terrain winding channel, 30,683 water units; 4096 visits; partial one-unit transfer proposed but two units cannot fit within budget. Direct planner and burial preflight preserve entire checkpoint. Move two available units within the boundary; exact final-cell success, all water conserved, actual burial and logistics audit pass. These are controlled internal terrain/water fixtures, not public terrain generation or rescue completion tests.
- Competing capacity: controlled geometry and initial water/worker placement, then public journaled supply and water commands. Two kits supplied in reverse landing-key order. Both preflight plans independently feasible, but first landing consumes shared capacity; second injury-only. 24 units conserved, original two UIDs preserved, two impacts, one burial. At population 2 and 512, all alive after the impact tick. Exact checkpoint load/replay and ownership audit. The 510 additional workers are outside the sealed impact region; this is not 512 simultaneous casualties or full rescue recovery. Both fixtures are reproducible from their recorded initial snapshots and journals.
- Saturated branching-volume fixture compares original feature-110 traversal implemented as a reference in the test against feature-111 planner. 64 varied capacity cases have identical transfer arrays, remaining volume, visited count, and limit status. Saturated case: 24576 versus 23639 neighbor examinations. 31 paired timing trials, recorded median 2379.41 vs 686.8 microseconds (3.46x faster, 71.1% lower time). Same fixed trial ordering; no claim of universal whole-engine performance or hardware-independent results. `validation/stage324-budget-expanded.log`.
- Prior extended hydraulic, hydraulic debris, rescue gravity, structural hydrology and debris disaster suites pass. Existing small actual staircase collapse beneath rescuer requalified; no new three-structure combined 512-worker rescue scenario.

Initial test compilation encountered nested main conflict; fixed with explicit guard in prior test. Initial competing fixture attempted public supply into depth-seven water; correctly rejected, fixed by supplying before adding water. Logs retained. Existing compiler warnings remain.

## Native compatibility

`validation/stage324-native-compare.py` compared actual compiled feature 110 and 111 libraries: all 21 unique recorded journals byte identical to expected checkpoint, including new 2- and 512-worker competition journals. Additionally two historical 512-worker wet disaster journals with extended activation inserted produce identical checkpoints across both versions and original inner payload. All 160 `df_*` exports identical. No new save format, command, or ABI. Full native suite, Windows/MSVC and Unity consumer not executed.

## Outstanding

- Combined three completed structure collapses with 512 workers, actual third collapse burying assigned rescuer, full recovery following competing hydraulic displacement, long-distance simultaneous hydraulic displacement in populated worlds.
- Pressure gradients, porous debris and submerged excavation, mechanical mass conservation. Current model is capacity-based, not a pressure solver.
- Persistent terrain-blocked workshop registry, fully incremental ordinal indexes, structural worklist timing optimization.
- Full 134-suite native regression qualification and Windows/Unity build.
