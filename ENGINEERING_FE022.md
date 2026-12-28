# FE-022 / A03.19 — Chronological geological and logistics event authority

Parent FE-021: ec8b7989c511f8a0563f1f1681e1a7bc0c7849ef.
FE-021 publication had been interrupted after local qualification;
the exact qualified tree 0b388a669dc675bc09902db9766eaa632d0d789e
was published and independently fetched before this work began.
FE-021 Actions 52240426440, Stage582 52240426474, Stage481
52240425845 and Stage496 52240427678 were pending at development
start. FE-020 remains the last fully cross-platform qualified parent.

## Native chronological authority

The native coupled trace now emits kind 9 at successful basalt
fragment merge, recording the donor/receiver UIDs, tile, prior
tag masses, exact transferred mass and enthalpy. The observer
preflights trace capacity before the merge; ordinary native ticks
retain existing behavior and allocate no trace storage. Kind 11
harvest and kinds 6/7 production remain native events.
Native save versions, feature 238, ABI 1 and all 327 exports remain
unchanged. Legacy coordinator op12 removes the newly observable merge
rows and reconstructs its existing canonical proof order from the
native ring, preserving prior successful replay bytes.

## Chronological coordinator command

Op13 (step_chronological) is explicitly selected on provenance-bearing
basalt profiles, through UnifiedProductionSession and
ArchivedProductionSession. It holds a live UID inventory and tag
mass table, updates the tables at each observed harvest/merge/
production row, and adopts or retires canonical identities at event
time rather than inferring changes from final inventory.
A fresh harvested UID can subsequently enter the event-time ledger;
a fully merged donor cannot be used again. Production binds the
exact current inputs to the native output and validates recipe,
quantity, worker and event enthalpy. The chronological proof retains
all native row ordering; tagged input proof rows are emitted after
their exact completion group.

Each native kind 9 is matched field-for-field against the exact
overlapping native ring suffix. Certificate frontiers and affected
binding masses remain FEI1 v5 fields. Native harvested, imported,
exported and both energy ledgers, per-UID tag and final inventory
must independently reconcile. Trace overflow, unexplained changes,
unavailable certificate history and unsupported recipes fail closed.
Structural reservation tokens remain endpoint-based (kind 8); this
iteration does not claim authoritative intermediate reservation epochs.

## Qualification

The two-worker combined fixture stages physical partial fragments
with accounted mass as in earlier scale tests, then runs a real
native coupled tick. The scheduler emits merge UID 2 -> UID 1
followed by geological harvest UID 3. Coordinator proof preserves
that order, retires the merged donor and adopts the new fragment.
Insufficient trace output capacity leaves bytes and written count
unchanged. Exhaustive native combined allocation recovery checks
619 points (618 rejected/retried, one identical successful recovery).
The chronological geological coordinator sweep tests all 1633 points
(1632 rejected/retried, one identical successful recovery).
Existing FE-020 and FE-021 fixture variants run under op13:
imported 3 + harvested 4 merge and production, split recovery,
certified re-export, and the 4096 -> 4097 ring transition. Independent
archive oracles check the five chronological fixture chains.
A resealed reordered proof is rejected by native replay.

No claim is made that the same native UID underwent multiple
geological/merge/production transitions in a single qualified
natural tick. The chronological ledger admits those transitions
only when they occur as valid native rows; such a workload and
multiple full ring turnovers remain open. Later native save wrappers,
durable client attempt exposure of op13 and intra-tick reserve/release
ordering are not part of this scoped implementation. The remote
selected CTest count grows from 35 to 40 and workflow budget from
45 to 60 minutes to accommodate both exhaustive geological sweeps.
No memory acceptance thresholds are changed.

## Recommended next target

FE-023 / A03.20 — Continuous intra-tick reservation and extended
geological authority. Review both FE-021 and FE-022 Actions;
extend op13 to exact native reserve/release transitions and durable
client attempts, qualify same-UID multi-event workloads and
tracked fragment transitions across repeated ring turnovers;
retain replay compatibility and fail-closed archive publication.
A03/GATE-2 remains open.
