# FE-007 / A03.4 — Compactable production sessions and reservation epochs

## Baseline

Parent `525085a94f1d4dd54ed147c9626754ea15da0d1c`.
[FE-006 dedicated qualification](https://github.com/arcainion/FortressEngine/actions/runs/51925620964)
succeeded on Linux GCC and Windows MSVC, including the oracle, CMake
configuration, native builds, contract tests, ABI and retained replay.
All 99 returned push workflows succeeded. This accepts FE-006 as the
engineering baseline, not closure of A03/GATE-2.

## Opt-in coordinator session

`src/coordinator/production_session.h` introduces `ProductionSession`.
It explicitly migrates a canonical replay-certified FEP1 checkpoint and
retains native identity lineage, detached custody, in-transit receipts,
production history and native claim observations. No mutable native
handle is exposed. The existing FE-006 interface remains available. Native
ABI 1, feature 229, all 315 public exports, managed bindings and native
save formats are unchanged. Existing FEP1 bytes and command semantics
remain valid.

### Compaction

The active FEP1 segment retains its original 4096-command, 8192-native-tick,
100-tick-per-command limits. Explicit `compact()` replaces the replay
baseline with the current reconciled FEI1 snapshot and starts a new
FEP1 tail, without changing native state. It preserves all observable
production and claim records, successful native cancellation request
receipts, and total command/tick counters. It does not discard historical
canonical items, native binding/transfer receipts or retired tombstones.
Compaction cannot reset cancellation request high-water marks.

Hard session limits: 65536 archived-plus-active production events,
65536 archived-plus-active claim events, 4096 successful job cancellation
receipts. FEI1's 4096 enrolled identity and physical transfer receipt
limits still apply. Explicit batch capacity is 64 recipe units. A full
archive rejects new mutations that would exceed its limits; no implicit
eviction, identity reuse or claim-epoch reset. A fully exhausted session
requires a future evidence-preserving archival design.

### Reservation epochs and stale cancellation

A `ClaimToken` carries canonical item, native world and UID, worker,
state, destination and epoch. The epoch is one plus the count of observed
claim transitions for that item in archived and active histories; it
advances conservatively on every observable transition, including
reserved-state progress. A new native binding also invalidates an old
token. Compaction preserves the epoch. Current claims remain owned by
the native engine, not a duplicate coordinator lock authority.

`cancel_claim(request, token, expected_kind, position)` validates the
current token, requires a native construction reservation state (5/6/7),
and checks the exact assigned worker and job site/kind against native
construction rows. It stages actual native job cancellation, updates the
claim history and publishes atomically. Native cancellation request IDs
remain monotonic for newly accepted requests across compaction. The
existing FE-006 retry identity is request ID + world/kind/position;
the token is a precondition on new work, not part of that idempotence
payload. Accepted matching retries return duplicate even if the old
token is now stale; mismatched retries conflict and old unknown IDs
reject. No additional mutation occurs.

Epochs describe tick-boundary observations, not a native sub-tick
reservation version: an identical release/reacquisition within one
tick that is invisible in snapshots is not detected. Migration cannot
recover claims that preceded the supplied FEP1 baseline. The new guarded
operation stages the established FEP1 cancellation command; the guard is
checked on admission, not independently encoded as a native epoch in
the replay row.

### Fresh-output resource transformations

`transform_batch(world, units)` stages independent recipe units as one
atomic coordinator transaction. Supported typed native recipe-unit
stoichiometry:

| Recipe | Input units | Output units |
|---|---|---|
| 1 | Stone | Stone block |
| 3 | Iron ore + coal | Iron bar |
| 4 | Two iron bars | Pickaxe |

All inputs must be already-enrolled, unique, owned, available loose native
items of the correct type in the specified world. The existing native
extraction/import primitives physically remove the exact stable inputs
and allocate a fresh output UID. Both inputs become irreversible
canonical tombstones; a fresh output canonical identity is allocated,
with explicit input/output UID and type provenance. Recipe-unit
accounting is not chemical mass conservation. Output cannot be used
as another input in the same batch; no duplicate input is accepted.
Every job unit is validated before publication. Failure of a later unit,
capacity exhaustion, or a staged allocation failure publishes no native
or coordinator changes. A repeated successful batch cannot consume the
same inputs twice.

Distinct from autonomous production: these are explicit converter
transactions on actual native inventory, not simulated worker completions,
and do not advance time, increment native workshop counters or consume
labor. New event fields identify output and mark fresh vs in-place
production. The tail records new FEP1 opcode 7 using existing 45-byte
row shape: world, a=recipe, b=first identity, c=second or zero, position
= output location. New readers accept old FEP1; an older reader does
not understand opcode 7. Batch boundaries themselves are not persisted
as separate request IDs; accepted recipe units are individually replayable.

## FEP2 serialization

Little-endian header (56 bytes): magic FEP2, u16 version=2, u16 reserved=0,
u64 scope, u64 anchor generation, u64 compacted command count,
u64 compacted tick count, u32 archived production count, u32 archived
claim count, u32 archived cancellation count, u32 active FEP1 length.
Then archived production rows (73 bytes), claim rows (49 bytes),
cancellation rows (32 bytes), exact active FEP1 image, IEEE CRC32.

Production rows: world u64, tick u32, recipe/worker/site/first native
UID/second native UID/first material/second material/output material
i32, first/second/output canonical IDs u64, output native UID i32,
fresh u8. Claim rows: world u64, tick u32, canonical item u64,
UID/before/after/old worker/new worker/old destination/new destination
i32, cancelled u8. Cancellation rows: request/world u64, kind i32,
x/y/z u32.

Restore verifies canonical framing, caps, CRC, active FEP1 deterministic
replay, scope and anchor/archived binding, type lineage, retirement,
recipe and claim consistency. Independently valid but incompatible
FEP1 anchors reject. The archived prefix is a **trusted compaction
anchor**, not independently replayed from the original history. CRC and
semantic checks are not authentication or proof of the full discarded
command prefix. Preserve earlier FEP1/FEP2 images externally if full
lifetime replay is required; no OS-crash durability or cryptographic
anti-rollback guarantee. The active tail retains full replay certification.

## Qualification

```sh
python3 validation/fe007/golden_oracle.py
cmake -S . -B build -DBUILD_TESTING=ON -DFE_COORDINATOR_QUALIFICATION=ON -DFE_PLATFORM_QUALIFICATION=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target production_session_tests
ctest --test-dir build --output-on-failure -R '^fe007_production_session_tests$'
```

Independent oracle fixes empty FEP2 bytes and three fresh-provenance rows.
Local GCC Release and coordinator UBSan: 6129 checks each. Test evidence:
- 500 truncations and 500 single-bit corruptions of empty FEP2;
  eight resealed archive/mismatched-child rejections, plus malformed
  claim binding and cancellation receipt rejections.
- Three different actual fresh-output recipes in one batch; late failure
  after prior staged recipes, duplicate/cascading input rejection and
  deterministic post-staging `std::bad_alloc` injection. Compaction also
  rejects at its injected prepublication boundary without state changes.
- Stale reservation epoch, real two-input cancellation, archived duplicate,
  conflict and unknown prior request rejection, restored token parity.
- Two different native workers complete their workshops at native tick
  41 in the same native step; raw native world bytes agree at every step.
- 256 enrolled native inputs, 64 fresh outputs in a single atomic batch,
  320 canonical identities; exact reconciled materials after retirement.
- 4096-command saturation, 8192-tick segment saturation, two successful
  anchor generations and 12387 total native ticks, with a 100-tick tail
  verified after cold restore.
- Unchanged native library hash relative to FE-006; FE-001–006, six
  selected native regressions, 315 ABI exports and 433 historical fixtures
  pass. Local direct compiler was used because CMake is unavailable.
  UBSan instruments the coordinator test TU, not the unchanged native
  library. The fault hook is test-only, not exhaustive production-allocator
  failure injection.

## Remaining engineering gates

FE-008 / A03.5: qualify advanced native envelope and actual native
multi-input/multi-output production support, durable native reservation
epochs (including sub-tick transitions), bounded external archival chain,
larger sustained workloads approaching FEI1 capacity, and broader
allocator/transaction fault injection. The FE-007 fresh-output path does
not replace time-based workshops or cover arbitrary recipes/advanced
native envelopes; 256 identities and 64 outputs are scoped tests, not
production performance certification. Licensed Unity runtime execution
not performed locally. Review FE-007 dedicated cross-platform results
before progression. A03/GATE-2 remains open.
