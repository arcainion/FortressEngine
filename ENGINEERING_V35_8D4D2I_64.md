# v0.35.8d.4d.2i.64 — Reusable per-save serialization workspace

**PRODUCTION OPTIMIZATION CANDIDATE / PARENT 92/92 CI PASS / LOCAL GCC EXACT RAW CHECKPOINTS, FOUR PROFILE MODES AND MAXIMUM-WORLD SAVE WORKSPACE PASS / FULL CANDIDATE CROSS-PLATFORM CI PENDING.** Pinned parent 62599d3f861cbd5e51a3be982c8e615f76330a38, Stage582 run 50238195080 Clang job 154944150480 and MSVC job 154944150804, Stage593 run 50238194806 Clang 154944149736 and MSVC 154944150095 all successful. Parent both same 706-record digest, Clang save 64.584% and MSVC 56.937% reduction vs v2i.62. All 92 push workflows completed successfully; Stage593 both compiler jobs completed. Licensed Unity player execution for this current series remains outstanding.

## Implementation

`save_base` computes its exact encoded length before writing, rejects size conversion overflow before narrowing to the ABI uint32, handles size-query error and short destination before allocation, and reserves the image once in `encode`. All 66 common nested wrappers reuse a distinct cleared metadata-prefix writer. Each prefix contains exactly the old header/metadata bytes, including unchanged structural marks handling; `prepend_save_envelope` checks aliasing, bound, vector maximum and checksum-tail length without overflowing, requires the pre-reserved image capacity, prepends the prefix in its original order, and appends the same checksum over the combined image. Final size equality and publication by copy from private staging remain. Verified the 66 wrapper transformations reverse to the exact previous metadata write sequence. Both buffers are destroyed on return, including exceptions; no cross-save/world caches, changes to loading, save version, journal, scheduler or rollback ownership. Outer history/strict/shared etc. wrappers retain their existing atomic private staging buffers. Source blob 2bed057c4fa67acdda78303b555734a5ed94ad01.

## Independent pinned-parent four-profile comparison

Same compiler, options, harness, source/headers extraction, fixtures, tick horizon and record order as v2i.63; compare the complete raw framed corpus, not hashes alone. Both 706 records / 375626604 payload bytes; SHA-256 136a7870d16646c9804605fbf0447bd057b32b612046fd8238972b0f04028c49. All four modes pass >=40% further save allocation traffic reduction, lower total traffic, peak nonincrease, exact scheduler receipts and zero residual. Local GCC Release -O1 -DNDEBUG:

| Mode | Parent save requested bytes | Candidate bytes | Reduction | Parent peak live increment | Candidate peak |
|---|---:|---:|---:|---:|---:|
| Full two repeats | 10662657740 | 761612550 | 92.857% | 14194970 | 13673498 |
| Disabled | 1577334948 | 121398629 | 92.304% | 14177730 | 13656470 |
| Ample credit | 1696481076 | 121695985 | 92.827% | 14142534 | 13621142 |
| Forced deferred | 1577336048 | 121399729 | 92.303% | 14864674 | 14343414 |

Full total requested bytes 12080106728 -> 2179061538 (81.962% lower); allocations/frees 265754 -> 141630; save allocations 130760 -> 6636; peak incremental live 14194970 -> 13673498 (3.674% lower). Residual zero. All non-save phase bytes and counts are unchanged. Save body is now 34.95% of full remaining requested allocation bytes; rollback preparation 643544344 bytes (29.53%), inclusive replay 400307672 bytes (18.37%), caller save buffers 188835224 bytes (8.67%). This is allocation traffic, not elapsed-time or process working-set reduction.

Seven save-contract fixtures still pass exact roundtrip, short-buffer/canary, truncated/corrupted load rejection and two exhaustive ordinary-allocation ordinal sweeps. Parent 42+327=369 failures; candidate 17+16=33 failures, every observed save allocation ordinal in each of the two representative fixtures. All returned -3 with untouched destination, restored live allocation bytes and post-sweep byte-identical save.

## Maximum-world save workspace (new orthogonal gate)

Actual 256x256x64=4194304-cell, four-worker world with the deep public feature stack; not maximum population or maximum project history. Two saves of the same world into an already allocated guarded caller buffer, then destroy original, cold-load and compare repeated save to the saved raw file in fixed-size chunks. Short-buffer rejection without any writes, success prefix/suffix canaries, exact repeat and cold roundtrip, balanced allocation/free calls and zero residual over each save/world scope. Measure ordinary allocation bytes and peak live increment only from the save call after excluding the already live world and caller destination; 1 GiB scoped peak cap asserted for both. Parent and candidate checkpoint byte-for-byte identical, 121636536 bytes SHA-256 816908fdb97c32e276999a4e55bcb10104c496383b6becb9b47e406ae5630dd5.

| Maximum-world two-save metric | Parent | Candidate |
|---|---:|---:|
| Requested bytes | 12692086224 | 981480910 |
| Allocation/free calls | 674 | 32 |
| Peak incremental live bytes | 616568300 | 490740368 |
| Residual | 0 | 0 |

92.267% lower requested bytes and 20.408% lower peak (588.005 -> 468.006 MiB). Comparison rejects changed same-length image and parent-vs-parent zero improvement. Maximum and four-profile gates now mandatory on both Stage582 compiler jobs: pin exact v2i.63 source and headers, require >=40% reduction, exact bytes, peak nonincrease, validated receipts. Binary corpus/maximum images remain outside artifact; logs/receipt retained. Maximum local result does not claim full-world RSS, speedup, or all possible allocators.

## Local regression

Fresh shared and standalone GCC Release compilation, source binding audit 313 signatures / 39 structures / 274 fields, 313 actual linked public ABI exports. Seven linked public ABI consumers pass (including 377 paired tick 32-worker multiwave, 10 physical members, 23 reloads, exact replay and 23879680-byte process peak), 27 direct linked native test executables pass, Stage593 exception-control direct/preflight/status pass and all 32 selected Stage593 modes pass, including auto_maximum (4194304 cells, 4096 requests, 128 projects, 121772056-byte save, backup/boundary fault rollback, cold-load, retry and replay). The two long maximum retained/localized modes were not rerun locally; both are mandatory on CI. CMake, Clang and dotnet unavailable locally; selected linked native tests are direct builds of CMake-declared test sources rather than full CTest execution. Full candidate Stage593 Clang/MSVC, full production CI and managed smoke remain required.

## Recommended next engineering target

v2i.65: verify all v2i.64 CI gates and target remaining outer serialization wrappers. History/strict/shared and other later envelopes still each allocate a full private nested destination; maximum save two-call traffic is now 981480910 bytes with 490740368 peak incremental bytes for a 121636536-byte checkpoint. Design a single private top-level staging allocation with checked nested offsets and checksum spans, or equivalent single per-call image workspace, retaining publish-only-on-success behavior. Use exact parent/candidate raw byte corpora, maximum-world same-call and cold roundtrip gates, canaries/malformed/fault sweeps, initially target >=40% further save allocation traffic reduction and maximum peak nonincrease. Keep due-tick rollback separate until serializer qualification is complete; full cross-platform regression and production compatibility remain required.
