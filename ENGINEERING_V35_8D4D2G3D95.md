# FortressEngine v0.35.8d.4d.2g.3d.95 — Qualification-only production freeze candidate

**CLOSURE_PRODUCTION_FREEZE_CANDIDATE_NATIVE_QUALIFICATION_OPEN / SERIES_OPEN**

## Production baseline
The v3d.94 archive passed CRC integrity; all 5,043 entries were compared against the working tree before changes. `src/engine.cpp` SHA-256 `aca24cfe9aa25fdf13202ff77b04eb505dc23fe957208847a1a9d1522962d72f` and the retained Linux shared library SHA-256 `66a376f6da65aade11ae5e0242e625d7fed87fda2534dae042ed1688f6d48aef` match v3d.94. All native production, public headers, managed bindings, registered tests, CMake inputs and replay fixtures remain unchanged. Feature 173, ABI 1, envelope 123, command 155, 231 exports. Freeze candidate; no formal release freeze or closure yet.

## Native qualification
GCC 14.2 Release `-O1 -DNDEBUG`; 9 completed selected build/test waves, 181 fresh distinct passing tests, 0 failed or incomplete in completed batches. Retained matching-source evidence: 102 passes from v3d.94 (101 JUnit cases and one recorded direct registered performance executable). Combined 283/390 distinct passes; 107 uncovered cases across 91 executable groups. These are not 283 freshly executed cases. Full build/test execution stopped before completion. All 296 replay paths, 231 exports, 30,000 ticks, 100 checkpoint cycles and prior performance/atomicity regressions are retained v3d.94 evidence, not fresh executions. A new source binding audit passes 231 signatures, 39 structures and 274 fields with byte-identical generated assertions. See stage395 batches and evidence register.

## Qualification infrastructure
`verify-frozen-evidence.py` verifies the frozen source/test/fixture manifest, registry, JUnit reports and hashes, and retained ABI/replay proof markers; rejects changed inputs or evidence, with a negative altered-JUnit check passed. This verifies evidence integrity and consistency, not independent authenticity or re-execution. `qualify-remaining-linux.sh --jobs 2` selects only groups containing uncovered cases, via the existing resumable runner. Planner executed successfully. Full runner not completed; selected runs do not assert final suite/platform acceptance. Windows script corrects stale version metadata, records and checks engine SHA-256, and requires 390 unique run-status JUnit cases without failure/error/skip. Windows script was not executed (Linux environment).

## Performance and memory
Retain v3d.94 results: 100 scan phases P95 0.081 ms, 30 cloned canonical maximum-world landing trials P95 0.824 ms, max 1.113 ms, requested scalar-new traffic max 26,057,952 bytes. Proposed latency thresholds met in measured scenarios. Allocation traffic is not isolated total peak live memory. No new performance run or arbitrary performance requirement added; formal disposition remains open.

## Closure decision
No new production changes. Continue only qualification or corrective work for demonstrated failures. Complete the remaining 107 cases, Windows/MSVC and licensed Unity acceptance, and formal performance/series closure. Use the Windows qualification status and actual logs, not a version number, to close the series. Full native and platform qualification not achieved.
