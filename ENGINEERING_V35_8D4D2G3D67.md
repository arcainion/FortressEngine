# FortressEngine v0.35.8d.4d.2g.3d.67 — Emergency recovery closure increment

## Release gate

TARGETED_VALIDATED and selected COMPATIBILITY_VALIDATED; not a final 3d series release.

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.66.zip`, SHA-256 `9411b02efcbe5a2b9a5e8530b3336aaca8eb146ae843958b9839bd000fbde4e5`; ZIP integrity verified, 3,033 files. GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1; Linux Release `-O1 -DNDEBUG`.

## Production defect and correction

The fatal foundation scenario exposed a liveness defect in `DFWorld::haul`: final structural construction rejected *any* worker record at the target, including a deceased worker who can never leave. In a pre-failure checkpoint comparison without the correction the victim was successfully rescued but the foundation remained destroyed through tick 478 (the exploratory baseline run also failed to rebuild within 250 ticks after collapse). The first corrected implementation allowed the rebuild but could not restore the final checkpoint, because `BurialLedger::validate_world` requires a record for every worker inside a solid tile, including the deceased.

Feature 154 introduces opt-in `df_enable_fatal_recovery` (general reconstruction prerequisite, idempotent; command 140). Living worker occupancy still prevents completion. A deceased worker's retained coordinates no longer indefinitely block construction. If a solid wall or column will encase a deceased worker record, prepare a copy of the authoritative burial ledger and record the occupancy before completing the construction. Install the ledger when committing the solid tile. Do not change health, impact deaths or rescue success counters. No corpse item is created and no worker record is teleported. Existing dead-worker rescue eligibility remains unchanged. Re-excavation clears the occupancy record without increasing the successful rescue count. This is an engineering treatment of historical worker records, not a simulation of corpse recovery, transport or funerary services.

Checkpoint envelope 109 is a 16-byte outer wrapper (magic, version, inner length, checksum) over the exact earlier checkpoint. It checks length, checksum, inner version and general reconstruction prerequisite, and rejects recursively nested envelope 109. Existing envelopes are unchanged if the feature is not enabled. Unity C# P/Invoke and feature-gated managed wrapper added. ABI remains 1; 209 exports, all 208 baseline exports retained.

## Executable emergency qualification

### Fatal physical foundation failure with distinct replacement

Three-worker 32x32x8 fortress; five actual physical constructions, mirrored primitive access for the replacement rescuer. Stage positions before the emergency and stage worker 2 health at 200/10000 so that one-level gravity impact (250) is fatal. No worker relocation, resource injection or replacement kit supply after the emergency starts. Public geological burial and public foundation excavation; rescue, impact, repair and replacement all execute through actual ticks.

| Event | Tick |
|---|---:|
| Active worker 2 reservation, foundation excavation | 351 |
| Replacement worker 3 admitted | 352 |
| Victim 1 recovered | 369 |
| Foundation rebuilt | 418 |
| Both dependent staircases rebuilt | 478 |

Preview: two dependent losses, one affected worker, one lost rescue assignment, five detailed records. Original reservation cancelled. Worker 2 died from actual fall; worker 3 replaced worker 2. Victim health at completion 8100/10000; victim and replacement alive. All six original physical item records retained, five incorporated; foundation UID 1 and affected stairs UIDs 4 and 5 restored, histories 1/2/7/4 and 1/2/9/4 respectively. Corrected world and independently restored world compare byte-identically on every tick; final checkpoint and command replay match. Deceased occupancy is recorded inside the rebuilt wall; independent re-excavation clears it and keeps rescueRecovered at 1. Earlier mode from identical pre-failure checkpoint still cannot rebuild the wall through tick 478.

### Reconstruction-dependent rescue with controlled negative comparison

Requalified and strengthened the existing offset-stair scenario against current general reconstruction and cause-specific history. Four physical staircase endpoints. Initial worker positions staged; a spare physical kit is supplied *before* the disaster. Remove two primitive alternate stair access endpoints before the emergency. Public staircase removal interrupts the active rescue; current reconstruction policy suppresses deliberate removal, so public re-enable is required. The parallel comparison world explicitly disables the destroyed stair's reconstruction and remains buried, unrepaired and alive through the successful world's recovery tick. Main world remains buried and unassigned until the repaired route becomes available, then physically traverses the repaired edge.

| Event | Tick |
|---|---:|
| Four original endpoints constructed | 315 |
| Active rescue / deliberate removal / re-enable | 316 |
| Destroyed staircase rebuilt | 343 |
| Victim recovered | 357 |

Victim health 6950/10000 at recovery. Replacement physical kit UID 5 is incorporated; original destroyed stair kit UID 2 remains present and unconsumed; no material supplied after incident. Checkpoint and replay exact. This proves a recovery dependent on restored staircase access (not specifically a foundation repair). The combined scenario in which victim recovery requires a reconstructed foundation, rather than the separate alternate rescue and subsequent foundation reconstruction, remains outstanding. No claim of original-kit reuse in this particular staircase experiment.

### Activation/persistence

Reject null and unmet prerequisite, idempotent journal activation, envelope 109 over baseline 99 and nested scheduled egress envelope 108, three checksum-valid malformed envelopes rejected (length, recursive version and unsupported inner version), malformed command 140 rejected. All restoration and replay assertions passed.

## Qualification evidence

- Three new registered direct-source tests: `structural_emergency_closure_{fatal,dependent,activation}_tests` all passed, freshly compiled.
- Seven previous direct-source tests freshly compiled: all five structural stair reconstruction modes and indexed-prefix fatal/burial; 7/7 passed.
- 51 previous ABI-linked executables reused from build66, explicitly loading the new build67 shared library (`stage367-abi-link.txt`); 51/51 passed.
- 61/61 selected executable entries passed; 294 registered entries, 233 not run. The three additional structural hazard provenance executable modes were not run as their compilation did not finish within the multi-target command timeout. Existing hazard provenance replay fixtures passed.
- 111/111 actual native-library distinct selected replay fixtures: 107 retained plus four new (`closure_dependent_construction`, `closure_dependent_emergency`, `fatal_physical_foundation_replacement`, `fatal_recovery_activation`). Byte-identical output. Not the entire historical corpus.
- Export list 209; `comm -23` against predecessor empty. No ABI layout changes.
- Historical exploratory logs deliberately retained: first fatal case exposed construction blockage; second exposed burial occupancy validation; final tests pass. Multi-target compilation interrupted after two targets linked. No Windows/MSVC, Unity runtime, full suite, allocation-failure rollback, general corpse handling or arbitrary foundation-dependent rescue qualification performed.

## Reproduction

See `validation/stage367-build-reproduction.txt` and `validation/stage367-*.log`. Direct-source tests contain the actual production engine translation unit, not a separate simulator. `stage367-native-replay.py` loads the actual compiled shared library.

## Fixed series closure scope

v3d.67: replacement following actual physical foundation failure and repair-dependent staircase recovery qualified, fatal construction obstruction corrected. Integrated foundation-repair-dependent rescue remains an explicit qualification item; do not expand the feature family indefinitely. Next v3d.68: generalized safe evacuation (dry and thermal-safe routes, dependent hazard-region evacuation, persistent evacuation reservations), with the remaining integrated rescue case if feasible. v3d.69: integrated disaster resilience; v3d.70: scheduling/performance closure; v3d.71: native qualification freeze; v3d.72: platform/Unity qualification; v3d.73: proposed final series release subject to measured gates. These are planned milestones, not guaranteed completion dates.
