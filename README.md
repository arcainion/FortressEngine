# Current v0.35.8d.4d.2i.67 — Ordinary tick copy-on-write terrain allocation optimization

**LOCAL GCC 94.018% ORDINARY-TICK TRAFFIC REDUCTION / 18.147% TOTAL TRAFFIC REDUCTION / 752 NON-MUTATING CHUNK DETACHMENTS ELIMINATED / 745 BYTE-IDENTICAL CHECKPOINTS / HISTORICAL ROLLBACK AND MAXIMUM SAVE GATES PASS / FULL CI PENDING.** Const-only terrain queries preserve actual mutation and rollback isolation; exclusive tick/replay allocation receipts, independently calibrated history allocation signature, 35 linked native tests and seven ABI consumers pass. Parent MSVC history signature correction and Windows full-native rerun pending qualification. [Engineering report](ENGINEERING_V35_8D4D2I_67.md).

---

# Current v0.35.8d.4d.2i.66 — Due-tick history reserve rollback optimization

**PARENT 92/92 WORKFLOWS PASS / LOCAL GCC 93.526% DUE-ROLLBACK TRAFFIC REDUCTION / 55.869% TOTAL TRAFFIC REDUCTION / 745 BYTE-IDENTICAL CHECKPOINTS / MAXIMUM SAVE NONREGRESSION / FULL CI PENDING.** Reuse live history capacity on nonthrowing restore while independently copying actual authoritative records; real append/near-full/full history rollback and allocation-free retry, 35 linked native and five history regressions pass. [Engineering report](ENGINEERING_V35_8D4D2I_66.md).

---

# Current v0.35.8d.4d.2i.65 — Single private outer save image

**PARENT 92/92 WORKFLOWS PASS / LOCAL GCC 73.935% FURTHER SAVE-BODY REDUCTION / 25.841% TOTAL TRAFFIC REDUCTION / 745 EXACT RAW CHECKPOINTS / 4,194,304-CELL MAXIMUM SAVE 74.359% TRAFFIC AND PEAK REDUCTION / FULL CI PENDING.** One exact-size private checkpoint image, checked nested lengths and checksum spans, atomic publication; 41 save-allocation faults, 35 linked native tests and seven ABI consumers pass. [Engineering report](ENGINEERING_V35_8D4D2I_65.md).

---

# Current v0.35.8d.4d.2i.64 — Reusable per-save serialization workspace

**PARENT 92/92 WORKFLOWS PASS / LOCAL GCC 92.857% FURTHER SAVE REDUCTION / 81.962% TOTAL TRAFFIC REDUCTION / 706 EXACT RAW CHECKPOINTS / 4,194,304-CELL MAXIMUM SAVE 92.267% TRAFFIC REDUCTION AND 20.408% PEAK REDUCTION / FULL CI PENDING.** One pre-reserved base image and reusable metadata prefix, no persistent scratch, atomic caller publication; 33 representative allocation faults, 27 linked native tests and seven ABI consumers pass. [Engineering report](ENGINEERING_V35_8D4D2I_64.md).

---

# Current v0.35.8d.4d.2i.63 — Nested save-envelope allocation optimization

**PARENT STAGE582 BOTH COMPILERS PASS / LOCAL GCC 64.584% SAVE-BODY REDUCTION / 61.681% TOTAL TRAFFIC REDUCTION / 706 BYTE-IDENTICAL CHECKPOINTS / 369 SAVE-ALLOCATION FAULTS PASS / 27 LINKED NATIVE TESTS + 7 ABI CONSUMERS PASS / FULL CI PENDING.** 66 nested wrappers reserve complete envelope and checksum capacity with checked arithmetic, preserving canonical format and atomic caller publication. [Engineering report](ENGINEERING_V35_8D4D2I_63.md).

---

# Current v0.35.8d.4d.2i.62 — Exclusive native allocation phase attribution

**PARENT STAGE582 BOTH COMPILERS PASS / LOCAL GCC FOUR EXCLUSIVE PROFILE MODES PASS / 95.50% SAVE-BODY ALLOCATION TRAFFIC / 328 DUE BACKUPS + 76 DEFERRALS / MATCHED DISABLED, AMPLE AND FORCED-DEFERRED POLICIES / ZERO RESIDUAL / CI PENDING.** Serialization dominates cumulative requested bytes independently of scheduler activation. Production unchanged; next target measured nested-envelope allocation reduction. [Engineering report](ENGINEERING_V35_8D4D2I_62.md).

---

# Current v0.35.8d.4d.2i.61 — Multi-wave construction recovery and scoped native allocation

**PARENT STAGE582 BOTH COMPILERS PASS / LOCAL GCC 377 PAIRED TICKS / 32 WORKERS / 7 COMPLETE + 3 CANCELLED / 10 PHYSICAL MEMBERS / 17 PARTIAL CANCEL REJECTIONS / 23 COLD RELOADS / NATIVE ORDINARY ALLOCATION RESIDUAL ZERO / CI PENDING.** Explicit dependency-chain recovery, split-stage atomic handover, three supply waves after initial kit, scoped live allocation limit and high cumulative request traffic measured. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_61.md).

---

# Current v0.35.8d.4d.2i.60 — Automatic physical contention under resource pressure

**PARENT STAGE582 CLANG/MSVC PASS / LOCAL GCC LINKED 199 PAIRED TICKS / 24 WORKERS / 6 COMPLETE + 1 CANCELLED / 8 PHYSICAL MEMBERS / 101 ACTIVE DEFERRALS / 12 COLD RELOADS / SCOPED PROCESS, CHECKPOINT AND JOURNAL LIMITS PASS / CI PENDING.** Delayed supply, atomic cancellation, rejected-operation rollback, fresh retry and two stage migrations. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_60.md).

---

# Current v0.35.8d.4d.2i.59 — Scaled multi-group automatic construction contention

**PARENT STAGE582 CLANG/MSVC NATIVE AND MANAGED PASS / LOCAL GCC LINKED 232 PAIRED TICKS / 16 WORKERS / 7 PROJECTS / 8 PHYSICAL MEMBERS / 3 RECIPES / 4 MIGRATIONS / 14 COLD RELOADS / CI PENDING.** Atomic multi-stage acquisition, dependency joins, nonpreemptive priority handover and distinct original kits. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_59.md).

---

# Current v0.35.8d.4d.2i.58 — Managed world ownership and sustained automatic contention

**PARENT STAGE582 BOTH COMPILERS PASS / LOCAL GCC LINKED 245 PAIRED TICKS / 4 PHYSICAL COMPLETIONS / 2 EXPLICIT MIGRATIONS / 15 COLD RELOADS / MANAGED AND CROSS-PLATFORM CI PENDING.** Component preloaded-world ownership and destruction guards; new mandatory host component lifecycle and sustained contention gates. Native production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_58.md).

---

# Current v0.35.8d.4d.2i.57 — Independent automatic scheduler ABI history qualification

**PARENT 92/92 WORKFLOWS PASS / STAGE593 68/68 MODES PASS / 313 LINKED EXPORTS / LOCAL GCC LINKED HISTORY, TYPED AND LEGACY ABI GATES PASS / CROSS-PLATFORM CI PENDING.** New mandatory independent 4096-record public ABI history, malformed-input, buffer and canonical replay checks. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_57.md).

---

# Current v0.35.8d.4d.2i.56 — Public automatic construction scheduler ABI

**PARENT STAGE593 66/66 MODES PASS / 32/32 LOCALIZED ADMISSION ALLOCATION FAULTS / FEATURE228 ADDITIVE ABI CANDIDATE / 313 EXPORTS / CI PENDING.** Native shared-group admission/cancel/migrate, canonical scheduler configuration and inspection, request discovery, managed facade and Unity component entry points. Default remains disabled; save and journal formats unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_56.md).

---

# Current v0.35.8d.4d.2i.55 — Automatic negative-dependency and terminal-admission robustness

**PARENT 92/92 WORKFLOWS PASS / STAGE593 62/62 MODES PASS / 5 REMOTE REBASES / 4 OBSERVED REJECTIONS / 262144 EXTRA REUSED LOGICAL UNITS / NEGATIVE AND TERMINAL ADMISSION QUALIFICATION CANDIDATE / CI PENDING.** Negative frontier dependency rejection, real fluid churn during terminal admission and observed allocation sweeps. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_55.md).

---

# Current v0.35.8d.4d.2i.54 — Localized automatic terrain dependency reuse

**PARENT STAGE593 60/60 MODES PASS / MAXIMUM DUAL FRONTIER 32 MiB / 8388608 OF 12886085 WORK REUSED / DEFERRED ADMISSION PASS / LOCALIZED PRODUCTION CANDIDATE / CI PENDING.** Existing chunk dependency receipts now authorize automatic prefix rebasing during ordinary simulation only, with strict lifetime/journal and canonical logical allowance. New maximum-world strict differential under real water churn. [Engineering report](ENGINEERING_V35_8D4D2I_54.md).

---

# Current v0.35.8d.4d.2i.53 — Maximum retained scheduler qualification recovery

**PARENT STAGE593 0/1 WORKFLOW PASS / BOTH COMPILERS REJECT INVALID UNIQUE_PTR RESET / 0/60 RUNTIME GATES EXECUTED / FIXTURE COMPILE RECOVERY CANDIDATE / CI PENDING.** Correct one-argument reset, derive admission budget from independent post-ordinary-tick reference, add phase receipts; preserve every mandatory runtime gate. Last accepted production v2i.51 92/92 workflows and 56/56 Stage593 modes. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_53.md).

---

# Current v0.35.8d.4d.2i.52 — Maximum retained scheduler and automatic admission qualification

**PARENT 92/92 WORKFLOWS PASS / STAGE593 56/56 MODES PASS / 12032 OF 17135 LOGICAL WORK REUSED / 212 COLD RELOADS / MAXIMUM RETAINED FRONTIER AND ADMISSION CANDIDATE / CI PENDING.** Real maximum due ticks, dual live frontier capacity, retained memory and timing receipts, cold differential, warm allocation faults and deferred admission contention. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_52.md).

---

# Current v0.35.8d.4d.2i.51 — Deterministic automatic deferred-work reuse

**PARENT 92/92 WORKFLOWS PASS / STAGE593 54/54 MODES PASS / MAXIMUM DUE TICK 8.174/3.997 ms / ONE OUTER ZERO RECEIPT BACKUPS / GUARDED REUSE CANDIDATE / CI PENDING.** Separate derived automatic continuation, full logical prefix debit, strict topology/lifetime/registry guards, cold fallback and long-horizon differential. [Engineering report](ENGINEERING_V35_8D4D2I_51.md).

---

# Current v0.35.8d.4d.2i.50 — Maximum-world automatic due-tick qualification

**PARENT 92/92 WORKFLOWS PASS / STAGE593 52/52 MODES PASS / 18/18 SCHEDULER FAULTS REJECTED / FOUR PROJECTS BUILT TICK91 / MAXIMUM AUTOMATIC TICK CANDIDATE / CI PENDING.** Actual due-tick resource receipts before serialization, one outer backup and zero nested receipt backups, full 4096-request history, 32-member lease/activation, sampled outer and scheduler faults, canonical cold load, retry, prefix and replay. Diagnostic-only production-source hooks; normal library behavior unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_50.md).

---

# Current v0.35.8d.4d.2i.49 — Automatic lifecycle and due-tick rollback qualification

**PARENT 92/92 WORKFLOWS PASS / STAGE593 48/48 MODES PASS / AUTOMATIC LEASES TICKS14/16, BUILT58 / LIFECYCLE AND SINGLE ROLLBACK CANDIDATE / CI PENDING.** Private automatic activation/completion, canonical envelope176 and journal231, shared due-tick rollback image, exhaustive scheduler-boundary faults and sustained real construction fixture. [Engineering report](ENGINEERING_V35_8D4D2I_49.md).

---

# Current v0.35.8d.4d.2i.48 — Canonical epoch automatic shared scheduling

**PARENT 92/92 WORKFLOWS PASS / STAGE593 46/46 MODES PASS / ALL STANDALONE RECIPES AND MAXIMUM TRANSACTION QUALIFIED / PRIVATE AUTOMATIC EPOCH CANDIDATE / CI PENDING.** Canonical epoch, period and adaptive allowance in opt-in envelope175; journal230 config; deterministic due-tick receipt publication without duplicate journal229; legacy default unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_48.md).

---

# Current v0.35.8d.4d.2i.47 — Receipt authority differential and maximum transaction qualification

**PARENT 92/92 WORKFLOWS PASS / STAGE593 38/38 MODES PASS / RECEIPT ADMISSION 5 WORK / 462/462 FINITE AND RECEIPT FAULTS PASS / EXTENDED DIFFERENTIAL CANDIDATE / CI PENDING.** All standalone recipes, lateral support, registered-span exclusion, live lease transfer, cold admission and maximum-world/history transaction timing. [Engineering report](ENGINEERING_V35_8D4D2I_47.md).

---

# Current v0.35.8d.4d.2i.46 — Resumable receipt acquisition authority

**PARENT 92/92 WORKFLOWS PASS / STAGE593 36/36 MODES PASS / BUDGET EXACT 14053 / RECEIPT AUTHORITY CANDIDATE / CI PENDING.** Private incremental admission retains validated selection, checks live topology and ownership, atomic publication without repeated geological search; synchronous manual/replay unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_46.md).

---

# Current v0.35.8d.4d.2i.45 — Budget-aware acquisition and world-owned selector storage

**PARENT 92/92 WORKFLOWS PASS / STAGE593 34/34 MODES PASS / COMBINED 514/760 REBASES / GUARDED 53/179 FAULTS PASS / BUDGETED ADMISSION AND LAZY WORLD STORAGE CANDIDATE / CI PENDING.** Retain synchronous winner and publication checks; reserve measured publication work before rollback image, defer without publication, store private transient selection in world. [Engineering report](ENGINEERING_V35_8D4D2I_45.md).

---

# Current v0.35.8d.4d.2i.44 — Combined-capacity localized selection and guarded acquisition optimization

**PARENT 92/92 WORKFLOWS PASS / STAGE593 30/30 MODES PASS / LOCALIZED REMOTE 19 SLICES, 18510 WORK / COMBINED CAPACITY AND GUARDED ACQUISITION CANDIDATE / CI PENDING.** Paired strict/localized/churn maximum-world full-history measurements and redundant intermediate preflight elimination, retaining full authoritative selection and transactional publication. [Engineering report](ENGINEERING_V35_8D4D2I_44.md).

---

# Current v0.35.8d.4d.2i.43 — Localized selection terrain dependencies

**PARENT 92/92 WORKFLOWS PASS / STAGE593 28/28 MODES PASS / CROSS-TICK 37 SLICES, 4686 WORK / FULL HISTORY 4096 REQUESTS QUALIFIED / LOCALIZED RECEIPT CANDIDATE / CI PENDING.** Opt-in read-chunk receipt, rebase only after exact dependency validation, retain all registry/lifetime/acquisition guards. [Engineering report](ENGINEERING_V35_8D4D2I_43.md).

---

# Current v0.35.8d.4d.2i.42 — Guarded cross-tick selection continuation

**PARENT 91/92 WORKFLOWS PASS / STAGE593 BOTH COMPILERS FAIL TEST LOCAL REDEFINITION / FIXTURE CORRECTION AND OPT-IN CROSS-TICK RECEIPT CANDIDATE / CI PENDING.** Preserve lifetime generation on successful tick-only progression, exact topology and registry revalidation, failed-step invalidation, stage proof signature and guarded acquisition. [Engineering report](ENGINEERING_V35_8D4D2I_42.md).

---

# Current v0.35.8d.4d.2i.41 — Engine-owned scheduler lifetime and stale-winner guard

**PARENT 92/92 WORKFLOWS PASS / STAGE593 24/24 MODES PASS / MAXIMUM SELECTOR 515/761 SLICES, 16 MiB / ENGINE-OWNED GENERATION AND SINGLE-USE ACQUISITION RECEIPT CANDIDATE / CI PENDING.** Noncanonical generation changes on mutable API entry, private shared mutations and rollback assignment; retain authoritative synchronous acquisition. [Engineering report](ENGINEERING_V35_8D4D2I_41.md).

---

# Current v0.35.8d.4d.2i.40 — Resumable global shared selection

**PARENT 92/92 WORKFLOWS PASS / STAGE593 22/22 MODES PASS / MAXIMUM PREFLIGHT 65 SLICES, IDENTICAL 4217159 WORK, 16 MiB / RESUMABLE SELECTOR CANDIDATE / CI PENDING.** Private caller-owned selection continuation with exact registry receipts, generation guard, incremental readiness/leases/preflight/scoring. [Engineering report](ENGINEERING_V35_8D4D2I_40.md).

---

# Current v0.35.8d.4d.2i.39 — Resumable ordinary construction preflight

**PARENT 91/92 WORKFLOWS PASS / 54 NESTED EXECUTIONS PER PLATFORM PASS BEFORE PAIRED-BANK NEGATIVE FIXTURE FAIL / FIXTURE REVISION CORRECTION AND PREFLIGHT CONTINUATION CANDIDATE / CI PENDING.** Publish synthetic footing change to reference cache, add ordinary preflight continuation with live ownership checks, resumable staging/target support and staircase roots. [Engineering report](ENGINEERING_V35_8D4D2I_39.md).

---

# Current v0.35.8d.4d.2i.38 — Resumable nested infrastructure support

**PARENT 92/92 WORKFLOWS PASS / STAGE593 18/18 MODES PASS / MAXIMUM FOUNDATION 96 SLICES, IDENTICAL 6225954 WORK / NESTED SUPPORT CANDIDATE / CI PENDING.** Add caller-owned surface and registered bridge continuation with bounded surface frontier, nested grounded-solid resume and exact topology invalidation. [Engineering report](ENGINEERING_V35_8D4D2I_38.md).

---

# Current v0.35.8d.4d.2i.37 — Resumable grounded-solid traversal

**PARENT 91/92 WORKFLOWS PASS / CLANG 8/8 STAGE593 MODES / EXACT BUDGET 4689 / MSVC PROBE COMPILE ERROR AT small / RESUMABLE FOUNDATION CANDIDATE / CI PENDING.** Rename Windows macro collision, introduce caller-owned incremental initialization and FIFO continuation with exact marker and terrain revision invalidation. No automatic tick integration. [Engineering report](ENGINEERING_V35_8D4D2I_37.md).

---

# Current v0.35.8d.4d.2i.36 — Deterministic structural-support work admission

**PARENT STAGE593 14/14 MODES PASS / PHYSICAL LATERAL AND BRIDGE LIFECYCLE PASS / MAXIMUM EIGHT-CANDIDATE DENSE SELECTOR 2304.48/934.53 ms / BUDGETED SELECTOR CANDIDATE / CI PENDING.** Optional deterministic work accounting, explicit deferred outcome, scratch admission and no partial winner; no automatic tick integration. [Engineering report](ENGINEERING_V35_8D4D2I_36.md).

---

# Current v0.35.8d.4d.2i.35 — Physical support integration and maximum-world arbitration cost

**PARENT STAGE593 10/10 MODES PASS / 4,194,304 CELLS / MEASURED 32 MiB MAXIMUM LIVE SUPPORT SCRATCH / PHYSICAL AND MULTI-CANDIDATE QUALIFICATION CANDIDATE / CI PENDING.** Add real lateral shared construction, registered bridge construction and demolition, maximum-world eight-candidate selector receipts. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_35.md).

---

# Current v0.35.8d.4d.2i.34 — Maximum-world structural-support capacity

**PARENT v2i.32 92/92 WORKFLOWS PASS / v2i.33 STAGE593 8/8 MODES PASS / 54/54 CROSS-PLATFORM SUPPORT CASES AND 50/50 SUPPORT FAULTS / MAXIMUM-WORLD QUALIFICATION CANDIDATE / CI PENDING.** Add measured maximum legal world scratch accounting, nested and dense support traversal, latency and process peak receipts. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_34.md).

---

# Current v0.35.8d.4d.2i.33 — Extended physical support equivalence

**PARENT STAGE593 6/6 MODES PASS / OPTIMIZED MSVC 12/12 FAULT BOUNDARIES AND 177/177 ROLLBACK / 90/92 WORKFLOWS PASS, TWO QUEUED / SUPPORT QUALIFICATION CANDIDATE / CI PENDING.** Add lateral surface and registered bridge bank/pier differential coverage on both axes, exhaustive observed support scratch faults and public span checkpoint/replay. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_33.md).

---

# Current v0.35.8d.4d.2i.32 — Explicit global arbitration failure sentinel

**PARENT 91/92 WORKFLOWS PASS / MSVC /O1 11/12 BOUNDARIES PASS / SOURCE-LOCAL PREFLIGHT RECOVERED / REDUNDANT SELECTOR THROW TERMINATION / RECOVERY CANDIDATE / CI PENDING.** Eliminate reconstructed arbitration exception, distinct sentinel and actual competing acquisition fault tests. Preserve full exhaustive rollback and existing standalone throwing support tests. [Engineering report](ENGINEERING_V35_8D4D2I_32.md).

---

# Current v0.35.8d.4d.2i.31 — Source-local global support allocation status

**PARENT STAGE593 CLANG PASS / MSVC /O1 FAIL / STANDALONE CONTROL 9/9 PASS / SYMBOLIZED ALLOCATION AND UNHANDLED EXCEPTION STACK RECOVERED / RECOVERY CANDIDATE / CI PENDING.** Catch scratch allocation exhaustion at source; propagate operational failure status through global support and preflight, preserve throwing standalone queries and exhaustive transaction gates. [Engineering report](ENGINEERING_V35_8D4D2I_31.md).

---

# Current v0.35.8d.4d.2i.30 — Stack-level allocation exception diagnosis

**PARENT 91/92 WORKFLOWS PASS / CLANG 9/9 BOUNDARIES AND 51/51 ROLLBACK / MSVC /Od 177/177 ROLLBACK / OPTIMIZED GLOBAL INFRASTRUCTURE PREFLIGHT TERMINATION / DIAGNOSTIC ITERATION / CI PENDING.** Production unchanged; independent exception control, symbolized Windows allocation/termination stacks, mandatory gates preserved. [Engineering report](ENGINEERING_V35_8D4D2I_30.md).

---

# Current v0.35.8d.4d.2i.29 — Separate global structural-support dispatch

**PARENT 91/92 WORKFLOWS PASS / CLANG 51/51 ROLLBACK / MSVC /Od 177/177 ROLLBACK / SCOPED WORKAROUND FAILED AT TARGET SUPPORT / RECOVERY CANDIDATE / CI PENDING.** Remove ineffective optimization pragma; split global and legacy support dispatch, explicit leaf noinline boundaries, additional indirect staircase faults. ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_29.md).

---

# Current v0.35.8d.4d.2i.28 — Scoped MSVC preflight optimization recovery

**PARENT 91/92 WORKFLOWS PASS / CLANG 51/51 ROLLBACK / MSVC /Od 177/177 ROLLBACK / MSVC /O1 RAW PREFLIGHT TERMINATION / RECOVERY CANDIDATE / CI PENDING.** MSVC-only optimization workaround restricted to pair preflight; finer diagnostic phase receipts, legacy/global admission comparison and optimized no-workaround control. ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_28.md).

---

# Current v0.35.8d.4d.2i.27 — Global shared-selection fault boundary

**PARENT 91/92 WORKFLOWS PASS / STAGE593 5/6 MODES PASS / MSVC SELECTION ALLOCATION-0 TERMINATION / RECOVERY CANDIDATE / CI PENDING.** Preserve fixed FIFO support; isolate raw preflight and explicit exception-to-status boundary, retain exhaustive transaction and query fault gates, add MSVC unoptimized diagnostic control. ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_27.md).

---

# Current v0.35.8d.4d.2i.26 — Indirect shared-support allocation recovery

**PARENT STAGE593 5/6 PASS / MSVC INDIRECT ALLOCATION-0 TERMINATION / RECOVERY CANDIDATE / CI PENDING.** Fixed-capacity uncached FIFO support traversal, explicit array fault injection, isolated cold support/selection boundaries and preserved full acquisition sweep, history and contention gates. ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_26.md).

---

# Current v0.35.8d.4d.2i.25 — Maximum shared staging history and contention

**PARENT 91/91 PASS / STAGE592 8/8 PASS / STAGE593 CANDIDATE / CI PENDING.** Bounded single-pass cross-registry audit, two-pass global selection, uncached vector-backed indirect support, 4096-request world history, eight-project physical contention and exhaustive indirect acquisition faults. ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_25.md).

---

# Current v0.35.8d.4d.2i.24 — MSVC global-acquisition fault recovery

**PARENT STAGE592 7/8 PASS / COLD-WARM 12/12 PASS / MSVC ALLOCATION-0 TERMINATION / CI PENDING.** Scope allocation-free positive direct foundation proof to global acquisition; preserve full support fallback, legacy arbitration, original mixed fault fixture and all prior modes. [Engineering report](ENGINEERING_V35_8D4D2I_24.md).

---

# Current v0.35.8d.4d.2i.23 — Global arbitration qualification recovery

**PARENT 90/91 PASS / STAGE592 ARBITRATION PASS 2/2 / REPEAT AND AGEING FAILED / CI PENDING.** Fix invalid zero-worker ageing fixture, preserve cold setup with stack-only boundary trace and all six trials, add exhaustive two-member global acquisition rollback sweep. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_23.md).

---

# Current v0.35.8d.4d.2i.22 — Global shared-staging arbitration candidate

**PARENT STAGE591 6/6 PASS / 2611/2611 MIGRATION ALLOCATION ROLLBACKS / PRIOR SETUP ROOT CAUSE UNCONFIRMED / CI PENDING.** Stage592 original cold versus diagnostic-preflight fixture repeatability, global feasible group selection, admission-ordinal ageing and 256-project history. Journal229 opt-in operation; legacy arbitration unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_22.md).

---

# Current v0.35.8d.4d.2i.21 — Stage591 fixture recovery instrumentation

**PARENT 89/90 WORKFLOWS PASS / STAGE591 0/4 RUNTIME PASS / ROOT CAUSE NOT YET ISOLATED / CI PENDING.** Both native builds passed; common setup failed before migration. Retain full handover and fault gates; add precise setup diagnostics and independent root-only/historical-peer/full-peer controls. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_21.md).

---

# Current v0.35.8d.4d.2i.20 — Non-wall completed-worksite migration

**PARENT STAGE590 6/6 PASS / TYPED MIGRATION CANDIDATE / CI PENDING.** Stage591 recipes8–14 completed-stage migration, stage-keyed structural worklist relocation, original-kit reconstruction, mixed-recipe handover and exhaustive observed allocation boundaries. Envelope174 and journal223 retained; ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_20.md).

---

# Current v0.35.8d.4d.2i.19 — Exhaustive shared-staging transaction qualification

**PARENT 89/89 PASS / TRANSACTION QUALIFICATION CANDIDATE / CI PENDING.** Stage590 four exhaustive scalar-allocation sweeps, independently valid but inconsistent registry payloads, malformed frames and 32-member/64-worksite capacity. Production unchanged; non-wall migration deferred pending results. [Engineering report](ENGINEERING_V35_8D4D2I_19.md).

---

# Current v0.35.8d.4d.2i.18 — Typed multi-member shared staging

**PARENT 87/87 PASS / ATOMIC TYPED GROUP CANDIDATE / CI PENDING.** Stage589 canonical grouped admission, all-or-none leases, dependency-aware priority/FIFO, mixed recipes7–14, pristine group cancellation and deterministic replay. Envelope174 retained; journal224–228; ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_18.md).

---

# Current v0.35.8d.4d.2i.17 — Completed shared-staging migration

**PARENT 86/86 PASS / COMPLETED WORKFACE MIGRATION CANDIDATE / CI PENDING.** Stage588 explicit adjacent repair-workface migration preserves original kit and releases old lease; sequential wall completion, original UID reconstruction, exhaustive observed migration allocation faults and corrupt envelope/replay. Envelope174 retained; journal223; ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_17.md).

---

# Current v0.35.8d.4d.2i.16 — Experimental shared-staging world handover

**PARENT 51/51 PASS / SINGLE-WALL WORLD INTEGRATION CANDIDATE / CI PENDING.** Stage587 queued project membership, physical acquisition and unfinished cancellation handover, experimental envelope174 and journal218–222. Completed leases retained pending provenance-safe migration. Public ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_16.md).

---

# Current v0.35.8d.4d.2i.15 — Queued shared-staging lease registry

**PARENT STAGE584/585 8/8 PASS / ISOLATED LEASE REGISTRY CANDIDATE / CI PENDING.** Stage586 stable request IDs, exclusive non-preemptive leases, priority/FIFO arbitration, strict codec, exhaustive allocation boundaries and capacity. Physical integration deferred; ABI and persistence unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_15.md).

---

# Current v0.35.8d.4d.2i.14 — Stage585 entry-point compile recovery

**PARENT STAGE585 0/4 RUNTIME MODES EXECUTED / TEST ENTRY-POINT FIX / CI PENDING.** Clang and MSVC identified duplicate main in inherited Stage584. Explicit FE_STAGE584_NO_MAIN guard; saturation criteria and production unchanged. Shared-stage design remains gated. [Engineering report](ENGINEERING_V35_8D4D2I_14.md).

---

# Current v0.35.8d.4d.2i.13 — Saturated multi-project scheduling

**PARENT STAGE584 4/4 PASS / SATURATION QUALIFICATION CANDIDATE / CI PENDING.** Stage585 twenty simultaneous worksites, four projects, varied priorities, five constrained material batches, worker4/8, bounded progress and deterministic provisioned suffix. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_13.md).

---

# Current v0.35.8d.4d.2i.12 — Concurrent construction resource contention

**PARENT STAGE583 2/2 PASS / RESOURCE CONTENTION QUALIFICATION CANDIDATE / CI PENDING.** Stage584 scarce original kit handover, exclusive staging conflict and reuse, concurrent typed projects, worker separation, bounded progress, dependency gate and deterministic replay. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_12.md).

---

# Current v0.35.8d.4d.2i.11 — Explicit phased project dependency policy

**PARENT 82/82 PASS / PHASE POLICY QUALIFICATION CANDIDATE / CI PENDING.** Stage583 public ABI mixed-recipe DAG, partial completion and explicit publication, priority ties, cancellation, checkpoint suffix and malformed replay. Production and ABI unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_11.md).

---

# Current v0.35.8d.4d.2i.10 — Public typed blueprint ABI feature227

**STAGE581 4/4 PASS / PUBLIC TYPED API CANDIDATE / CI PENDING.** Three additive exports, 304 native/managed declarations, managed checked wrapper, original kit/work estimates, unchanged persistence and layout. [Engineering report](ENGINEERING_V35_8D4D2I_10.md).

---

# Current v0.35.8d.4d.2i.9 — Stage581 mixed-recipe qualification recovery

**PARENT 81/82 PASS / TEST COMPILE FIX / LOCAL CODEC PASS / CI PENDING.** Resolve inherited mixed() symbol collision; separate standalone codec, preserve physical criteria and record diagnostics. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_9.md).

---

# Current v0.35.8d.4d.2i.8 — Recipe-aware construction projects

**PARENT 12/12 PASS / FULL INHERITED QUALIFICATION RECOVERED / MIXED RECIPE CANDIDATE / CI PENDING.** Internal atomic recipe7–14 admission, typed registry v2, wall-only v1 retained, recipe-validated replay and progress. [Engineering report](ENGINEERING_V35_8D4D2I_8.md).

---

# Current v0.35.8d.4d.2i.7 — Feature226 inherited qualification recovery

**PARENT 78/80 PASS / STAGE579 PUBLIC API PASS / INHERITED GATE FIX / CI PENDING.** Repair stale feature225 and export292 checks; retain fixture bytes and full native inventory, report actual feature. Production unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_7.md).

---

# Current v0.35.8d.4d.2i.6 — Public construction project ABI feature226

**STAGE578 6/6 PASS / PUBLIC API CANDIDATE / CI PENDING.** 68 allocation fault positions qualified on parent. Nine additive exports and managed declarations; feature226 ABI1, 301 exports, no layout or persistence changes. Independent Stage579 native consumer and prior ABI probes. [Engineering report](ENGINEERING_V35_8D4D2I_6.md).

---

# Current v0.35.8d.4d.2i.5 — Stage578 qualification compile recovery

**PARENT 78/79 CI PASS / TEST FIX / CI PENDING / PUBLIC ABI GATED.** Correct undeclared patch32 in Stage578, retain all mutations, qualify helper locally on Clang/GCC; collect all three modes even on failure. Production source unchanged. [Engineering report](ENGINEERING_V35_8D4D2I_5.md).

---

# Current v0.35.8d.4d.2i.4 — Atomic physical wall blueprint admission

**PARENT 79/79 CI PASS / ATOMIC BLUEPRINT CANDIDATE / CI PENDING.** Stage577 cross-platform dependent tick102/cancellation tick39. Canonical multi-site physical admission with whole-operation rollback, existing journal frames and strict corruption qualification. Public ABI deferred until new transaction qualifies. [Engineering report](ENGINEERING_V35_8D4D2I_4.md).

---

# Current v0.35.8d.4d.2i.3 — Experimental authoritative world project integration

**PARENT 43/43 CI PASS / WORLD INTEGRATION CANDIDATE / CI PENDING.** Internal strict-mode project registry, draft scheduling gate, dependency activation, physical completion, scoped cancellation, experimental envelope173 and journal211–217. Public ABI deferred; existing wall sites only. [Engineering report](ENGINEERING_V35_8D4D2I_3.md).

---

# Current v0.35.8d.4d.2i.2 — Durable multi-site project registry foundation

**v2i.1 77/77 CI PASS / REGISTRY LOCAL CLANG+GCC PASS / WORLD INTEGRATION OPEN / CI PENDING.** Stable IDs, exclusive multi-site intent, lifecycle, dependency DAG, priority readiness and strict canonical version1 payload; no engine ABI/persistence change yet. [Engineering report](ENGINEERING_V35_8D4D2I_2.md).

---

# Current v0.35.8d.4d.2i.1 — Explicit site ownership and competing construction qualification

**PRODUCTION CANDIDATE / CI PENDING / SERIES OPEN.** v2h.51 Stage574 19/19 PASS. Central explicit target-to-worksite ownership, admission and audit; new Stage575 shortage/cancellation and concurrent reservations fixtures with checkpoint/replay. Existing ABI/persistence unchanged; historical platform scope retained. [Engineering report](ENGINEERING_V35_8D4D2I_1.md).

---

# Current v0.35.8d.4d.2h.51 — Formal owner-approved series closure

**CLOSED_OWNER_APPROVED / TECHNICAL GATES PASS / STAGE574 RECORD CI PENDING.** Explicit owner provenance and scoped memory acceptance received 2026-12-14. Frozen feature225 ABI1 envelope172 journal210; 76/76 native workflows, 13495 fault positions, Windows 589/589, 433 native and managed replays, Unity standalone and scoped memory PASS_RECORDED. Total rollback memory OPEN_SCOPED. Production and historical receipts unchanged. [Closure report](ENGINEERING_V35_8D4D2H_51.md) · [Closure record](validation/stage574/series-closure.json).

**Next:** v0.35.8d.4d.2i — Concurrent construction projects (roadmap 1.8). Begin authoritative project scheduling and reservation/dependency audit with deterministic competing-project qualification.

---

# Current v0.35.8d.4d.2g.4.66 — Structural landing qualification and scaled autonomous reconstruction

**TARGETED VALIDATED / SERIES OPEN.** Both previously outstanding maximum-world structural landing and repeated profile tests passed; structural closure qualification 16/16 cumulative. 353/589 registered native passes, 433/433 frozen ELF clean replays retained. Prepared 12,288-cell concurrent reconstruction passed complete autonomous ticks after admission, both kits installed and deterministic replay verified. Maximum-world protected landing equivalence is not exhaustive injected rollback. Medium/max autonomous recovery, remaining native regressions, conflict scope and Windows/Unity acceptance remain open. See `ENGINEERING_V35_8D4D2G4_66.md` and `validation/stage471/`.

**Next:** v4.67 — scaled full-tick convergence, remaining native suites and final acceptance boundaries.

---

# Current v0.35.8d.4d.2g.4.65 — Scaled concurrent-project rollback and native convergence

**TARGETED VALIDATED / SERIES OPEN.** 309/589 cumulative registered native passes; 433/433 frozen ELF replays retained. Both active slots pass sampled canonical rollback and complete retry equality at up to 4,194,304 cells and 1,000 workers in prepared geometry with production admission and controlled scheduling. Maximum-world scan profile passed; full structural rollback, repeated landing profile, mutual conflict scope and platform acceptance remain open. See `ENGINEERING_V35_8D4D2G4_65.md` and `validation/stage470/`.

---

# Current v0.35.8d.4d.2g.4.63 — Scoped maximum-world canonical rollback

**TARGETED VALIDATED / SERIES OPEN.** Exact frozen ELF retained (433/433 clean replay receipts), 227/589 cumulative native passes. Late allocation failure on 4,194,304 cells preserves all 155,318,652 checkpoint bytes and allows same-world retry; full registered rollback and live-project qualification remain open. See `ENGINEERING_V35_8D4D2G4_63.md` and `validation/stage468/`.

---

# Current v0.35.8d.4d.2g.4.62 — Native convergence and maximum-world checkpoint phase qualification

**TARGETED VALIDATED / SERIES OPEN.** Exact frozen ELF retained, 433/433 historical clean replays, 212/589 cumulative native passes. Maximum-world public save/load/save canonical roundtrip passed; full rollback and active-project resource qualification remain open. See `ENGINEERING_V35_8D4D2G4_62.md` and `validation/stage467/`.

---

# Current v0.35.8d.4d.2g.4.59 — Frozen restricted-optimization candidate

**TARGETED VALIDATED / SERIES OPEN.** Production source unchanged. Alternate Clang O1 configuration builds; exact Linux ELF retained. 69 linked native passes, 150 clean fresh replay passes, 284-export native consumer passes. Standard O1, bridge atomicity build and full-queue retry interrupted. Maximum-world, conflict and platform gates remain open. See `ENGINEERING_V35_8D4D2G4_59.md` and `validation/stage464/`.

---

# Current v0.35.8d.4d.2g.4.58 — Bounded regression and replay convergence

**TARGETED VALIDATED / SERIES OPEN.** Production source unchanged. Fresh O0 build (O1 interrupted); 48 previously outstanding native cases passed, 128 clean replay receipts, 284-export ABI and sustained simulation passed. Eight native cases timed out and full-queue replay receipt remains open. New bounded runners and updated platform evidence pins; no new resource or conflict qualification. See `ENGINEERING_V35_8D4D2G4_58.md` and `validation/stage463/`.

---

# Current v0.35.8d.4d.2g.4.57 — Medium-world canonical rollback and native regression convergence

**TARGETED VALIDATED / SERIES OPEN.** Production source unchanged; fresh optimized library. 109/589 fresh native tests and six selected fresh replays pass. Canonical local terrain rollback qualified at 65,536 and 524,288 cells. Maximum-world canonical attempt interrupted; genuine mutual topology conflict not reproduced. Full native, fresh replay, live-project maximum-world and platform gates remain open. See `ENGINEERING_V35_8D4D2G4_57.md` and `validation/stage462/`.

---

# Current v0.35.8d.4d.2g.4.56 — Sustained concurrent hazard and replay qualification

**TARGETED VALIDATED / SERIES OPEN.** Production source unchanged. Four hazard scenarios recover both original kits, exhaustive descent publication passes 850 allocation rejections, 9/587 native tests passed, 433/433 replay assertions completed (432 clean subprocess receipts; one isolated retry logged PASS before outer timeout). Mutual conflict liveness, live-project large-world canonical rollback, full native and platform qualification remain open. See `ENGINEERING_V35_8D4D2G4_56.md` and `validation/stage461/`.

---

# Current v0.35.8d.4d.2g.4.55 — Physical terrain commit resource qualification

**TARGETED_VALIDATED / TERRAIN_COMMIT_RESOURCE / SERIES_OPEN.** Feature 221, ABI 1, envelope 170, command 205, 284 exports retained. Internal carve commit extracted without changing planner policy. Fifteen scoped physical-mutation samples and eighteen sampled allocation rejections passed. Maximum world (4,194,304 cells) peak requested allocation 25,925,408 bytes; local invariants only, canonical restoration and active-project profiling still open. Five fresh native and 24 fresh replay passes. See `ENGINEERING_V35_8D4D2G4_55.md` and `validation/stage460/`.

**Next:** v4.56 — genuine mutual topology deferral fixture, safe conflict arbitration, sustained hazard recovery and remaining active-project resource/compatibility gates.

---

# Current v0.35.8d.4d.2g.4.54 — Cross-level descent recovery liveness

**TARGETED_VALIDATED / PRIMARY_DEATH_RECOVERY / SERIES_OPEN.** Feature 221, ABI 1, envelope 170, journal 205, 284 exports. Both original materials installed after primary worker death by tick 706; actual burial reconstruction still completes by 926. Exhaustive concurrent hazard rollback: 638 rejected allocations. Initial rollback image measurements and 9/579 native, 145/429 replay passes. Mutual topology liveness, large-world physical transaction and full platform qualification open. See `ENGINEERING_V35_8D4D2G4_54.md` and `validation/stage459/`.

**Next:** v4.55 — mutual topology conflict liveness, actual large-world physical transaction qualification and broader regression/replay coverage.

---

# Current v0.35.8d.4d.2g.4.49 — Global staircase capacity reservations

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 216, ABI 1, envelope 165, journal commands 199/200, 279 exports. Installed pairs + pending active-route vertical stages + explicit owner claims cannot exceed 16. Controlled physical three-/four-stage recovery, competing capacity admission, cancellation, hazard replacement and scoped journal-allocation rollback validated. Capacity-only owner claims are groundwork, not concurrent excavation. See `ENGINEERING_V35_8D4D2G4_49.md` and `validation/stage454/`.

**Next:** v4.50 — persistent worker-specific physical terrain projects and concurrent recovery. Full native/replay, Windows/Unity, large-world rollback and concurrent material/footprint ownership remain open.

---

# Current v0.35.8d.4d.2g.4.48 — Competing original repair goals and bounded scheduler fairness

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 215, ABI 1, envelope 164, journal 198, 276 exports. Two independent viable original goals qualified from the same origin. Viable hazardous route replacement retains original kit 4 (installed tick 669); sustained source obstruction defers kit 4, installs kit 5 at tick 647 and returns to kit 4 at tick 814 after cooling. Single-goal timed search-opportunity retry restores kit 4 at tick 762. Three misses, six deferred search opportunities; one persistent deferred slot. 358 new scoped allocation rejections qualified. Nine of 548 fresh Release native cases and 93/407 independent replay fixtures passed. Windows and Unity NOT RUN. See `ENGINEERING_V35_8D4D2G4_48.md` and `validation/stage453/`.

**Next:** v4.49 — global staircase capacity reservation authority and deterministic competing project admission, followed by concurrent worker recovery. General arbitrary-goal fairness, global capacity, multi-worker coordination, large-world rollback and complete regression/platform gates remain open.

---

# Current v0.35.8d.4d.2g.4.47 — Deep pure descent and dormant-goal retry

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 214, ABI 1, envelope 163, journal 197, 275 exports. Three- and four-stage pure downward recovery physically completed with original kit 4 restored; four-stage case reaches 16/16 natural stair capacity. Dormant pin retry after heat removal passed. 928 scoped allocation rejections including activation. 9/544 fresh native passes (5 Release, 4 O0), one historical test interrupted; 90/404 independent replay passes. Windows and Unity NOT RUN. See `ENGINEERING_V35_8D4D2G4_47.md` and `validation/stage452/`.

**Next:** genuine competing viable repair frontiers, permanent obstruction fairness, then capacity and concurrency closure.

---

# Current v0.35.8d.4d.2g.4.46 — Persistent original repair-goal pinning

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 213, ABI 1, envelope 162, journal command 196, 274 exports. Fresh Clang Release CTest 8/539; independent shared-library replay 87/401. Controlled hazard-after-descent scenario restores original kit 4 and releases the pin at tick 664. 722 replacement-preflight and one explicit-cancel allocation rejection qualified. Genuine competing viable routes and three-/four-stage pure descent remain unqualified. Windows and Unity not run. See `ENGINEERING_V35_8D4D2G4_46.md` and `validation/stage451/`.

**Next:** v4.47 — Competing viable original-goal hazard recovery and deeper pure descent qualification; preserve strict pin identity, qualify dormant retry and release/fairness, and physically traverse three/four supported staircase stages.

---

# Current v0.35.8d.4d.2g.4.45 — Persistent mixed-direction terrain recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 212, ABI 1, envelope 161, journal command 195, 273 exports. Fresh Linux CTest 62/537 (36 Clang Release `-O1 -DNDEBUG`, 26 separately rebuilt Clang `-O0 -DNDEBUG`); independent replay 86/400. Two-stage descent/horizontal and three-stage descent/horizontal/ascent original-kit recovery passed. Four scoped allocation-failure sweeps rejected 2,221 allocations with canonical rollback and retry. Windows/MSVC and licensed Unity NOT_RUN. See `validation/stage450/release-gates.json`.

**Next:** v4.46 — Persistent original-goal pinning during competing-goal hazard replanning and three-/four-stage pure downward qualification. Preserve the original kit identity while replacing a hazardous pending route; qualify actual physical traversal, capacity limits and rollback. Global concurrent allocation and multi-worker recovery remain open.

---

# Current v0.35.8d.4d.2g.4.44 — Full-capacity horizontal original-material recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 211, ABI 1, envelope 160, journal command 194, 272 exports. Fresh Linux CTest 56/531 (40 Clang Release `-O1 -DNDEBUG`, 16 separately rebuilt Clang `-O0 -DNDEBUG`), independent replay 44/398. Complete seven-kit bridge reconstruction via one- and two-barrier horizontal routes at unchanged 16/16 natural staircase capacity; post-first-descent hazard replacement of original kit 4; scoped rollback. Windows/MSVC and licensed Unity NOT_RUN. See `validation/stage449/release-gates.json`.

**Next:** v4.45 — Generalized persistent mixed-direction terrain access. Implement per-stage direction encoding, safe transit and capacity reservation; qualify mixed downward/horizontal/upward routes, then three/four descent stages and competing-goal replacement. Full-capacity horizontal reconstruction is now targeted validated; formal series closure remains open.

---

# Current v0.35.8d.4d.2g.4.43 — Persistent multi-stage downward terrain access

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 210, ABI 1, envelope 159, journal command 193; 271 exports. Fresh Linux CTest 51/526 (46 Release `-O1 -DNDEBUG`, five separately rebuilt Clang `-O0 -DNDEBUG`), independent replay 41/395. Two-stage physical descent, original-kit reinstallation, hazardous pending-stage replacement, 15/16 and 16/16 saturation rejection, and scoped rollback passed. Windows/Unity NOT_RUN. See `validation/stage448/release-gates.json`.

**Next:** v4.44 — Full-capacity horizontal-only original-material recovery and mixed-direction staged recovery. Qualify actual end-to-end original structural kit reconstruction at 16/16 staircase capacity, extend the stage representation to allow mixed downward/horizontal/upward operations, qualify three- and four-stage routes, and preserve the persistent original goal during hazard-triggered replanning after a completed stage. Extend capacity and fault qualification to competing goals and then multiple workers. Do not close the series without broader replay, native and platform evidence.

---

# Current v0.35.8d.4d.2g.4.42 — Capacity-aware original-repair goal precedence

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 209, ABI 1, envelope 158, command 192; 270 native exports. Fresh Linux native 46/521 (36 CTest and ten separately compiled Clang direct cases); independent shared-library replay 39/393. Original repair goal precedence, actual 16-pair capacity rejection and unsafe published landing cancellation passed. Windows/Unity NOT_RUN. See `validation/stage447/release-gates.json`.

**Next:** v4.43 — Persistent bounded multi-stage downward access, with distinct supported stair columns, safe intervening transit, explicit capacity reservation for all remaining stages and autonomous alternative landing selection. Qualify actual horizontal-only original-kit reconstruction at 16/16 capacity and successful hazard-triggered alternate-route completion. Retain original physical identities, scoped rollback, deterministic checkpoint/replay and opt-in historical behavior.

---

# Current v0.35.8d.4d.2g.4.41 — Isolated upper-component recovery and downward natural-stair access

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 208, ABI 1, envelope 157, journal command 191; 269 exports. Fresh Linux CTest 45/520 (42 historical and three new; zero failures); independent replay 205/392 (179 previously qualified, 25 additional historical, one new). The slow geological failure now restores the original seven structural components in 450 recovery ticks. Footing 206 fails at tick 120, worker stranded at tile 386; replacement 374/470 selected at 149 and carved from upper face at 167; worker physically traverses 470→374 at 168. Worker final health 9909. Scoped publication and carve allocation sweeps pass 155 and 727 rejections; inherited geological phase sweep passes 590. Windows/Unity NOT_RUN. See `validation/stage446/release-gates.json`.

**Next:** v4.42 — Capacity-aware competing repair goals and bounded multi-stage downward access. Qualify alternative landing and alternate-route replan after post-publication hazards, full-capacity horizontal-only access, multiple workers, and broader native/replay and large-world rollback gates. Preserve opt-in historical replay and original physical identities.

---

# Current v0.35.8d.4d.2g.4.40 — Opt-in geological footing degradation and environmental recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 207, ABI 1, envelope 156, journal command 190; 268 exports. Fresh native 178/517 (176 historical, two new, two timeouts, two interrupted, 335 not run); independent replay 179/391 (158 previous, 20 newly qualified historical and one new). With controlled high-temperature exposure, natural footing 206 fails through ordinary simulation processing at recovery tick 108, with no explicit excavation command. Automatic replacement 374/470 selected at 109, carved at 125, ascended at 193, all seven original structural components restored at 505. Scoped geological phase passes 590 allocation failures; malformed damage and invalid activation rejected. Slower exposure fails after worker ascent at 120 and no reconstruction after 1400 ticks. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_40.md` and `validation/stage445/release-gates.json`.

**Next:** v4.41 — Isolated upper-component disaster recovery and safe downward-access planning; reproduce slower failure, physical return route, complete reconstruction, capacity-aware competing goals, geological phase expansion and remaining qualification gates. Preserve opt-in history and physical material identities.

---

# Current v0.35.8d.4d.2g.4.39 — Generalized original repair frontier and post-footing-loss access restoration

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 206, ABI 1, envelope 155, journal activation 189; 267 exports. Fresh native 178/515 (173 previous, five new, two historical timeouts, 335 not run); independent replay 158/390 (131 historical reruns, 25 additional historical, two new). Actual footing excavation at tile 206 destroys 302/398 at recovery tick 102; ordinary scheduler selects replacement 374/470 at 109, carves at 125 and completes the original seven structural components at 505. Controlled mixed route 375→374/470 selected at tick 1, horizontal carve at 10, upward carve at 21, ascent at 95, reconstruction complete at 402. Three scoped fault sweeps pass 391+684+699 allocation failures; old envelope and duplicate route rejected. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_39.md` and `validation/stage444/release-gates.json`.

**Next:** v4.40 — Conservative opt-in geological degradation specification and actual environmental foundation failure; autonomous recovery after spontaneous support loss, multi-goal capacity allocation, full-capacity horizontal-frontier qualification, remaining native/replay gates and large-world transaction latency/memory. Preserve physical identities and historical replay semantics.

---

# Current v0.35.8d.4d.2g.4.38 — Capacity-aware original repair frontier

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 205, ABI 1, envelope 154, command 188; 266 exports. Fresh native 173/510 (113 prior v4.37, one new, 59 recovered historical direct cases); independent replay 131/388. The original capacity-release failure is resolved in 495 ticks with 7/7 original kits, a single natural staircase 374→470, and 15/16 slots occupied. New opt-in mode prioritises a direct natural stair to a reachable original kit's inaccessible deck-repair frontier when capacity is scarce. Publication at tick 89, carve at 108, actual ascent at 183. Fault sweeps pass 162+649 rejections; checksum-valid unrelated-kit record rejected; invalid command 188 rejected. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_38.md` and `validation/stage443/release-gates.json`.

**Next:** v4.39 — Autonomous vertical-route restoration after actual footing loss, capacity-aware mixed repair-frontier goals, environmental degradation specification and qualification, broader rollback-scale and regression/replay coverage. Preserve original physical materials and fail closed under impossible topology.

---

# Current v0.35.8d.4d.2g.4.37 — Natural staircase geometry transactions and undermined structural collapse

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 204, ABI 1, envelope 153, command 187; 265 exports. Fresh native 113/509 (109 prior and four new; 61 previously qualified direct tests not freshly rebuilt), independent replay 130/387. Installed natural stair geometry is protected during active projects. Removal of either half passes 1,128 allocation rejections. Explicit undermining prunes both halves; actual gravitational collapse moves two terrain voxels in one tick and the scoped phase passes 423 allocation failures. Earlier replacement-route continuation restores all seven original kits in 384 additional ticks. Capacity refill passes at 114 ticks, but complete reconstruction remains a failed 1,400-tick diagnostic. Spontaneous natural-footing destruction is not modeled. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_37.md` and `validation/stage442/release-gates.json`.

**Next:** v4.38 — Diagnose post-capacity-refill material routes, recover deck construction without extra kits, qualify actual vertical access recovery following footing loss, define opt-in geological degradation semantics before environmental failure implementation, and broaden outstanding regression/replay and rollback-scale qualification. Keep series open.

---

# Current v0.35.8d.4d.2g.4.36 — Terrain-access feasibility, capacity exhaustion and recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 204, ABI 1, envelope 153, command 187; 265 exports. Fresh native 170/505; independent replay 126/383. Dynamic persisted routes must not overbook the 16-pair limit. Controlled 14/15/16-pair checkpoints and overbooking rejection pass; public footing excavation releases two slots, followed by autonomous publication at 89 ticks and refilling both slots at 114 ticks. Every scheduler checkpoint restores and both new fixture triples replay. Original final-wall obstruction still fails after 160 ticks; relaxed static search visits 138 cells and 47 safe barriers without reaching pocket 380, with overhead stockpile protecting alternate 379. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_36.md` and `validation/stage441/release-gates.json`.

**Next:** v4.37 — Investigate environmental support-loss and actual partial vertical-route collapse, autonomous reconstruction following capacity release and alternative access respecting existing user storage; scoped rollback memory/latency, additional native and replay qualification. Keep series open.

---

# Current v0.35.8d.4d.2g.4.35 — Generalized terrain-stage transit and autonomous final-barrier recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 204, ABI 1, envelope 153, command 187; 265 exports. Fresh native 169/504 (all 164 prior, two new, three additional historical cases); independent replay 111/381. Nonadjacent terrain stages 343 and 368 with explicit work faces 342 and 356 restore all seven original structural components in 499 ticks; v4.34 planner finds no route in the controlled topology. Later-stage replacement passes 346 allocation rejections, selects on the next tick and restores access in 11 ticks after alternate approach clearance. Original unchanged-topology final-wall diagnostic still fails at 160 ticks. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_35.md` and `validation/stage440/release-gates.json`.

**Next:** v4.36 — Diagnose unchanged final-barrier feasibility and expand physically safe alternate routes; exact natural-stair capacity exhaustion and recovery, environmental foundation-loss transactions, partially collapsed vertical routes, and large-world transaction latency/peak memory. Expand outstanding native and replay coverage. Keep series open.

---

# Current v0.35.8d.4d.2g.4.34 — Dynamic terrain-project interruption recovery and foundation protection

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 203, ABI 1, envelope 152, command 186; 264 exports. Fresh native 164/502 and independent replay 61/379. Seven prospective foundation cells and installed first-stair footing protected while a project was active; cancellation releases protection and journaled footing removal replays. The two-ascent route restores all seven original structural components in 549 ticks. After the first excavation, the original final wall was heated and the alternative approach made available by removing a user stockpile: replacement selected next tick and physical material access restored in 11 ticks. Unchanged-topology final-wall diagnostic failed after 160 ticks. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_34.md` and `validation/stage439/release-gates.json`.

**Next:** v4.35 — Generalized open-space stage transit, autonomous final-barrier replanning without user clearance, vertical capacity exhaustion and replacement transaction atomicity; environmental foundation-loss safety, large-world rollback measurements and outstanding regression/replay qualification. Keep series open.

---

# Current v0.35.8d.4d.2g.4.33 — Staged terrain-project transactional hardening

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 202, ABI 1, envelope 151, command 185; 263 exports. Fresh native 162/500 and independent replay 59/377. The staged two-ascent route completed all seven original structural components in 549 ticks. Allocation-failure sweeps covered publication and each of four stage commits (2738 rejections), plus journaled explicit natural-stair footing loss (597), totaling 3335 with unchanged authoritative checkpoints and successful same-world retries. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_33.md` and `validation/stage438/release-gates.json`.

**Next:** v4.34 — Later-stage interruption and alternative-route replanning with persistent foundation-footprint protection. Qualify physical transit between stages, natural staircase capacity exhaustion, other support-loss entry points and large-world transaction memory/latency. Expand native and replay qualification. Keep series open.

---

# Current v0.35.8d.4d.2g.4.32 — Autonomous staged terrain-access projects

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 202, ABI 1, envelope 151, command 185; 263 exports. Fresh native 161/499 and replay 58/376. Explicit upward-stage masks and bounded iterative-depth search now qualify autonomous horizontal/upward/horizontal reconstruction in 554 ticks, and a four-stage two-upward-transition reconstruction in 549 ticks. Both preserve all seven original structural kits and checkpoint at every tick. Original mixed fixture protection attempt remains a failed diagnostic. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_32.md` and `validation/stage437/release-gates.json`.

**Next:** v4.33 — Staged terrain-project transactional hardening, later-stage alternative route replanning, support-loss atomicity and generalized transit between excavation stages. Qualify capacity, large-world latency and peak rollback memory; expand native and replay coverage. Keep series open.

---

# Current v0.35.8d.4d.2g.4.31 — Exclusive terrain-project footprint ownership

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 201, ABI 1, envelope 150, commands 183/184; 262 exports. Fresh native 159/497 and replay 56/374. Persistent footprint derived from active excavation record; 10 cells protected and explicit journaled cancellation releases ownership. Four-wall reconstruction 519 ticks; publication 717, four wall commits 572 each, cancellation 1 allocation rejection: total 3,006. Alternative material access 48 ticks. Autonomous mixed selection failed after seven direct carve alternatives were protected; multiple vertical transitions remain open. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_31.md` and `validation/stage436/release-gates.json`.

**Next:** v4.32 — Autonomous mixed and intermediate vertical terrain-route selection, later-barrier replanning and natural stair support-loss atomicity. Qualify explicit multi-stage route geometry, search budget, rollback scale and broader regression/platform gates. Keep series open.

---

# Current v0.35.8d.4d.2g.4.30 — Bounded turning terrain-access projects

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 200, ABI 1, envelope 149, journal 182; 260 exports. Fresh native 158/496 and replay 55/373. Four-wall turning corridor excavates original material access in 135 ticks and completes seven-component reconstruction in 519 ticks. First-barrier interruption replans and restores material access in 48 ticks. Publication/first carve allocation sweeps 717/572. Controlled mixed horizontal/vertical persisted plan restores seven original components in 423 ticks. Last-barrier alternative recovery remains open. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_30.md` and `validation/stage435/release-gates.json`.

**Next:** v4.31 — Exclusive terrain-project footprint ownership and autonomous multi-stage route selection. Qualify footprint release/replanning, multiple independently supported vertical transitions, support-loss and later-stage transaction atomicity, and broader regression/platform gates. Keep series open.

---

# Current v0.35.8d.4d.2g.4.29 — Persistent multi-wall terrain access

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 199, ABI 1, envelope 148, journal 181; 259 exports. Fresh native 156/494 and replay 53/371. Controlled two-wall pocket: existing spare kit UIDs 8/9 recovered after 115 ticks, complete original structural reconstruction in 499 ticks. Persistent corridor advances work face after each physical excavation; revalidates remaining terrain. Publication 261 and two wall commits 570+570 allocation rejections passed; second-stage interruption preserves first excavation. Original donorless natural vertical reconstruction also passes with new mode in 387 ticks, carve fault sweep 616. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_29.md` and `validation/stage434/release-gates.json`.

**Next:** v4.30 — Generalized turning and combined horizontal/vertical terrain-access routes, persistent exclusive footprint reservations and alternate-route replanning. Qualify multi-level safety, support-loss atomicity, excavation by-products and large-world transaction performance; widen regression and platform gates. Keep series open.

---

# Current v0.35.8d.4d.2g.4.27 — Donor-independent one-wall terrain access

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 197, ABI 1, envelope 146, journal 179; 257 exports. Fresh native 153/491 and replay 50/368. In a controlled same-level material pocket, the lone survivor excavated a safe natural soil barrier in 104 recovery ticks, recovered the existing spare kit UIDs 8 and 9, and restored all seven original structural components in 514 ticks. Scoped final excavation rollback passed 570 injected allocation rejections; a new user stockpile above the barrier cancelled excavation. Original vertical-only donorless topology still failed reconstruction after 1400 ticks with no unsafe excavation. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_27.md` and `validation/stage432/release-gates.json`.

**Next:** v4.28 — Physical vertical terrain-access feasibility and bounded multi-wall excavation, with preserved material provenance and safe failure; investigate natural rock stair geometry or locally produced physical kits without adding free connectivity. Qualify interruption, persistent footprint/drain atomicity and representative memory; continue regression and platform gates. Keep series open.

---

# Current v0.35.8d.4d.2g.4.26 — Scoped dependency-repair transaction hardening

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 196, ABI 1, envelope 145, journal 178; 256 exports. Fresh native 152/489 and replay 49/367. A single authoritative deck repair reopening transaction passed 123 allocation rejections with unchanged checkpoints and successful retries. Material-aware readiness rejects a reachable stage with a disconnected original kit (controlled probe). Full original saturated span reconstructed again in 539 ticks. Donorless worker-2-only diagnostic still fails after 1400 ticks; no physical access route to the spare pair has been established. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_26.md` and `validation/stage431/release-gates.json`.

**Next:** v4.27 — Donor-independent feasible physical access, including terrain-route feasibility and fail-closed detection when necessary resources are unreachable; persistent footprint reservation, occupied-cell drain and bottom-up cancellation fault qualification, wider regressions and platform validation. Keep series open.

---

# Current v0.35.8d.4d.2g.4.25 — Dependency-aware deck staging and access-route completion

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 195, ABI 1, envelope 144, journal 177; 255 exports. Fresh native 150/487 and replay 48/366. The previously failed controlled saturated disaster now fully restores the original damaged span, all seven original support/deck kits and both original stair kits in 539 recovery ticks. From the v4.24 saved access milestone, the deck dependency chain completes in 222 ticks; all four original kit identities verified. The unrelated new span remains incomplete. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_25.md` and `validation/stage430/release-gates.json`.

**Next:** v4.26 — Donor-independent physical access feasibility and dependency-repair transaction hardening; safe alternative access with existing physical materials, scoped reopening/drain atomicity, interruption/recovery, and wider platform/regression qualification. Keep series open.

---

# Current v0.35.8d.4d.2g.4.24 — Saturated staircase staging reclamation

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 194, ABI 1, envelope 143, journal 176; 254 exports. Fresh native 147/485, replay 46/364. Normal scheduler reclaimed saturated lower staircase footprint, restored all original supports, installed the original gravity-delivered kit UIDs 8/9 at 327/423, and worker 2 physically ascended after 496 recovery ticks. 802 scoped publication allocation rejections passed. Original deck UID 5 moved to tile 315, but stage 389 remains inaccessible and the 1800-tick diagnostic failed full reconstruction. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_24.md` and `validation/stage429/release-gates.json`.

**Next:** v4.25 — Dependency-aware deck staging and access-route completion, recover UID 5 and restore target 390; no-donor survivor feasibility, drain transaction and interruption qualification. Keep series open.

---

# Current v0.35.8d.4d.2g.4.23 — Autonomous inter-component material delivery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 193, ABI 1, envelope 142, journal 175; 253 exports. Fresh native 155/484, replay 45/363. Both existing spare kits (UIDs 8/9) physically delivered through an automatically provisioned ledge in 18 ticks, including at the 32-cell clearance cap. Reservation and successful-release fault sweeps passed 74 and 480 rejections. Original stored ore protected, occupied worker landing rejected, user adoption retained. Complete saturated reconstruction remains incomplete after 1800 ticks; original kit UID 5 still buffered, and no lower staircase project published. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_23.md` and `validation/stage428/release-gates.json`.

**Next:** v4.24 — Saturated staircase staging reclamation and physical deck reconstruction, alternate-survivor no-donor access, bottom-up interruption and outstanding qualification. Keep series closure open.

---

# Current v0.35.8d.4d.2g.4.22 — Physical deck-access recovery and bottom-up stairs

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 192, ABI 1, envelope 141, journal 174; 252 exports. Fresh native 153/482, replay 43/361. Physical bottom-up stair pair and actual ascent; worker-2-only reconstruction with two locally supplied physical kits in 458 ticks; worker-1-only recovery in 397 ticks. Original materials preserved. Original saturated and unprovisioned-local-kit alternate-survivor diagnostics remain incomplete. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_22.md` and `validation/stage427/release-gates.json`.

**Next:** v4.23 — Physical material delivery to isolated components, complete saturated and alternate-survivor reconstruction without additional kit supply, bottom-up atomicity and remaining qualification. Keep series closure open.

---

# Current v0.35.8d.4d.2g.4.21 — Cross-claimed material recovery and bounded clearance buffers

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 191, ABI 1, envelope 140, journal 173; 251 exports. Native 161/480, replay 41/359. All three original supports restored at saturation in 151 ticks, original deck kit UID 5 preserved in buffer 376, 123 scoped allocation rejections handled, worker-1-only recovery in 397 ticks. Full saturated deck reconstruction and worker-2-only reconstruction remain failed diagnostics. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_21.md` and `validation/stage426/release-gates.json`.

**Next:** v4.22 — Physical deck-access recovery, bottom-up access where feasible, buffered original-kit installation and prospective-support buffer reclamation. Keep series closure open.

---

# Current v0.35.8d.4d.2g.4.20 — Component-aware structural recovery (partial deadlock resolution)

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 190, ABI 1, envelope 139, journal 172; 250 exports. Native 158/477, replay 39/357. Component-aware emergency spare floor, direct original-kit reservation with 50 allocation rejections, one formerly blocked support restored at capacity in 61 ticks, worker-1-only cascade in 397 ticks. Full saturated and worker-2-only reconstruction remain failed diagnostics. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_20.md` and `validation/stage425/release-gates.json`.

**Next:** v4.21 — Resolve residual cross-claimed-kit obstruction and physically feasible alternate-component access; complete saturated reconstruction and qualification. Keep series closure open.

---

# Current v0.35.8d.4d.2g.4.19 — Worker-survivable recovery and critical material protection

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 189, ABI 1, save envelope 138, command 171; 249 exports. Native qualification: 154/473; replay: 37/355. Capacity exchange in 11 ticks preserving both critical spares; two-worker and controlled worker-1-only cascade restoration using seven original kits. Full saturated and worker-2-only reconstruction remain failed diagnostics, despite survival with provisions. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_19.md` and `validation/stage424/release-gates.json`.

**Next:** v4.20 — Resolve remaining saturated support-clearance deadlock and alternate-survivor access; component-aware recovery, nutrition preemption atomicity and large-world cancellation qualification.

---

# Current v0.35.8d.4d.2g.4.18 — Autonomous clearance saturation recovery and rollback-copy scaling

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 188, ABI 1, save envelope 137, command 170; 248 exports. Native qualification: 150/469; replay: 33/351. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_18.md` and `validation/stage423/release-gates.json`.

**Next:** v4.19 — Worker-survivable saturated reconstruction, bounded material access for competing spans, and full single-worker disaster recovery. Keep full-series closure open.

---

# Current v0.35.8d.4d.2g.4.17 — Transactional worker assignment and autonomous exhaustion recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 187, ABI 1, envelope 136, journal 169, 247 exports. Controlled physical draining and cap exchange with unrelated incomplete span; actual distinct-worker reassignment and source-reserved upper retarget; 87 scoped reservation allocation rejections; controlled no-alternate fallback. Fresh native 148/467, replay 32/350; Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_17.md` and `validation/stage422/release-gates.json`.

**Next:** v4.18 — End-to-end autonomous saturation recovery, multi-span fairness, cap-exchange and source-reserved retarget atomicity, full single-worker recovery and rollback-scale qualification.

---

# Current v0.35.8d.4d.2g.4.16 — Saturation exhaustion and per-project clearance reclamation

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 186, ABI 1, envelope 135, journal 168, 246 exports. Per-span clearance ownership and independent retirement; controlled exact 32-cell cap and no-candidate qualification; actual physical ore draining and industrial reservation protection; 42 scoped allocation rejections. Fresh native 143/462, replay 32/348; Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_16.md` and `validation/stage421/release-gates.json`.

**Next:** v4.17 — Complete access-project reassignment and autonomous exhaustion recovery; drain-reservation atomicity, no-alternate worker fallback and large-world rollback qualification.

---

# Current v0.35.8d.4d.2g.4.15 — Bounded autonomous clearance-stockpile lifecycle

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 185, ABI 1, envelope 134, journal 167, 245 exports. Two actual saturation/recovery cases; 38 publication allocation rejections, journaled adoption, nonallocating retirement and reserved-destination protection. Fresh native 136/455, replay 32/346; Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_15.md` and `validation/stage420/release-gates.json`.

**Next:** v4.16 — Saturation exhaustion, per-project clearance reclamation and remaining reassignment atomicity; large-world rollback qualification.

---

# Current v0.35.8d.4d.2g.4.14 — Transactional access-project reassignment

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 184, ABI 1, envelope 133, journal 166, 244 exports. Actual cancellation-triggered distinct carrier and published upper-haul retarget with original carrier/kit retained. 73 + 77 scoped allocation rejections preserved checkpoints and allowed same-world retry. Fresh native 132/451, replay 32/344; Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_14.md` and `validation/stage419/release-gates.json`.

**Next:** v4.15 — Bounded autonomous clearance-stockpile lifecycle and saturation recovery, remaining reassignment and large-world rollback qualification.

---

# Current v0.35.8d.4d.2g.4.13 — Clearance-capacity-aware structural disaster recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 183, ABI 1, envelope 132, journal 165, 243 exports. Actual combined collapse recovered with original seven structural kits and autonomously designated clearance stockpiles, including original ore/coal transport and iron UID 12. Clearance publication fault sweep: 37 unchanged checkpoint/retry rejections. Fresh native 128/447, replay 38/342; Windows/Unity NOT_RUN. Cancellation-triggered distinct worker replacement diagnostic failed; remains open. See `ENGINEERING_V35_8D4D2G4_13.md` and `validation/stage418/release-gates.json`.

**Next:** v4.14 — Transactional access-project reassignment, published upper-haul recovery, bounded clearance lifecycle and large-world rollback qualification.

---

# Current v0.35.8d.4d.2g.4.12 — Combined structural disaster recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 182, ABI 1, envelope 131, journal 164, 242 exports. Actual two-bank and pier loss with four dependent deck collapses; seven original kits restored with automatic physical stairs and competing wall demand. Source-reserved/upper-carried cancellation and active-lower-haul upper-ledge retarget sweeps pass. Fresh native 125/444, replay 47/340 (one timeout); Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_12.md` and `validation/stage417/release-gates.json`.

**Next:** v4.13 — Clearance-capacity-aware recovery, cancellation-worker replacement and competing industrial demand; large-world rollback qualification before multi-level access and excavation.

---

# Current v0.35.8d.4d.2g.4.11 — Autonomous structural support salvage and transactional disaster recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 181, ABI 1, envelope 130, journal 163, 241 exports. Independent thermally destroyed bank and pier recovered through automatic physical stairs with original support and staircase kits; active carried-kit cancellation and 68 allocation-failure rollback/retry cases passed. Linux 118/437 native cases passed, 319 not run; 13/336 freshly passed replay fixtures, one timeout and 322 not rerun. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_11.md` and `validation/stage416/release-gates.json`. Next v4.12: combined support/deck collapse and reconstruction, source/upper-stair cancellation, active retarget, worker replacement and rollback memory qualification.

---

# Current v0.35.8d.4d.2g.4.10 — Disaster-resilient access projects

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 180, ABI 1, envelope 129, command 162; 240 exports. Actual alternate-shaft and ledge retargeting, physical support loss and staircase worker replacement passed. Linux 114/433 passed, 319 unexecuted; 133/333 freshly qualified replay fixtures (123 of 124 previously outstanding). Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_10.md` and `validation/stage415/release-gates.json`. Next v4.11: independent bank/pier access recovery, active-haul cancellation atomicity and remaining qualifications.

---

# v0.35.8d.4d.2g.4.9 — Managed salvage access project lifecycle

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 179, ABI 1, envelope 128, journal 161, 239 native exports. Opt-in exact pair reservations, cancellation/rescheduling and round-robin span selection. Linux 100/427 passed, 0 final targeted failures, 327 not run; 205/329 replay fixtures freshly qualified, 124 outstanding after timeout. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_9.md` and `validation/stage414/release-gates.json`. Next v4.10: actual staircase worker replacement, alternate-shaft retargeting, support-column recovery and cancellation fault qualification.

---

# v0.35.8d.4d.2g.4.8 — Autonomous salvage access and serial thermal industrial recovery

**4_SERIES_AUTONOMOUS_SALVAGE_ACCESS_THERMAL_SERIAL_RECOVERY_TARGETED_VALIDATED / SERIES_OPEN.** Opt-in feature 178, ABI 1, envelope 127, command 160. Autonomous one-level physical stairs through existing safe shafts; competing wall and dual actual thermal deck failure with original eight bridge kits and original ore/coal recovered, iron UID 15 produced. Fresh Linux 93/420 passed, 0 failed, 327 not run; 323/323 retained replays. Windows/Unity NOT_RUN. No automatic excavation or generalized access lifecycle yet. See `ENGINEERING_V35_8D4D2G4_8.md` and `validation/stage413/release-gates.json`. Next v4.9: explicit access-project lifecycle, material budgeting, interruption recovery, support-column access and fairness.

---

# v0.35.8d.4d.2g.4.7 — Support-kit ownership, gravity replacement and serial industrial recovery

**4_SERIES_SUPPORT_KIT_FALL_REPLACEMENT_INDUSTRIAL_RECOVERY_TARGETED_VALIDATED / SERIES_OPEN.** Feature 177, ABI 1, envelope 126, journal 159 unchanged. Bank support kit protected against competing wall (baseline negative control fails); actual carrying fall followed by replacement worker 2; two serial spans reconstructed with eight original kits, original ore and coal consumed to produce iron. Linux 90/417 passed, 0 failures, 327 not run; all 320/320 replays passed in one final execution. Windows/Unity NOT_RUN. Autonomous creation of salvage access remains open; tested scenarios use commanded stairs. See `ENGINEERING_V35_8D4D2G4_7.md` and `validation/stage412/release-gates.json`.

---

# v0.35.8d.4d.2g.4.4 — Explicit bridge salvage and physical bank recovery

**4_SERIES_EXPLICIT_SALVAGE_AND_BANK_RECOVERY_TARGETED_VALIDATED / SERIES_OPEN.** Feature 177, ABI 1, envelope 126, journal 159. New `df_salvage_bridge_segment` preserves original site and kit identity using existing destroyed-surface persistence; legacy command 128 retains permanent abandonment semantics. Spare-kit regression now passes under explicit salvage; actual thermal bank-column loss and autonomous reconstruction passed. Fresh Linux 70/408, 0 failures, 338 not run; 311/311 distinct replays in two batches (199 before timeout, 112 on retry). Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_4.md` and `validation/stage409/release-gates.json`. Next: carrying/installation interruption and original-kit reservation under competing jobs.

---

# v0.35.8d.4d.2g.4.3 — Disaster-interrupted bridges and original-kit recovery

**4_SERIES_DISASTER_BRIDGES_TARGETED_PASS_DECONSTRUCTION_PROVENANCE_OPEN / SERIES_OPEN.** Feature 176, ABI 1, envelope 126, journal 158. Actual worker fall and replacement, heat-induced deck and pier failure, and competing spare during actual disaster repair qualified. Recoverable original kit in transit retains repair preference. Fresh Linux 67/406 passed, 1 failed (deliberate deconstruction competing original kit), 338 not run; 309/309 replays. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_3.md` and `validation/stage408/release-gates.json`. Next: resolve persistent salvage intent and qualify support restoration.

---

# v0.35.8d.4d.2g.4.1 — Autonomous physical bridge spans

**4_SERIES_AUTOMATIC_BRIDGES_TARGETED_VALIDATED / SERIES_OPEN.** Feature 175, ABI 1, envelope 125, journal 157. Opt-in automatic construction from either bank; physical pier support and same-kit reconstruction; 31 allocation rejection/retry cases pass. Fresh Linux 60/398, replay 303/303, 234 native exports. Full native and Windows/Unity qualification open. See `ENGINEERING_V35_8D4D2G4_1.md` and `validation/stage406/release-gates.json`. Next: interrupted span recovery, plan lifecycle and multi-span physical logistics.

---

# v0.35.8d.4d.2g.4 — Generalized multi-cell physical bridges

**4_SERIES_INITIAL_BRIDGE_IMPLEMENTATION_TARGETED_VALIDATED / SERIES_OPEN.** Owner approved formal 3d closure and scoped memory acceptance; see `validation/stage405/3d-closure.json`. Initial straight-span plan registry, deck staging, physical per-segment material provenance and bank-dependent support implemented; feature 174, ABI 1, envelope 124, journal 156. New and historical selected native regressions, fixture compatibility and platform handoff are recorded in `validation/stage405/release-gates.json`. See `ENGINEERING_V35_8D4D2G4.md`. Next: autonomous sequential construction, intermediate support and original-kit reconstruction.

---

# v0.35.8d.4d.2g.3d.102 — Current-production requalification

**CLOSURE_PLATFORM_REPLAY_MEMORY_PASS_LINUX_REQUALIFICATION_OPEN / SERIES_OPEN.** Frozen v3d.101 unchanged. Returned Windows/Unity bundle audited PASS (390 native, 296 native and managed replay); fresh Linux 115/390 and 296/296 replay; current maximum-world latency and scoped memory profile PASS. 275 Linux cases outstanding; formal memory disposition and closure remain open. See `ENGINEERING_V35_8D4D2G3D102.md` and `validation/stage402/release-gates.json`.

---

# v0.35.8d.4d.2g.3d.101 — Evacuation allocation consistency repair

**CLOSURE_WINDOWS_EVACUATION_ATOMICITY_REPAIR_LINUX_TARGETED_PASS_WINDOWS_RETRY_REQUIRED / SERIES_OPEN.** Windows v3d.100 case 368 failed a state-preservation assertion after rejection at allocation 4. Production route reset now clears existing storage without allocating and removes the redundant post-cleanup reset. 16/390 fresh Linux cases, native ABI smoke passed; 374 native tests and full retained replay remain open due to production source change. Windows retry and Unity acceptance outstanding. See `ENGINEERING_V35_8D4D2G3D101.md` and `validation/stage401/release-gates.json`.

---

# v0.35.8d.4d.2g.3d.100 — Allocation-failure regression portability

**CLOSURE_WINDOWS_REGRESSION_PORTABILITY_FIX_LINUX_VALIDATED_WINDOWS_RETRY_REQUIRED / SERIES_OPEN.** Windows case 368 reported failed; exact assertion not supplied. Replaced library-specific fixed allocation counts with a bounded fail-closed sweep and same-world retries. Production source unchanged; 8/8 fresh Linux cases and 382 retained unaffected results, 296 replay results retained. Updated frozen manifest, Windows runner and auditor; Windows retry and Unity execution outstanding. See `ENGINEERING_V35_8D4D2G3D100.md` and `validation/stage400/release-gates.json`.

---

# v0.35.8d.4d.2g.3d.99 — Scoped memory profile passed

**CLOSURE_SCOPED_MEMORY_PROFILE_PASS_PLATFORM_EVIDENCE_REQUIRED / SERIES_OPEN.** 390/390 retained native regressions and 296 retained replay fixtures. Actual maximum-world memory retry completed with checkpoint comparison and restoration; 7,360 KiB resident growth and 26,151,768 peak net tracked heap bytes. No production changes. Windows/Unity not run, formal total-memory disposition open. See `ENGINEERING_V35_8D4D2G3D99.md` and `validation/stage399/release-gates.json`.

---

# FortressEngine v0.35.8d.4d.2g.3d.97 — Series closure mode

**CLOSURE_PLATFORM_HANDOFF_READY_WINDOWS_UNITY_NOT_RUN / SERIES_OPEN.** No frozen input changes. All 390 native cases and 296 replay cases remain retained evidence, not fresh tests. Frozen evidence verifier passed. Fresh C/C# source audit 231 signatures, 39 records, 274 fields; GCC layout assertion compilation passed. Windows/Unity runner strengthened, offline auditor passed 14 synthetic tests. Windows/MSVC and Unity NOT_RUN; formal total rollback memory disposition remains open. See `ENGINEERING_V35_8D4D2G3D97.md` and `validation/stage397/release-gates.json`.

---

# FortressEngine v0.35.8d.4d.2g.3d.96 — Series closure mode

**CLOSURE_NATIVE_QUALIFIED_PLATFORM_ACCEPTANCE_OPEN / SERIES_OPEN.** Unchanged production freeze candidate. 107 newly executed passes; 283 retained distinct matching-input passes; 390/390 combined. 0 uncovered, 0 failed or incomplete in completed batches. 296 retained replays, not rerun. Formal rollback memory disposition and Windows/Unity acceptance open. See `ENGINEERING_V35_8D4D2G3D96.md` and `validation/stage396/release-gates.json`. No new gameplay functionality.

---

# FortressEngine v0.35.8d.4d.2g.3d.95 — Series closure mode

**CLOSURE_PRODUCTION_FREEZE_CANDIDATE_NATIVE_QUALIFICATION_OPEN / SERIES_OPEN.** Unchanged v3d.94 production freeze candidate. 181 fresh native passes and 102 retained matching-source passes: 283/390 combined, 0 failed or incomplete in completed batches, 107 uncovered. 296/296 replays retained from v3d.94, not rerun. Native full suite, performance disposition and Windows/Unity remain open. See `ENGINEERING_V35_8D4D2G3D95.md`, `validation/stage395/release-gates.json`, and `validation/stage395/qualify-remaining-linux.sh`. No new gameplay scope.

---

# FortressEngine v0.35.8d.4d.2g.3d.93 — Series closure mode

**CLOSURE_TERRAIN_CHUNK_ROLLBACK_VALIDATED_LANDING_BUDGET_OPEN / SERIES_OPEN.** Terrain rollback now uses chunk-level copy-on-write; other state remains deep copied. 74/388 fresh native passes, 0 final failures, 314 not rerun; 296/296 replays. Maximum-world actual protected landing 90.990 ms versus 519.785 ms in v3d.92, single samples; byte-identical checkpoints, actual burial and restoration passed. Whole-collapse fault sweep 52/52, scan rejection 18/18, chunk-detach rejection 2/2. Proposed landing and memory budgets remain open; Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G3D93.md` and `validation/stage393/release-gates.json`. Next v3d.94: profile and localize remaining non-terrain rollback costs, repeated latency/memory qualification and full native/platform acceptance.

---

# FortressEngine v0.35.8d.4d.2g.3d.92 — Series closure mode

**CLOSURE_SCAN_ROLLBACK_OPTIMIZED_LANDING_PERFORMANCE_OPEN / SERIES_OPEN.** Feature 173, ABI 1, envelope 123, journal 155. Scan-only rollback optimization; 112/387 fresh native passes, 0 failed, 275 not rerun; 296/296 retained replays. Maximum-world paired scan mean 180.278 -> 0.253 ms; actual protected landing 519.785 ms, correctness passed, performance open. 18 scan allocation rejections and 51 actual collapse rejections passed. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G3D92.md` and `validation/stage392/release-gates.json`. Next v3d.93: localized actual landing rollback optimization and full release qualification.

# FortressEngine v0.35.8d.4d.2g.3d.91 — Series closure mode

**CLOSURE_MAX_WORLD_AND_MULTI_REGION_VALIDATED_QUALIFICATION_OPEN / SERIES_OPEN.** Feature 173, ABI 1, envelope 123, journal 155, 231 exports. Production source and rebuilt shared library byte-identical to v3d.90. 113/385 fresh native tests passed, 0 failed, 272 not freshly run. Separate combined v3d.90/v3d.91 evidence: 190 distinct passes, 195 outstanding; not a fresh full-suite pass. 296/296 retained replays passed. Maximum-world 4,194,304 cells and 1,000 workers: actual protected landing correctness passed, 535.982 ms measured phase, 2,064,536 KiB process peak; performance suitability open. Two-region 1,000-worker safe arrival passed by tick 45. Windows/MSVC and licensed Unity NOT_RUN. Formal freeze and closure deferred.

Next v3d.92: comprehensive native/platform qualification, explicit maximum-world rollback latency and memory acceptance, corrective work only if demonstrated necessary. Resumable Linux qualification runner in validation/stage391. See `ENGINEERING_V35_8D4D2G3D91.md` and `validation/stage391/release-gates.json`. Historical entries follow.

---

# FortressEngine v0.35.8d.4d.2g.3d.90 — Series closure mode

**CLOSURE_RESUMABLE_EGRESS_128_TARGETED_VALIDATED_QUALIFICATION_OPEN / SERIES_OPEN.** Feature 173, ABI 1, opt-in envelope 123, journal 155, 231 exports. Persistent bounded discovery, live route revalidation and priority for established routes. 138/383 registered native regressions passed; 0 failed, 0 timed out, 0 errors, 245 not rerun. 296/296 retained replay paths passed against final production shared library. 1000/1000 safe arrivals in 32, 64, 96 and 128 square worlds by ticks 50, 45, 63 and 86 respectively; all alive. Whole-collapse sweep and integrated acceptance pass. Windows/MSVC and licensed Unity NOT_RUN. Full native suite, maximum-world performance, generalized multi-region contention and formal freeze remain open.

Next v3d.91: comprehensive release qualification on the frozen corrective scope, not new feature families. See `ENGINEERING_V35_8D4D2G3D90.md` and `validation/stage390/release-gates.json`. Historical entries follow.

---

# FortressEngine v0.35.8d.4d.2g.3d.89 — Series closure mode

**CLOSURE_QUALIFICATION_EXPANDED_WIDE_EGRESS_FAILED / SERIES_OPEN.** Production source unchanged (feature 172, ABI 1, envelope 122, command 154, 230 exports). 124/378 registered tests passed, one new broad egress regression failed, 253 not rerun. 295/295 retained replays passed again. Three scoped rollback profiles passed up to 524,288 cells and 1,000 workers; no peak-memory or latency SLA asserted. Wide 64×64×12 region: 0/1,000 safe arrivals after 128 ticks; all alive and all still feasible by test oracle. Production freeze deferred. Windows/MSVC and Unity not run.

Next v3d.90: repair bounded wide-region shared route discovery, qualify persistent/resumable service and unreachable versus exhausted diagnostics, then finish native and platform gates. No feature expansion. See `ENGINEERING_V35_8D4D2G3D89.md` and `validation/stage389/release-gates.json`. Historical entries follow.

---

# Current closure increment: v0.35.8d.4d.2g.3d.88

Feature 172, ABI 1, opt-in envelope 122, command 154, 230 exports. Both previously failing safety gates pass: 51 failure-atomic wet-collapse rejections and all 1000 exposed workers ever safe by tick 26. 82/374 fresh native cases passed; 295/295 retained replay paths passed. Full native/platform qualification and large-world rollback qualification remain open. See `ENGINEERING_V35_8D4D2G3D88.md` and `validation/stage388/release-gates.json`.

# Current closure increment: v0.35.8d.4d.2g.3d.87

Feature 171, ABI 1, envelope 121, journal 153, 229 exports. Combined sequential structural–thermal disaster acceptance and narrow occupancy allocation hardening passed. 102/373 native tests passed, 2 failed, 269 not rerun; 294/294 retained fixtures passed. Whole-collapse atomicity and dynamic safe arrival are explicit failing release gates. Windows/Unity not run. Series remains open; see `ENGINEERING_V35_8D4D2G3D87.md` and `validation/stage387/release-gates.json`.

# Current closure increment: v0.35.8d.4d.2g.3d.86

Feature 170, ABI 1, opt-in envelope 121, journal command 153, 229 exports. Deterministic thermal scheduling correction, integrated directional egress and original-haul recovery, and narrow occupied-impact allocation rollback validated. 75/368 fresh native tests passed. See `ENGINEERING_V35_8D4D2G3D86.md`, `ENGINEERING_ROADMAP.md` and `validation/stage386/release-gates.json`. The 3d series remains open; whole-collapse atomicity, bounded safe arrival, combined disaster acceptance and complete platform qualification remain outstanding.

# Current closure increment: v0.35.8d.4d.2g.3d.85

Feature 169 preserves ABI 1, envelope 120 and journal command 152 while making basalt transfer rollover constant-time and thermal escape search allocation-free. 93/364 native cases freshly passed; 290/290 retained fixture paths passed. Short 100/500/1000-worker thermal profiling and bounded transfer history passed; timely evacuation fairness, whole-collapse atomicity, integrated disaster acceptance and full native/Windows/Unity qualification remain open. See `ENGINEERING_V35_8D4D2G3D85.md` and `ENGINEERING_ROADMAP.md`.

## v0.35.8d.4d.2g.3d.73 — platform-qualified closure package

Feature 157, ABI 1, save 112, journal 143. Actual Windows MSVC 307/307 CTest; Windows native and Unity Mono managed 237/237 replays each; foundation-dependent rescue and 11-sample memory smoke pass. All twelve supplied evidence files and the independent audit are in `validation/stage373-closure/`. Production source unchanged. Final series closure remains conditional on aggregate status/DLL hash evidence and explicit structural–thermal scope decision. See `ENGINEERING_V35_8D4D2G3D73_CLOSURE.md` and the latest `ENGINEERING_ROADMAP.md`.

## v0.35.8d.4d.2g.3d.61 — connected demolition-region evacuation and full queue qualification

Feature 148, ABI 1, opt-in envelope 104, journal command 135: `df_enable_region_evacuation` provides bounded live exit discovery through connected queued demolition tiles. Natural full 64-site queue qualification and overflow rejection passed. 58 selected native tests and 91 selected shared-library replay fixtures passed. See `ENGINEERING_V35_8D4D2G3D61.md` for limitations and reproduction. Full release gate remains open.

## v0.35.8d.4d.2g.3d.60 — direct demolition evacuation and indexed structural history

Feature 147, ABI 1, opt-in envelope 103, journal command 134: `df_enable_demolition_evacuation` adds safe one-step evacuation of idle occupants of queued demolition targets and excludes other queued targets as work faces. Existing work and emergency precedence retained. Derived incremental site-history index accelerates existing history queries without save changes. Five new and 65 previous selected tests passed, 89 selected native-library replays byte-identical. Natural nine-job admission and loaded bridge crossing qualified; initial idle occupancy and sleep interruption use staged checkpoints. See `ENGINEERING_V35_8D4D2G3D60.md` for limits. Full release gate remains open.

## v0.35.8d.4d.2g.3d.59 — resilient demolition approaches and paginated history

Feature 146, ABI 1, opt-in envelope 102, command 133: dry-only alternative work-face search, preservation of active progress at the preview-budget boundary, and ordered cursor-based site history pages. Four new and 56 previous selected tests passed; 84 native-library replay fixtures byte-identical. Nine synchronized physical demolition jobs tested with staged progress. See `ENGINEERING_V35_8D4D2G3D59.md` for scope and limits. Full qualification remains open.

## v0.35.8d.4d.2g.3d.58 — persistent worker-scheduled demolition

Feature 145, ABI 1, opt-in envelope 101, journal commands 130–132: worker-scheduled guarded demolition with persistent reservations and progress, cancellation, stale-target invalidation, emergency precedence and filtered site history inspection. Five new and 56 previous selected native tests passed; 79 native-library replay fixtures byte-identical. See `ENGINEERING_V35_8D4D2G3D58.md` for scope and limits. Autonomous evacuation and active-rescue foundation collapse remain open; full release gate not completed.

## v0.35.8d.4d.2g.3d.56 — structural demolition preview and guarded execution

Feature 143, ABI 1, envelope 99, command 128 unchanged: two additive APIs preview immediate structural removal and one gravity pass on an isolated checkpoint, or reject predicted dependent destruction, worker harm and emergency assignment loss before executing existing demolition. Four new and 57 previous selected native tests passed; 68 selected native shared-library journal fixtures byte-identical. Preview is bounded, not a guarantee against future collapse. See `ENGINEERING_V35_8D4D2G3D56.md` for precise scope and qualification limits.

## v0.35.8d.4d.2g.3d.55 — Live structural deconstruction and salvage

Feature 142, ABI 1, envelope 99, command 128: `df_deconstruct_structural_construction` immediately removes unoccupied live explicit physical infrastructure, releases original salvage and permanently releases construction site/staging ownership. Dependent disasters retain their repair policy. Six new and 59 previous selected native tests passed; 65 selected native-library fixture replays byte-identical. Actual loaded worker traversal across rebuilt bridge qualified. See `ENGINEERING_V35_8D4D2G3D55.md` for limits; full release gate open.

## v0.35.8d.4d.2g.3d.54 — permanent construction site lifecycle and provenance

Feature 141, ABI 1, envelope 99, command 127: `df_abandon_structural_construction` permanently releases unfinished/destroyed explicit sites and staging ownership, preserving physical salvage; `df_get_construction_provenance` exposes current lifecycle and kit UID. Generalized reconstruction mode required. Live destruction is a separate operation. Fixed checkpoint restoration when the final extended-crafting workshop is removed. Four new and 55 previous selected tests passed; 59 selected native-library replays byte-identical. See `ENGINEERING_V35_8D4D2G3D54.md` for qualification limits.

## v0.35.8d.4d.2g.3d.53 — generalized physical infrastructure reconstruction

Opt-in `df_enable_general_reconstruction` (feature 140, ABI 1, envelope 99, command 126) extends physical reconstruction and per-site suppression to columns, floors, platforms and bridges. A durable pending repair ledger preserves old kit identity while existing authoritative construction handles support, clearance and material ownership. Four new and 56 previous selected tests passed; 55 selected shared-library replays byte-identical. See `ENGINEERING_V35_8D4D2G3D53.md` and `ENGINEERING_ROADMAP.md` for qualification boundaries. Full release gate remains open.

## v0.35.8d.4d.2g.3d.52 — disaster-aware reconstruction policy and physical foundations

Opt-in `df_enable_reconstruction_policy` (feature 139, ABI 1, envelope 98, commands 124–125) distinguishes deliberate stair removal from automatic reconstruction, provides durable per-site suppression/resume and cancels active kit hauling without duplication. Explicit built walls can be automatically restored with grounded support and preferred original materials, allowing dependent stair restoration. Four new and 69 previous selected tests passed, 51 selected shared-library replays byte-identical. See `ENGINEERING_V35_8D4D2G3D52.md` and `ENGINEERING_ROADMAP.md` for evidence and outstanding limitations. Full release gate remains open.

## v0.35.8d.4d.2g.3d.49 — geometric emergency discovery and physical offset stairs

Opt-in `df_enable_complete_prefix_access` (feature 136, ABI 1, envelope 95, command 121): geometry-derived counted budget reservation and evaluation of queued endpoints after expansion exhaustion. Five new and seven previous tests passed, including replacement rescue and physical offset stair construction; 33 distinct selected native-library journal replays byte-identical. See `ENGINEERING_V35_8D4D2G3D49.md` for precise qualification scope and outstanding limitations. Earlier modes preserved; full release gate remains open.

## v0.35.8d.4d.2g.3d.48 — extended mixed-level emergency approaches

Opt-in `df_enable_extended_approach` (feature 135, ABI 1, envelope 94, command 120): up to four off-level horizontal moves, budget-safe deferral with durable worker cursor, delayed flood recovery, twelve-emergency contention, and natural cooldown/ordinary worker wake recovery from a staged position checkpoint. Seven new and five previous selected tests passed; 27 distinct native shared-library replay fixtures reproduced byte-identically; see `ENGINEERING_V35_8D4D2G3D48.md` for precise evidence, limitations and reproduction. Earlier feature modes remain unchanged; full qualification is outstanding.

## v0.35.8d.4d.2g.3d.47 — bounded offset staircase emergency access

Opt-in `df_enable_mixed_level_access` (feature 134, ABI 1, envelope 93, journal command 119): up to three monotonic vertical stair steps and two off-level open horizontal steps within the existing eight-step route limit, counted prefix discovery, persistent active reservations, public cancellation and repair. Five new and nine previous selected tests pass; 18 shared-library replay fixtures reproduce byte-identically. Eight concurrent rescue routes in a 1,000-worker world reached the existing reservation cap; all eight victims survived. Not fully qualified; see `ENGINEERING_V35_8D4D2G3D47.md` for evidence and limitations.

## v0.35.8d.4d.2g.3d.46 — stacked emergency staircase approaches

Opt-in `df_enable_stacked_access` (feature 133, ABI 1, envelope 92, journal command 118): up to three consecutive directed stair transitions, persistent active cross-level rescue routes, immediate interruption and repair, and 1,000-worker mixed-level qualification. Nine selected CTest entries and twelve native replay fixtures passed. See `ENGINEERING_V35_8D4D2G3D46.md` for precise limitations and `ENGINEERING_ROADMAP.md` for current execution priorities.

## v0.35.8d.4d.2g.3d.3

Graph-enabled localized navigation chunk invalidation, warm-cache/reference microbenchmark, repeated floor/platform salvage reuse and destruction. All 18 selected native suites passed; see `ENGINEERING_V35_8D4D2G3D3.md` and `validation/ctest-debris3-all-final.txt` for evidence and limitations.

## v0.35.8d.4d.2g.3d.2

Opt-in physical floor, platform and bridge salvage with original masonry-kit provenance. Feature 89, ABI 1, envelope 65, journal command 91. See ENGINEERING_V35_8D4D2G3D2.md for qualification and limitations.

## v0.35.8d.4d.2g.3d.2

Opt-in floor/platform/bridge material provenance and original kit salvage; feature 89, ABI 1, envelope 65, journal command 91. See ENGINEERING_V35_8D4D2G3D2.md and validation/ctest-surface-debris-all-final.txt (18/18 selected tests passed).

## v0.35.8d.4d.2g.3d.1

Original masonry-kit reuse across two columns, provenance auditing and checkpoint validation; see ENGINEERING_V35_8D4D2G3D1.md.

# v0.35.8d.4d.2g.3d — targeted column debris recovery

Opt-in `df_enable_structural_debris` (feature 87): recover original column masonry-kit identity after graph failure. See ENGINEERING_V35_8D4D2G3D.md for tested scope and limitations.

# FortressEngine v0.35.8d.4d.2g.3b

Current increment: [Graph-aware physical structural failure](ENGINEERING_V35_8D4D2G3B.md). Feature 85; ABI 1; envelope 63; journal 89. Two new dry/wet graph failure branches and 14 selected native suites passed; standalone Linux shared library compiled. Graph-enabled rescue/industrial recovery and localized invalidation remain outstanding. Earlier sections are historical.

# FortressEngine v0.35.8d.4d.2g.2d

Current increment: [Concurrent disaster and wet cascading collapse qualification](ENGINEERING_V35_8D4D2G2D.md). Feature 82; ABI 1; save envelope 61 for combined worlds; 15 hydrology branches and 11 selected native suites passed. All three collapse paths qualified, including deferred retry. Standalone Linux shared library compiled. Full-suite, Windows and Unity qualification remain outstanding. Earlier sections are historical.

# FortressEngine v0.35.8d.4d.2g.2c.3

Current increment: [Coupled flooded emergency recovery](ENGINEERING_V35_8D4D2G2C3.md). Feature 81; ABI 1; save envelope 61 for combined worlds; eight hydrology experiment branches and 11 selected native suites passed. Standalone Linux shared library compiled. Cascading wet-collapse and longer stress qualification remain pending. Earlier sections are historical.

Previous increment: [Integrated structural hydrology and qualification](ENGINEERING_V35_8D4D2G2C2.md).

# FortressEngine v0.28

Current increment: [ENGINEERING_V28.md](ENGINEERING_V28.md) — conservative isolated phase transitions, water thermal advection and coupled material accounting. Earlier notes below are historical.

# FortressEngine v0.26

Current increment: [ENGINEERING_V26.md](ENGINEERING_V26.md) — unrestricted flood persistence, deterministic hazard response, submerged resource recovery and cyclic flood qualification. For the latest contract consult the current header and engineering notes; older README sections below are historical.

# FortressEngine v0.11

See [ENGINEERING_V10.md](ENGINEERING_V10.md) for the current hierarchical route-query API, evidence and limitations. Earlier notes below are historical.

# FortressEngine v0.2 update

See [ENGINEERING_V02.md](ENGINEERING_V02.md) for the current persistence/chunk contract and validation. The original v0.1 notes below are historical where they conflict with the v0.2 increment.

# FortressEngine 0.1 — native simulation for Unity

A C++17 reimplementation of selected systems from the supplied MIT-licensed dwarf-fortress-simulation repository, commit d1c3c40c13e258d1539ef5d5bdb56cfc093ddec2. Original license retained. This is a working first increment, not a full parity port or the commercial Dwarf Fortress engine.

## Windows / Unity

Prerequisites: CMake 3.20+, Visual Studio 2022 with Desktop development with C++, Windows x64 Unity editor/project. In PowerShell at package root:

```powershell
.\Build-Windows.ps1
```

Copy the contents of `Unity/Assets` into your Unity project's Assets directory. Select the DLL in Unity and configure plugin import for Windows x86_64 Editor and Standalone. Create an empty GameObject, add `FortressSimulation` and `FortressDebugView`, and enter Play mode. Enable Gizmos in Scene view (or Game view) for the diagnostic display. The OnGUI panel allows mining and production. Click Designate east wall; queue two iron bars before forging one pickaxe. The sample is a debug view rather than a production renderer. No Unity license is required for the native CMake build. Windows and Unity execution have not been tested here.

Linux native verification:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Contract

`include/fortress.h` is the public C ABI, version 1. Unity owns the native handle and calls on one thread. No C++ object layout, STL containers or allocated native buffers cross the boundary. Copy snapshots into caller-owned arrays. The native engine never invokes Unity callbacks. `df_step` advances integer ticks (100 ms of simulation per tick); Unity accumulates real time and caps catch-up at eight ticks per frame while retaining backlog. Command calls take effect immediately between ticks. Coordinates are x,y horizontal and z vertical; Unity maps to (x,z,y). Layer indexing is y*width+x. Needs are hundredths of a point, so 3000 means 30/100. Mood/stress are 0–10000 normalized units. A failed step (-3) may leave partial changes; discard/reset the world rather than retrying. No concurrent access, persistence, or replay log yet. Config limits: 4–256 width/height, 3–64 levels, 0–1000 dwarves; these are bounds, not performance guarantees. Initial dwarves may overlap and no occupancy restrictions apply.

## Source traceability and implementation decisions

| Original source | Native status |
|---|---|
| core/config.py, core/game_engine.py | 10 Hz fixed ticks, source material IDs, seeded world and update loop; rendering removed from native simulation |
| world/world_generator.py, world/world_state_simple.py | Dense flat 3D grid, hardness, ore and temperature; intentionally simple flat terrain and starting wall rather than original Perlin/biome/history generation |
| entities/dwarf_simple.py | Five needs with source decay rates, mood, stress, health, stamina, mining/crafting/farming skill fields; names, age, personality, trauma, combat skill and personal inventory not ported |
| ai/decision_tree_simple.py, ai/dwarf_ai.py | Need threshold 30, eating/drinking/sleep/social/wander and mining decisions; resource consumption uses global inventory rather than location-aware search |
| ai/pathfinding_simple.py | Bounded A* (1000 expansions), integer costs and stable tie-breaking; changed to four horizontal neighbors, stairs required on both ends of vertical edges; corrected original permissive solid-tile passability predicate |
| resources/resource_manager.py, resources/production_chain.py | Source iron smelting, tool forging and food preparation inputs/outputs/times; functional FIFO production with consumption at start; no worker/skill gating, physical stockpiles, spoilage or hauling yet |
| simulation/physics_engine.py | Original fluid/heat/structure routines are placeholders; native dynamic physics deferred; water and temperature fields only |
| ai/relationship_system.py | Original placeholder; basic nearby social satisfaction added, no relationship graph |
| utils/save_system.py, utils/spatial_partition.py, utils/history_generator.py | Not ported; no save compatibility, spatial acceleration or history generation |
| gui/, rendering/ | Replaced with Unity C# debug consumer, no full GUI parity |

Mining designations are reserved by one dwarf, work is performed from a horizontal adjacent open tile, hardness sets work duration, and extracted ore/stone enters global inventory. Reservations survive need interruptions. Mining target scans and A* allocation are intentionally simple; a distant target may exceed the search budget. No job cancellation, construction, falling, realistic surface support or starvation recovery for dead agents. Global food/drink starting stocks are finite. Production queues can block behind missing inputs. Determinism demonstrated for identical seed/commands on one Linux build; cross-platform equivalence is not verified.

## Validation and next milestones

Linux GCC 14.2 Release build and CTest passed (1 test executable with multiple assertions): ABI version, bounds, small buffer rejection, mining, recipes, snapshot equality for 450 single ticks vs one batch, walkable dwarf positions. No Windows DLL or Unity player built in this environment. Next: native Windows + Unity smoke test, state serialization/versioning and command replay, chunked world and job index, persistent path cache, physical items/stockpiles/hauling and workshops, Perlin terrain/biomes, fluids/heat/structure, combat and relationships. Add per-system regression tests and performance benchmarks before targeting large fortresses.

## v0.3 additions
See ENGINEERING_V03.md for replay contract, transient chunk revisions, Unity chunk view, benchmark limitations and outstanding work. Feature version is now 3; ABI and save format remain 1. Build with the existing script. Run fortress_benchmark from the build output directory for a small native timing smoke test.

## v0.4 scheduling and navigation

See [ENGINEERING_V04.md](ENGINEERING_V04.md) for the implementation, caveats and benchmark scope. `df_feature_version()` returns 4. New APIs: `df_copy_jobs(world, NULL, 0)` returns job count; provide a caller-owned DFJob array to retrieve a snapshot. Worker 0 means unassigned. `df_get_work_stats` returns last tick's search/expansion/cache/defer/candidate counters. Corresponding C# bindings are in FortressNative.cs. Run `scalability_benchmark` in the build output to reproduce the 100/500/1000 dwarf scenarios. Save encoding remains version 1, but replay results across feature versions are not guaranteed.

## v0.5 update

See ENGINEERING_V05.md for verified changes and outstanding work. New additive ABI functions: `df_connected` (1 connected, 0 disconnected, negative error), `df_get_nav_stats`, `df_cancel_mine`, `df_copy_job_details` (NULL output queries count). Job detail kind 1 mining / 2 production; state 0 queued / 1 reserved / 2 started. Production IDs are queue ordinals. Feature version 5, ABI/save version 1. Unity P/Invoke bindings included; Windows/Unity not tested. Connectivity rebuild cost is outside the A* expansion budget; see benchmark evidence before using large maps.

## v0.6 incremental connectivity

See ENGINEERING_V06.md. Connectivity is built once on create/load and maintained through union-by-size updates on excavation and stair addition. Existing ABI/save version 1 retained; feature version 6. Six native test suites passed. Full hierarchical/resumable routing remains pending.

## v0.7 resumable navigation

See ENGINEERING_V07.md for changes, validation and limitations. Feature 7, ABI 1, save format 2 (loads v1). Search frontier and complete route retained per worker; topology changes clear routes. Save stores reconstruction metadata. `df_get_work_stats` expansions now count queue pops and cache hits include resumed searches. Run `navigation_stress` for 1,000 reachable mining jobs over 10,000 ticks. Full hierarchical routing remains pending.

## v0.8
See ENGINEERING_V08.md for dynamic topology editing, compatibility and validation.

## v0.9 — Chunk-local connectivity
See ENGINEERING_V09.md for the region graph, diagnostics and qualification. ABI 1 and save format 2 remain unchanged.

## v0.11 autonomous hybrid navigation

See [ENGINEERING_V11.md](ENGINEERING_V11.md). Feature version 11, save version 3, ABI version 1. Portal worker integration is experimental and has a measured job-throughput regression; flat search fallback remains available.

## v0.12 navigation productivity recovery

See [ENGINEERING_V12.md](ENGINEERING_V12.md). Feature version 12, ABI 1, save format 3. Large populations use flat A*; small worlds may use hierarchical routes with weighted local refinement. Existing 1000-job benchmark returns to completion tick 277. Windows/Unity validation and sustained workload qualification remain pending.


## v0.13 physical economy

See [ENGINEERING_V13.md](ENGINEERING_V13.md). Designating the first stockpile enables physical mining drops, exclusive item and storage reservations, and autonomous hauling. Feature version 13, ABI 1, save v4 for physical worlds (v3 otherwise). Physical stock is separate from legacy production inventory. Use `economy_tests` and `economy_stress` to reproduce validation. Unity bindings and optional Gizmo view included; Windows/Unity runtime remain unverified.

## v0.14: physical construction and stoneworking

Enable physical resources with a stockpile. Use `df_designate_wall` to queue a wall consuming one physical stone or block; `df_designate_stonework` creates a free station and `df_queue_stone_block` queues a one-stone-to-one-block recipe. `df_cancel_wall` cancels either pending order. `df_copy_construction` and `df_copy_workshops` expose snapshots. Unity equivalents: `DesignateWall`, `DesignateStonework`, `QueueStoneBlock`, `CancelConstruction`, `CopyConstruction`, `CopyWorkshops`. Immediate `PlaceWall` remains an editor primitive. See ENGINEERING_V14.md for limitations and validation, including save format 5 and new item states. Run `construction_tests` for the physical construction and manufacturing regression.

## v0.15
Initial two-input masonry-kit manufacturing; see ENGINEERING_V15.md for API, evidence and limitations.

## v0.16
See ENGINEERING_V16.md for registry-backed recipes, physical metallurgy, material indexing and qualification results.

## v0.17
See [ENGINEERING_V17.md](ENGINEERING_V17.md) for persistent farm plots, autonomous seed planting, automatic growth/harvest, renewable seeds, the crop registry, worker-death and competing-order qualification, Unity bindings, save version 8 and the continuously requeued farming benchmark. This is farming infrastructure; food and drink consumption remain abstract. Build-Windows.ps1 writes binaries under `build-win/Release` and stages the native DLL into the Unity plugin folder.

## v0.18 physical nutrition
See [ENGINEERING_V18.md](ENGINEERING_V18.md) for full scope and qualification. Physical nutrition is explicit opt-in (`df_enable_physical_nutrition`, C# `EnablePhysicalNutrition`) after designating a stockpile. Queue registered recipe 6 for crop-to-meal or 7 for crop-to-drink at a generic stoneworking station. Needs consume physical crops/meals/drinks only in this mode. Supply initial seeds and requeue planting and manufacturing as orders finish; no automatic requeue yet. Save v9, ABI 1, feature 18. The eight-dwarf renewable scenario passes 10,000 ticks; the 1,000-dwarf survival benchmark fails and is retained as evidence. See validation/nutrition-stress-v18.txt. Windows and Unity runtime remain unverified.

### v0.21 long-horizon economy (opt-in)

After enabling physical nutrition, call `df_enable_long_horizon(world)` (Unity: `EnableLongHorizon()`) to enable deterministic consumed-slot reuse and soft population-scaled automatic production targets. Public item IDs are no longer equivalent to storage indices in this mode. `df_get_economy_stats` / `TryGetEconomyStats` expose lifetime counters since activation. See ENGINEERING_V21.md for qualification and limitations.

Run `long_horizon_stress 3 42 verify` for a 50,000-tick survival and replay experiment, or `long_horizon_stress 3 43` and `long_horizon_stress 3 44` for other tested seeds. Arguments are initial provisions per dwarf per type, seed, and optional verify flag.

### v0.22: geological worlds (opt-in)
Use `df_create_profile(&config, 1)` or enable `geologicalTerrain` in the Unity simulation inspector (minimum 16x16x8). Profile 0 remains the legacy default. `df_get_generation_profile` reports the saved profile. Profile 1 includes a central plateau, exposed starter mineral seams and a dry stair shaft. See ENGINEERING_V22.md. Run `geology_tests` and `geological_economy_stress 3 43 verify` for terrain and population qualification.

### v0.23: isolated hydrology (opt-in)

See [ENGINEERING_V23.md](ENGINEERING_V23.md). Configure zero population and no stockpiles, call `df_enable_hydrology`, then `df_add_water`, `df_drain_water` and `df_fluid_excavate` for controlled water experiments. Water uses depths 0–7 and changes chunk revisions. Populated flood simulation is intentionally disabled. Run `fluid_tests` for qualification.

### v0.24: protected populated hydrology and persistent hydraulic boundaries

See [ENGINEERING_V24.md](ENGINEERING_V24.md). Call `df_enable_populated_hydrology` on an initially dry world for conservative worker/item/plot protection, adjacent evacuation, and route invalidation. `df_set_hydraulic_boundary` configures an accounted source (1), drain (2), or removal (0) in either hydrology mode. This is not unrestricted submerged-entity simulation. Run `populated_fluid_tests` and `populated_fluid_stress 3 42 verify`.

### v0.27 isolated thermal experiments

Use a zero-population dry world. Enable isolated hydrology, then `df_enable_thermal`. Add heat/magma or drain/cool using the additive APIs in `include/fortress.h`; query `df_copy_thermal_layer` for visualization. Unity wrappers include `EnableThermal`, `AddHeat`, `RemoveHeat`, `AddMagma`, `DrainMagma` and `TryCopyThermalLayer`. The chunk view has an optional `showTemperature` inspector toggle. Run `thermal_tests` or all CTest suites. Water and populated thermal operation are intentionally rejected; phase transitions are not implemented. See `ENGINEERING_V27.md` for equations, restrictions and qualification evidence.

## v0.29 partial milestone
Opt-in conservative vapor transport; see ENGINEERING_V29.md. Populated thermal mode remains disabled.

## v0.30 partial populated thermal milestone
Conservative thermal hydraulic sources, drains and pumps are available in isolated vapor-enabled phase worlds (feature 30). See [ENGINEERING_V30.md](ENGINEERING_V30.md) and `thermal_hydraulic_tests`. Populated thermal mode is still prohibited.

## v0.31 — Populated thermal initialization
See ENGINEERING_V31.md. Opt-in via df_enable_unrestricted_hydrology then df_enable_populated_thermal on a dry world. Experimental: heat hazards and large-population qualification remain pending. Native 32/32 regression suites passed.

## v0.32
Opt-in thermal hazards: see ENGINEERING_V32.md and thermal_hazard_tests.

Safe thermal routing and localized population benchmark: see ENGINEERING_V33.md, safe_thermal_route_tests and thermal_economy_stress.

## v0.34.1
See ENGINEERING_V34_1.md for opt-in environmental telemetry, ABI and qualification limitations.

## v0.34.2
Expanded environmental telemetry regression coverage; see ENGINEERING_V34_2.md and validation/linux-v342.txt.

## v0.34.3
Dense thermal benchmark: `thermal_economy_stress 3 42 verify thermal-dense`. See ENGINEERING_V34_3.md for failed sustainability and passed accounting/replay results.

### v0.35.1 structural prototype
See [ENGINEERING_V35_1.md](ENGINEERING_V35_1.md). Standalone dry-grid support and collapse test; not yet integrated into DFWorld.

### v0.35.2
Authoritative isolated dry-world structural mode, conservative collapse, structural stats, save envelope 26 and command 53. See ENGINEERING_V35_2.md.

## v0.35.3
Opt-in incremental structural scheduler: see ENGINEERING_V35_3.md. Run structural_schedule_tests and structural_schedule_stress.

### v0.35.4 initial populated cave-in impacts
`df_enable_populated_structural` enables dry worker-only structural simulation; `df_get_structural_impact` retrieves cumulative damage statistics. Occupied destinations defer rock displacement. See ENGINEERING_V35_4.md for restrictions and qualification.

## v0.35.5
Combined populated and incremental structural modes (feature 39, save envelope 29). See ENGINEERING_V35_5.md for qualification and limitations.

## v0.35.6
Opt-in structural emergency evacuation; see ENGINEERING_V35_6.md. Six structural suites passed on Linux Release.

## v0.35.7a
Derived structural occupancy index; see [engineering notes](ENGINEERING_V35_7A.md).

### v0.35.7b
Opt-in localized structural retries (feature 41): see ENGINEERING_V35_7B.md and validation/structural-v357b.txt.

### v0.35.7c structural cooldown
After enabling populated, incremental and localized structural modes, call `df_enable_structural_cooldown` (Unity: `EnableStructuralCooldown`, feature >=42). This limits repeated crushing damage per worker to once per 10 ticks. See ENGINEERING_V35_7C.md and validation logs.

## v0.35.7d
Configurable populated structural benchmark: `structural_population_stress 1000 200 3`. See ENGINEERING_V35_7D.md and validation/population-v357d.txt.

### v0.35.8a
Standalone burial ledger and qualification: see [ENGINEERING_V35_8A.md](ENGINEERING_V35_8A.md). Native engine behavior and ABI unchanged.

### v0.35.8b.1
Strict complete-population burial ledger validation; see ENGINEERING_V35_8B1.md. Native world integration remains pending.

### v0.35.8b.2
Opt-in authoritative burial via `df_enable_burial` after structural cooldown activation. See ENGINEERING_V35_8B2.md.

## v0.35.8b.3
Opt-in continuous burial survival damage and individual telemetry. See ENGINEERING_V35_8B3.md.

### v0.35.8c.2
Bounded rescue pathfinding and native rescue regression; see ENGINEERING_V35_8C2.md.

### v0.35.8c.3
Standalone concurrent rescue reservation manager; see ENGINEERING_V35_8C3.md.

### v0.35.8c.4
Opt-in concurrent rescue scheduling: see ENGINEERING_V35_8C4.md.

## v0.35.8c.5b
Standalone resumable rescue BFS: see ENGINEERING_V35_8C5B.md and rescue_frontier_tests. Native frontier integration pending.

### v0.35.8c.5b.1
Opt-in authoritative persistent rescue navigation (feature 48): see ENGINEERING_V35_8C5B1.md for activation, test evidence and limitations.

## v0.35.8c.5c.1
Deadline-aware persistent rescue discovery ranking; see ENGINEERING_V35_8C5C1.md and validation logs.

See ENGINEERING_V35_8C5C4.md for controlled rescue policy comparison and recovered discovery checkpoint qualification.

See ENGINEERING_V35_8C5D.md for vertical rescue integration and qualification limits.

## v0.35.8c.5d.1
Added vertical checkpoint and protected staircase regression. See ENGINEERING_V35_8C5D1.md.

## v0.35.8c.6
Concurrent rescue stress fixture and measured results: see ENGINEERING_V35_8C6.md and validation/rescue-stress.csv.

## v0.35.8c.6a
Adversarial vertical rescue test: `structural_rescue_adversarial_tests`. See ENGINEERING_V35_8C6A.md for measured results and limitations.

### v0.35.8c.6a.1
Eight concurrent persistent frontier saturation regression; see ENGINEERING_V35_8C6A1.md.

### v0.35.8c.6b
Rescue ranking and derived route caching; optional stress profiling. See ENGINEERING_V35_8C6B.md for measured results and limitations.

## v0.35.8c.6b.1
Combined adversarial population regression: see ENGINEERING_V35_8C6B1.md. Performance and determinism pass; survival 10/100, unresolved.

### v0.35.8c.6b.2
See [ENGINEERING_V35_8C6B2.md](ENGINEERING_V35_8C6B2.md) for lifecycle diagnostics and limitations. Run `structural_rescue_lifecycle_tests` in a writable working directory to emit CSV traces.

## v0.35.8c.6b.3
Configurable rescue capacity (8/16/32/64), feature 49, envelope 39 for expanded capacity. See ENGINEERING_V35_8C6B3.md and validation/capacity.csv.

### Adaptive rescue capacity (v0.35.8c.6b.4)
Opt in using `df_enable_adaptive_rescue` after persistent rescue activation (native feature 50). See ENGINEERING_V35_8C6B4.md.

### Deadline-aware reservation reassessment (v0.35.8c.6b.5)
Adaptive rescue mode rejects candidates whose optimistic travel plus excavation exceeds the remaining living ticks, reassesses active reservations using remaining excavation work, and rejects discovered routes that cannot finish in time. Rescue executes before burial damage, so equality is feasible. See ENGINEERING_V35_8C6B5.md and validation/ctest-deadline.txt. This changes adaptive-mode replay semantics relative to older builds, without changing the binary save schema.

### v0.35.8c.6b.6
Adaptive rescue now invalidates frontiers by conservative local topology dependencies; see ENGINEERING_V35_8C6B6.md.

### v0.35.8c.6b.7
Adaptive rescue failure cooldown and save envelope 41; see ENGINEERING_V35_8C6B7.md.

### v0.35.8c.6b.8
See ENGINEERING_V35_8C6B8.md and validation/ablation.csv for comparative survival qualification.

### v0.35.8d: structural loose-resource burial

Structural worlds can explicitly place loose resources with `df_supply_structural_item` (feature 52; Unity `SupplyStructuralItem`). `df_copy_items` returns state 10 when solid terrain covers an item, and state 0 when uncovered; unique IDs and quantities are preserved. Envelope 42 persists structural resources and journal command 67 reproduces placement. Stockpiles, hauling and physical economy remain isolated in structural mode. See `ENGINEERING_V35_8D.md` and `validation/ctest-resource-compat.txt` for targeted Release qualification.

## v0.35.8d.1a
Structural loose-resource accessibility indexes now follow terrain changes and are rebuilt on envelope-42 restoration. See ENGINEERING_V35_8D1A.md.

### v0.35.8d.1b
Derived spatial resource index for isolated structural items; see ENGINEERING_V35_8D1B.md.

### v0.35.8d.1d
Opt-in structural hauling (native feature 54, command 70, save envelope 44). See [engineering notes](ENGINEERING_V35_8D1D.md) and validation/ctest-hauling-compat.txt.

### v0.35.8d.1e
Structural hauling cancellation accessibility fix and emergency contention regression; see ENGINEERING_V35_8D1E.md.

### v0.35.8d.1f
Integrated falling-rock carrier burial, autonomous rescue and resource redelivery regression: see ENGINEERING_V35_8D1F.md.

### Destructible structural stockpiles (v0.35.8d.2)
After enabling structural hauling, call `df_enable_destructible_stockpiles` (Unity `EnableDestructibleStockpiles`, feature 55). Falling rock can bury destinations; stored items retain their identities and become inaccessible until excavated. Save envelope 45; journal command 71. Protected stockpiles remain the default. See ENGINEERING_V35_8D2.md.

### v0.35.8d.3
See ENGINEERING_V35_8D3.md for integrated disaster recovery regression and qualification limitations.

Structural nutrition: see ENGINEERING_V35_8D4A.md.

### v0.35.8d.4b
Opt-in structural nutrition reservations: `df_enable_structural_nutrition_reservations`, feature 57, envelope 47, journal 73. See ENGINEERING_V35_8D4B.md.

### Structural kitchen (v0.35.8d.4c.1)
Enable structural hauling and structural nutrition, designate one kitchen with `df_designate_structural_kitchen`, queue positive counts with `df_queue_structural_meals`, and supply loose crop type 9. Workers carry crops to the kitchen and process them for ten ticks; output is a loose meal type 10. Optional destructible stockpile mode permits kitchen collapse. See ENGINEERING_V35_8D4C1.md for qualification and limitations.

### v0.35.8d.4c.2
Generalized structural workshops and production-first bounded scheduling; see ENGINEERING_V35_8D4C2.md. Native feature 59, envelope 49.

## v0.35.8d.4c.3a
Stored-input collection and stoneworking: see ENGINEERING_V35_8D4C3A.md.

## v0.35.8d.4c.3b
Transactional iron smelting (recipe 4), feature 61, envelope 51. See ENGINEERING_V35_8D4C3B.md and validation/ctest-smelting-final.txt.

### v0.35.8d.4c.3c
Recipe-driven two-input production and recipe 5 (iron bar + coal -> pickaxe, 30 ticks). Bounded rotating input candidate probes, feature 62, envelope 51 retained. See ENGINEERING_V35_8D4C3C.md for qualification and limitations.

### v0.35.8d.4c.3d
Quantity-aware structural crafting, masonry kit recipe 6, envelope 52, feature 63. See ENGINEERING_V35_8D4C3D.md for measured qualification and outstanding compatibility gates.

### v0.35.8d.4c.4a
Inventory targets and deterministic prerequisite planning: see ENGINEERING_V35_8D4C4A.md.

### v0.35.8d.4c.4b
Opt-in industrial order reconciliation, manual/automatic ownership, deterministic workshop balancing and save envelope 54. See ENGINEERING_V35_8D4C4B.md.

## Physical construction (feature 66)
Recipe 7 stages one masonry kit and builds the adjacent +X wall; queue one order. See ENGINEERING_V35_8D4D1.md.

### v0.35.8d.4d.2a
Explicit wall targets and four-direction staging: see ENGINEERING_V35_8D4D2A.md and validation/*orientation*.txt.

### v0.35.8d.4d.2b
Explicit construction-site clearance uses existing physical hauling and waits for accessible ordinary stockpile capacity. See ENGINEERING_V35_8D4D2B.md and validation logs.

### v0.35.8d.4d.2c
Opt-in dynamic construction staging, feature 69, envelope 56, journal 81. See ENGINEERING_V35_8D4D2C.md.

### v0.35.8d.4d.2d
Opt-in resilient hauling reconciliation, feature 70, save envelope 57 and command 82. See ENGINEERING_V35_8D4D2D.md.

### v0.35.8d.4d.2e
Persistent latest-leg logistics records and read-only ownership auditing (feature 71, envelope 58, journal 83). See ENGINEERING_V35_8D4D2E.md and validation/*audit*.txt for executed qualification and limitations.

### v0.35.8d.4d.2f
Physical directional staircase construction: see ENGINEERING_V35_8D4D2F.md and validation/*stairs*.txt.

### v0.35.8d.4d.2g
Physical infrastructure recipes and local support checks (partial); see ENGINEERING_V35_8D4D2G.md.

### v0.35.8d.4d.2g.1
Opt-in surface-aware navigation and physical bridge-dependent logistics. See ENGINEERING_V35_8D4D2G1.md and validation/*surface*.txt.

### v0.35.8d.4d.2g.2
Opt-in surface gravity: see ENGINEERING_V35_8D4D2G2.md and validation/*gravity*.txt.

### v0.35.8d.4d.2g.2a
Gravity safety and rescue assignment cleanup: see ENGINEERING_V35_8D4D2G2A.md and validation/*gravity-safety*.txt.

### v0.35.8d.4d.2g.2b
Emergency gravity: remote held input recovery and fatal interruption classification; see ENGINEERING_V35_8D4D2G2B.md.

## v0.35.8d.4d.2g.2c

Feature 78: held-input connectivity reconciliation and autonomous manufacturing recovery. See ENGINEERING_V35_8D4D2G2C.md and validation/ctest-recovery-all.txt (5/5 selected suites passed). Emergency rescue closure remains partial.

## v0.35.8d.4d.2g.2c.1

Current increment: [ENGINEERING_V35_8D4D2G2C1.md](ENGINEERING_V35_8D4D2G2C1.md). Feature 79, ABI 1, envelope 60, journal 87. Surface-aware rescue pathfinding, actual falling-rescuer replacement and directional staircase delivery under gravity validated by public-command regressions. Flooded entity landing fixture validated; structural/hydrology joint activation remains blocked. Six selected native suites passed; full suite not run.

## v0.35.8d.4d.2g.3

Feature 83, ABI 1, envelope 62, journal 88. Opt-in vertical foundation connectivity and deep support loss qualification. See [engineering report](ENGINEERING_V35_8D4D2G3.md) and `validation/ctest-foundation-all.txt` (12/12 selected suites passed). Generalized horizontal support, column destruction provenance and incremental graph updates remain outstanding.

### v0.35.8d.4d.2g.3a
Opt-in generalized support graph (feature 84, envelope 63, journal 89); see ENGINEERING_V35_8D4D2G3A.md and validation/ctest-graph-all.txt.

### v0.35.8d.4d.2g.3c
Feature 86, ABI 1, envelope 63, journal 89. Bounded derived foundation dependency cache, chunk-revision invalidation, graph-enabled rescue/industrial recovery, actual graph-induced flooded held-input recovery and nominal column kit record accounting. See [engineering report](ENGINEERING_V35_8D4D2G3C.md) and `validation/ctest-graphcache-all-final.txt` (16/16 selected suites passed). Physical debris conservation, graph-induced burial qualification, localized navigation invalidation and full-suite qualification remain outstanding.

### v0.35.8d.4d.2g.3d.4
Feature 91, ABI 1, envelope 65, journal 91. Foundation support certificates, remote graph-surface rescue frontier invalidation, cross-chunk collapse with all-pairs navigation partition comparison, and original material salvage/replay. See [engineering report](ENGINEERING_V35_8D4D2G3D4.md) and `validation/ctest-debris4-all.txt` (18/18 selected tests passed). Full native suite and Unity/Windows builds remain outstanding.

### v0.35.8d.4d.2g.3d.5
Feature 92, ABI 1, opt-in envelope 66 and journal command 92. Enable `df_enable_debris_impact` at tick zero after surface debris, burial survival and rescue pathfinding are enabled. Deterministic falling masonry burial, rescue, original cargo recovery and bridge material reuse. See [engineering report](ENGINEERING_V35_8D4D2G3D5.md) and `validation/ctest-debris5-selected.txt` (9/9 freshly executed tests passed; emergency gravity build timed out; full qualification outstanding).

### v0.35.8d.4d.2g.3d.6
Feature 93, ABI 1, opt-in envelope 67 and journal command 93. Enable `df_enable_flooded_debris_impact` at tick zero after debris impact and unrestricted hydrology. Wet masonry impacts injure and interrupt without removing water or creating solid rubble. Actual assigned-rescuer burial and industrial transaction recovery qualified with public commands. See [engineering report](ENGINEERING_V35_8D4D2G3D6.md) and `validation/ctest-debris6-selected.txt` (5/5 freshly executed suites passed, including the emergency gravity retry; full qualification remains open).

### v0.35.8d.4d.2g.3d.7
Feature 94, ABI 1, opt-in envelope 68 and journal command 94. Physical wall and directional staircase material provenance and salvage. See [engineering report](ENGINEERING_V35_8D4D2G3D7.md).

### v0.35.8d.4d.2g.3d.8
Feature 95, ABI 1, opt-in envelope 69 and journal command 95. Enable `df_enable_staircase_support` at tick zero after built kit provenance. Foundation-dependent physical staircases, cascading destruction, original UID recovery and reuse, construction support revalidation and reverse indexing of cached foundation certificates. See [engineering report](ENGINEERING_V35_8D4D2G3D8.md) and `validation/ctest-stair-support38.txt` (6/6 freshly executed suites passed; full qualification open).

### v0.35.8d.4d.2g.3d.9
Feature 96, ABI 1, envelope 69, journal 95. Live structural support certificates and reverse chunk dependencies; integrated cross-chunk collapse and wall/staircase debris rescue and exact material reuse. See [engineering report](ENGINEERING_V35_8D4D2G3D9.md).

### v0.35.8d.4d.2g.3d.10
Feature 97, ABI 1, envelope 69, journal 95. Deterministically ordered structural failure worklists under existing staircase support mode. Mixed collapse, populated-world candidate counts, construction pressure and feature-96/97 replay equivalence are qualified. Nine selected native CTest suites passed; the 24-job construction-pressure case remained incomplete and the small measured edit timing did not improve. See [engineering report](ENGINEERING_V35_8D4D2G3D10.md) and `validation/fe310-ctest.txt`.

### v0.35.8d.4d.2g.3d.11
Feature 98, ABI 1, opt-in envelope 70 and journal command 96. Activate `df_enable_fair_construction_scheduling` at tick zero after staircase support. Bounded ordinal workshop rotation and staging-local construction kit preference resolve the previous 24-order scheduling stall. All 24/32/64-order new-mode fixtures complete with 64–512 workers. Seven selected suites passed; legacy journal replay comparison, full qualification limitations and reproduction instructions are in [engineering report](ENGINEERING_V35_8D4D2G3D11.md) and `validation/fe311-ctest.txt`.

### v0.35.8d.4d.2g.4.51
Feature 218, ABI 1, opt-in envelope 167 and journal command 202. `df_enable_concurrent_topology_recovery` / `EnableConcurrentTopologyRecovery()` protects peer route connectivity from horizontal excavation support loss and services a dormant secondary goal with the primary slot idle. The original dual-worker failing fixture now completes both kits at tick 675 after both workers excavate. See [engineering report](ENGINEERING_V35_8D4D2G4_51.md) and `validation/stage456/release-gates.json`. Formal series closure remains open.


## v4.52 concurrent disaster interruption

See [engineering report](ENGINEERING_V35_8D4D2G4_52.md). Actual burial replacement assigned at tick 519; kit 4 installed, kit 5 not installed by 1160. Full disaster reconstruction and peer recovery remain open.

## v4.53 integrated concurrent burial reconstruction

See [engineering evidence](ENGINEERING_V35_8D4D2G4_53.md). Actual burial fixture recovers both original kits by tick 926; failed endpoint resumes by tick 1406. Primary-death recovery, mutual topology conflict liveness, exhaustive hazard rollback, large-world rollback memory/latency and complete platform qualification remain open. Next v4.54: close those remaining recovery/liveness defects and begin measured large-world qualification.


## Roblox integration (RBX-001)

Opt-in local native HTTP gateway and Studio feasibility probe: [integration guide](integrations/roblox/README.md). Separate from the native version series; no core or Unity changes. Local GCC HTTP/direct/replay qualification passed; MSVC CI and Studio execution pending.
