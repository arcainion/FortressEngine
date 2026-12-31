# FE-054 / A03.51 — Persistent dry-window bridge readmission and continuous multi-profile resource authority

## Baseline

FE-053 master be105984a07b6fe3063c0dfcec1c19493974c287 (verified
tree 6be214b34978455462a25da3b5b8d7484dcbd430).
Development gate run 52906574557 completed successfully on Ubuntu
and Windows, including native regressions, archive proof and crash
recovery. No repair or rerun was needed.

## Engineering

- MultiInputTick compares a bounded, globally ordered kind-12 trace
  across explicitly selected persistent inputs, including an exact empty
  transition set, and the complete set of recipe completions in the same
  native tick. Inputs must be live, local, distinct and enrolled;
  completion inputs must be included in the tracked set. Verify native
  clock even when no event occurs. Exact basalt mass, exclusive input
  consumption and existing receipt semantics are retained.
- PhaseRedistributionTick can additionally require phase-eight admission
  at the exact prior hub epoch, paired with its native kit reservation.
  Require a dry liquid/vapour endpoint and unchanged external water
  ledger and total water plus steam. Guard failure remains atomic.
- The previous FE-053 dry window was missed because another temporary
  delivery owned the only slot. Qualify the original ledge after a real
  prior native admission, then one water addition and three heat edits.
  No external drain is issued; autonomous fluid/thermal ticks and normal
  scheduling implement the recovery. No scheduler semantics, C ABI or
  archive/replay dialect changes are required for this scoped fixture.
- Exercise connected direct rescue release by the exact live worker
  and epoch; reject stale epoch and wrong worker. Historical emergency,
  corridor and general access same-tick replacement remain tested by
  their native profile fixtures.
- Durable multi-input operation uses the authenticated free-input
  predecessor and fixed ordered native expectations. Actual pre/post
  CAS process exits, immutable retry, and two-publisher contention
  against a hazard (including interrupted pre-CAS publication) pass.
- Register new focused regressions and independent archive proof
  checks in the existing development gate and historical recovery suite.
  Preserve the single ordinary push-triggered workflow policy.

## Local qualification

- Native original ledge 433 (1,4,4): readmission after five fluid
  ticks, durable epoch 3 (admit, retire, readmit), exact native
  checkpoint parity, and independent no-drain command ancestry PASS.
- Multi-input authority: 55 guarded native ticks, three ticks with
  multiple selected transitions and two exact recipe completions.
  Smelting initially claims the coal, a causal magma edit releases it,
  forging takes it and consumes it with its iron input; the stone
  recipe consumes seven units of basalt. The original smelt remains
  queued. Independent archive oracle PASS.
- Connected direct rescue release and independent causal lifetime
  oracle PASS; historical native replacement profiles 1, 2, 3 PASS.
- Multi-input durable proof: two actual process exits, immutable
  retry/conflict, ordinary and interrupted-pre-CAS races PASS.
- ABI audit: 343 signatures, 42 sequential structures, 299 managed
  fields. CI policy: 135 workflows, one ordinary engine push workflow.

## Scope

The bridge recovery is qualified for the exact original ledge and
initial environmental configuration, not a universal guarantee of
readmission in every scheduling or fluid configuration. The legacy
emergency/corridor native profiles are not promoted into the fully
connected archive dialect. The direct rescue and multi-input tests
use separate authenticated worlds, not one integrated cross-world
intervention. Existing FE-052 covers nutrition and general access
under connected custody. Local build uses direct GCC C++17 Release
(-O1 -DNDEBUG); CMake and MSVC are unavailable locally. Full
cross-platform qualification remains the GitHub development gate.

## Recommended next target

FE-055 / A03.52 — Durable dry-window bridge readmission races and
integrated connected multi-input and direct rescue arbitration.
Certify the bridge readmission itself through durable pre/post CAS
process loss and competing environmental edits; integrate new
multi-input and direct-rescue guards with existing harvest, nutrition,
access and settlement authority within one atomic connected prefix.
Investigate explicit fair scheduling of short dry windows and
compatibility of older emergency/corridor profiles, without changing
existing replay semantics or increasing ordinary push CI workflows.
