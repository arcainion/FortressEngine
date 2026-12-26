# FE-006 / A03.3 — Native production, claim lifecycle and reconciliation

## Baseline and qualification

Parent: `e3307f3c89077eef81b1b2722b0ba0962cd49f84`.
[FE-005 dedicated qualification](https://github.com/arcainion/FortressEngine/actions/runs/51242147124)
completed successfully on both Linux GCC and Windows MSVC; all oracle,
compile, contract/native tests, ABI and historical fixture steps succeeded.
All push workflows returned in the review succeeded, including the previous
RBX Windows gateway failure. This is a scoped FE-005 baseline acceptance,
not closure of A03/GATE-2.

## Opt-in coordinator

`src/coordinator/production_exchange.h` introduces `ProductionExchange`.
Explicit migration takes a canonical FEI1 snapshot and preserves its
native v11 handles, claims, canonical item identities, transit receipts,
detached custody and other coordinator state. The FE-005 class remains
unchanged behaviorally (including rejection of tracked material retyping);
the new coordinator does not change native C ABI 1, feature 229, the 315
exports, Unity bindings or native save formats. There is no exposed mutable
native handle. Import new worlds before migration; no new world admission
inside the sealed production replay session.

Native step is subdivided into single ticks within a private transaction.
It observes real native inventory and construction rows, including the
assigned primary stable UID, worker, destination, recipe, completion
progress and native completed counter. For two-input recipes the unique
second input is obtained from the same worker and destination, native
reservation state 5/6, and required material. Certified transformations:

| Native recipe | Physical inputs | Physical output |
|---|---|---|
| 1 | stone | stone block |
| 3 | iron ore + coal | iron bar |
| 4 | 2 iron bars | pickaxe |

Native recipe-unit accounting is not chemical mass conservation. The
native engine retains the primary UID as output, and retires the second
UID. The coordinator retains the corresponding canonical identities:
the primary's current material changes; the secondary becomes a
permanent tombstone. If either input is tracked, the formerly untracked
partner is adopted from the verified pre-tick observations. No phantom
native item or detached resource is issued. Provenance records world,
tick, job/worker, recipe, both canonical IDs and native UIDs, input and
output material types. A second input cannot be counted twice.

The adapter deliberately fails closed for unresolved tracked recipes
(e.g. masonry kit, which is outside FEI1's material vocabulary), incomplete
or ambiguous observed input bindings, unsupported native envelopes or a
tracked type change without a certified completion. Native workers remain
the authority for reservations. `claims()` reports observed per-tick
state/worker/destination transitions for tracked units (state 1/2 hauling
or 5/6/7 construction/workshop input; -1 indicates native disappearance).
Observation starts at enrollment/migration, or automatic adoption; it is
not a historical reconstruction of pre-enrollment reservations. Claim
events describe tick-boundary changes, not every sub-tick internal phase.
When a nonrecipe native consumption removes a tracked item (e.g. building
a wall), retain a tombstone; do not assert a production output.

`cancel_job(request, world, expected_kind, position)` performs actual
native cancellation via the existing v11 construction cancellation path,
including native release of both reserved inputs, at the current native
tick. Supports kind 0, 1, 3 and 4; verifies exact job coordinates and kind
before staging and checks canonical native serialization, actor mapping and
entire inventory UID/type/quantity parity after cancellation. Cancellation
events are marked explicitly. Successful request IDs have a separate
monotonic namespace; retries are duplicate, changed payloads conflict,
old unknown IDs reject. Failed cancellations never allocate a receipt.
It does not implement new client-owned asynchronous native locks.

`reconcile()` audits all FEI1 historical native bindings and returns
enrolled live, in-transit and retired identities and live/transit counts
by material. Foreign/unsupported/untracked native inventory and FE-004
detached lots are not conflated with this result. Cross-world FEI1
departure/arrival/cancellation remain available, including after a
certified change of material. The inner FEI1 snapshot describes current
material, while the outer FEP1 history preserves its earlier material
and exact recipe lineage.

## FEP1 checkpoint and replay

Little-endian 32-byte header: magic FEP1, u16 version=1, u16 reserved=0,
u64 scope, u32 baseline FEI1 bytes, u32 command count, u32 final FEI1 bytes,
u32 total native ticks. Then immutable baseline FEI1 bytes, ordered
45-byte command rows (u8 opcode, u64 world, u64 a/b/c, u32 x/y/z), final
FEI1 bytes and IEEE CRC32. Commands: 1 enroll (a=UID), 2 step (a=ticks),
3 depart (world=source,a=request,b=item,c=destination,position=delivery),
4/5 arrive/cancel (a=request), 6 native job cancellation
(world, a=kind, b=request, position=job). Unused fields are zero.
The checkpoint stores the complete replayable input history, not a
second redundant event array. Restore independently replays the accepted
commands from the original canonical FEI1 image, reconstructing the
production and claim history, then requires exact final checkpoint
bytes and tick count. Invalid or noncanonical command rows, replay
divergence, independently valid but inconsistent final images and
cross-scope replacement reject before publication.

Bounded history: 4096 accepted commands, 8192 native ticks, 100 ticks per
command, 65536 events each for claims and production; no history eviction.
FEI1's 4096 item/receipt capacities continue to apply. Rejected operations
and duplicate retries do not append commands. This is a bounded reference
implementation: cloning/replay is expensive; CRC32 detects corruption
rather than authenticating history or preventing rollback. No OS crash
durability, production throughput guarantee, arbitrary advanced native
envelopes or arbitrary many-to-many recipe support demonstrated.

## Run qualification

```sh
python3 validation/fe006/golden_oracle.py
cmake -S . -B build -DBUILD_TESTING=ON -DFE_COORDINATOR_QUALIFICATION=ON -DFE_PLATFORM_QUALIFICATION=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target production_exchange_tests
ctest --test-dir build --output-on-failure -R '^fe006_production_exchange_tests$'
```

The independent Python oracle fixes FEP1 empty and command-row bytes.
Native-linked tests exercise three actual recipes, adoption when just the
fuel/secondary is enrolled, exact native raw-image differential stepping,
active reservation extraction rejection, native two-input cancellation
and retry/conflict, migrated in-transit custody, construction tombstones,
post-production transfer, restored event parity, truncation, mutation,
resealed semantic corruption, substitution of a valid but mismatched
final FEI1 image, and batch rollback on unsupported recipes.
The FE-005 and historical fixtures are unchanged.

Local GCC direct compilation is used because CMake is unavailable.
The dedicated FE-006 workflow qualifies the CMake path on GCC/MSVC.
UBSan instruments the new coordinator/test translation unit, not the
unchanged native library. No licensed Unity runtime run is claimed.

## Remaining engineering gates

The recommended next iteration is FE-007 / A03.4: bounded checkpoint
compaction/replay anchors, explicit reservation epochs and complete typed
production coverage (including fresh-output many-to-many paths); qualify
large tracked inventories, overlapping native worker completions, advanced
native envelopes and fault-injected allocation/commit rollback. Review
FE-006 dedicated cross-platform results before progressing. A03/GATE-2
remains open.
