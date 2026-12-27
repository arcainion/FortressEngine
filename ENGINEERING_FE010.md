# FE-010 / A03.7 — Bounded authenticated production archives and kit custody

## Baseline

Parent `06eb85ea64162182f5397f60d79c044a881ec454`, tree
`be4b1383f79866dca014a4e07013a9506fdf9cfa`.
[FE-009 qualification](https://github.com/arcainion/FortressEngine/actions/runs/52038813686)
passed Linux but failed Windows compilation, specifically C2039/C3861
for std::stoul in unified_production_session.cpp. Add the explicit
standard header <string>. 99 of the 100 retrieved push runs passed.
[Stage582](https://github.com/arcainion/FortressEngine/actions/runs/52038811271)
passed both Clang and MSVC, closing the prior allocation regression.
This does not establish FE-010 cross-platform qualification.

## Authenticated archive foundation

`ArchivedProductionSession` is opt-in. Existing FEP3 legacy restore and
its golden bytes remain intact. Genesis replays the complete FEP3 input.
A seal produces three independent values: exact FPA1 checkpoint bytes,
the proof (entire replayable FEP3 genesis or prior anchored FPT1 tail),
and the SHA-256 checkpoint head. The caller must retain that head through
a trusted independent channel. Opening a checkpoint requires the
expected head, not a supplied self-asserted digest. A seal does not
mutate the running session: persist proof/checkpoint and atomically
publish the trusted head before opening the successor. No file service,
key store, signature, or atomic disk publication code is provided.

FPA1 header (104 bytes, LE):
magic, version=1 u32, generation/cumulative FEP3 command count/cumulative
trace+production receipt count (u64 each), previous FPA1 SHA-256 (32 bytes,
zero for genesis), proof SHA-256 (32 bytes), physical ledger length and
epoch-row count (u32 each). Then canonical FEI ledger, sorted 81-byte
epoch rows (world u64, UID i32, epoch u64, observed byte, 60-byte native
event), CRC32. SHA-256 covers all bytes including framing and CRC.
Maximum 65536 epoch rows, existing FEI capacities. Every native epoch
binding has an existing world and issued UID; observed events validate
kind, UID, sequence and tick. Unobserved legacy seed rows have a zero
event. A checkpoint preserves the last observed event for each UID;
unobserved baseline claims remain unauthorized. A current claim still
requires exact matching native physical state.

FPT1 is the bounded FEP3-style command/receipt stream whose anchor is
the 32-byte trusted FPA1 head, not the full preceding history. Final
native FEI bytes and every receipt are compared during replay. Limits
4096 commands per active segment, 8192 total tail commands, 65536
events per tail. A seal resets tail counters while accumulating the
authenticated command/event totals and preserving all canonical IDs,
transfer receipts, epochs and native state. The full archived prefix is
not embedded in active storage. Immutable external proof segments are
retained for auditing: verify_genesis replays first proof and
verify_link opens the trusted predecessor, replays tail, regenerates
checkpoint and compares the exact bytes/head. Historical proofs must
be kept separately. A trusted head authenticates the checkpoint,
not a separately mutable unsealed tail; FPT1 verifies replay semantics
but external durability/anti-rollback of pending tails is a future
integration responsibility. A valid alternative branch is possible;
the external head authority selects the accepted branch.

Independent Python oracle uses hashlib and CRC32, checks proof digest,
exact final ledger, previous-head anchoring, receipt framing and
cumulative generation/counts. Its fixture trust heads are calculated
during testing; real use must obtain them independently. C++ SHA-256
tested against empty, abc, and one-million-a standard vectors.

## Construction kit resource authority

Native feature 231, ABI 1, no new exports/layout changes. The profile
material APIs now allow kit type 4, and grouped native batch accepts
recipe 2 (two blocks -> one kit). Existing loose-material v11 APIs
still reject type 4. Native profile envelope scope remains base v11
or geological v12 wrapping v11; no hydrology/thermal/structural save
envelope expansion. Unsupported hydrology, solid destination, active
journal and duplicate input rejection are byte-atomic.
FEI1 magic retains version 1 for existing physical materials; version
2 is canonical iff a kit identity is present (including a tombstone).
Legacy version-1 kit injection rejects; version-2 without a kit rejects.
Detached FCL1 material vocabulary is unchanged. FEP1/FEP2 old native
recipe-2 rejection remains; authoritative traced FEP3/FPT1 allow actual
timed kit production with paired block provenance and secondary adoption,
plus grouped fresh-output conversion and guarded cancellation.
Native in-place kit production retains primary UID and canonical ID;
explicit conversion retires both block identities and creates a fresh kit.

## Qualification

Direct GCC 14.2 C++17 O1 shared build (CMake unavailable locally).
Native ELF SHA-256 d72a9c9999eaf46ed46f71ebfde3d0156d086b81d24eba543ac83b04501c18fd.
Qualification evidence in [validation/fe010](validation/fe010).
Stage582 unchanged ordinary allocation gate was green in FE-009 remote
run; FE-010 triggers it again after publication. Full licensed Unity
runtime not executed locally. UBSan covers coordinator/test TU only.
Sampled FE-009 standalone native ordinary-allocation sweeps rerun;
new multi-world prepublication fault tests use the coordinator test
hook, not an exhaustive native allocator or multi-process disk-fault
sweep. All old golden formats remain preserved.

## Recommended next target

**FE-011 / A03.8 — Durable archive publication and hazard-aware native
custody.** Review FE-010 and recovered FE-009 Windows Actions first.
Add crash-safe externally authenticated head/tail publication with
compare-and-swap and recovery of interrupted seals; qualify replay
across repeated checkpoint generations, independently retained archive
proofs and anti-rollback; extend supported native envelopes conservatively
with conservation/thermal/hydrology interruption evidence; expand real
native allocation failures for multi-world transaction paths. A03/GATE-2
remains open.
