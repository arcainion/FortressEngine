# v0.35.8d.4d.2i.65 — Single private outer save image

**PRODUCTION OPTIMIZATION CANDIDATE / PARENT 92/92 PUSH WORKFLOWS PASS / LOCAL GCC EXACT RAW CHECKPOINTS, FOUR PROFILE MODES AND MAXIMUM-WORLD WORKSPACE PASS / FULL CANDIDATE CROSS-PLATFORM CI PENDING.** Parent bb3e555cd88de31ee75131e708a27b2b9cfbd69c, source 2bed057c4fa67acdda78303b555734a5ed94ad01. Stage582 run 50247639328 (Clang 154975010071, MSVC 154975010654), Stage593 run 50247637172 (Clang 154975003860, MSVC 154975003456) successful. Licensed Unity player execution for this current series remains outstanding.

## Implementation
- `df_save` reserves one exact-size private checkpoint image and publishes to the caller once, only after all nested writers succeed and the image length matches the size query.
- History, demolition, fatal recovery, hazard evacuation, coupled thermal, overload/terrain, automatic overload, strict repair and project/shared scheduler envelopes append their metadata and nested payload into that image. Each enabled layer checks its header, declared child size and actual region length, then computes its checksum over its own span.
- Base encoding shares that image. Its existing metadata-prefix workspace uses region-relative lengths, inserts prefixes only at the current nested start and computes each checksum on its own region. No payload-sized nested destination, persistent buffer, format change, public ABI change or scheduler semantics change.
- Check exact capacity/size before writing; guard each word against the reserved image limit. Preserve null/short-buffer behavior and error paths; allocation failures never publish partial bytes. Scope is ordinary C++ allocation traffic and peak incremental live allocations, not process RSS or performance timing.

## Local qualification (GCC C++17 Release -O1 -DNDEBUG)

Pinned parent and candidate source/headers with the same expanded harness: all **745** length-framed raw checkpoint records match (380,959,024 payload bytes, framed SHA-256 `22f1cc4102f2c2f022fa1939c9a1aded8499bff353c398e2cd101c413d70be5d`). Preserve the original 706 records and add 39 records from 19 additional public activation configurations: top versions 100, 105, 101–104, 106–113, 125, 171–173, 175. All 26 fixture configurations check short and oversized guarded buffers, truncation, checksum corruption and exact cold roundtrip. Three candidate allocation fault sweeps reject all 41 faults (17/13/11) without changing the caller or retained allocations. Parent rejects all 49 faults (17/16/16).

| Profile | Parent save-body requested bytes | Candidate requested bytes | Reduction |
|---|---:|---:|---:|
| Full paired workload, two runs | 761612550 | 198513518 | 73.935% |
| Disabled | 121398629 | 31910473 | 73.714% |
| Ample | 121695985 | 32069553 | 73.648% |
| Deferred | 121399729 | 31911573 | 73.714% |

Full scope requested bytes 2179061538 -> 1615962506 (25.841% lower), 141630 -> 140592 allocations/frees, peak incremental live 13673498 -> 13609020 bytes, residual zero. All four profile peaks nonincreasing and scheduler receipts unchanged. The largest remaining phase is now due-rollback preparation (643544344 bytes, 41898 allocations; 39.824% of candidate full traffic), followed by replay-inclusive (400307672 bytes). Save body now 12.285% of full traffic. Replay-inclusive is intentionally not decomposed.

Maximum supported world: 256 x 256 x 64 = 4194304 cells, four workers, populated shared-staging mode, identical 121636536-byte file SHA-256 `816908fdb97c32e276999a4e55bcb10104c496383b6becb9b47e406ae5630dd5`. Exact byte comparison, repeat and cold roundtrip, short-buffer/canary and zero residual checks pass.

| Maximum two-save workspace | Parent | Candidate |
|---|---:|---:|
| Requested bytes | 981480910 | 251662142 |
| Allocation/free calls | 32 | 26 |
| Peak incremental live bytes | 490740368 | 125830984 |
| Residual | 0 | 0 |

Requested traffic down 74.359%; peak down 74.359% (468.006 -> 120.002 MiB). Both Stage582 compiler jobs retain mandatory pinned-parent exact corpus and maximum-workspace gates requiring >=40% save-traffic reduction and nonincreased peak.

## Local regression
Fresh standalone and shared GCC compilation, source binding audit (313 signatures, 39 sequential structures, 274 managed fields), all 313 actual linked public ABI exports, seven linked public ABI consumers and 35 direct linked native CMake-declared test executables pass. Multiwave consumer: 377 paired ticks, 32 workers, 10 physical members, 23 reloads, exact replay, 20721664-byte process peak. All 32 selected Stage593 modes pass, including auto_maximum (4194304 cells, 4096 requests, 128 projects, 121772056-byte checkpoint, backup and boundary faults, cold restoration, retry and replay); exception-control direct, preflight and status pass. Comparator negative controls reject zero improvement and a changed same-length maximum checkpoint. CMake, Clang and dotnet unavailable locally; native linked tests are direct builds, not full CTest. Two long Stage593 modes (auto_localized and auto_retained_maximum), Clang/MSVC, managed smoke and remaining full CI are mandatory on GitHub; no claim of complete candidate platform qualification.

## Recommended next engineering target

v2i.66: verify all v2i.65 CI gates, then profile and reduce due-tick rollback preparation, now 643544344 bytes / 41898 allocations (39.824% of full scoped traffic). Attribute copied authoritative versus derived collections and reserved capacity, especially the existing lifecycle rollback image. Investigate preflight/skip or narrower rollback ownership only where identical transaction semantics can be established. Preserve all injected backup/boundary failures, prefix atomicity, journal replay, same-tick/partition behavior, credit/deferred accounting, maximum-world budgets and cross-platform regression. Start with exclusive, reproducible parent/candidate byte-attribution evidence and a measurable scoped reduction gate; do not weaken existing safety or memory contracts to optimize. Full licensed Unity execution remains a separate outstanding qualification.
