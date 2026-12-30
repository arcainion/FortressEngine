# FE-049 / A03.46 — Autonomous fluid-topology recovery and integrated multi-recipe custody authority

Baseline: FE-048 7c65e133c7b21ad54158768bfac75efa92ab934d.
GitHub Actions 52845218280 completed successfully on Ubuntu and Windows;
no recovery rerun was necessary.

## Engineering

* Native `df_step_bridge_fluid_trace` advances a complete tick with the
  cross-phase mutation observer. After flow and thermal reconciliation,
  a live gravity-delivery reservation at a wet/unsafe ledge, shaft or
  landing is released through the native haul lifecycle, before worker
  service. The existing scheduler can admit a dry alternative without
  an explicit bridge-admission command. Release precedes hub retirement.
* Coordinator opcode 48 requires the certified bridge envelope, geological,
  ordered, connected and hub-lifetime authority. It uses the existing
  chronological receipt framing, native topology reconciliation and epoch
  ledger. The durable archive exposes the new tick and typed connected
  interventions. Existing tick and replay dialects remain unchanged;
  this is an explicitly selected tick dialect, not a mandatory persistent
  feature marker or a change to ordinary df_step.
* Typed RecipeTick guards require exact logical tick and the complete
  multiset of native tracked recipe/input identities before accepting a
  connected batch. No extra untracked completion is permitted. The actual
  native production receipt is persisted using the existing ordered tick
  opcode; the caller's expectation is a transactional precondition, not
  an extra serialized receipt field.
* Six-world connected fixture: bridge, basalt supplier, nutrition,
  general access, stone processing and smelting. Verify a flooded original
  ledge is bypassed by a phase-8 native admission at tick 354 (alternate
  ledge 409); wetting that active ledge causes phase-4 release and
  retirement on the subsequent tick. Assert native/adapter checkpoint
  parity, insufficient trace-buffer atomicity, stale input identity
  rejection after earlier candidate commands, exact hub epoch advance,
  two distinct recipe outputs, and complete basalt escrow settlement
  (three units arrived, two cancelled). Seal/replay the connected batch
  and independently decode chronology, receipt grammar and hub epochs.
* Retain the one ordinary development workflow; add focused and
  scheduled/manual coverage to existing gates only.

## Qualification

Direct GCC C++17 Release (-O1 -DNDEBUG) compilation and native execution;
CMake and MSVC are not installed locally. The FE-049 fixture and independent
archive oracle pass. Durable attempt consumer syntax-check passes. ABI
source audit: 343 signatures, 42 structures, 299 managed fields.
Historical native controls: FE-048, FE-047, FE-045, FE-046, FE-040 and FE-022 pass;
historical independent oracle checks for FE-048 water/magma, FE-047,
FE-046, and FE-040 pass. FE-048 and FE-047 sampled allocation failures
remain atomic; FE-022 exercised 619 allocation points (618 rejected, one recovered). No additional workflow dispatch or rerun.

## Remaining scope / next iteration

FE-050 / A03.47 — Durable autonomous topology publication and simultaneous
multi-recipe geological custody.

The FE-049 production completions occur in separate native worlds and
consume ordinary stone/ore/coal, while basalt is in connected transfer
escrow. Qualify co-located recipes with competing shared resources and
direct basalt provenance in the manufactured output, integrate emergency
and corridor access actors, and extend independent verification to native
fluid redistribution/drainage causing readmission at the original ledge.
Add dedicated durable crash/retry and contention campaigns for opcode 48
and guarded multi-recipe batches. The existing general durable
publication path is reused, but those specific crash campaigns were not
executed in this iteration. Preserve the single ordinary CI workflow.
