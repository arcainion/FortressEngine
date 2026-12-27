# FE-009 / A03.6 — Unified native production receipts and continuous reservation authority

## Baseline and regression recovery

Parent `baa53cede94b1045f76f13e5a6bd2f950401c954`, tree
`1e9146fe2f79e7abc9d70baacd6925e9ac04ae64`.
[FE-008 dedicated run 52032006033](https://github.com/arcainion/FortressEngine/actions/runs/52032006033)
passed all Linux and Windows stages. Of 100 returned push runs, 99 passed;
[Stage582 run 52032006361](https://github.com/arcainion/FortressEngine/actions/runs/52032006361)
failed both Clang and MSVC at the unchanged `full_two_runs: total or peak increased`
assertion, despite the 745-record corpus being byte-identical.

FE-008 added a trace pointer to each DFWorld. FE-009 replaces it with a
thread-local, exact-candidate observer scoped by RAII. Ordinary world size
and saves do not change, concurrent threads have independent observers,
and nested trace transactions are rejected. The original Stage582 comparator
passes locally using its pinned source and unchanged comparator (GCC O1):
745/745 raw checkpoint payloads, 380959024 framed payload bytes,
SHA-256 22f1cc4102f2c2f022fa1939c9a1aded8499bff353c398e2cd101c413d70be5d;
full_two_runs allocation traffic 713138570 -> 583725386 bytes, peak
13257072 -> 13257072. This is the ordinary-tick comparator, not a fresh
execution of every Stage582 managed/maximum/rollback gate. The remote
Stage582 workflow remains the cross-platform acceptance authority.

## FEP3 unified successor

`UnifiedProductionSession` migrates canonical FEP2 without rewriting
the old anchor. The legacy FE-006–008 interfaces and save formats remain
available and their existing golden bytes are unchanged. ABI 1, feature
230, 320 exports, 41 record layouts remain unchanged.

FEP3 retains the entire FEP2 anchor and all accepted post-migration
commands (1 enroll, 2 single authoritative native tick, 3 depart,
4 arrive, 5 return, 6 guarded native cancellation, 7 grouped native
conversion, 8 explicit segment rollover). All operations stage a
candidate FEI1 exchange. The native construction trace is collected on
the same candidate that supplies the physical inventory, not from an
unrelated replay. Legacy endpoint observations still reconcile material
changes, tombstones and untracked counterpart adoption; FEP3 adds exact
native transition rows to the same immutable command receipt. Grouped
conversion calls the actual native batch API once for up to 64 units:
all inputs are distinct pre-command owned identities; retire each input,
mint a fresh canonical and native identity per output, and publish once.
Explicit conversion does not increment autonomous job counters. Mixed
recipe/envelope coverage remains the already qualified 1/3/4 and v11 or
profile-1 v12 wrapping v11; no additional recipe is enabled.

FEP3 command receipts encode authoritative 60-byte native event rows and
73-byte canonical production rows, including paired inputs and new
output identities, plus final FEI1 checkpoint. Replay reconstructs all
commands and receipts, and final serialization must be byte-identical.
No externally mutable world handle is exposed.

Claims are keyed by world+stable native UID, bound to canonical identity,
recipe, site, worker, state and destination; every observed native
transition increments the epoch. Current native inventory must still
match a traced claim before cancellation. Explicit segment rollover
retains prior receipts and epoch authority, even on cold restore;
neither epochs nor request/identity history are reset. Before a new
authoritative event, a claim present at the FEP2 anchor is not authorized
by FEP3. Historical endpoint observations seed the epoch offset but do
not retroactively certify sub-tick transitions. FEP3 is bounded (4096
commands per segment, 8192 total commands, 65536 trace+production rows,
4096 canonical physical identities/transfer receipts). Rollover is a
logical boundary, not destructive compaction: replay cost and storage
grow with retained history. External independently retained SHA-256
authentication for FEP3 and compact archival proofs are still outstanding;
the FE-008 FET1 chain verifier remains available separately.

FEP3 little-endian framing: magic, version u32=1, anchor length, final
length, count (u32 each), FEP2 anchor, command rows: op u32, world/a/b/c
u64 each, position i32 x/y/z, unit count u32; each unit is recipe i32,
first/second u64, position i32 x/y/z; receipt length u32, two count words
(ordered native trace and canonical production), row bytes; FEI1 final,
CRC32. Independent Python oracle fixes empty FEP3 (726 bytes).

## Local qualification

GCC 14.2 C++17 O1 direct shared build (CMake unavailable). Native ELF
SHA-256 2e23e718ff1b2e724d4ee5f48dc61bc470b95efc9bd32320bc898ec191b91a8d.
- 16435 optimized full-capacity checks: 4032 inputs, 64 fresh outputs,
  4096 canonical identities, eight successful cross-world transfers,
  capacity rejection, 4096-command segment saturation/rollover and replay.
- 5874 UBSan checks at 512 enrolled inputs plus 64 fresh outputs.
  UBSan covers coordinator/test TU only, not shared native library.
- Real construction claim 0->5->6 in the same tick, epoch=2;
  stale cancellation, valid release after rollover and restore, native
  smelting counterpart adoption, byte parity, resealed receipt rejection,
  and staged publication failure.
- Separate standalone actual native allocation fault sweep: 74 of 97
  ordinary C++ allocation positions for batch, 74 of 96 for traced tick;
  all 148 reject atomically, preserve output canaries and checkpoint bytes,
  retry to exact success. Sampled, not exhaustive or aligned allocation.
- FE-001–008 contracts, independent oracles, six selected native regression
  suites and 433/433 retained historical fixtures passed; 320 exports,
  41 structures, 295 managed fields match. No licensed Unity execution.
- Stage582 original pinned ordinary allocation comparator passed all four
  modes. Full cross-platform CI remains pending publication/review.

See [qualification receipts](validation/fe009/local_qualification.json).

## Next target

**FE-010 / A03.7 — Bounded authenticated production archives and expanded
native resource workflows.** Review FE-009 dedicated and Stage582 Actions
first. Introduce independently anchored FEP3 archival checkpoint proofs,
preserve authoritative epoch continuity while bounding replay/storage,
add qualified recipe/envelope support (including native kit/material
vocabulary and hazard-aware custody only with native conservation tests),
expand sustained transfer receipt saturation, and broaden native
allocation-failure injection to multi-world publication and additional
native transaction phases. GATE-2 remains open.
