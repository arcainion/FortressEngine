# FE-029 / A03.26 — Environmental and access-path rescue authority

## Baseline

FE-028 master `0398052aba3fca3ac6c248e85a425b4b1c2adf68`,
GitHub Actions run 52447056712: success; Linux GCC job 162243749110 and
Windows MSVC job 162243749336 both passed focused native and ABI gates.
Exactly one push-triggered workflow. No failed job required a rerun.

## Implemented

- Opt-in unified operation 19: `change_environment_certified`, with
  archived and durable CAS append APIs. The normal environment API
  selects op19 when a certified rescue/nutrition epoch already exists;
  the recorded op9 replay dialect is unchanged.
- No elapsed tick. Exact native before/after reservation inventories
  certify immediate direct rescue releases (kind 14), and emergency,
  corridor and general access release endpoints (kind 15, recipe 1/2/3).
  Native access inventory uses the new `df_copy_access_reservations`
  query; a general route reports its first path tile and progress, not
  a hash or full copy of the route. Reject acquisitions and modifications
  of surviving rescue/access tuples during this operation.
- Native nutrition release gets kind 13 rather than a generic endpoint,
  preserving its item epoch independently of the negative actor epoch.
  Existing heat/water/magma energy balance, checkpoint canonicalization,
  material identity and stable tick checks remain required.
- Access receipts are deterministic endpoint certificates, not
  intra-command chronology. Kind 15 is proof-only, not a persistent
  access epoch. The native replay validates actual access inventories;
  independent Python validation checks release grammar, ordering,
  uniqueness and direct rescue/nutrition cross-seal continuity.
- Additive C/managed query: feature 242, ABI 1, 333 exports, 42
  sequential structures, 299 managed fields. No save format change.

## Qualification

Direct GCC Release native fixture and shared library; immediate direct
rescue release with zero tick, same native image, cold archive restoration
and subsequent rescue tick passed. General access and nutritional
invalidation fixture passed; independent archive validation rejects a
rehashed stale rescue predecessor. Native probe passed 333 exports,
100 checkpoint cycles, 10,000 continuous and 20,000 paired-world ticks.
Focused durable oracle passed actual process exits before/after CAS for
nutrition, rescue and a nonempty general access environmental release.
All 362 environmental allocation injection points rejected atomically
and retried to the exact committed tail; the scoped shard rejected 6/6.
FE-027 nutrition and FE-028 rescue prior scoped regressions passed (9/575
and 10/620 points), with their independent archive oracles.
Full CMake/MSVC qualification remains remote.

## CI cadence

Unchanged trigger policy: one ordinary push workflow, two platform jobs;
weekly full FE recovery, monthly portability and manual historical suites.
One additional targeted CTest and two independent archive checks, plus
one focused durable operation, are included in the existing gate. No new
workflow or push trigger. The general-access fixture qualifies kind 3;
kind 1/2 query and release paths are implemented but not yet independently
exercised in coupled archive fixtures.

## Recommended next target

FE-030 / A03.27 — Persistent access-path reservation epochs and continuous
native access authority (including emergency/corridor/general admission,
progress, invalidation, replacement and transition to direct rescue).
Imported mass change through repeated geological turnovers and exhaustive
nonempty operation 16 fault/process-loss coverage remain open. A03/GATE-2
remains open; review FE-029 focused GCC/MSVC qualification before advancing.
