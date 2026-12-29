# FE-032 / A03.29 — Cross-level access geometry and geological mass reconciliation

Baseline: FE-031 `de02017a7c90d709fab3bda1434897ea26f8b048`.
GitHub Actions run 52453079593 completed successfully on both GCC/Linux
and MSVC/Windows, including archive and durable recovery qualification.

## Implementation

- Existing path-authoritative operations 22/23 now reconcile every kind-15
  face transition for a previously known full route. A face advance must
  remove precisely its leading cell; a live known route cannot silently gain,
  reorder, or replace its remaining cells. Release ends that lifetime;
  fresh admissions still use native boundary geometry. The independent
  Python proof validator applies the same chronological suffix contract.
- Cross-level native mixed access fixture: a remaining route with a real
  vertical edge, cold archive open, water invalidation and all route-slot
  tombstones, draining, deterministic reacquisition and victim recovery.
  Exact native image equality is checked after each command. Independent
  proof tests reject a forged unrelated face advance.
- Compact geological operation 16: native nonempty local consolidation,
  imported material's mass changes from 3 to 2, and the certified binding
  and native state agree across a cold archive replay. Independent proof
  verifies the changed binding at frontier 2. The durable process fixture
  publishes the transfer and geological certificate separately, seals it
  and verifies its exact checkpoint before exercising the nonempty tick.
- No native ABI or serialized format change. The historical complete-route
  test remains compatible; native profile query tests now include exact
  one-face emergency and ordered two-/three-face corridor paths, no partial
  writes, and cancellation.

## Qualification

GCC Release direct compilation of the native library, item/authority tests
and durable test executable; 335 public exports, 42 sequential structures,
299 managed fields, ABI 1 / feature 244. Public probe passed 100 checkpoint
cycles, 10,000 continuous and 20,000 paired-world ticks.
FE-031 same-level route and independent second-cell forgery regression passed.
FE-032 cross-level and imported mass fixtures and independent proofs passed.
Compact emergency (two workers) and corridor (four workers) native queries,
interruption and recovery passed. FE-026 9,000 native merges, two full ring
overwrites, unchanged imported binding and re-export regression and its
independent five-segment proof passed.
All 1,132 op16 allocation points were exercised across eight disjoint local
shards: every rejection preserved the exact prior tail and every retry
produced the same committed tail. Actual process exits immediately before
and after CAS publication, identical receipt retry, immutable conflict and
head recovery passed for nonempty consolidation.

CMake/CTest and MSVC are not available locally; cross-platform qualification
is provided by the existing development gate. Emergency/corridor archive
authority remains out of scope for the older native profiles.

## CI cadence

One ordinary push workflow, two matrix jobs; two new focused CTests and
two independent proof checks. The weekly recovery workflow also runs
the complete compact consolidation fault sweep and compact mode-specific
native query tests. No new workflow or trigger. Workflow policy passed.

## Outstanding and recommended next target

FE-033 / A03.30 — Full intra-tick geometry receipts and changing imported
mass across repeated geological turnovers. FE-032 certifies continuity
for a previously known route, but does not record every cell at the
instant of a fresh admission or intermediate release/reacquisition.
Combine the changed imported donor with a native 9,000-merge long-horizon
scenario so the changed mass survives two complete ring overwrites; add
receiver-side growth, retiring donors and eligible re-export evidence.
Qualify archive-level emergency/corridor profiles if supported by an
explicit compatible production authority. Review the FE-032 GCC/MSVC
gate before advancing. A03/GATE-2 remains open.
