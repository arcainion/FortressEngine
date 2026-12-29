# FE-038 / A03.35 — Chronological native hub topology authority and ephemeral reservation re-admission

## Baseline and scope

- Master predecessor: `4f600c765b61b3bd8d890bead6430a351603e10f`.
- FE-037 development gate: GitHub Actions run 52635536168, Linux and Windows successful.
- A03/GATE-2 remains open.

## Implementation

- Opt-in unified commands 27 (topology-aware consolidation tick) and
  28 (topology-aware environmental intervention) preserve existing native
  production and custody semantics. Certified geological worlds only;
  reject existing path, nutrition, rescue or general-access authority.
- Proof-only kind 18 rows encode exact sorted differences in native
  stockpile membership at command boundaries, including construction
  staging relocations. Obtain both endpoint sets from canonical native
  checkpoints using the existing stockpile-copy API. Validate dimensions,
  tick delta, site bounds and uniqueness. No public ABI, native save or
  persistent coordinator schema expansion.
- Archive replay regenerates receipts; the independent oracle recognizes
  topology-covered segments without an externally asserted preserving
  scope. It replays commanded and native membership deltas together,
  rejects an in-bounds rehashed forged relocation, and preserves legacy
  scoped verification for older segments.
- Actual native falling-wall relocation on a 20x16x8 map, sealed direct
  access re-admission after an ephemeral release, and topology-aware
  29-tick production followed by occupied-to-empty hub removal.
- Durable fixtures start from actual native predecessors of relocation
  and completion. Existing one-command CAS/immutable-attempt protocol
  remains unchanged.

## Qualification

- GCC C++17 Release -O1 -DNDEBUG with allocation injector; separate
  GCC -O0 durable executable. CMake/CTest and MSVC unavailable locally.
- Native staging relocation 1449 -> 1428 at tick 11, exact native
  checkpoint agreement and archive replay. Two sampled allocation failures
  rejected atomically with exact retry; one sampled index was not reached
  on restored replay (1001 measured allocations including observation).
- Ephemeral access epoch 3 (released) -> 5 (re-admitted) after sealing,
  cold-open, draining and native re-admission. Geometry marker persists.
- Native production completes after 29 topology-aware ticks; five
  commanded membership edits and two environmental interventions;
  consumed input leaves source hub removable.
- Independent FE-038 topology, production and repeat-epoch oracles pass.
  Four FE-036/037 native regressions and corresponding oracles pass.
- Relocation and mixed-production durable writer process exits before/after
  CAS (four actual exits total), exact immutable retry and conflict rejection pass.
- Workflow trigger policy and public/managed ABI source audits pass.
  New scenarios use the existing development gate and scheduled/manual
  recovery workflow; no additional ordinary push workflow.

## Outstanding and recommended next target

FE-039 / A03.36 — Persistent hub topology authority and native phase-level
event certification.

FE-038 observes net topology changes at command boundaries, not transient
changes within native phases. Topology commands are optional and restricted
to pre-path certified worlds; older command dialects remain valid and
segments containing uninstrumented native mutations do not receive
unconditional exact membership certification. The direct-access
ephemeral re-admission is covered, but real ephemeral emergency/corridor
admission/release cases remain outstanding (FE-036 separately exercises
replacement in all three profiles). Introduce persistent topology
authority with downgrade prevention; combine it with mandatory geometry
and actor epochs; certify intermediate native topology changes, expand
real emergency/corridor ephemeral coverage, and retain exact durable
replay and the single ordinary push workflow.
