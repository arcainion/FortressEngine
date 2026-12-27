# FE-015 / A03.12 — Coupled native item-energy custody

Baseline: FE-014 master c32c44e804e44278a21a74234ebfe97e55b57491.
FE-014 run 52082061874 passed Linux and Windows (25/25 selected
tests on each, 433 retained replays each). FE-009 through FE-013 recovery
runs were also successful (52082060219, 52082061880, 52082060003,
52082060286, 52082061959). This closes the observed Windows allocation
cascade on the baseline, not blanket future platform qualification.

## Contract

Two additive C ABI exports extract and import one exact integer enthalpy
unit with its physical material, with outputs untouched on failure.
The engine uses a staged canonical round trip and no-throw publication.
The profile is intentionally restricted to exact structural envelope
v117 with extended crafting active, no active native journal, stable
append-only IDs, types 1–7, loose and unclaimed units, supported dry
non-hazardous non-bridge sites, no basalt provenance. Extended crafting
is required because its existing structural tombstone format supports
retired industrial material. A consumed structural UID retains its
historical tile; it is never reused. Neither site temperature nor an
ambient default substitutes for native item enthalpy. Import issues a
new UID and registers precisely the exported energy in the native ledger.

Coupled physical exchange requires exact v117 at both endpoints; ordinary
FEI1 v1/v2 behavior and serialization remain unchanged. Version 3 adds one mode
byte and four little-endian enthalpy bytes to each receipt, and is
canonical only if at least one receipt is coupled. Coupled energy in
transit is the sum of enthalpy in transit-stage receipts; arrived and
cancelled receipt values are historical evidence, not additional
energy. Production reconciliation reports the current transit enthalpy separately. Destination/cancellation hazards are revalidated at settlement.
Native lattice plus native item energy plus transit enthalpy is
conserved for these non-ticking transfers. Existing FEP replay and
archive seal bind the physical receipt and its derived native checkpoint
through deterministic replay; CRC alone is not authentication.

No structural coordinator production ticks, environmental editing,
conversion, basalt, other structural envelope versions, coupled-to-ordinary
transport, or general hot-item worker handling are enabled. Native
energy statistics remain local ledgers of import/export, not a global
energy ledger. The two new native exports bump feature to 234 with
ABI 1 unchanged; managed imports and generated export contract updated.

## Qualification

The existing FE-014 recovery workflow now includes the fifth structural
enthalpy test mode, transport, on Linux and Windows. It exercises
nonambient exact import, wrong profile and active journal rejection,
claimed destination refusal, cancellation with fresh UID, arrival,
stale UID, CRC-repaired invalid receipt mode and enthalpy, conservation and authenticated archive link/reopen. Local
evidence and scope are recorded in validation/fe015. CI publication
is not evidence of successful execution.

## Recommended next

FE-016 / A03.13 — Coupled environmental authority and production
reconciliation. Review FE-015 platform qualification and recover any
regressions; add hazard changes and native structural production trace
only with exact energy and reservation reconciliation, including
provenance-aware basalt custody. Extend allocation-failure and
independent replay/oracle coverage to coupled transfers. Provision
authenticated remote authority and test independent durable client
receipts. A03/GATE-2 remains open.
