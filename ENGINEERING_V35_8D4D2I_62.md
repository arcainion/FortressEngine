# v0.35.8d.4d.2i.62 — Exclusive native allocation phase attribution

**QUALIFICATION CANDIDATE / LOCAL GCC PHASE AND LINKED ABI GATES / CROSS-PLATFORM CI PENDING.** Parent f80ca93217ac5f6f05e26487e7166db531535f42: Stage582 run 50203507654 Clang 154830300967 and MSVC 154830301323 both green. Both multiwave consumers: 377 paired ticks, 32 workers, seven complete/three cancelled, ten physical members, 17 rejected partial cancels, 23 reloads, 578756-byte peak checkpoint, 111 commands, exact replay. Peak process Clang 32276480 bytes / MSVC 26775552 bytes, both below 160 MiB. Standalone ordinary scope: Clang 15814918 peak live increment, 283738 allocations/frees, 31524741528 cumulative requested bytes; MSVC 15286569 peak, 457080 allocations/frees, 27037400140 cumulative. Both residual zero and <=64 MiB. Last full production v2i.56 92/92 workflows and Stage593 68/68; managed host component lifecycle passed, not licensed Unity player evidence.

## Scope and instrumentation

Preserve the existing exact native allocation envelope and warmup + two measured full lifecycle runs. New exclusive allocation-origin counters cover client checkpoint buffer, public save-size, save body, standalone load, ordinary tick, due-tick rollback preparation, automatic boundary (including lifecycle selection/publication), public logistics audit, inclusive journal replay, and other (including setup, actions, and command storage). Existing test-only diagnostic hooks mark successful due-tick rollback preparation, ordinary tick completion, and automatic boundary completion. The probe predicts a due epoch from canonical public policy and checks both hook receipts on every stepped world. No new production hooks or shipped ABI changes. Replay is deliberately inclusive: nested operations during replay are not counted again in top-level buckets. Non-scheduler rollback work inside ordinary ticks stays in the ordinary-tick bucket; the due rollback bucket measures backup preparation, not forced failure recovery.

Each allocation request is charged once at origin; phase boundaries do not alter live byte accounting, and frees can cross phases. Sum of phase calls and bytes must equal independently accumulated totals, with calls equal frees, baseline live bytes restored and peak incremental live requested bytes <=64 MiB. Ordinary scalar/array new/delete only, including sized and nothrow variants; excludes malloc, over-aligned new, CRT overhead, stacks, process working set. No bandwidth, throughput, or maximum-population claim.

## Full workload (local GCC -O1 -DNDEBUG)

Two measured repetitions after warmup, each 82 ticks, five cold reloads, 71 journal commands, paired canonical histories, migration and exact replay. 328 explicit successful due backups/boundaries, 76 reported deferrals; replay is excluded from these hook counts. Exact prior GCC totals reproduced: 283738 allocations/frees; peak 15814918 bytes, residual 0; total requested 31524741528 bytes.

| Exclusive phase | Allocations | Requested bytes |
|---|---:|---:|
| Save body | 148744 | 30107292540 |
| Due-tick rollback preparation | 41898 | 643544344 |
| Replay inclusive | 44086 | 400307672 |
| Caller checkpoint buffers | 348 | 188835224 |
| Ordinary tick | 39670 | 91765280 |
| Load | 5690 | 39273880 |
| Automatic boundary | 152 | 31594656 |
| Other / setup / actions | 1686 | 22069372 |
| Audit | 1464 | 58560 |
| Save-size | 0 | 0 |

Save body alone = 95.50% of cumulative requested bytes; save body + client save buffer = 96.10%. In this fixture, save-size is allocation-free, not necessarily so for all save feature combinations (e.g. nonempty rescue frontiers). Rollback preparation = 2.04%, automatic boundary = 0.10%. The dominant churn is repeated checkpoint serialization, not a heap retention defect or evidence that the scheduler itself allocates 31.5 GB.

## Matched fixed-horizon policies

Same 48x48x8, 32-worker config, seed, two-member group topology and two physical kits, 24 paired ticks, three cold reloads, final journal replay in each case. Disabled (no automatic policy), ample credit (65536 per tick), forced deferred (1 per tick). Assert both requests remain queued for disabled/deferred and acquired or completed for ample; disabled must have zero due backups/boundaries, enabled must have 48 each, forced deferred must report 48 deferrals. Authoritative trajectories may differ after configuration; comparison is same fixture/horizon, not equal physical work or benchmark timing.

| Policy | Total requested bytes | Save body bytes | Due backup bytes | Automatic boundary bytes | Allocations | Peak live increment | Deferrals |
|---|---:|---:|---:|---:|---:|---:|---:|
| Disabled | 4485908200 | 4431706452 | 0 | 0 | 31325 | 15797042 | 0 |
| Ample | 5003798092 | 4788605012 | 94148880 | 687488 | 45589 | 15762242 | 0 |
| Forced deferred | 4645656592 | 4431707552 | 94321032 | 1373568 | 40162 | 16483986 | 48 |

All three matched scenarios: allocation/free balance, zero residual, <=64 MiB peak, exact warm/cold checkpoints and final journal replay PASS. Disabled / ample / deferred recorded 64 / 66 / 66 commands respectively. Save body dominates even with the scheduler disabled (98.79% of requested bytes). The ample policy has different physical behavior, so differences in total traffic are not a causal estimate of scheduler overhead. Exclusive rollback/automatic-boundary counters provide a more direct scoped observation.

## Regression and compatibility

Fresh local Linux GCC -O1 -DNDEBUG library compile and standalone native probe. Binding audit 313 signatures, 39 sequential types, 274 fields. Both Stage582 platform jobs now require all four explicit phase-profile PASS markers as well as the original scope marker. Native and managed production source unchanged (engine blob 95da32f59390f365776cc30ce38a7180943e8183), additive feature228 ABI1, existing envelopes/journal and frozen v2h.51 preserved. Cross-platform phase attribution, managed smoke and licensed Unity closure evidence not claimed locally.

## Recommended next engineering target

v2i.63: reduce nested save-envelope allocation churn while retaining exact save bytes, including checksum and disabled-feature compatibility. Static inspection of save_base reveals 67 vector insert sites and no reserve; the common pattern appends a nested image then appends its checksum. Investigate capacity reservation for the complete envelope before append, with overflow checks, avoiding accidental changes to format, failure semantics or caller publication. Measure candidate against the four v2i.62 profiles with an identical horizon before claiming improvement; propose >=30% reduction in full-workload save-body requested bytes, no increase in scoped peak live bound, and exact parent/candidate checkpoint corpus, short-buffer canaries, malformed-load rejection and replay equivalence. Retain rollback correctness and full production regression, including Clang/MSVC, before declaring qualification. No production optimization was made in v2i.62: the profile is the measured baseline, not a claimed savings.
