# FE-053 / A03.50 — Natural fluid redistribution and continuous pre-reservation arbitration

## Baseline

FE-052 master d04b804fe5fa0a5e7e3fed9f1ba362664bae0787.
Development gate run 52878649153 succeeded on Ubuntu and Windows.
No failed-run repair or rerun was necessary.

## Implementation and native qualification

- Connected CustodyTick validates the exact ordered kind-12 transition
  sequence for an enrolled persistent item and logical tick, including
  site, prior/successor state, worker and destination. A workerless
  multi-input hold (state 13) is not misrepresented as a hauling claim.
  Incorrect expectations reject the entire candidate.
- Begin the new arbitration fixture with two competing native orders
  (smelting, forging), a separate stone order and a single free coal
  item, before either order can reserve it. Authenticate from genesis
  through promotion and every ordinary native tick. Native smelting
  reserves coal, the causal magma edit releases it, forging takes the
  same item and consumes it together with its iron input. The original
  smelt order remains pending. The seven-unit basalt input also becomes
  a stone product; this control uses preseeded basalt, with actual magma
  harvesting already covered by FE-051/052.
- Confirm byte-exact native checkpoint parity, wrong-site rollback and
  ordered acquisition, release, reacquisition, haul and final identity
  consumption. Independent oracle checks exact command chronology and
  material consumption.
- Durable CAS test uses the authenticated free-coal predecessor. Pass
  two real process exits (pre/post CAS), immutable attempt retry, and
  two competing publishers (ordinary and interrupted pre-CAS) against
  an environmental hazard. Inspect the actual native coal state and
  successor operation.
- PhaseRedistributionTick guards native water/vapour occupancy at a
  specified site and tick, closed external water ledgers, and conserved
  total liquid plus steam. It uses the established op48 tick; no replay
  or wire-format changes.
- Original bridge fixture at (1,4,4): one water plus three initial heat
  edits is followed exclusively by native fluid ticks. Native
  evaporation/vapour transport can temporarily clear the site without
  a drain command. This is a dry-window qualification, not proof of
  native bridge readmission. Earlier drain-driven readmission remains
  covered by FE-051. Independent oracle authenticates initial edits
  and the exclusively native subsequent command prefix.
- Preserve the existing single ordinary push-triggered CI gate.

## Scope and next target

Local direct GCC C++17 Release (-O1 -DNDEBUG) build; CMake and MSVC
unavailable in the local container. The cross-platform development
gate is the source of full platform qualification.

FE-054 / A03.51 — Persistent dry-window bridge readmission and
continuous multi-profile resource authority. Resolve scheduling during
the naturally cleared ledge interval; qualify subsequent actual hub
admission with no externally commanded drain. Extend guarded custody
to simultaneous tracked inputs, combined reservation and completion
conditions, and direct rescue / historical emergency and corridor
profiles. Maintain a single ordinary CI workflow.
