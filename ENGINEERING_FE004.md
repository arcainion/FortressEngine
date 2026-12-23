# FE-004 / A03.1 — Local-world ownership and custody foundations

## Baseline and scoped GATE-1 readiness

Original FortressEngine opt-in engineering following the scoped RE-100 handoff.
Remote master parent: `cd191cddffa21d3481ea27c20c863cfaf05419ad`.
FE-003 [dedicated qualification](https://github.com/arcainion/FortressEngine/actions/runs/51216448844)
completed successfully on GCC/Linux and MSVC/Windows; independent oracles,
build, coordinator and selected native tests, ABI and replay fixture steps passed.
95 of the 96 push workflows passed. The separate
[RBX-001/RBX-002 gateway workflow](https://github.com/arcainion/FortressEngine/actions/runs/51216448809)
failed on Windows after successful compilation: the invalid Content-Type test
expected HTTP 415 but encountered WinError 10054 (connection reset). Its Linux
job passed. No gateway change or root-cause determination is claimed here.
This is an outstanding repository-wide qualification issue, not a failure of
the dedicated coordinator gate.

Scoped GATE-1 is ready for A03 development: FE-001 canonical commands,
FE-002 identity/checkpoint migration and FE-003 deterministic clock/RNG
are all cross-platform qualified. This is not formal closure of production
simulation integration, arbitrary-event replay, durability or the RBX gate.

## Native adapter

`LocalWorldSet` owns real opaque DFWorld handles using move-only RAII and
the existing C ABI. No native pointer is exposed or shared; deletion occurs
exactly once. New construction/import explicitly creates a new isolated
lineage. Importing an identical native image twice creates two separate
instances and distinct canonical identities, not an assertion of a single
physical lineage. FEA1 restoration instead preserves existing identities.

Each owned handle maps to one canonical world and settlement. Dwarf IDs in
the sorted native snapshot map to canonical actor IDs allocated by FE-003's
authority, with actor-home and settlement-world references. Native IDs are
local, not global. This slice is a closed population with generation-one
bindings; native dwarf snapshot rows include dead dwarves, which remain
identities, not guaranteed living actors. Birth, removal, reassignment and
world destruction/reuse are not supported; an inconsistent actor set is
rejected. Canonical mappings are reconciled against actual loaded handles,
unique world/settlement/actor bindings, full FE-002 authority count and
typed references. No assumption is made that native ordinal equals a global ID.

Native inventory inspection sorts real DFItem records by local public ID,
includes native aggregate DFStats and indicates whether long-horizon native
stable-item-ID support is enabled. Native inventory, including legacy
aggregate stocks, is observational and not included in the detached ledger.
FE-004 does not assign canonical item IDs or infer persistent identity from
reusable native slots. Real item extraction/import with conservation remains
a later native adapter capability; the existing ABI has supply functions but
no matched lossless extraction primitive.

Native stepping is bounded (1..1000 ticks per call), checks uint32 tick
overflow, clones the exact native save, verifies canonical round-trip,
executes on a private handle, reconciles identities, validates resulting
tick and save capacity, then replaces only that handle. Failure or exception
before publication leaves the original world intact. Local native tick
advancement is distinct from FE-003 global logical time and command receipts.
FE-003 commands remain fixture operations with no native effects.
Single-writer contract; no raw handle access or arbitrary native operations.

## Transactional resource custody

`CustodyLedger` is for explicitly endowed **detached coordinator-owned lots**.
It is not a mirror or duplicate claim on native inventory. Lot ID, material,
quantity and initial owner are immutable; explicit endowments are the sole
creation operation. Six typed materials (stone, ore, block, coal, iron bar,
pickaxe) use integer quantities with a per-material uint64 total guard.
Whole lots are indivisible in this slice.

A scoped transfer request has unique monotonic request ID, lot, source world
and destination world. It must name two distinct valid owned worlds.
Departure removes the source owner's custody and sets the sole transit
receipt. Arrival assigns custody to destination; cancellation returns custody
to source. There is no dual ownership. Retry of the exact request or same
terminal outcome is a no-op; conflicting request content/opposite terminal
outcome is rejected. A lot cannot depart again while in transit. Terminal
receipts are retained; new request IDs are strictly increasing, and there
is no implicit reuse/eviction. The balance invariant per material:
sum of owned quantities plus in-transit quantities equals explicitly endowed
quantity. Transfer operations do not modify native DFWorld bytes.

All validation precedes mutation; departure publishes a successfully allocated
receipt before changing its lot. Terminal settlement involves only checked
value updates. Rejected actions preserve snapshots. This is in-memory
atomicity and checkpointed transit, not filesystem atomicity or distributed
two-phase commit. There is no route, occupancy, partial lot, capacity
reservation or native import/export effect yet.

## Canonical formats and restore

All integers are little-endian. FCL1 custody header (24 bytes): magic 4,
version u16=1, reserved u16=0, scope u64, lot count u32, transfer count u32.
Lot row (25 bytes): ID u64, material u8, quantity u64, initial owner world
value u64. Transfer row (33 bytes): request ID u64, lot ID u64, source and
destination world values u64 each, stage u8 (1 transit, 2 arrived, 3 cancelled).
Rows are strictly sorted by IDs. The trailing IEEE CRC-32 covers all preceding
bytes. Scope implied; world generation 1. Restore derives current custody
from genesis lots and ordered receipts, rejecting impossible history rather
than trusting a mutable balance. Interleaved unrelated lots commute; chronology
of individual terminal resolutions beyond each lot's dependency is not journaled.
Bounds: 4096 lots and 4096 transfer receipts, max 237596 bytes.

FEA1 adapter header (28 bytes) magic 4, version u16=1, reserved u16=0, scope
u64, FES3 byte length u32, FCL1 byte length u32, world count u32. It embeds
the exact FES3 coordinator and FCL1 ledger images. Each ascending world
record has world ID u64, settlement ID u64, actor count u32, native save
byte length u32, then ascending native dwarf ID u32 / canonical actor ID u64
rows and the exact native save bytes. All generations in these mappings are 1.
Trailer CRC-32 covers every preceding byte. Caps: eight worlds, 1000 actors
per world, 8 MiB per native save, FE-002's shared 4096 identity limit,
262144 observed native items per query, wrapper declared framing max 68151402
bytes. These are scoped limits, not fitted production performance budgets.

Before publishing, restore independently validates inner contracts, scope,
bounded record framing, native load and canonical re-save, actual native
dwarf IDs, canonical reference graph, uniqueness, coverage and all custody
world references. A foreign scope is rejected. All candidate handles are
RAII-owned; rejection cannot replace the target. Native save format is
unchanged; no FEA1 migration from standalone FES3 or native save is implied.
Explicit import is required for a new native lineage. CRC is accidental
corruption detection, not authentication, proof of lineage or anti-rollback.

## Qualification

Independent Python struct/zlib golden oracle emits a 202-byte FCL1 image
covering arrived, cancelled and in-transit custody and a 170-byte empty FEA1
envelope. Linked C++ tests cover real native item snapshots with overlapping
local IDs, actor authority mapping, native isolation and direct df_step parity,
canonical reload, transfer retry/cancel/conservation, 80 paired transfers with
20 in-transit cold restorations, 25 paired native ticks, 4096 lot/receipt
combined saturation, eight-world capacity and checksum-corrected cross-layer
defects. The native engine binary is unchanged; all older coordinator and
nine selected native regressions and the 433 retained replay fixtures are rerun.

Run:

```sh
python3 validation/fe004/golden_oracle.py
cmake -S . -B build -DBUILD_TESTING=ON -DFE_COORDINATOR_QUALIFICATION=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target local_world_adapter_tests
ctest --test-dir build --output-on-failure -R '^fe004_local_world_adapter_tests$'
```

Local result receipts: `validation/fe004/local_qualification.json` and
`validation/fe004/retained_replay.txt`. Direct GCC C++17 used locally because
CMake was unavailable; UBSan instruments the adapter/test translation unit,
not the separately rebuilt native shared library. The new dedicated CI
workflow runs CMake, all four coordinator/adapter suites, selected native
regressions and native fixture probe on GCC and MSVC. FE-004 cross-platform
results must be reviewed after publication.

Outstanding: production ingestion/export and item identity migration,
partial lots and physical custody, routes/occupancy, global scheduling,
injected allocation/native-operation failure, performance at production scale,
durable transaction recovery and integration of the new coordinator into
production. A03/GATE-2 remains open.

Local final result: 12573/12573 checks in both optimized and adapter UBSan
builds; 372 truncations, 405 single-bit mutations (complete golden images and
sampled populated images), 26 resealed semantic defects; 28945-byte paired
adapter checkpoint; 313/313 native exports, nine native regressions, 433/433
retained replays. The production GCC shared-library SHA-256 remains unchanged
from FE-003.
