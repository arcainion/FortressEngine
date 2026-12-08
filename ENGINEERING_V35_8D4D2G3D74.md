# FortressEngine v0.35.8d.4d.2g.3d.74 — structural–thermal coupling, stage 1

Status: **SENSIBLE_HEAT_COUPLING_TARGETED_VALIDATED / FULL_PHASE_COUPLING_AND_PLATFORM_REQUALIFICATION_REQUIRED**. The user explicitly required structural–thermal integration before series closure. This increment implements conservative opt-in sensible heat, not the entire multiphase coupling. The 3d series remains open. No deferral of the outstanding integration has been approved or assumed.

## Baseline and implementation

Cumulative baseline: `FortressEngine-0.35.8d.4d.2g.3d.73-aggregate-qualified.zip`, 3463 entries, SHA-256 `07de207a61516739626a0f356443eff8e734b772108173dfde56e33cf6be4ddc`. Baseline Windows/Unity aggregate PASS is preserved as historical evidence, including its recorded matching DLL hashes. Production modifications now require fresh platform qualification.

- Feature 158, C ABI 1, additive export `df_enable_structural_thermal`, journal command 144, save envelope 113. Old exports and record layouts retained. Activation requires the existing scheduling-closure stack, populated structural and unrestricted hydraulics, without a competing thermal mode. Idempotent and journaled.
- Sensible heat uses existing conductive solver and fixed capacity 8. A falling geological solid exchanges energy with its landing cell. Independent hydrology retains its existing water mass accounting and wet masonry burial path; water does not advect heat in this mode.
- Heat-threshold changes clear stale rescue/access certificates and frontiers; hot work, hauling, nutrition, rescue, demolition and unsafe evacuation paths are reconciled. Ordinary workers experience existing temperature damage and thermal escape uses supported geometry. Physical material identities are retained. Hot rescue targets and demolition targets/faces are excluded. Guarded demolition preview checks heat-safe component partitions so a hot alternate exit cannot be mistaken for a safe one.
- New canonical envelope wraps structural envelope 112, persists heat, cursor, energy and environmental counters. It rejects invalid checksums/lengths, phase counters, invalid energy/cursor and conservation mismatch. Four new retained fixture triples. See `validation/stage374/COUPLING_CONTRACT.md` for contract and limitations.
- Managed native declaration and shipping component wrapper added. Windows qualification scripts updated for the new inventory and explicit managed coupling smoke marker. Source-level ABI audit passes 214 signatures, 39 structures and 274 fields; no managed/native layout change. Actual C# compilation and Windows execution not available locally.

## Actual executable evidence

Linux Release `-O1 -DNDEBUG`, CMake/Ninja. Fresh final shared library and 51 selected old ABI-linked tests built and executed: 51/51 pass. Four new direct-source regression cases freshly built and executed: 4/4 pass. 311 registered cases (256 not rerun). Source-level ABI audit and exact old export comparison: 213 prior exports retained, 214 total. Final public native consumer independently passed all **241/241 retained replay triples** (237 historical plus four new), each with byte-identical expected checkpoint, canonical final checkpoint restoration and logistics audit. The earlier pre-egress run passed 240/240 and is preserved separately. Public consumer passes 20,000 paired ticks and 10,000 continuous ticks on its ordinary small smoke world, not a sustained coupled workload.

| New test | Actual evidence |
|---|---|
| Activation / heat-safe routing | Full structural mode accepted; old activation remains rejected; 7-point hot detour vs 5-point cooled path; simultaneous water mass and sensible energy invariants over ticks; six checksum-valid malformed saves rejected; malformed command rejected; checkpoint and journal pass |
| Hot demolition | Active reservation at progress 2; heat at service face releases ownership; hot target held through tick 42; external cooling allows autonomous original demolition at 49; 82 temperature-damage telemetry units and evacuation step observed; physical UID 1 retained |
| Hot geological collapse | Real ceiling fall at tick 2; source/landing energy 2901/7762; worker buried; no rescue while held hot through tick 5; external cooling of rubble and adjacent faces; autonomous rescue tick 26, health 7800/10000; per-tick energy/water/ownership audit and identical continuation from restored checkpoint |
| Heat-safe demolition egress | Physical bridge and redundant stair path; cool alternative allowed; heating alternate stair produces four reservation/service loss rows; guarded removal rejected without mutation; cooling alternative admits safe removal; journal and checkpoint pass |

Worker positions and needs were staged before test initial checkpoints in the hot demolition, collapse and egress experiments. Subsequent commands use public API; cooling is an explicit external heat-removal command, not proof of passive cooldown. The first direct test compile incorrectly referenced a nonexistent public job face member, fixed by using the internal work-face in the direct-source test. The first 51-target build command used a CTest name rather than its CMake target alias; corrected to `sustainability_stress`. Both unsuccessful logs retained. Final four cases pass (0.97 s); selected legacy regressions pass (10.52 s). Existing compiler warnings remain.

## Outstanding mandatory integration before formal closure

1. Phase/enthalpy: water heat advection, steam, evaporation/condensation, magma flow, solidification and energy/phase mass conservation together with structural terrain changes. Keep phase/magma activation fail-closed until safe. Validate displacement preflight, rock formation, structural occupancy, protection of workers and all resource reservations. No unrestricted phase bypass.
2. Thermally induced structural strength failure and buried-worker thermal damage are not implemented. Define the discrete model and qualify actual heated structural failures, multi-phase burial, rescue and reconstruction. Heat of carried material is not modeled; qualify industrial/hauling interruption and resumption in the integrated environment. Clarify model fidelity and supported bounds; not a continuum thermo-mechanical solver.
3. Extend malformed save validation to semantic ownership and route consistency, large-population thermal search and performance, mixed hydraulic/thermal/structural disasters; complete all registered native tests and full replay corpus after the final production revision.
4. Actual Windows MSVC and Unity qualification of feature 158 (and subsequent complete coupled mode). Previous aggregate PASS is not evidence for the new production revision.

No full closure, no approval to defer, and no progression to v4 until the required integration and acceptance gates are satisfied.

## Evidence

`validation/stage374/` contains final build log/exit, test logs/exits, native consumer log/exit, binding audit, native exports, registered inventory, library digest and coupling contract. `validation/stage374-fixtures/` contains four initial/journal/expected triples. All baseline evidence and file paths are preserved.
