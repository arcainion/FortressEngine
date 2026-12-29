# FE-030 / A03.27 — Persistent access reservation epochs and native access authority

## Baseline

FE-029 master `07b3e69758324499f8f51ef3883ba6c672089051`: GitHub Actions
run 52448652101 completed successfully; Windows MSVC job 162249036468 and
Linux GCC job 162249036766 passed. One push workflow; no failed jobs to rerun.

## Implemented

- Native opt-in `df_step_access_production_trace` (feature 243, ABI 1).
  Kind 15 access rows are emitted at real emergency/corridor/general
  admission, progress, current-face advancement, cancellation and completion
  hooks. Completion means the access excavation/approach ended, not victim
  recovery; kind 14 tracks subsequent direct rescue separately. Legacy trace
  options do not emit the new rows.
- Unified operation 20 replays native chronology against the initial and
  final access inventories and checks victim, worker, access kind, face and
  progress. Endpoints check access and direct rescue exclusivity. Native
  canonical checkpoints retain full access geometry; the receipt contains the
  current face, not every path tile or an independent full-path hash.
- Persistent access epoch key `INT32_MIN+victim` is disjoint from positive
  material UIDs and negative direct-rescue actor keys. Exact previous kind,
  state, worker, face and progress are verified across commands/seals.
  Archive validation and the independent proof oracle recognize the new key
  domain. Older readers cannot interpret it; existing checkpoint formats and
  historical operations retain their prior replay dialects.
- Certified environmental operation 21 promotes kind 15 release to a
  persistent access epoch. Existing environment and direct rescue public
  entrypoints select the new operation when access authority exists; explicit
  `step_access`/`change_environment_access` APIs and durable CAS append.
  Earlier explicit production tick dialects remain opt-in legacy operations.
- Native source audit: 334 exports, 42 sequential structures, 299 managed fields.

## Qualification

GCC Release direct compilation and native ABI probe passed (334 exports,
100 checkpoint cycles, 10,000 continuous ticks, 20,000 paired-world ticks).
General access fixture begins with a physically buried actor surrounded by
walls, native scheduler admits a worker and progresses, completes excavation,
then performs direct rescue and recovery. Native image comparison each tick,
archive seal/cold restore, zero-buffer rejection, external heat cancellation,
independent epochs and a rehashed forged predecessor rejection all passed.
Full allocation sweep covered 601 points: 595 rejected atomically and
retried exactly; six recovered internally to the exact committed state.
The normal scoped shard rejected 10/10 points.
Focused process-oracle actual exits before/after CAS for nonempty access,
rescue, nutrition and certified environmental release passed. Prior FE-027,
FE-028 and FE-029 scoped native fixtures and independent archive oracles passed.
A separate header/API replay against a certified access seal verified public
`step_rescue` automatically promotes to continuous access authority.
Full CMake/MSVC qualification remains remote.

## CI cadence

Unchanged: one push development workflow (GCC/MSVC), weekly FE recovery,
monthly portability, manual historical runs. Add one targeted CTest, two
independent archive fixtures and one focused durable operation to the existing
gate. No new trigger/workflow. The new fixture scopes routine allocation work.

## Outstanding / recommended FE-031 / A03.28

Certify multi-worker access replacement, multi-face/cross-level path authority
and dedicated emergency/corridor modes. Emergency and corridor hooks are
implemented, but earlier mode-only worlds are not yet qualified through the
coupled archive trace API; the end-to-end fixture covers general access only.
Full path provenance per receipt, imported binding mass change across repeated
geological turnovers, and exhaustive nonempty operation 16 allocation/crash
coverage remain outstanding. A03/GATE-2 remains open. Review FE-030 GCC/MSVC
remote qualification before advancing.
