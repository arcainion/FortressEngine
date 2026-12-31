# FE-052 / A03.49 — Integrated connected harvest, bridge and emergency reservation contention

## Baseline

FE-051 remote master 4a691da07775e1fba0a41a92b1a5a30b6e5b5125,
development gate run 52873821944: Ubuntu 24.04 and Windows 2022 succeeded.
No rerun or recovery fix was necessary.

## Authority and verification

* Add a connected ReservationRelease action. Validate the current certified
  nutrition, rescue or access observation, exact epoch, owner and source
  destination. The ordinary causal environmental command must emit one
  matching release, with an unowned successor and epoch increment of one.
  Reacquisition or an incomplete release rejects the entire batch.
* Build one eight-world native fixture, including a real cooled magma
  harvest, an active temporary bridge ledge, two production workshops,
  nutrition, short access and a separate two-cell general access path.
  The nine-action transaction harvests seven units, retires the bridge
  hub, completes stone and iron recipes, releases nutrition and two
  access reservations, then settles two escrow transfers. Stale late
  reservation epoch, harvest site and bridge epoch controls leave the
  entire candidate unpublished. The harvested UID is later consumed by
  its own tracked stone recipe. Check native checkpoint parity.
* Durable qualification installs the authenticated active fixture in an
  isolated store. Independent producer processes publish the exact
  connected command through production CAS, with pre/post-CAS exits,
  immutable retry and a competing escrow cancellation. Inspect the
  surviving epoch, escrow, harvest and reservation state instead of
  relying on process exit status alone.
* Pre-reservation coal contention fixture queues smelting and forging
  before either reserves the single coal item. Check both orders and
  free coal in the native initial state; native scheduling and archive
  replay preserve exclusive custody at simultaneous stone/iron
  completion. The archive proof for this control starts after scheduling
  established the winning reservation, not at the initial queue state.
* Register new tests and proof checks in the existing development gate
  and scheduled/manual FE-014 workflow. No public ABI or wire-format
  change; previously established replay operations remain authoritative.

## Qualification scope

Direct GCC C++17 Release (-O1 -DNDEBUG) native and durable executables
compiled locally. CMake and MSVC are unavailable locally. Integrated
native batch, independent archive oracle, native pre-reservation coal
control, prior FE-050 simultaneous production and FE-051 geological
chain pass. Durable integrated publication passed two actual process exits
(pre/post CAS), immutable retry and rejection from the advanced head; two
competing-publisher contests passed (ordinary and forced pre-CAS loss),
with exactly one winner. CI policy and ABI audit pass (343 signatures,
42 sequential structures, 299 managed fields). The development gate
supplies cross-platform qualification.

## Remaining work and next target

FE-053 / A03.50 — Natural fluid redistribution and continuous
pre-reservation geological/production arbitration.

The two access releases are general access reservations of different path
lengths (not separate legacy emergency/corridor scheduler dialects).
Standalone direct rescue release and legacy emergency/corridor profiles
still require integrated qualification. Original FE-048 ledge recovery
without external drainage is outstanding; FE-052 tests retirement and
keeps the FE-051 drain-driven readmission control. Move pre-reservation
coal arbitration into a certified replay from the initial queue state;
qualify simultaneous competing recipe acquisition and later retry.
Maintain one ordinary engineering CI workflow.
