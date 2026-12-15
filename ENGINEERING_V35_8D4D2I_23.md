# v0.35.8d.4d.2i.23 — Global arbitration qualification recovery

**PARENT 90/91 WORKFLOWS PASS / STAGE592 2/6 RUNTIME PASS / RECOVERY CANDIDATE / CI PENDING.** Parent d68fa61d8937e7a5e2314e5bb63b2bf0d4ce5b2f; Stage592 run49508679282, Clang152417402961 and MSVC152417403494. Native compilation succeeded; arbitration mode passed on both compilers at tick33 (blocked-head bypass, dependency, atomic, two original kits, checkpoint/replay and invalid winner). Repeat failed first cold fixture at tick0; ageing failed initialization. Stage591 inherited run49508678485 passed.

## Demonstrated ageing fixture defect
The fixture constructed DFConfig{16,16,8,0,42}, but df_enable_populated_structural explicitly rejects empty dwarves (return -2). Parent modes require populated structural activation. Correct to two dwarves and derive z from the worker, verify zero-worker rejection separately, require no simulation ticks advanced through the entire ageing history. Preserve all 256-project, age255 tie, overflow, checkpoint and replay gates. No production policy changes.

## Cold setup diagnostic
Stage592 repeat reproduced Stage591 pre-instrumentation failure at tick0. Exact failing operation remains unconfirmed. Replace chained expressions with explicit stack-only operation/return/ordinal trace. Cold path has no diagnostic preflight or logging before the command. Warm path performs the same preflights as before. On return, emit trace and failed registry state; continue all six independent trials, compare successful snapshots/journals and checkpoint/replay, require all three cold and three warm passes. This does not claim a root cause or a correction for the cold failure. Do not substitute a warmed fixture or stop on the first failure.

## Additional global fault gate
Two-member feasible mixed wall/floor group bypasses a higher-priority group blocked by an existing lease. Restore identical checkpoint, record global acquisition command229, measure scalar allocations, inject every observed position and require exact rollback, same selected candidate, retry or exact committed result, full journal and deterministic replay. All four modes must pass on both compilers. No full 4096-request history, sustained scheduling or automatic arbitration claimed.

Production unchanged, native feature227/ABI1/304 exports, envelope174 and journal218–229 unchanged. No local engine build or licensed Unity run. Frozen v2h closure unchanged.

## Next
Inspect exact cold boundary evidence, recover any remaining failures; qualify exhaustive history and sustained contention only after Stage592 passes. Public ABI remains gated.
