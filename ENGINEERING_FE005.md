# FE-005 / A03.2 — Native physical material exchange

## Baseline and scope

Original FortressEngine engineering following the scoped RE-100 handoff.
Remote master parent `94551b6e6e7f76c744547da33633a39a825a2564`.
[FE-004 dedicated qualification](https://github.com/arcainion/FortressEngine/actions/runs/51225898802)
passed both GCC and MSVC; all oracle, build, native/adapter and replay steps
passed. 96 of 97 push workflows succeeded. The separate
[RBX Windows gateway workflow](https://github.com/arcainion/FortressEngine/actions/runs/51225896558)
again failed after compilation with WinError 10054 at its invalid Content-Type
request (expected HTTP 415); Linux passed. This is unresolved and unchanged.

FE-005 connects native material units to an opt-in single-writer coordinator.
It is not a reimplementation of an existing game, nor a production-wide
multiworld scheduler. FE-004 detached lots stay separate from native inventory.

## Additive native API

ABI remains 1, feature increases 228 -> 229. Two new C exports with C# P/Invoke
declarations (315 signatures; 39 existing structures and 274 existing managed
fields unchanged):

- `df_extract_loose_material(world, uid, expected_type)`
- `df_import_loose_material(world, type, x, y, z, &uid)`

Supported type codes are 1 stone, 2 iron ore, 3 stone block, 5 coal,
6 iron bar, 7 pickaxe. Each native item is one unit. Require canonical base
save version 11 and long-horizon stable item IDs, no active native journal,
and saves at most 8 MiB. Advanced thermal, structural, geological
and other outer save envelopes are rejected rather than stripping metadata.
Extraction checks exact stable UID and material, loose state 0, no worker,
destination or held-input marker, dry passable tile, loose/material index
membership, no item enthalpy or basalt provenance. Stored, reserved, carried,
staged, buried and consumed items are not extractable. Import checks type,
dry passable tile, no workshop/farm/build site, native capacity and UID
availability, then creates one actual loose native unit with fresh native UID.
It is a primitive (not an independent receipt authority); external callers
must ensure their own source custody. No tile routing or occupancy claim.

Both APIs stage a canonical native save/load clone, perform the mutation
using existing authoritative item lifecycle helpers, and validate canonical
save/load round-trip before nonthrowing native handle-state publication.
Invalid/rejected/internal-failure returns preserve authoritative bytes and
the output UID. Extraction retires the old native slot/UID; import may reuse
a slot, never a stable UID. Native v11 format unchanged, no new native
journal opcodes; a recording native world rejects instead of silently omitting
exchange from its journal. Adapter FEI1 receipts are the exchange history.
Existing callers not invoking these APIs retain previous mechanics.

## PhysicalExchange and persistent item identity

Owns a closed `LocalWorldSet`, with explicit migration from FEA1 preserving
native handles' canonical images, actor mappings, FE-001–003 state and FE-004
detached custody. Migrated native items are initially untracked; `enroll`
explicitly claims an existing live native unit. No detached endowment is
synthesized. IDs monotonically allocated 1..4096 in a separate scoped
physical-item namespace; not native slot indices or FE-002 entity kinds.
Enrollment retries return the existing ID. Local stable UIDs may overlap
between worlds.

Departure atomically validates request scope, distinct worlds, destination
coordinates, current owner, type and unreserved native UID; extracts the
unit from a private source handle and publishes the escrow receipt and
candidate handle. A reservation is the checked source availability/extraction
in one single-writer operation, not a new asynchronous native reservation.
In transit, neither native world owns the enrolled unit. Arrival imports a
single matching unit at the destination position, associates the fresh
native UID with the same canonical physical ID, and terminally marks the
receipt. Cancellation imports to the exact recovery position in the source
world with a new native UID. If destination/recovery is unavailable, the
receipt remains in transit; retry or alternate terminal choice remains
possible. A terminal outcome cannot change and duplicate request/terminal
retries are no-ops. Request IDs are strictly increasing for new departures;
old identical retries resolve first. The detached-lot and physical transfer
request namespaces are separate.

The conservation invariant for each enrolled unit during exchange:
exactly one native backing item OR one transit receipt; never both.
Counts of untracked native items and FE-004 detached lots are not merged
with this invariant. Native simulation may produce or consume items outside
exchange operations. Adapter stepping clones the full integrated state and
retains identity tombstones when enrolled native UIDs disappear. The legacy
crafting path can retype an item under the same UID; the adapter rejects
that step atomically for tracked items until a type-transformation history
is implemented, rather than falsely preserving the original material.
This is intentionally a scoped immutable-material exchange ledger, not
general lifecycle integration. Cross-world transport time/route and physical
quantity splitting remain open.

## FEI1 canonical wrapper

Little-endian header (28 bytes): magic FEI1, version u16=1, reserved u16=0,
scope u64, FEA1 byte length u32, enrolled item count u32, receipt count u32.
Next exact FEA1 bytes. Item rows (22 bytes, ascending contiguous canonical
ID): ID u64, material u8, origin world u64, origin native UID u32, retired flag
u8. Receipt rows (65 bytes, ascending request ID): request u64, item u64,
source world u64, destination world u64, source UID u32, resulting UID u32
(zero in transit), recovery x/y/z u32, delivery x/y/z u32, stage u8
(1 transit, 2 arrived, 3 cancelled). All coordinates must be within their
respective native configurations. All world IDs use implied scope and
generation 1. Trailing IEEE CRC-32. Cap 4096 enrolled IDs and 4096 receipts;
no eviction. Existing FEA1/FCL1/FES3 formats unchanged.

Restore reconstructs custody from origin and ordered receipt history,
then applies native-consumption tombstones. Cross-layer inspection checks
all historical (world, native UID) bindings for uniqueness and native
high-water range; owned tracked IDs have exactly one live native backing
item of matching type and quantity, and all other historical bindings are
absent from native live inventories. Reject unknown owners, re-used bindings,
impossible stages or pending/terminal conflicts, and independently valid
nested FEA1 worlds inconsistent with the exchange ledger. All candidate
state is validated before publication. CRC is corruption detection, not
cryptographic authentication, anti-rollback, or proof of original external
native lineage. Receipt order records departures; terminal operations for
independent items need not preserve a total chronology.

## Qualification

Independent Python struct/zlib oracle verifies a 202-byte empty FEI1 wrapper
and 239-byte lineage rows for two items with arrival, cancellation and
in-transit history. Native-linked tests cover all six materials, raw
extraction/import, stable UID during slot reuse, a loader-valid saturated
UID image, actual native hauling reservation rejection, native journal
rejection, blocked arrival and cancellation, native construction consumption
tombstones, in-place crafting-change refusal, 40 paired physical transfers and
ten transit cold restores, genuine native stepping and cross-layer corruption.
Independent original native world counts are checked on every transfer.
Full native regressions and retained fixture replay are repeated against the
new library. `validation/platform/audit_bindings.py` verifies source parity
and regenerated export manifest; Unity runtime not locally executed.

Run:
```sh
python3 validation/fe005/golden_oracle.py
python3 validation/platform/audit_bindings.py
cmake -S . -B build -DBUILD_TESTING=ON -DFE_COORDINATOR_QUALIFICATION=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target physical_exchange_tests
ctest --test-dir build --output-on-failure -R '^fe005_physical_exchange_tests$'
```

Local compilation uses GCC directly (CMake unavailable); UBSan qualifies the
adapter/test translation unit linked to the separately compiled native library,
not a fully instrumented native library. New CI must qualify GCC and MSVC
CMake. Native API is additive; exact legacy byte fixtures and 313 prior
exports must survive. Full 4096 physical item/receipt capacity, arbitrary
native transformations, advanced world envelopes, asynchronous reservations,
multi-cell occupancy/route planning, allocation-failure injection, OS crash
durability, and production performance remain unqualified. A03/GATE-2
remains open. Local receipts are under `validation/fe005/`.

Local final evidence: 2467/2467 checks in optimized and adapter UBSan builds;
202 truncations, 227 single-bit mutations (full empty and sampled populated
images), 19 resealed semantic/cross-layer rejections. Forty paired physical
transfers with ten in-transit restores and ten paired native ticks,
43 terminal/pending receipts and 27859-byte final FEI1 image. GCC export set:
315/315 current, exactly the two additions and no removals relative to FE-004.
Nine selected native suites, FE-001–004 contracts and 433/433 historical native
replay fixtures passed. Feature 229, ABI 1.
