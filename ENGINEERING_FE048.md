# FE-048 / A03.45 — Fluid-driven native bridge admission and multi-profile connected custody chronology

Baseline: FE-047 4403c7daa775a7066cc0480a94536ceaa1a9648c.
GitHub Actions 52722187307 passed the focused native, ABI, archive
and recovery qualification on Ubuntu 24.04 and Windows 2022; no rerun.

## Engineering

* Add df_bridge_fluid_admission_trace: a final water or magma unit is
  drained from a blocked, non-hub ledge; require that the ledge becomes
  safe and the actual native gravity-delivery retry admits a temporary
  hub and reserves its loose kit at exactly that location. Require a
  live uncommitted worker; reject unrelated releases, wrong ledges,
  residual heat/fluid, existing delivery, and insufficient output space
  without publishing any candidate changes.
* New coordinator opcode 47 is a no-tick command with mandatory connected,
  ordered topology and hub-lifetime authority. Reconcile energy, actors,
  complete item tuples, native hub membership and precise admission order
  (kind20 then kind12). Preserve existing FE-047 cycle opcode 46.
  Expose both as typed connected interventions; expose opcode 47 in the
  durable single-command API. No on-disk envelope version bump.
* Four independent native worlds share authenticated connected custody:
  bridge, basalt supplier, nutrition and general-access. Two material
  receipts hold three and two basalt units. Exercise water and cooled
  magma admission, persistent intermediate live custody, magma release
  and native hub retirement, native nutrition/general-access release,
  first receipt arrival and second receipt cancellation. Verify direct
  native parity, cold replay, stale late intervention rollback, and the
  independently decoded chronological epochs.
* New verifier grammar checks authority, drained site coordinate, exact
  admission chronology, kit predecessor and membership/epoch continuity.
  Reordered and relocated proof rows are rejected even after recalculating
  proof digest and CRC. Add dedicated old/new bridge crash-and-retry
  campaigns and admission-versus-cancellation CAS contention checks to the
  existing focused and scheduled/manual qualification; reuse the initialized
  immutable test fixture for separate process scenarios.

## Qualification

Direct GCC 14.2 C++17 release (-O1 -DNDEBUG) compilation; locally no CMake
or MSVC. Both fluid admission variants passed, including rejection of
magma drainage before sufficient cooling. Measured allocation points:
water 6,855 and magma 6,854; all six sampled injected failures rejected
atomically and retried to the exact successful tail. The four-world
fixture and independent oracle passed both fluid variants; five historical
native control modes and four independent historical archive checks passed.
ABI source audit: 342 signatures, 42 structures, 299 managed fields.
The actual bridge-cycle and bridge-admission process exits (four in total) before and after CAS passed exact
attempt retry and immutable conflict checks. The two-process fluid
admission/cancellation race passed ordinary contention and a forced
pre-CAS producer exit with exactly one publication and correct
superseded attribution. One ordinary master-push workflow; no additional
workflow.

## Remaining scope / next iteration

FE-049 / A03.46 — Autonomous fluid-topology recovery and integrated
multi-recipe custody authority.

Admission in FE-048 is a deliberate drain plus actual native retry in one
environmental command; it is not a spontaneous retry from ordinary legacy
fluid commands. Extend automatic native fluid-driven admission/retirement
across ticks, combine emergency/corridor with bridge/general/nutrition
profiles in the same connected intervention, and reconcile multiple
production recipes and geological energy provenance under the same
durable publication boundary. Keep allocation sweeps scheduled/manual
and preserve a single ordinary development workflow.
