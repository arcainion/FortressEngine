# FE-035 / A03.32 — Atomic geological hub lifecycle and intra-tick geometry continuity across extended custody horizons

## Baseline

FE-034 master f267793eeb18be39d00615a017e213f7859a2a57:
GitHub Actions 52469438508 passed both GCC/Linux and MSVC/Windows.
No recovery rerun was needed. Native ABI 1, feature 245, 336 exports unchanged.

## Implementation

Operation 26 now validates the exact native stockpile membership delta
(including occupancy and coordinates of all unaffected hubs), rejects
out-of-range positions, duplicate designation/removal, and unexpected
reservation-query errors. All existing candidate checkpoint, energy,
item tuple, geological ring and canonical replay checks remain. An
explicit DurableArchive append_geological_hub method uses the existing
CAS attempt protocol for both directions. No new operation or save
envelope is introduced.

The strict geometry row grammar now enforces native per-mode bounds:
one face for emergency, three for corridor, eight for general access.
A test-only entry point exercises the actual strict verifier with
same-tick release/re-admission receipts for all three modes, with
wrong predecessors, missing or reordered witnesses, wrong workers and
oversized paths rejected. The independent Python verifier separately
checks all three mode lifetimes and forged receipt ordering.

## Combined geological custody horizon

A single 1,000-worker native scenario imports two fragments at an isolated
hub, certifies the destination and designates the hub. The first native
tick produces 1,000 actual merges; imported UID 18001 grows from 3 to 5
units while UID 18002 changes from 2 to 0 and its physical identity is
retired. Nine additional native ticks each execute 999 local merges.
At certified frontier 9,991 (8,991 subsequent merges, two full 4,096-row
ring overwrites after growth), cold restore preserves both bindings.
The hub is removed, export of the retired donor is rejected, and the
receiver is re-exported to its original world at 5 units with zero
transit mass. Five linked archive checkpoints are produced.

The independent oracle reads the fixture's native stockpile envelope
with its native FNV checksum, verifies exact add/remove membership and
unchanged hub membership through the turnover, checks the certificate
frontiers and both binding masses, and rejects a reversed hub edit and
a forged post-merge receiver certificate with repaired inner and outer
checksums/digests. This native-envelope reader is scoped to the
16x16x8 qualification fixture rather than a general native save parser.

## Local qualification

- GCC C++17 Release -O1 -DNDEBUG coordinator/item fixture and durable
  attempt binaries compiled. Native engine source unchanged; linked
  the existing locally compiled shared library and reran ABI probe.
- Full op26 add sweep: 1,013 allocation positions, 991 atomic rejections
  with exact retry and 22 in-call recoveries.
- Full op26 removal sweep: 1,004 positions, 982 atomic rejections with
  exact retry and 22 in-call recoveries. Eight disjoint shards; all
  2,017 positions converge to the fault-free tail. Final build repeats
  scoped sweep and combined extended scenario.
- Actual writer process exits: four (add/removal pre/post CAS), exact
  retry, immutable attempt conflict and head recovery passed.
- Same-tick receipt verifier modes 1/2/3 and independent verifier pass.
  This tests the validator with constructed receipts, not native
  scheduler-triggered release/re-admission in each profile.
- FE-034 compact bidirectional and mandatory geometry, FE-033 mixed
  level geometry regressions, independent archive proof and native
  ABI smoke passed; 336 signatures, 42 structures, 299 managed fields.
- Existing ordinary development workflow remains the sole push gate
  with Linux and Windows jobs. Extended binding and geometry lifetime
  cases, hub process exits and independent proof are integrated into
  that gate; exhaustive hub sweeps also run in scheduled/manual FE-014.
  CMake/CTest and MSVC unavailable locally; remote jobs are required.

## Outstanding and recommended next target

FE-036 / A03.33 — Native intra-tick access re-admission and certified
cross-mode custody boundaries. Generate actual native scheduler
release/re-admission in emergency, corridor and general profiles,
qualify same-tick worker replacement and ephemeral lifetimes end to
end, and generalize the independent hub endpoint validator beyond the
fixed qualification geometry. Exercise negative hub edits with active
reservations and different occupancy states, and verify legacy
archives under stricter operation-26 preconditions. Keep one
ordinary push workflow. A03/GATE-2 remains open.
