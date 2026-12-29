# FE-033 / A03.30 — Native admission geometry and long-horizon geological authority

Baseline: FE-032 `6aedfeee01d1a33373899ae5da7dfa2adcda4a4d`.
GitHub Actions run 52464361579 passed GCC/Linux and MSVC/Windows.

## Geometry authority

- New additive C ABI `df_step_access_geometry_trace` (feature 245, ABI 1).
  Kind 17 emits each ordered path cell immediately after its native kind-15
  admission, for emergency, corridor and general access. It includes victim,
  worker, kind, route length, cell and ordinal. No change to existing trace
  exports, serialized native saves or prior archive dialects.
- Opt-in unified/archive/durable operation 24 verifies the complete admission
  group, bounds, Manhattan adjacency, uniqueness, worker, victim, length,
  chronological face shifts and cancellation. The resulting path map must
  equal the native end-of-tick boundary. Kind 16 continues to certify
  persistent path slot epochs; kind 17 is immutable proof-only evidence,
  including admissions that begin and end in one command.
- Independent Python proof validates ordinal coverage, admission identity,
  ordered suffix, missing/extra witnesses and terminal coverage. Native
  deterministic replay checks exact receipt bytes and physical adjacency.
- Existing operation 22 remains available for explicit compatibility.
  Callers wanting full new geometry must select operation 24; no persistent
  mandatory dialect promotion is added in this iteration.

## Qualification

Direct GCC Release compilation, public ABI probe: 336 exports, 42 sequential
structures, 299 managed fields; 100 checkpoint cycles, 10,000 continuous
and 20,000 paired-world ticks. Cross-level native admission case emitted
seven complete admission cells, passed cold seals, flood cancellation,
drain, reacquisition and rescue, exact native snapshot comparison.
Insufficient native buffer leaves sentinel and checkpoint untouched.
Independent archive proof rejected a missing admission cell and unrelated
face advance. Actual durable operation-24 exits before/after head CAS,
exact immutable retry and conflict rejection passed. Historical FE-031 and
FE-032 proof fixtures independently passed.

## Long-horizon geological qualification

1,000 workers, four bulk hubs and one isolated donor hub; 18,000 staged
native fragments plus the two local fragments. The synthetic genesis
logical tick is chosen to align the existing five-tick haul eligibility
and bounded UID scan with the imported donor's UID. No scheduler rule or
native mass receipt is fabricated or changed. The actual public transfer,
certificate, every merge, and each seal are native/coordinator operations.
The 3-unit imported donor (UID 18003) contributed one unit to a 6-unit
receiver, promoting it to 7. At frontier 4,997 the donor held two units;
9 further ticks added 8,991 actual merges, reaching frontier 13,988.
Both complete 4,096-entry ring horizons after the mass change were
overwritten. Native audit, exact total heat conservation, seal/replay,
and independent four-segment proof all passed. The proof checks the donor
reduction, receiver promotion and native donor retirement. The original
FE-026 re-export fixture remains separately available: the changed donor
in this new fixture is in a stockpile and is not yet eligible for export.

## CI and outstanding work

The existing ordinary development workflow remains the single push
workflow, with GCC/Linux and MSVC/Windows matrix jobs. Two new focused
CTest cases, two independent archive checks and one durable process
case are registered; no new workflow triggers. Local CMake/CTest and
MSVC are unavailable, so those are pending the remote gate.

FE-034 / A03.31 — Mandatory persistent geometry dialect and bidirectional
geological binding lifecycle. Persist the stronger geometry authority
across cold seals so later legacy operations cannot silently downgrade
it, qualify entirely intra-tick release/re-admission and mode-specific
archive profiles, and exercise imported receiver growth, imported donor
retirement and admissible re-export after long-horizon changes. Add
exhaustive op24 allocation qualification. A03/GATE-2 remains open.
