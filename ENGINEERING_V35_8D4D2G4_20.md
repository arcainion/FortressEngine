# v0.35.8d.4d.2g.4.20 — Component-aware structural recovery (partial deadlock resolution)

## Production changes
- Additive opt-in `df_enable_component_bridge_recovery`, feature 190, ABI 1, envelope 139, journal command 172. Requires survivable bridge recovery; legacy activation and replay semantics retained. Unity native declaration and convenience binding updated.
- During an active bridge disaster, count safe available unclaimed masonry kits in the candidate's connected component rather than globally when preserving the emergency pair. Original provenance and already-owned access kits remain protected by the previous ownership checks. This is a conservative per-component floor, not optimal demand-specific assignment.
- Evaluate reachable obstructed reconstruction targets independently of the reachability of their own original kits before planning stairs. Use the existing bounded same-level clearance publication and donor protection, with no larger cap. In the new mode try explicit construction clearance before at-cap generic drainage. Independent publication effectiveness has not been separately demonstrated.
- A pending bridge-column repair whose own original loose kit is the sole target obstruction may reserve that kit directly for its existing construction stage. Validate both worker-to-source and source-to-stage safe routes before committing through the authoritative reservation helper. Physical pickup and travel still clear the target; existing construction machinery installs the original material. No new materials, teleportation, or relaxation of safety or exclusive ownership.

## Executed qualification
Linux Release `-O1 -DNDEBUG`: 154 prior and four new native cases, 158/477 passed, 319 not run. Independent replay: 39/357 (37 previously selected and 2 new); 318 not run. Native probe 250/250 exports, 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Source-level C/C# ABI audit: 250 signatures, 39 structures, 274 managed fields. Synthetic platform auditor 14/14. No Windows/MSVC or Unity execution.

- Reproduced v4.19 full saturation failure: jobs at targets 292 and 295 obstructed by loose kits; worker 2 reaches both but the only free destinations in the component are construction workshops. Three idle donor cells exist elsewhere. The prior diagnostic stalls for 1800 ticks.
- New `component_repair_atomic`: direct reservation of original kit UID 3 by worker 2; 50 injected allocation failures, unchanged checkpoint, same-world retry and logistics audit. Activation prerequisite, idempotence, envelope 139 restoration and malformed journal activation checked. Scoped reservation, not whole-tick rollback.
- New `component_spare_floor`: a disconnected third spare no longer releases a local emergency pair; a third spare in the same reachable component does. Controlled supplied-item comparison with v4.19 policy; checkpoint and logistics audit pass.
- New `component_partial_exchange`: starting from the retained controlled cap-32 checkpoint, normal scheduler ticks exchange capacity and restore original support kit UID 3 at target 295 after 61 elapsed ticks, no manual adoption. Supplies, cooling and permanent storage supplied as in baseline diagnostic; both workers alive; byte-identical restoration and journal replay. Test identifies the direct-reservation candidate using a cloned world, not a mutation of the recovering world.
- New `component_single1`: controlled worker-2-unavailable checkpoint; worker 1 reconstructs all seven original structural components in 397 elapsed ticks (final tick 747), health 10000. Physical provisions and cooling supplied by commands, checkpoint/replay pass. Baseline v4.19 elapsed 437 ticks; not a generalized performance claim.

## Outstanding diagnostics and limits
The extended saturated diagnostic still fails after 1800 ticks. It now restores one formerly blocked support (target 295), leaving target 292 blocked by another original kit and pending deck jobs. Both workers survive with actual provisions and cooling. Worker-2-only reconstruction still fails at 1400 ticks despite nutrition; the spare kits lie in a different connectivity component. The changes do not create an access route where no existing physically feasible route can be found. No full multi-span fairness, full cap reconstruction, general clearance redistribution, nutrition interruption atomicity, prolonged exhaustion resumption or complete large-world cancellation memory/latency qualification. See `validation/stage425` for the baseline and failed diagnostics, logs, fixture triples and release gates. These failures are not counted as passing registered tests.

## Reproduce
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R '^physical_bridge_component_.*_tests$' --output-on-failure
build/fortress_platform_probe
python validation/stage425/replay-batch.py build/libFortressEngine.so validation/stage425/replay-inputs.txt
# Known failing diagnostics (nonzero expected)
build/physical_bridge_atomic_tests component_exchange validation/stage423/fixtures/fair_exchange.initial
build/physical_bridge_atomic_tests component_single2 validation/stage418/fixtures/clearance-publication.checkpoint
```
The updated Windows qualification script requires the full retained regression and replay inventories. It has not been executed on Windows in this increment.

## Recommended next target — v4.21
Resolve the residual cross-claimed-kit obstruction at target 292 without sacrificing original ownership or using an occupied or reserved staging tile as ordinary storage. Investigate safe bounded clearance buffers and accessible material staging, and plan physical access from either worker component (including a bottom-up staircase where feasible). Qualify complete saturated and alternate-survivor reconstruction, nutrition interruption atomicity, prolonged storage exhaustion and true large-world cancellation peak live memory and latency. Expand native and replay coverage. Keep series closure open.
