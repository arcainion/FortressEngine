# FE-021 / A03.18 — Certified basalt history compaction and geological production authority

Parent FE-020: 2f282a2559a69e7f1b697e95b7f41564bc14eafe.
FE-020 qualification 52218445642: Linux and MSVC 32/32 selected
CTest, 433/433 retained native replays and 327 exports per platform.
Stage582 52218446318 passed both MSVC and Clang, including 745 raw
checkpoint records and all four allocation modes. Stage496
52218447522, Stage481 52218446300 and RBX 52218446279 passed.
All 100 returned push workflow runs were successful.

## Geological authority

Native coupled production trace kind 11 binds a real harvested
portion to source/delivery cells and receiver UID. The row carries
prior and resulting basalt tag, portion mass and event-time energy.
It describes both a new physical fragment and promotion of an
existing partial fragment. The existing native save family, C ABI
layout, ABI 1 and feature 238 are unchanged. The staged observer
rejects overflow or failed allocations instead of publishing an
incomplete trace. Ordinary native stepping does not allocate trace
storage.

Variable coordinator ticks reconcile the summed trace mass to the
native harvested counter delta, every affected UID to native mass,
and energy to the native lattice/item ledgers and total conservation.
The real receiver gets a canonical identity (if not already tracked);
a split mints only the new physical fragment. Unexplained inventory
changes and unsupported operations are still rejected. Existing FE-020
proof framing is unchanged; old successful no-harvest ticks remain
byte-compatible.

## Certified custody frontier

The native merge log remains a 4096-row ring. The coordinator
compares monotonic total counts and the entire exact overlap of
successive windows before adopting the new suffix. A missing overlap
or an unknown, previously truncated starting world fails closed.

A world establishes a certified frontier just before its first
coordinated harvest or ring rollover, while the full previous native
history is available. For each imported receipt UID, the coordinator
derives its current or historical mass from that full history.
Subsequent native merge/harvest rows update the affected certificates;
departure freezes the historical UID mass and arrival creates a new
binding. Certified nondeparted bindings (including retired UIDs) are
checked against their native tag. Departed bindings are checked
against their actual outgoing receipt. Native import/export totals
remain independently reconciled to all receipts.

FEI1 v5 is emitted only when a frontier exists. After the v4-sized
receipt region it adds two u32 counts, ordered (world u64, total u64)
frontiers and ordered (world u64, native UID u32, mass u32) bindings,
then the existing CRC. Storage is bounded by eight worlds and 4096
receipts. FEI1 v1-v4 encode/decode remains unchanged for earlier state.
The FPA1/FPT1 authenticated checkpoint and replay chain binds this
extension, its predecessor and all new proof rows; a CRC alone is
not an authentication mechanism. Prior-to-genesis native history is
trusted only as the admitted baseline, not independently reconstructed.
The latest checkpoint does not reconstruct all evicted merge rows;
retain the chronological authenticated archive segments for genealogy.

## Qualification scope

The geological scenario uses native magma cooling and construction
clearance work, importing a real 3-unit fragment and harvesting 4
units directly into it. The split variant harvests 6, completes 7
and mints a separate 2-unit native/canonical fragment. Both exercise
re-export of the completed receipt-backed fragment, exact combined
energy, archive segmentation and replay; forged frontier/mass with
corrected CRC are rejected by physical audit.

The rollover fixture stages prior physical fragments using the
existing scale-test setup (not 4096 geological excavation commands);
the actual native merge implementation creates all 4096 historical
rows. A normal traced tick crosses to 4097, certifies the existing
custody binding and publishes a verified archive. Restoration and
subsequent re-export resolve the original imported fragment even after
the oldest native entry is evicted.

Independent Python oracle validates new proof row shapes and FEI5
framing, bounded/sorted frontier and exact imported binding coverage.
The native replay verifies physical state and authoritative event data.
A same-UID harvest and haul merge or consumption in one tick is
intentionally rejected rather than guessing order across the two
native streams. No general-purpose geological excavation command or
later structural-envelope wrappers are admitted by this iteration.

## Recommended next target

FE-022 / A03.19 — Chronological geological and logistics event authority.
Unify the native event sequence for harvest, fragment merges, production,
and reserve/release; enable same-tick dependencies with exact ordering
and evidence. Extend certified rollover tests to tracked donor/receiver
changes over multiple ring turnovers, and qualify merge and split
allocation failures plus long archive chains. Review FE-021 Actions
before advancing; A03/GATE-2 remains open.
