# FE-051 / A03.48 — Shared geological custody chains and fluid-driven ledge readmission

## Baseline

FE-050, remote master 9344b6c2aa9aed28b0c18371507100bad1f8e8af.
Development gate run 52866271709 completed successfully on Ubuntu and
Windows. No prior-run repair was required.

## Changes

- Connected HarvestTick validates the ordered native harvest event list
  against exact logical tick, UID, site and before/after mass. Its
  transaction is rejected without changing the archive tail on mismatch.
- Connected BridgeHubTick checks the expected lifetime epoch, native
  mutation phase, direction and adjacent kit reservation event, and the
  resulting epoch increment. The actual native op48 tick remains the
  replay authority. Both guards reuse existing receipt dialects; there
  is no save-format or public C ABI change.
- The geological fixture begins with real native magma deposition, cooling
  and two pending clearance sites, not preseeded basalt items. Two native
  harvests merge to seven units in one UID, subsequently consumed by the
  tracked stone recipe. Native checkpoints are compared byte-for-byte and
  total heat is conserved at each tick.
- The bridge fixture starts with the native FE-049 alternate ledge under
  active connected custody, floods it, observes retirement, drains it
  through the ordinary environmental command and observes autonomous
  readmission of that same ledge without an explicit bridge retry command.
  Rejected stale epoch, kit release/acquisition and two lifetime increments
  are checked with exact native checkpoint parity; five escrow units remain
  in transit.
- Independent archive proof verification checks both chronological chains.
  Existing durable attempt campaign is extended to the guarded bridge
  retirement operation, using its authenticated FE-049 active seed.
- Register focused and scheduled qualification in existing workflows;
  keep one ordinary push-triggered engineering gate.

## Scope and follow-up

This is a same-previously-active-ledge recovery, not original FE-048
ledge recovery by unassisted water redistribution. The new geological
and readmission paths are separately qualified; FE-049's existing
multi-profile intervention is retained. Guarded harvest-specific crash
and arbitration qualification, full integrated emergency/corridor
reservation releases, and competing orders before either has reserved
coal remain open. Local compilation is direct GCC C++17 Release
(-O1 -DNDEBUG); CMake and MSVC are unavailable locally.

FE-052 / A03.49 — Integrated connected harvest, bridge and emergency
reservation contention with durable guarded attempts. Combine the
native chains within one connected transaction and qualify guarded
harvest crash/retry and competing publishers; extend autonomous
recovery to unassisted environmental redistribution and genuine
pre-reservation multi-recipe coal contention. Maintain one ordinary
CI workflow.
