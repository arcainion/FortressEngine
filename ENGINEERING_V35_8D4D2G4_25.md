# v0.35.8d.4d.2g.4.25 — dependency-aware deck staging and access-route completion

Status: TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN. Feature 195; ABI 1; 255 exports; save envelope 144; journal command 177. `df_enable_dependency_deck_recovery` requires saturated stair recovery and is opt-in; older replay semantics preserved.

## Verified cause and production changes
An outstanding downstream repair at 390 prevents `reopen_destroyed_stairs` from reopening destroyed prerequisite deck tiles 387–389. Stage 389 cannot be traversed until the preceding repairs are finished. The new policy verifies a safe reachable physical bank or intact supported deck as a stage, a supported target, a free staging slot and safe worker-to-original-kit and kit-to-stage routes (bounded 4096 expansion checks). It reopens an eligible existing original repair even when inaccessible jobs are pending, but not while any reachable stage for another pending segment of that span exists. It preserves the existing provenance ledger, physical construction mechanism, stage geometry and journal activation. The new mode does not generally solve all dependency graphs or retarget completed/occupied staging; the existing automatic retargeting remains unchanged. No new materials or artificial routes are created.

## Executed regression evidence
- `deck_frontier_repair`: exact v4.24 access milestone checkpoint; old mode blocked 250 ticks. New mode restored 387 UID 4 at recovery tick 53, 388 UID 5 at 102, 389 UID 7 at 158, and 390 UID 6 at 222. Original mapping verified, both workers alive, checkpoint restoration every tick, byte-identical journal replay at absolute tick 1068. Activation idempotence and invalid command 177 rejection passed. Prior diagnostic used the internal item index 5 (UID 6) for target 390; UID 5 is actually the kit for target 388. Both were installed correctly.
- `deck_saturated_reconstruction`: original controlled 32-cell starting checkpoint. Actual gravity deliveries UID 8/9 at 9/18 ticks; stair publication tick 181; staircase tiles 327/423 installed. All three original support columns and four original deck segments restored in 539 recovery ticks, with both workers alive (10000 and 9739 health). No extra staircase kits, user adoption or worker teleportation; physical nutrition, explicit cooling and five added permanent storage cells follow prior fixture policy. Logistics audited every tick, sampled checkpoints restored byte-identically, final journal replay passed. The unrelated new span target 471 is still pending; this is full reconstruction of the damaged original span, not every registered span.
- Fresh native 150/487: all 147 previously qualified cases plus two new and one additional historical stair-support case. No selected failures; 337 not run. Unchanged linked test binaries reused against the current shared library after checking test-source equality with the earlier source archive. Atomic, staircase and stair-support direct targets rebuilt; historical stair-reconstruction target interrupted during compilation and excluded. Replay: all 48 selected (46 previous, two new), 318 not run. Native ABI smoke: 255 exports, 20,000 paired ticks, 10,000 continuous ticks and 100 checkpoint cycles; C/C# audit 255 signatures, 39 structures, 274 fields. Windows/MSVC and licensed Unity NOT_RUN.

## Open qualifications and next target
The new readiness predicate is a local frontier policy, not a general dependency solver. Pending repairs with reachable stages but inaccessible kits can still block progress. No independent fault sweep of repair reopening, drain transactions, nutrition preemption or whole-tick rollback. Donorless alternate survivor has not been solved or rerun; disconnected source material cannot be created, teleported or delivered by a deceased donor. Next v4.26 should establish feasible donor-independent physical access (including explicit fail-closed cases when material is unavailable), generalize stage/dependency selection, harden interruption and scoped repair/drain transactions, and expand historical native/replay/Windows/Unity qualification. Do not close series.

## Reproduction
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine
cmake --build build --target physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R 'physical_bridge_deck_(frontier_repair|saturated_reconstruction)_tests' --output-on-failure
build/fortress_platform_probe
python validation/stage430/replay-batch.py build/libFortressEngine.so validation/stage430/replay-inputs.txt
```
