# FortressEngine v0.35.8d.4d.2g.2c.3 — Coupled flooded emergency recovery

## Baseline and release contract

Cumulative baseline: `FortressEngine-0.35.8d.4d.2g.2c.2.zip` (feature 80).
Current feature: 81; ABI 1; save envelope 61; latest journal command 87. No additional serialized fields or ABI functions. Existing Unity bindings remain applicable. Cross-version replay involving corrected rescue/escape behavior is not qualified.

## Production changes

`src/engine.cpp`:
- `escape_step`: with surface-aware navigation enabled, require `gravity_landing(b)==b` when exploring unrestricted flooded cells. This rejects unsupported space while retaining physically supported depth-seven cells and directional staircase compatibility. Legacy escape behavior is unchanged when surface navigation is disabled.
- `rescue_path_step`: exclude nonwalkable worker origins during persistent ranking and candidate execution when surface navigation is enabled. A submerged or unsupported worker must not reacquire a rescue assignment before emergency evacuation. Existing reservation cancellation and physical resource ownership remain authoritative.
- Bump native feature version to 81.

## Executed qualification

`tests/structural_hydrology.cpp` extends the existing registered suite, retaining the previous three branches. The eight branches cover:

1. Public-command flooded worker and original resource landing at depth 7, water accounting, checkpoint and replay.
2. Concurrent persistent rescuer fall, replacement and recovery, 20 ticks, with hydrology active but dry rescue site.
3. Actual wet geological collapse; seven units conserved, no water in solid terrain; checkpoint and replay; 1 tick.
4. Public drainage and restoration of access using legacy stairs; stockpile flooded-capacity exclusion and restoration; original UID delivered in 7 ticks; malformed envelope 61 with valid outer checksum rejected; checkpoint and replay.
5. Actual worker evacuation from a flooded corridor; 101 ticks of water conservation and ownership checks; checkpoint and replay.
6. Unsupported shallow escape rejected in favor of supported alternative; direct invocation of production search with an explicitly initialized search budget and public terrain/water commands. This is a search-level fixture, not a separate full-tick evacuation/replay experiment.
7. Actual burial followed by naturally scheduled persistent concurrent rescue; public water commands submerge assigned rescuer and cancel reservation; replacement and victim recovery in 20 ticks; checkpoint and replay. This qualifies one flooded rescuer scenario, not multiple simultaneously flooded victims.
8. Remote held industrial input falls into depth-seven water; transaction cancellation; public drainage and legacy staircase access restoration; autonomous original queued order consumes three original input UIDs and creates exactly one masonry kit. Water conservation and ownership checks during resumed production, checkpoint and replay.

Eight experiment branches passed, suite runtime 0.04 s in the final CTest run. Seven structural suites and four fluid suites passed (11/11; 2.00 s total). Standalone Linux shared library compiled. Configuration: CMake Release, `-O1 -DNDEBUG`.

Final evidence: `validation/ctest-hyd3-coupled.txt` (branch output), `validation/ctest-hyd3-all-final.txt` (11 suites), `validation/build-hyd3-fluid-final.txt` (shared library and linked suites), `validation/ctest-hyd3-structural-all.txt` (7 structural suites), `validation/configure-hyd3.txt`. Initial failures retained: wrong staircase function arity; initial recovery test omitted persistent rescue prerequisite for legacy stairs; compilation timeout during compatibility target group. Corrected through the documented retry builds. No failed behavior remains in the final selected suite run.

## Remaining acceptance gates

| Gate | Result |
| --- | --- |
| Actual flooded worker evacuation | PASS |
| Surface-aware emergency escape | PASS (direct search fixture + actual corridor evacuation) |
| Persistent concurrent rescue in flooded terrain | PASS (assigned rescuer submerged) |
| Replacement rescuer during coupled disaster | PASS |
| Original submerged resource recovery | PASS |
| Flooded stockpile capacity restoration | PASS |
| Industrial production after drainage | PASS |
| Multiple cascading wet geological collapses | NOT_RUN |
| Independent qualification of all collapse execution variants | NOT_RUN |
| Long-duration water conservation | PARTIAL (101 ticks in coupled world; longer stress pending) |
| Malformed envelope 61 with valid checksum | PASS |
| Authoritative resource ownership audit | PASS (targeted) |
| Byte-identical checkpoint restoration | PASS (targeted) |
| Public-command deterministic replay | PASS (targeted; direct search fixture excluded) |
| Seven current regression suites | PASS |
| Prior fluid compatibility suites | PASS (four selected) |

Full 107-suite regression, Windows native compilation and Unity runtime execution not performed. Thermal simulation and hydraulic boundaries remain excluded from combined structural hydrology. Drainage and access restoration are player/public commands; autonomous drainage or autonomous staircase reconstruction are not implemented. Physical water model remains voxel-volume based rather than momentum/pressure based.

Qualification: COUPLED_FLOODED_RESCUE_AND_INDUSTRIAL_RECOVERY_VALIDATED — PARTIAL_CASCADE_AND_STRESS_QUALIFICATION.

## Recommended next target

v0.35.8d.4d.2g.2d — Comprehensive concurrent disaster and cascading wet-collapse qualification. Require multiple physically distinct and interacting wet collapses; test reachable standard/incremental/localized collapse paths independently and document unreachable feature combinations; multiple simultaneous victims and interrupted rescue assignments; repeated flooding and drainage; simultaneous industrial recovery; conservation, identity, deterministic checkpoints and replay over at least 1,000 ticks; larger-world performance and all 11 selected compatibility suites. Do not treat unexecuted cases as passing. Foundation-connected structural support is the next major architectural milestone after this closure.
