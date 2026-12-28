# FE-023 / A03.20 — Continuous intra-tick reservation and extended geological authority

Parent FE-022: 980b533036575698867f4ea598e23b5187476eff.
FE-021 52240426440: 35/35 selected tests per OS; FE-022 52241819895:
40/40 per OS. Both commits returned 100 successful push workflows in the
100-run retrieval; Stage582 (2 jobs), Stage496 (18 jobs) and Stage481
(30 jobs) succeeded for both. Both native job logs confirmed 327 exports
and 433/433 retained replays. No failed jobs required corrective CI work.

## Opt-in native transition authority

The additive C ABI `df_step_continuous_production_trace` requests the
same staged native tick and geological/production rows plus kind 12
reservation rows. The old trace ABI returns its original dialect.
No existing ABI layout, save version, native feature 238 or ABI 1
changes. Unity exposes the additional export; the audited count is 328.
The observer is thread-local and inactive on ordinary ticks.

Kind 12 identifies material UID, reservation site and exact before/after
state, worker and destination. It is emitted at structural haul
acquisition, pickup, drop, held-input assignment/release/handoff,
ordinary delivery, gravity delivery and basalt merge release; production
consumption remains kind 7. The staged observer refuses overflow and
insufficient output capacity without publishing a partial tick.

Operation 14 (`step_continuous`) processes these rows in the chronological
UID ledger. The old tuple must match live event-time custody, worker,
site and transition grammar; merge release must precede its exact ring
receipt; completion inputs match their current custody tuple. The
resulting live/held/touched inventory must reconcile with the native
endpoint, and each observed transition advances the reservation epoch.
An unchanged active claim may receive a kind 8 endpoint heartbeat;
unrelated non-haul custody states retain endpoint evidence only.
Archived epoch rows admit kind 12 under the same FPA1 encoding and
validate its tuple and transition shape. Native replay rejects a
checksum/digest/head-resealed false transition. Existing ops 10/12/13
retain their previous receipt and replay behavior.

This is continuous authority for the supported structural haul and held
input states (1/2/13), not a claim of exact intermediate nutrition,
rescue, or every possible higher-level structural reservation. These
commands remain opt-in: callers needing continuous authority must use
op14. Older readers are not expected to accept the newly introduced
command/epoch kind. Unsupported changes fail closed where they affect
the chronological material/haul ledger.

## Extended geological authority and durable attempts

The real native two-worker shared-face scenario harvests two separate
rock cells into the same fresh UID in one tick: 0 -> 3 -> 7 tag units.
The coordinator adopts one canonical identity and checks exact mass,
energy, final inventory and authenticated replay. The imported 3 +
harvested 4 production and heat-interruption fixture, split 3 + 6 into
7 + 2, and authenticated 4096 -> 4097 rollover/re-export fixture also
run under op14. The native long ring workload stages physical fragments
as in FE-022 and invokes the real merge implementation for 12289 events;
two complete overwrites, exact retained 4096-entry suffix and cold
load are checked. The coordinator refuses advancement from untrusted
truncated prehistory without a certified frontier. The repeated native
ring test does not establish a coordinator-tracked imported binding
across two complete turnovers; that remains outstanding.

`DurableArchive::append_chronological` and `append_continuous` use the
existing immutable FPR1 attempt receipt and compare-exchange head.
A caller supplies its exact expected head. A retry of an unchanged
head reproduces the exact candidate; confirmed or stale expected heads
cannot advance a second tick. The test exercises pre/post-CAS interruption
and restart; the independent Python attempt oracle also terminates real
writer processes at both boundaries for both operations and checks
durable receipts and exact retry. No durability guarantees are added
beyond the existing trusted authority/filesystem contract.

## Qualification scope

Seven new CTest modes: continuous_production, continuous_split,
continuous_rollover, continuous_claim, continuous_harvest,
continuous_variable and continuous_ring. The claim fixture checks two
actual ordered events on one UID in one tick (0->1->2), two epochs,
short buffer rollback, exact native legacy-state equivalence, replay,
stale token rejection and persistent client retries.
The three-input masonry kit fixture checks held-input and handoff
transitions, publication rollback, recipe bindings and energy.
The independent oracle validates native transition grammar, tuple
continuity, merge/consumption linkage, and malformed CRC-valid rows.
The workflow retains its 60 minute budget; selected tests increase
from 40 to 47 and Stage476 inventory from 604 to 611 unique names.
No memory qualification thresholds were relaxed.

## Recommended next target

FE-024 / A03.21 — Certified long-horizon reservation and geological
authority. Review FE-023 cross-platform Actions; qualify tracked
imported custody across repeated full ring turnovers; qualify exact
hazard-driven release/reacquisition of the same UID within one tick
and broader nutrition/rescue or structural reservation states where
supported. Extend independent archive epoch continuity across segment
boundaries and process-loss recovery under concurrent producer CAS.
A03/GATE-2 remains open.
