# FortressEngine v0.35.8d.4d.2g.3d.48 — Extended mixed-level approaches, bounded discovery and queued rescue recovery

Cumulative baseline: v0.35.8d.4d.2g.3d.47 (native feature 134; archive SHA-256 `3ff740a7921cd60f76ad0ab2b43380851d5c56a4a763612e419a9427c2e6855b`). Release candidate: feature 135, native ABI 1, save envelope 94, activation journal command 120. Targeted and selected compatibility validation, not fully qualified.

## Production changes

- New tick-zero, idempotent opt-in `df_enable_extended_approach`, requiring mixed-level access. Added native declaration, shared-library export, C# P/Invoke and guarded managed wrapper. Earlier feature modes remain available. Existing signatures and earlier checkpoint layouts are unchanged.
- Extend off-level horizontal route allowance from two to four steps, retaining three monotonic stair transitions, eight total approach/excavation steps and three wall barriers. Both discovery and authoritative route geometry/load validation use the new limit. All intermediate travel must be dry, open, structurally safe and connected; vertical movement uses directed stair edges. No intermediate excavation or vertical detours.
- Extended-mode prefix probes are capped at 512 per worker instead of 256. Before starting an off-level attempt, reserve enough remaining counted global budget for one worker attempt, 512 prefix probes and the shared 256 alternative-excavation probe allowance. If insufficient, stop that victim's worker scan without advancing the durable worker cursor past the deferred attempt. The victim scheduler still rotates among victims. Manhattan lower bounds discard prefixes that cannot fit the eight-step path budget (plus final victim adjacency). Global counted search ceiling remains 4,096. Worker attempts remain capped at 128 per victim per tick. This is conservative admission, not persistent BFS frontier resumption, and may leave unused global budget. The per-worker cap can still truncate a search, and a first canonical prefix per tile can omit alternatives.
- Save envelope 94 preserves the stacked-route record structure of 92/93 while enabling extended validation. Envelope 93 rejects the tested active route requiring four off-level horizontal steps; malformed tile indices with recomputed checksums and malformed activation command payloads are rejected. Tick-zero activation itself is replay-tested.

## Executable qualification

Native shared library and selected test executables built with GCC 14.2.0, CMake/Ninja, C++17, Release `-O1 -DNDEBUG`. No compiler/link failures in final builds. Compiler warnings and one recovered Ninja log warning from overlapping build invocations are retained. Use sequential commands in `validation/stage348-build-reproduction.txt` to reproduce.

| New scenario | Evidence |
| --- | --- |
| Four-horizontal-step offset ascent | First vertical transition tick 1; recovery tick 18; two actual vertical moves; original UID 1 preserved. |
| Four-horizontal-step offset descent | Recovery tick 18; two actual vertical moves; original UID 1 preserved. |
| Delayed stair removal and repair | Two intervening ticks; recovery tick 20. |
| Delayed flood drainage | Seven water units, three intervening ticks with water conserved; flooded checkpoint restored; public drainage at tick 4; recovery tick 21. |
| 1,000 workers / twelve simultaneous victims | Eight active route slots reached; all twelve victims admitted and recovered by tick 27; 24 vertical moves; all workers alive and 12 original UIDs preserved; peak 1,200 counted probes. |
| 65-worker discovery budget pressure | 63 blocked off-level workers and one feasible rescuer; first tick 3,348 counted operations, durable cursor 29; checkpoint retains cursor; worker 65 admitted later; victim recovery tick 17. |
| Natural cooldown and ordinary worker wake | 72 burial impacts in a 74-worker fixture; victim 6 enters cooldown naturally at tick 11; staged worker placement checkpoint; ordinary hauling moves worker 74 and clears cooldown at tick 16; assigned worker 74 recovers victim at tick 30, victim health 7,550. |

All seven new tests include actual native simulation ticks, public impact-triggering resource supply, ownership audit, checkpoint byte equality and deterministic replay from the documented initial or staged checkpoint. The cooldown fixture independently replays the 442-command initial disaster to natural eviction (tick 11), then stages worker 74's position and replays the ordinary movement and recovery phase; it does not claim public-only continuous movement from the original remote enclosure. Only the target victim's recovery is asserted, not survival or recovery of all 72 victims. Delayed flood testing uses public water commands and explicit drain, not automatic pump operation. Stairs are primitive public placements, not newly constructed physical stair kits. Population counts are not simultaneous rescue counts. Peak counted work is not a wall-clock or memory benchmark.

Five selected feature-134 native regression entries also passed; 12/12 selected CTest entries. Registered suite count 215. The actual shared library retained all 177 prior `df_` exports plus the new activation (178 total); ABI 1 verified. The previous 18 selected historical shared-library fixtures remain byte-identical, including the 790-tick triple-disaster journal. 27/27 distinct selected native shared-library fixtures passed byte-identically (18 retained plus nine new, including separate natural eviction and staged wake phases). New fixture evidence is in `validation/stage348-fixtures/`; run `validation/stage348-native-replay.py` for cumulative selected replay. Failed exploratory cooldown fixture attempts (wrong victim ID) were retained in logs; they are superseded by the successful registered scenario.

## Open qualifications

- Fully public-only continuous cooldown-to-recovery across initial disaster and worker arrival without staged reposition; actual replacement rescuer after new mixed-level interruption; physically constructed offset directional staircases.
- Persistent mixed-level prefix frontiers, alternate-prefix completeness, precise topology dependencies, and per-worker cap exhaustion recovery. No unrestricted 3D routing or safe vertical excavation.
- Combined mixed-level infrastructure/industrial disaster recovery and sustained flooding with autonomous drainage; larger queue and frontier saturation, tick-time and memory profiling.
- Full 215-test suite, complete historical corpus, Windows/MSVC build, Unity runtime consumer and full release qualification remain NOT_RUN.

Broader bridge/load, construction lifecycle, agriculture and economy roadmap milestones remain open. No claim of full production readiness.
