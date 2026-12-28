# FE-025 / A03.22 — Multi-turnover imported custody and hazard-driven reservation reacquisition

## Baseline

FE-024 master 809de7ac5d2b18f6a02e28d145d38fb65b2aa967.
Recovery run 52376167571 passed all 48 selected tests on both Linux
and Windows, including certification, actual process loss, and CAS
supersession. 100 retrieved push workflows were successful.

## Implementation

- Geological certification builds a binding index and replays the
  already decoded complete native ring once, instead of copying and
  rescanning the ring separately for every imported receipt. The
  mass predecessor checks and final physical audit are retained.
- Native basalt unit queries use a verified UID-to-slot hint for
  normal monotonic inventories, falling back to the original search
  when the slot does not match (including recycled UIDs).
- The independent archive oracle verifies the predecessor custody
  tuple of native continuous transitions or explicit releases against
  the most recent observed structural epoch across command and archive
  boundaries. A forged predecessor with matching updated epoch and
  repaired proof, CRC and archive hashes is rejected.
- Existing command and checkpoint layouts and the C ABI are unchanged.

## Qualification

New hazard_reacquire fixture: two workers, one staged pre-tick
reservation from an unsafe worker to a cool input. Native scheduling
actually emits release 1->0, acquisition 0->1 by a second worker,
and pickup 1->2 of the same UID in one tick. Native/coordinator image
equality, epoch 3, cold restore, stale cancellation rejection and
exact replay are checked. No transition rows are fabricated.

New certified_production fixture: real imported three-unit basalt and
four-unit harvested fragment, explicit pre-merge certification with
native state preservation, actual native merge, exact early-vs-late
certificate/ledger equivalence, thermal interruption and production,
and four-segment archive validation. Allocation failure injection
round-trips each tested rejection to the exact successful candidate.
The test defaults to all allocation points; optional shard index and
count allow scoped local runs without changing the CI default.

The native 12289-merge fixture additionally checks every historical
donor/receiver basalt mass through the public query and adversarial
missing UID output preservation. The FE-024 4096->4097 authenticated
rollover remains in qualification.

50 selected recovery CTests; 614 unique Stage476 inventory entries.
No thresholds relaxed.

## Outstanding and recommended next target

FE-026 / A03.23 — Multi-turnover scheduler scale and extended
reservation authority. FE-025 qualifies the same-tick hazard
release/reacquisition and the certificate/production path but does
not yet establish an imported binding across two full coordinator-
authorized ring overwrites. A scalable multi-worker workload that
executes >8192 actual merges after initial certification and retains
an imported binding through archive restoration/re-export is required.
Nutrition and rescue reservation authority are not yet implemented
in the chronological dialect. Review FE-025 cross-platform CI and
complete whole-sweep certification fault evidence before claiming
closure. A03/GATE-2 remains open.
