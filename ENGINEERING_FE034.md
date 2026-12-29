# FE-034 / A03.31 — Mandatory persistent geometry dialect and bidirectional geological binding lifecycle

## Qualification baseline

FE-033 master `a207925fb2b5cbd60080ffe599bb65dca6599440`, development
gate 52466530318: both Ubuntu/GCC and Windows/MSVC succeeded.
The native public ABI remains 1, feature version 245, 336 exports.

## Persistent authority

Op25 explicitly promotes a world by performing one native full-geometry
tick and atomically publishing its receipt together with a canonical
reserved epoch (UID INT32_MIN, epoch 1, no observation, zero event).
Historical op24 and existing archives are unchanged. New readers
validate marker framing; old readers cannot load a promoted archive.
The marker is scoped to the world, survives a cold seal even with no
path observations, and does not consume a native actor ID. After
promotion, access and rescue select op24 and environmental edits select
op23, while legacy ticks, explicit downgrade, duplicate promotion,
legacy claim cancellation and batch conversion are rejected. Custody
transfers and certification remain available through their established
commands. Native replay and the separate Python archive oracle enforce
the new dialect and marker continuity.

The new fixture covers both marker-only promotion and a two-cell route
with heat cancellation, native worker replacement (2 to 3), multi-face
advancement and rescue completion. Rehashed marker removal and
second-face predecessor forgery are rejected independently.

## Geological lifecycle

Op26 designates or removes a quiet certified geological hub through the
existing native stockpile APIs, on a candidate world only. It refuses
uncertified worlds, path-authority worlds, active item/rescue/access
reservations, no-ops, and any changed item tuple, energy ledger, tick or
geological ring. It is deliberately not a general stockpile mutation
interface. In particular it does not release stored items into a
different custody state. Native reload and exchange audit are mandatory.

The fixture imports two partial fragments into the same free tile,
certifies the destination, designates a hub, executes native op16
consolidation (receiver 3 -> 5; donor 2 -> 0 and retired), seals and
reopens, removes the hub, rejects export of the retired identity, and
re-exports the 5-unit receiver to the original world with no transit
mass remaining. Independent proof checks both imported certificates
and the frozen departed binding. FE-033's separate changing-turnover
fixture still passes 13,988 native merges including an imported donor
mass change and two full ring overwrites.

## Local qualification

- GCC C++17 Release -O1 -DNDEBUG: native item executable, shared library,
  durable attempt executable and platform probe compile.
- Op25 full allocation sweep: 846 allocation positions; 840 rejected
  atomically and retried; 6 recovered in-call.
- Subsequent op24 full allocation sweep: 852 positions; 838 rejected
  atomically and retried; 14 recovered in-call. Every resulting tail
  matched the fault-free committed tail. Eight disjoint shards, with
  final-build scoped rerun (14 positions per operation) after adding
  marker-only and invalid hub cases.
- Two actual writer process exits (pre/post CAS), exact retry,
  immutable client attempt conflict pass for op25.
- Native and independent archive checks: FE-031 full path, FE-032
  nonempty mass change, FE-033 geometry and 13,988-merge turnover,
  FE-034 mandatory geometry and bidirectional binding.
- Source policy: one ordinary engine push workflow, 336 signatures,
  42 sequential structures and 299 managed fields.
- ABI probe: all 336 exports, additive overload ABI, 10,000-tick
  continuous simulation, 100 checkpoint cycles, 20,000 paired ticks; all 433 retained replay fixtures.

The regular existing development gate adds two focused native tests,
two archive oracles and one process-loss case. Its two platform jobs
remain the only ordinary push qualification; exhaustive sweeps are
also registered in the existing scheduled/manual recovery workflow.
Local CMake/CTest and MSVC are unavailable; remote qualification is
therefore required before declaring cross-platform closure.

## Recommended next target

FE-035 / A03.32 — Atomic geological hub lifecycle and intra-tick
geometry continuity across extended custody horizons. Exhaustively
qualify op26 allocation and process-loss rollback, assert same-tick
release/re-admission across emergency/corridor/general modes and
combine imported receiver growth, donor retirement and admissible
re-export with two post-change full native ring overwrites in a single
fixture. A03/GATE-2 remains open.
