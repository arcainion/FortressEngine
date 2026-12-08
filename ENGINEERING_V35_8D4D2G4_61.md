# v0.35.8d.4d.2g.4.61 — Complete frozen replay acceptance and direct native convergence

Qualification-only increment from v4.60. Exact v4.59 restricted-optimization Linux ELF retained; production C++ and managed sources, ABI, envelope and journal commands unchanged. Baseline archive CRC and all 1579 frozen inputs verified before execution. Final frozen input count: 1582.

## Completed qualification

- All 110 outstanding retained fixtures passed with clean child-process receipts, giving **433/433** against the exact frozen ELF (SHA-256 `a0cea4e73a9ab67f50f50d181bfe109927743a27343cc008a325e9e794714439`). Region full queue and closure full queue both passed on longer isolated retries; no assertion was relaxed. Four interrupted outer batches and the initial individual timeout are preserved in the logs. Only clean individual PASS receipts count. No reported byte mismatches.
- Previously timed-out sustainability recovery case passed in 41.449998 s: 1000 dwarves, 10000 ticks, all survived, 28054 harvests, 18000 consumed, full scenario replay and accounting passed. Mean tick 1.80243 ms, p95 3.95511 ms, max 63.7963 ms. Frozen linked native coverage is 107/589.
- Fresh restricted-O1 direct bridge atomicity build (Clang 17, -std=c++17 -O1 -DNDEBUG -w -fno-inline-functions -fno-vectorize -fno-slp-vectorize -DDF_BUILD -Iinclude). All 60 registered cases passed; executable hash and exact receipts retained. Slowest case 52.846542 s. Direct engine-source test executable is not linked to the frozen ELF.
- Fresh direct structural-frontier compaction build, same flags, all 13 registered cases passed. The direct executable incorporates the engine implementation and its own hash is recorded.
- 107 linked + 60 bridge direct + 13 frontier direct = **180/589** unique registered native cases with clean receipts across the three qualification categories. 409 remain without accepted receipts. 74 new native passes. Do not conflate direct engine-source results with exact shared-library linkage. The prior ABI probe remains historical evidence on the identical ELF.
- New reconciliation verifies unique exact names and fixture paths, the frozen source/library identity, direct executable hashes, test command identity and individual clean return codes. This is inventory reconciliation, not independent execution attestation.
- Windows script freeze pins updated; 14/14 synthetic platform audit cases passed. Windows/MSVC and licensed Unity remain NOT RUN.

## Remaining closure gates

Maximum-world canonical local terrain commit probe freshly built, reached world activation and barrier preparation, then timed out at 210 s without producing completed assertions (exit 124). No maximum-world canonical result or active concurrent project transaction result claimed. No genuine mutual topology deferral fixture or arbitration change. Standard O1 build not rerun; the frozen candidate is the restricted O1 configuration. Formal closure remains open. No scope expansion. Evidence and frozen direct executables are in `validation/stage466/`.

## Next increment v4.62

Keep the exact production ELF and source freeze. Carry forward the 433 clean replay receipts and 180 native case receipts, maintaining the linked/direct identity distinction. Compile and execute remaining direct native suites, prioritising structural closure, geological recovery and concurrent recovery/rollback. Instrument the maximum-world canonical probe by phase to identify its time bottleneck without weakening assertions; separately qualify live concurrent projects at scale. Reproduce mutual conflict or seek explicit scoped acceptance. Execute Windows/MSVC and licensed Unity acceptance. Do not close the series without all gates or explicit release-owner scope acceptance.
