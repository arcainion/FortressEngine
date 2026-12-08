# FortressEngine 0.35.8d.4d.2g.3d.43 — Reactive emergency admission

Baseline: cumulative `.3d.42` (feature 129). Feature 130, ABI 1, envelope 89, activation journal 115. Source-only cumulative release; Linux native targeted qualification, not a full Windows/Unity release gate.

## Production changes

- New opt-in `df_enable_reactive_access` requires adaptive access at tick zero and is idempotent. Native header and managed Unity binding/activation updated. Envelope 89 wraps exactly envelope 88 with a 16-byte wrapper and no new per-victim state. Loader verifies wrapper length, checksum and nested version. Journal command 115 accepts only zero arguments.
- Reactive terrain wake-up compares phase-local chunk mutation revisions, conservatively testing changed chunks intersecting a victim's radius-ten horizontal dependency region and foundation/overhead levels. Runs at structural, rescue, hydraulic, thermal and worker/production phase boundaries. The baseline revision is local to a tick, so checkpoint loading cannot itself trigger a wake. Public mutation wake-up from feature 129 remains unchanged.
- Worker-triggered wake-up compares available worker origins at tick start and end. Living, unburied workers with eligible open origins are considered, excluding active emergency reservations. A worker entering the same-level radius-nine footprint or becoming available within it wakes the cooled search. Movement within the footprint is not a new entry. Ordinary work may be interrupted by the existing rescue scheduler. The check does not assert that a worker has a feasible route; authoritative safety, deadline, ownership and capacity rules remain in admission. No cross-tick derived snapshots serialized.

## Evidence

- 73-worker/72-victim fixture: water initially placed at z+2 does not cause the public adaptive wake. Actual internal flow reaches z+1 at tick 12 and clears two cooldowns, including victim 30; legacy control retains victim 30's cooldown. Distant internal water flow wakes zero searches. Water volume one unit. Warm/restore continuation and replay exact.
- 74-worker/72-victim fixture: controlled, audited checkpoint places idle worker 74 outside victim 30's footprint (22,42). A stockpile and item are supplied by public commands; normal worker movement takes the worker to (22,41) on tick 15, from Manhattan distance 10 to 9. Two cooldowns terminate, no terrain wake, legacy retains victim 30's cooldown. Worker is not carrying/hauling at the measured arrival (`hauling=-1`). Warm/restore continuation and replay exact. Initial trial used a worker already holding a general excavation reservation and was correctly rejected by the audit; idle-wander/hauling search attempts did not establish an arrival. Final fixture uses a separate idle worker and fixed verified origin. These scenarios qualify wake-up, not rescue completion or survival improvement of the cooled victims.
- Reactive-mode 512-worker triple disaster: alignment tick 331, actual three staircase collapses tick 332, six victims recovered and original four wall/industrial orders completed tick 629, twelve walls and material reuse complete tick 790. All 512 workers alive, 24 physical records accounted for, nine water units conserved; no new material supply during follow-on construction. Controlled pre-disaster positions as in earlier qualification. This scenario does not specifically qualify a collapse-triggered cooldown wake.
- 83 historical unique journals replay byte-identically across actual feature 129 and 130 shared libraries. Three reactive-mode journals replay exactly in 130 and are rejected in 129; historical extended hydraulic comparisons and historical active three-collapse restore pass. 172 old native exports preserved, one added.
- 12/12 selected CTest entries passed (3 reactive, 9 existing), 189 total registered. CTest real totals 14.07 + 13.25 + 14.19 + 10.24 + 15.47 = 67.22 seconds. Fresh separate Release builds with `-O1 -DNDEBUG`.

## Limitations and next engineering increment

Conservative chunk-based wake-up may include unrelated edits in a matching chunk, including an edit that worsens safety rather than repairs it. Worker availability is sampled at tick boundaries, not each movement; movement inside the footprint does not trigger a wake. Newly available workers released from emergency reservations are covered by the logic, but explicit release-specific qualification remains open. Structural-phase terrain reconsideration is implemented but an isolated actual collapse-triggered cooldown wake remains unqualified. No universal fairness, survival improvement or runtime/memory speedup established. The 1000-worker test rerun is adaptive mode, not reactive mode. Full suite, Windows/MSVC, Unity runtime qualification, exact evicted-frontier dependencies, vertical excavation, natural triple-hauler alignment and global memory profiling remain open. Next: exact evicted dependency certificates and wake filtering, genuine post-wake rescue recovery and vertical rescue access infrastructure.

## Reproduction

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_reactive_access_tests -j1
cmake --build build --target structural_frontier_compaction_tests -j1
cmake --build build --target structural_adaptive_access_tests -j1
ctest --test-dir build -R '^structural_reactive_access_(flow|worker|triple)_tests$' --output-on-failure
```

See `validation/stage343-*` for full logs, failed initial fixture attempts, export lists, native replay script and fixtures. Use feature 129 and 130 shared library paths with `validation/stage343-native-compare.py`.
