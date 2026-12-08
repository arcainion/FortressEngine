# v0.35.8d.4d.2g.4.21 — Cross-claimed material recovery and bounded clearance buffers

## Production changes
- Additive opt-in `df_enable_cross_claim_recovery`, feature 191, ABI 1, envelope 140, command 173. Requires component-aware bridge recovery; prior policy semantics preserved. Unity native and convenience binding added.
- When a loose original kit blocks a different bridge support, the scheduler can route it directly to its own ready bridge support/deck repair stage. It must have an authoritative pending repair claim, a free exclusive destination, clear supported target, and safe worker-to-source and source-to-stage routes. No alteration of original provenance or use of a workshop as ordinary storage.
- Expand deterministic same-level clearance search from Manhattan radius four to sixteen in the new mode. Prefer ordinary non-structural ground. When a bridge support is blocked by another original kit and ordinary space is exhausted, allow temporary clearance on prospective support ground beneath another registered span only if the site has no existing column, destroyed column, pending repair, construction ownership, reservations, items, stockpile, stairs or other incompatible designation. Existing safety and grounding checks and the global 32-cell cap remain in force. A later column designation at an occupied buffer can be delayed; independent preemptive reclamation for new designations remains open.

## Executed qualification
Linux Release `-O1 -DNDEBUG`: 161/480 selected native cases passed (158 prior and three new); 319 not run. 41/359 replay triples matched independently, 318 not rerun. Native ABI probe: 251 exports, 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Source-level C/C# signature audit: 251 signatures, 39 layouts, 274 managed fields. Windows/MSVC and Unity execution NOT_RUN.
- `cross_buffer`: normal scheduler ticks from the retained controlled saturated checkpoint, with physical supplies, cooling and permanent storage commands as in v4.20. All three original support columns restored after 151 recovery ticks. Kit UID 5 (claimed by a deck repair) physically stored in new clearance buffer tile 376 with original claim preserved. No manual adoption. Cap 32 maintained, logistics audit and byte-identical replay pass. Scoped buffer-publication fault sweep on cloned checkpoint: 81 injected allocation rejections, unchanged checkpoint and same-world retry. The recovering world is not mutated by the fault probe.
- `cross_direct_atomic`: controlled loose-kit placement on a different support target before the reservation. Worker 2 reserves original kit UID 1 for its own stage 291; physical installation follows after 34 ticks. 42 injected allocation rejections preserve authoritative checkpoint, logistics and successful retry. Activation replay, idempotence, envelope 140 and malformed journal activation checked.
- `cross_single1`: controlled worker-2-unavailable checkpoint; worker 1 restores all seven original components in 397 ticks, health 10000, final tick 747. Checkpoint and replay pass.

## Outstanding diagnostics
The expanded-radius-only attempt failed at target 292. The prospective buffer resolved that obstruction and the final extended diagnostic had no remaining support jobs, but two deck jobs remained pending after 1800 recovery ticks; both workers survived. Full saturated reconstruction is **not qualified**. The worker-2-only scenario remains incomplete at 1400 recovery ticks with no reachable spare masonry pair; bottom-up access is not implemented. The two failed diagnostics are excluded from passing regression counts. Scoped fault injection does not qualify whole-tick rollback; nutrition interruption atomicity and complete large-world cancellation latency/peak memory remain open. Future construction pressure on a borrowed prospective support cell is not independently qualified.

## Reproduction
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R '^physical_bridge_cross_.*_tests$' --output-on-failure
build/fortress_platform_probe
python validation/stage426/replay-batch.py build/libFortressEngine.so validation/stage426/replay-inputs.txt
# Known failed diagnostics (nonzero expected)
build/physical_bridge_atomic_tests cross_exchange validation/stage423/fixtures/fair_exchange.initial
build/physical_bridge_atomic_tests cross_single2 validation/stage418/fixtures/clearance-publication.checkpoint
```

## Recommended next target — v4.22
Determine why staging tile 389 for deck target 390 is inaccessible to both workers after support recovery. Qualify a physical access path from the occupied component (including bottom-up stairs only when physical kits and safe staging exist); recover the buffered original deck kit and reconstruct the remaining segments, including under competing span demand. Implement safe prospective-buffer reclamation when a new column is designated. Continue alternate-survivor reconstruction, nutrition interruption atomicity, large-world transaction measurements, native and replay qualifications. Keep series closure open.
