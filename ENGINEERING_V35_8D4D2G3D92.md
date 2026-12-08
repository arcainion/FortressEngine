# v0.35.8d.4d.2g.3d.92 — Scan-only rollback optimization

Status: **CLOSURE_SCAN_ROLLBACK_OPTIMIZED_LANDING_PERFORMANCE_OPEN**. Series OPEN. Feature 173, ABI 1, envelope 123, journal 155, 231 exports; no new gameplay or wire formats. Baseline v3d.91 source hash verified. Production changes confined to structural phase selection and frontier capacity preflight. All baseline files retained. No prior native regression passes counted on changed production source.

## Corrective implementation

Avoid the deep world image only when the incremental phase cannot reach a terrain displacement within its 4,096-operation budget. Stages 1 and 2 require at least one full budget remaining; stage 3 requires a full budget of existing frontier entries. Stage 4 prechecks the exact current collapse candidate predicate. Deferred retries, uncertain transitions and all possible collapse phases retain original deep rollback. Reserve the bounded maximum frontier growth before any scanner changes; rebuild occupancy using the existing prepare-and-swap index. Allocation failure during either preflight leaves canonical bytes unchanged. This relies on the validated scanner invariant that marked nodes enter the frontier at most once. No full tick atomicity claim. See production patch and tests.

## Qualification

GCC Release -O1 -DNDEBUG; 112/387 registered tests freshly passed, zero failed, 275 not run. Batches: 9 core closure, 52 linked regression cases, 2 new scan cases, 10 retained closure, 1 maximum-world landing, 38 tests across six resumable runner groups. 34 previously uncovered cases from the preceding two increments now pass, but historical passes do not qualify this changed build. All 296 retained replay fixtures passed in one public consumer execution, 231 native exports, 30,000 ticks, 100 checkpoint cycles. Binding audit 231 signatures, 39 structures, 274 fields. Whole-collapse sweep: 51 injected failures, no changed/unrestorable checkpoints or ownership/burial mismatches. New scanner sweep: 18 rejected allocations across stages 1/2/3/4 (4/5/5/4); restoration, successful retries and equivalence with original protected path all passed. Retained wide-region and multi-region evacuation tests passed.

## Performance

Maximum supported 256x256x64 world, 1000 workers, three paired stage-1 mark-reset phases: optimized mean 0.253 ms, deep rollback mean 180.278 ms (99.86% reduction); final checkpoints identical and restorable. Peak process RSS 2,378,916 KiB includes paired worlds and checkpoint operations. Actual landing retest: 2,071 preparation phases, one actual protected landing 519.785 ms, unprotected 0.146 ms; burial, audit, exact comparison and checkpoint restoration passed. Peak process RSS 2,048,148 KiB, checkpoint 155,318,680 bytes. These are separate workloads and not a statistically representative latency distribution. Concurrent tests/compilation may affect timings. Actual landing retains deep copy and remains a major performance concern. Proposed budgets (not agreed SLA): max-world scan p95 <=10 ms, landing p95 <=50 ms, incremental rollback peak memory <=256 MiB, under isolated matched workload with >=100 scan and >=30 landing samples. See performance-acceptance-proposal.json. These gates are not declared passed from this limited benchmark.

## Reproduction

`python3 validation/stage392/qualify-batches-linux.py --jobs 2` (387 cases, 187 groups); six selected groups actually ran and passed. Full runner not completed. Conventional `bash validation/stage392/qualification-linux.sh`. Windows runner `Qualify-WindowsUnity.ps1` now requires 387 native cases. Windows/MSVC and licensed Unity unavailable/not run. Formal production freeze deferred.

## Next v3d.93

Concentrate on the remaining actual-landing deep-copy latency. Investigate bounded transaction staging or localized undo/copy-on-write storage only with exhaustive rollback fault sweeps and successful checkpoint equivalence. Profile actual landings in isolated paired runs; measure incremental rollback memory independently of checkpoint/second world. Continue full native qualification and Windows/Unity release gates. No new gameplay families.
