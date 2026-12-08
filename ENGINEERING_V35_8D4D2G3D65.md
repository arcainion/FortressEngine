# FortressEngine v0.35.8d.4d.2g.3d.65 — Production-aware structural demolition

## Release disposition
TARGETED_VALIDATED and selected COMPATIBILITY_VALIDATED. The full native and Unity release gate remains open.

Baseline: cumulative v0.35.8d.4d.2g.3d.64 archive (2,964 entries, CRC integrity verified, SHA-256 `964568825aad8c421afa2a2a0b69c1874c2704551896a93ed8efe8fe22ca2c29`). Actual production modifications in `src/engine.cpp`, `include/fortress.h`, and Unity P/Invoke and managed wrappers. All previous public exports preserved. Native feature 152, ABI 1, envelope 107, journal activation 138. 287 registered tests; 59 selected passed, 228 not run. 103 selected journal fixtures passed byte-identically using the built shared library, including all 99 selected predecessor fixtures.

## Production changes
- `df_enable_production_demolition` is idempotent, requires operational demolition mode, journals command 138 with zero payload. Activation may occur in an existing world. Envelope 107 uses the same demolition job payload as 106; its version distinguishes the new mode, restoring all previous prerequisites. Historical 101–104 and 106 behavior is unchanged. Nested history envelopes 100 and 105 remain supported by the loader.
- In the new mode `demolition_reservations` adds kind 8 for every held state-13 industrial input. The worker ID is the owner of the active hauling transaction, subject is the actual held item's physical UID, coordinates identify the workshop and progress is 13. The active carrier remains kind 6. The report sorts by kind, worker, subject; one cancelled transaction can generate multiple records, not multiple cancelled workers. Legacy mode retains its one carrier record. The underlying haul reconciliation already protects connected multi-input transactions in feature 151; this increment adds explicit full input identities and executable evidence, not a new smelting scheduler.
- Kind 9 identifies active structural construction work: worker, kit UID, construction target coordinates, workshop work progress. Before removing the candidate structure on the canonical checkpoint clone, capture supported active construction reservations. After deconstruction, gravity and existing haul reconciliation, reconcile newly unsupported reservations using the same terrain/support predicate as `haul()`. If their terrain becomes invalid, call the existing `drop_haul` on the clone. This catches support loss before any completed dependent structure exists. An already unsupported construction is not newly cancelled by this extra check. Kind 6 still identifies the corresponding haul, so the two rows can share a UID intentionally. The live world is not modified during preview.
- Immediate and scheduled operational guards both consume the same nonzero loss count, so they defer destructive edits that would cancel these reservations. Existing aggregate structural impact fields retain their old meaning. No changes to command 128, physical item formats, deterministic worker ordering, or the 28-byte reservation record layout.
- No ordinary mining protection was implemented: the public mining designation is rejected when structural mode is enabled, so the proposed check would not address a reachable structural-mode workflow.

## Executable evidence
All new cases use public commands and actual tick-driven movement; no worker positions, needs, job progress or reservations are staged. Tests audit physical logistics after ticks, assert canonical checkpoint round trips and complete journal replay.

| New test | Observed result |
|---|---|
| Two-input smelting | Actual ore carrier worker 2 UID 2, held coal UID 3 at tick 48. Legacy operational mode returns only kind 6; new report returns 6 and 8. Old structural guard allows bridge removal and releases held transaction; new operational guard rejects unchanged. Scheduled demolition at tick 66 only after all inputs have reached workshop and the transaction is still intact. Both original inputs retired by successful smelting at tick 96, iron bar UID 4 at workshop. |
| Three-input masonry kit | Actual active carrier worker 2 UID 3, held block UID 2 and iron bar UID 4 at tick 48. Report returns kind 6 and two kind 8 rows in UID order. Counterfactual structural-only removal releases held inputs. Scheduled demolition tick 67, all inputs already staged; original transaction finishes tick 92, masonry kit UID 5. |
| Pending floor support | Column physically built first. At tick 59 the kit UID 2 is actively carried for an unfinished floor; no live dependent loss, worker exposure or rescue loss. Feature 151 mode reports no reservation loss and permits demolition, causing the haul to cancel next tick. Feature 152 returns kind 6 and kind 9 for worker 2 UID 2 and rejects unchanged. Queue column demolition before construction finishes; guard preserves it until floor completion at tick 91. Queue floor demolition, both safely removed by tick 115. Two physical kit records retained, no replacement supply. |
| Activation/persistence | Null and missing prerequisite rejected, activation idempotent, envelope 107 round trip, valid-checksum excessive queue count rejected, malformed nonzero command 138 payload rejected, activation journal replay identical. |

Smelting and masonry tests specifically establish that the guard does not prohibit removal merely because production is ongoing: once the carrier and every input are on the workshop bank, the transaction no longer needs the bridge. They verify current transaction completion, not future workshop access or worker escape routes. These are continuous public-only qualification scenarios, not proof of a natural last-service-tick race.

Native ctypes consumer `validation/stage365-native-production.py` independently reconstructs prefix checkpoints from new fixtures, calls feature 152 through the shared library, verifies envelope and idempotent activation, exact kind/UID records, 28-byte record size, short-buffer atomicity, and checkpoint-preserving rejection. No managed runtime was exercised.

## Qualification matrix
- Fresh Release shared library: PASS. GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, `-O1 -DNDEBUG`.
- Four new native direct-source CTest cases: PASS (`stage365-qualified-tests.log`).
- Three prior scheduled-operations entries and one prior smelting entry freshly compiled: PASS (`stage365-compat-tests.log`).
- 51 ABI-linked previous entries freshly compiled and run: PASS (`stage365-abi-build.log`, `stage365-abi-tests.log`).
- Total selected: 59/59; full 287 entries not run (228 outstanding).
- Selected historical/new native shared-library replay: 103/103 (`stage365-native-replay.log`); four new triples under `stage365-fixtures`.
- Native exports: 207; all previous 206 preserved (`stage365-native-exports.txt`).
- C# native declaration and managed feature-gated wrapper added. Windows/MSVC and Unity runtime NOT_RUN. Allocation failure rollback, complete historical replay corpus and full native gate NOT_RUN.
- Actual separate build commands and reproducible checks in `stage365-build-reproduction.txt`.

## Exploratory issues and decisions
The initial smelting test required the bridge to remain until the final iron bar was created. That assumption was too restrictive: diagnostic execution showed the transaction intact on its workshop bank after tick-66 demolition. The final tests assert actual input staging before removal and successful original-material production, rather than artificially blocking safe demolition. Earlier exploratory logs are retained; the diagnostic's final 'demolition' field was the final tick rather than removal tick, corrected in final tests. Initial investigation of mining identified its structural-mode public API exclusion, so no mining feature was retained. Production protection is opt-in to avoid changing historical scheduled demolition behavior. No broader performance improvement is claimed.

## Remaining work
Reconstruction-dependent rescue and distinct replacement rescuer following foundation failure; general dependent hazard evacuation and persistent routes; worker egress/connectivity after safe operational demolition; future industrial order/service accessibility beyond active reservations; natural last-service-tick operational races; actual impact-induced demolition replacement; asynchronous geological provenance; persistent alternative-prefix rescue discovery; integrated structural/industrial disaster recovery; adversarial scheduler fairness; full cross-platform regression and replay gate. No claim that these are complete.
