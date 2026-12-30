# FE-039 / A03.36 — Persistent hub topology and native phase certification

## Predecessor qualification and portability recovery

Master predecessor: `847c596a255f11b7e683414dd49bc1d2df4e574a`.
Reviewed GitHub Actions run 52639784871: Ubuntu succeeded; Windows failed
during focused native build because MSVC did not discover std::inserter
through transitive includes (C2039, C3861, C2672). Add the standard
`<iterator>` header explicitly. Remote MSVC recovery is pending the
new gate; no separate historical rerun is necessary for this source fix.

## Scope

- Add native feature 246, ABI version 1; additive
  `df_step_hub_phase_trace` and matching managed import. Preserve old
  trace functions and native save formats. Kind 19 rows encode the net
  membership delta per completed native phase (1–9), sorted by site.
  Capture from the actual staged native world; emit old/new membership
  and phase, enforce capacity, publish only after successful transaction.
- Coordinator command 29 atomically promotes a certified geological
  world to mandatory topology and strict geometry authority during a
  real native tick. Command 30 advances the combined authority, while
  31 executes a certified environmental change and endpoint topology
  reconciliation. Ordinary access ticks and environmental operations
  route through these dialects after promotion.
- Disjoint reserved zero-event topology epoch key -536870912 persists
  across archive seals. Require the mandatory geometry marker and
  certified geological frontier on reopening. Legacy tick/environment,
  conversion/cancellation and quiet hub edit dialects cannot bypass
  the combined authority; legacy proofs are unchanged.
- Reconcile phase rows against actual initial and final native membership,
  requiring ordered phases/sites and exact predecessor membership.
  Native replay certifies phase placement. Independent Python verification
  checks grammar, membership and marker continuity on covered segments.
- Qualify combined geometry through actual same-tick direct-access
  admission/release, cold seal, water drain, and native re-admission.

## Local qualification

- GCC C++17 Release -O1 -DNDEBUG with allocation injector.
  Durable test executable separately built with GCC -O0.
- Actual native falling-wall staging relocation 1449 -> 1428 during
  phase 6 of tick 11; independent membership and exact native replay;
  short native output buffer fails without modifying the world or output.
  Native replay rejects a fully rehashed false phase label.
- Combined ephemeral access epoch 3 -> 5, with both markers retained
  across two seals. Legacy tick/geometry/hub operations rejected without
  advancing the tail.
- Promotion measured 1238 allocations; three sampled injected failures
  rejected atomically and exact retry recovered the same pending tail.
- Two actual durable promotion writer exits (before/after CAS), immutable
  attempt retry and conflict rejection.
- Independent marker-removal and membership forgery checks, FE-038
  regression fixtures, workflow policy and 337-signature ABI source
  audit. Existing one ordinary push workflow, two platform jobs.
  Scheduled/manual Windows recovery checks each relevant Python exit.
- Native CMake/CTest and MSVC are not available in the local executor.
  Remote Linux/MSVC development qualification remains necessary.

## Outstanding and next target

FE-040 / A03.37 — Combined quiet hub editing and mutation-level
topology/reservation authority.

Phase-boundary differences are not individual mutations within a phase;
a remove-and-add pair wholly within one phase can cancel out. Native
replay certifies the phase labels; the independent endpoint verifier
alone cannot establish arbitrary intermediate phase labels. Independent
membership reconciliation is scoped to segments composed of covered
command dialects. Existing quiet hub edit op26 is rejected after
combined promotion instead of permitting an actor/geometry bypass.
Actual ephemeral emergency and corridor lifetimes remain outstanding
(FE-036 separately covers replacement in all three profiles). Extend
combined authority to guarded quiet hub edits and local consolidation,
capture individual native membership mutations, and qualify transient
cross-profile lifetimes, multi-world and mixed-production durable tails.
Maintain the existing single ordinary push workflow.
A03/GATE-2 remains open.
