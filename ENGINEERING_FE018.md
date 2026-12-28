# FE-018 / A03.15 — Variable-input structural production receipts and CI inventory recovery

Baseline FE-017 master 1f3ced9ef47c270d8319409fa4ad32e3c12a7dc0.
Run 52179532188: Linux job 161353407755 and Windows job
161353407358 both passed 28/28 selected tests, 433/433 retained
replays and 324 native exports. Of the first 100 returned push
workflows, 98 passed; Stage481 (52179533268) and Stage496
(52179533220) failed in their 16 inventory-verification shards each.

## Recovery

Downloaded actual inventories from Stage481 artifact 18005321659
and Stage496 Windows shard 0. Both contain 592 registrations,
not the frozen 589. The manifest omitted transport, authority and
epochs modes. Add these three and the new variable mode to the
existing structural-item-enthalpy executable group. Both verifiers
derive the count from the explicitly tracked manifest and reject
duplicate, missing and unexpected registrations; Windows also
requires exact JUnit results. Prior historical coverage evidence
is unchanged. Stage496 aggregate reports the current manifest count.
New workflows must execute against the corrected commit; rerunning
the old failed commit cannot deploy its replacement manifest.

## Variable receipts

Operation 12 (step_variable) is an explicit new FEP3/FPT1 command
with an extended receipt. It preserves the previous receipt
encoding for operations 1–11, including FE-016 and FE-017.
It supports structural recipes 3, 4, 5 and 6 on exact v117 worlds.
Recipe 6 consumes two block UIDs and one iron UID, mints a fresh
construction-kit UID and adopts untracked counterparts if any input
is tracked. The bounded array (current recipes at most three inputs)
records each native UID, canonical identity, material and event-time
enthalpy, with exact output canonical/native ID, worker, site and
output enthalpy. Total combined energy must remain unchanged.
Proof reexecution compares every receipt byte; the independent
oracle checks command framing, native trace linkage, recipe
cardinality, distinct identities and energy arithmetic. Segment
event accounting charges one row plus one row per input. Native
feature remains 236, ABI 1, 324 signatures; native source unchanged.

A direct native checkpoint differential and production publication
failure prove staged atomicity for the three-input recipe; the
legacy structural command rejects its completion without mutation.
Sealed replay and repaired-CRC proof tampering are tested.

## Scope and remaining work

The basalt-provenance transport portion of A03.15 is not implemented.
The current v117 custody path intentionally rejects v118+ basalt
profiles and tagged fragments. Native basalt accounting ties local
harvested/recycled units to local geological mass; importing foreign
provenance without explicit persistent imported/exported counters
would fabricate native harvest history or lose provenance. Do not
extend the envelope allowlist alone. The next iteration must design
separate provenance mass counters and versioned escrow receipts.
Exhaustive allocation injection for new coupled/variable operations
remains outstanding; only the publication fault was injected here.
No new native feature or C ABI is needed for this scoped iteration.

## Recommended next

FE-019 / A03.16 — Basalt mass-provenance escrow and coupled
allocation-failure recovery. Review FE-018 workflow and both full
inventory recovery runs, then implement versioned native
import/export mass ledgers and tagged basalt escrow, and exhaustive
coupled transaction fault injection. A03/GATE-2 remains open.
