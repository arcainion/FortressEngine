# FortressEngine v0.35.8d.4d.2g.3d.79 — Partial basalt recovery and thermal-economy safety

**BASALT_RECOVERY_AND_BRIDGE_DEPENDENT_INDUSTRY_TARGETED_VALIDATED / SERIES_OPEN**

Baseline: cumulative v3d.78 archive. Actual production implementation and native executable qualification, not a planning-only increment. Feature 163, ABI 1, envelope 118, activation command 149 and partial harvest command 150. All 221 prior exports retained; 225 current exports.

## Production changes

- Opt-in `df_enable_basalt_recovery` requires item enthalpy mode. Prior save envelopes and older mode behavior retained. `df_harvest_partial_basalt` requires a cooled eligible partial deposit and reachable collection face; it does not drain magma or erase phase mass. `df_get_basalt_units` and `df_get_basalt_recovery_stats` expose quantity and accounting. Matching managed declarations and component wrappers added.
- Physical basalt quantities 1–7 are associated with item identity. Incomplete fragments are unavailable for ordinary full-unit recipes; cool fragments aggregate locally, retaining existing UID. Seven units form a recipe-eligible stone batch. Recovered enthalpy transfers conservatively from the phase cell, proportional to discrete quantity; the unit-capacity model is scaled by units/7 for fragments. Integer rounding is a gameplay approximation. Full batches can enter existing crafting. Ledger includes consumed records and recycled slots; harvested equals retained quantities plus recycled quantities, and is bounded by magma removal less remaining rock. Active raw-stone units are not a downstream product mass ledger.
- Idle-worker cooled-obstruction clearance precedes demolition and ordinary hauling; bounded rotating staging search (16 entries per worker, up to 512 route probes per candidate and existing shared budget). Pending reconstruction site, accessible safe face and eligibility checks required. No permanent clearance reservation; general fairness and large-population performance unqualified.
- Scheduled/direct guarded deconstruction checks hot installed-kit enthalpy, not only cell temperature. Ordinary editorial fluid excavation is not equivalent to the guarded demolition API. Primary concurrent rescue excavation harvests full basalt before clearing the terrain; inability to harvest leaves work short of completion. Not every legacy geological removal route has been converted into inventory harvest.
- Envelope 118 appends two 64-bit cumulative counters and four bytes of rock quantity per item slot. Exact shape, bounds, checksum and ownership/quantity checks on load. Two checksum-valid malformed checkpoints rejected, plus malformed activation payload and atomic unavailable-harvest rejection tests. Allocation-failure injection not qualified.

## Executable outcomes

| Case | Verified result |
|---|---|
| Activation | Prerequisites, idempotence, atomic rejection and persistence; two malformed saves |
| Aggregation and consumption | 3+4 units -> UID 1, 7 units, 281 energy; actual recipe consumes UID 1 and produces block UID 2, harvested=7 active=0 |
| Original obstruction | Fall 94, solidification 95, clearance 100, bank 133, smelt 166, bridge 174; old mode remains blocked at 745; original UIDs 1–4 plus fragment and iron |
| Hot installed kit | Active demolition interrupted, kit enthalpy 613; cooled cell insufficient; direct/operational guard rejection atomic; queued removal completes tick 49, UID 1 retained |
| Basalt rescue | Actual fall and burial tick 9, rescue tick 34, health 7727/10000; 7 units recovered into one item |
| Bridge-dependent production | Held input isolated; clearance 112, bank 147, bridge 188, iron 248; reconstruction-disabled control at tick 750 remains disconnected and produces no iron |

Initial worker positions were staged for disaster experiments, with cooling and salvage stockpile commands used externally. No replacement industrial inputs or construction kits were introduced. Recovery and production after these interventions were autonomous. The previously blocked partial basalt site was cleared after solidification, not drained while molten. Comparison control checkpoints were checked; only the accepted branches are new retained journal triples. Aggregation and consumption have separate triples (seven new fixtures total).

## Qualification

Fresh GCC 14.2 Linux Release `-O1 -DNDEBUG` shared library, six new and 27 earlier coupled direct-source tests (33 fresh registered cases). 51 previously compiled ABI-linked regression cases executed using explicit library override and verified dynamic linkage against current library. 84/340 selected tests passed; 256 not rerun. Complete native consumer exit 0: 225 exports, 100 paired checkpoint cycles (20,000 simulated ticks), continuous 10,000 ticks, 273/273 retained fixtures. Independent exact fixture-path inventory equality confirmed. All fixtures pass canonical restoration, journal replay and ownership checks. 225 native/managed signatures, 39 layouts and 274 fields matched; native and header-only Windows-target layout probe passed, not actual MSVC compilation. Updated platform harness requires 340 tests, 273 replays, 225 exports and MANAGED_BASALT_RECOVERY_PASS. Windows/Unity feature 163 execution remains outstanding.

Evidence: validation/stage379/ (build and test logs, original failed attempts, exit codes, exact registered and selected inventories, library hash, ABI audit and complete replay). Fixtures: validation/stage379-fixtures/. Initial helper main collision, basin setup conflict, rescue support/debris layout and bridge staging conflict corrected; failed records retained. Final CTest and replay supersede unsuccessful attempts. The 51 ABI-linked executables are not freshly compiled; current library is freshly compiled.

## Limitations and remaining acceptance

Local aggregation only; arbitrary cross-site autonomous fragment consolidation and relocation are not qualified. Cool incomplete fragments can participate in ordinary clearance hauling, but that branch is not separately tested. Raw-stone quantities are audited up to consumption, not through all downstream product mass. No allocation-failure injection or generalized transactional rollback proof. No guarantee of global clearance fairness. Primary basalt rescue harvest and guarded demolition are qualified; all alternative excavation/deconstruction paths are not. The underlying thermal model remains discrete, not calibrated material physics. Large-fortress weakening and fragment handling performance, individual column/stair/surface failure, phase-driven egress and broader thermal economy safety remain open. Full current native and Windows/Unity qualification required before formal 3d closure; no scope deferral implied.

## Next target

v3d.80 — Thermal structural safety closure: actual column, stair and surface thermal failures, phase-driven safe egress, generalized fragment consolidation and relocation, failure-atomic phase/ownership transactions, and bounded large-population thermal scheduling qualification. Then complete current native and platform release gates.
