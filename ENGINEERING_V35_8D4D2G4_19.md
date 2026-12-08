# v0.35.8d.4d.2g.4.19 — Worker-survivable saturated reconstruction and critical material protection

## Production changes
- Additive opt-in `df_enable_survivable_bridge_recovery`, feature 189, ABI 1, envelope 138, journal command 171. Requires fair clearance recovery and structural nutrition reservations. Previous modes retain their replay semantics. Unity bindings and generated ABI contract updated.
- While actual active bridge repair provenance remains and no access project owns its pair, preserve the last two globally available, unclaimed masonry kits against fresh construction consumption. Existing original material claims and ordinary physical transport remain eligible. This is a conservative global floor, not a component-aware allocation or cancellation of existing commitments.
- At the 32-cell limit, try a physical drain to permanent storage before ordinary clearance/production. Prevent generic loose-item and basalt hauling from refilling autonomous clearance cells. Explicit construction clearance and physical project draining still operate.
- During active recovery, seek physical food/drink below 4500 rather than 3000; preflight safe routes using the existing operation budget before interrupting assignments. Existing needs, health, hazards and supply remain authoritative. No free resources or health resets.

## Executable qualification
Linux Release `-O1 -DNDEBUG`: 150 previously qualified native cases plus four new cases (154/473, 319 not run). Independent replay 37/355, including all four new triples (318 not run). All 249 exports passed native probe; C/C# source audit 249 signatures, 39 structures, 274 managed fields; 100 checkpoint cycles, 20,000 paired and 10,000 continuous ticks. Synthetic platform auditor 14/14. No Windows/MSVC or Unity execution. Exact evidence and source diff under `validation/stage424`.

- Unprovisioned control: both workers' drink reserves reached zero before dying; health loss consistent with the engine's 50 health/tick thirst penalty. This is not a thermal mortality fix.
- Scoped critical-kit test: two spares protected from an already published unrelated bridge job, three original repair claims remain usable, a third spare permitted. Both workers reserve and consume physical drinks above the legacy threshold within three ticks, with byte-identical checkpoint/replay. Activation prerequisites, idempotence and invalid activation checked.
- Controlled 32-cell cap fixture, same starting state as v4.18 exchange: normal scheduler physically drains and exchanges in 11 ticks (previous 61), retains both spare kit IDs and respects the cap. No user adoption or new supplies during exchange; checkpoint and replay pass. Diagnostic trace shows that without generic hauling exclusion, a newly drained donor was refilled with a spare kit before exchange. The exclusion and drainage priority together address this observed failure.
- Original post-collapse fixture (not at saturation): 3 support and 4 deck components restored using the seven original installed material identities. Both workers alive at tick 672 (322 elapsed), health 10000/9909; actual physical supplies and cooling provided by commands. Checkpoint and replay pass.
- Controlled single-survivor checkpoint (worker 2 unavailable before journal begins): worker 1 restores the same seven original materials, reaches completion at tick 787 (437 elapsed), health 10000; checkpoint and replay pass. Complementary worker-2-only control stalls after 1400 ticks despite surviving. This is topology-specific, not an actual worker death-event qualification.

## Outstanding and failed diagnostics
Complete saturated recovery is still incomplete after 1800 ticks. Physical food/drink, cooling and five additional permanent stockpile cells were supplied after the cap exchange; the second worker's component offered no eligible additional permanent cell. Both workers remained alive (10000/9849 health, drink 6800/6824), with two blocked support jobs remaining and no active stair project. The initial new-mode trials exposed depot obstruction and donor refill; logs are retained, with `full-saturation-final.log` and `survivable_single2-final.log` documenting the remaining failed diagnostics. The new feature does not guarantee survival without physically accessible supplies. Neither the cap fixture nor the single-survivor fixture proves general multi-span fairness or naturally accumulated saturation.

Nutrition preemption/allocation atomicity, component-specific material allocation, complete large-world cancellation latency and isolated live rollback memory, 319 native cases and 318 replay cases remain open. Whole-tick rollback and platform gates remain open. See `release-gates.json` for the machine-readable status. The passing registered tests do not include the two intentionally failing diagnostic modes.

## Reproduce
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R '^physical_bridge_survivable_.*_tests$' --output-on-failure
build/fortress_platform_probe
python validation/stage424/replay-batch.py build/libFortressEngine.so validation/stage424/replay-inputs.txt
# Known failing diagnostic modes; nonzero result expected
build/physical_bridge_atomic_tests survivable_exchange validation/stage423/fixtures/fair_exchange.initial
build/physical_bridge_atomic_tests survivable_single2 validation/stage418/fixtures/clearance-publication.checkpoint
```
For Windows/MSVC and Unity use the updated `Qualify-WindowsUnity.ps1`. Full platform qualification requires the complete registered suite and complete retained replay inventory, not just the targeted Linux set.

## Recommended next target — v4.20
Resolve the remaining two blocked support jobs at full saturation without creating unbounded clearance or bypassing physical routes. Add component-aware material and clearance demand prioritization, permanent-storage availability wakeups, and a physically feasible alternate-survivor access planner. Qualify nutrition interruption atomicity, prolonged storage exhaustion/resumption, actual large-world cancellation latency and peak live memory, and continue outstanding native and replay suites. Keep series closure open.
