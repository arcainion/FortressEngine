# v0.35.8d.4d.2g.4.56 — Sustained concurrent hazard and replay qualification

Status: `TARGETED_VALIDATED_HAZARD_RECOVERY_REPLAY_ASSERTIONS_COMPLETE_SERIES_OPEN`. Qualification-only increment; production engine source and shared library are byte-identical to the verified v4.55 freeze. No new feature, ABI, checkpoint envelope, journal command or arbitration policy. All 1,562 baseline input hashes and archive CRC verified. New optimized native test executables were built against the frozen source.

## Hazard recovery

Starting from the existing `stage456/fixtures/topology_control.expected` (tick 509, two live distinct worker-owned projects), enable concurrent disaster, cross-level and recovery-liveness policies and record the activation and heat inputs. Four tests heat the initial barrier of one slot to at least 600 before a step; the held variants restore that threshold before each of the first 30 steps while the barrier is solid. Thermal diffusion may lower temperature within a step. No worker relocation or extra materials. Each test asserts immediate peer assignment retention, affected route replacement, capacity invariant, authoritative logistics audit, canonical restoration at every step and byte-identical replay. Both original materials must install. Physical carve evidence is attributed to the recorded project objective, not inferred from successful installation.

| Scenario | Kit 4 installed | Kit 5 installed | Peer physical carve | Affected objective physical carve | End tick |
|---|---:|---:|---|---|---:|
| Primary pulse | 723 | 658 | yes | yes | 723 |
| Secondary pulse | 671 | 594 | yes | no observed | 671 |
| Primary held 30 steps | 669 | 791 | no observed | yes | 791 |
| Secondary held 30 steps | 600 | 595 | yes | no observed | 600 |

Initial secondary-pulse and primary-held experiments failed a stricter assertion requiring both affected and peer objectives to carve. Both installed both materials. The final test retains those distinctions: primary pulse requires both carve flags, secondary modes require peer carve, primary held requires affected carve and both installations. The primary held run loses the peer route after tick 510, so it does not establish uninterrupted peer progress under sustained hazards. Four final CTest cases passed. New replay triples are in `validation/stage461/fixtures`.

## Exhaustive cross-level descent publication

Added a separate full fault-sweep case to `tests/recovery_liveness.cpp`. The prior bounded 64-position case is retained. The full case reproduces the real primary-death trajectory through tick 608, isolates the scheduled tick-609 publication, verifies the three-stage route and iterates allocation injection until the first non-injected success. 850 injected allocation rejections passed unchanged canonical checkpoint, logistics audit and same-world retry with expected output. Historical hazard exhaustive sweep (638), primary-death and burial cases and sampled publication case also passed. This is scoped transaction atomicity, not whole-tick or large-world qualification.

## Replay and platform evidence

All 433 distinct fixture assertions completed using the hash-matched v4.55 optimized shared library: every result is printed only after independent journal replay, byte comparison, logistics audit and canonical save. 432 had successful isolated subprocess receipts in the batch runner. `stage370-fixtures/closure_full_queue.initial` timed out in the initial 25-second batch; the isolated retry wrote PASS after the checks, but the outer execution wrapper timed out before returning a clean process receipt. No replay mismatch observed; complete clean-exit execution receipt remains open for that one fixture. Raw batch and retry logs retained. Nine fresh native CTest cases passed out of 587. Source-level ABI audit: 284 signatures, 39 structures, 274 fields. Fresh native consumer build with existing hash-matched shared library: 284 exports, 100 checkpoint cycles, 20,000 paired ticks and 10,000 continuous ticks. Windows qualification inventory and managed/native replay count assertions updated to 433; auditor synthetic tests 14/14, no Windows or Unity runtime execution.

## Remaining gates

Genuine mutual topology deadlock was not reproduced; no arbitration code introduced and fail-closed peer protection unchanged. Both original objectives recovered under each tested heat condition, but sustained unaffected peer execution in the primary-held case remains unqualified. Large-world active-project canonical rollback remains open. Full native regression acceptance, clean process receipt for the final replay and Windows/MSVC and licensed Unity execution remain open. Next increment should focus on a valid two-sided conflict fixture, measured safe arbitration (not forced excavation), live-project canonical resource qualification and full native/platform closure. The existing replay assertion evidence remains attributable to the unchanged engine hash.
