# v0.35.8d.4d.2i.21 — Stage591 fixture recovery instrumentation

**PARENT 89/90 WORKFLOWS PASS / STAGE591 0/4 RUNTIME PASS / DIAGNOSTIC CANDIDATE / CI PENDING.** Parent 59641d6652d0054c039700c2c36f4f51fb9d3805; run49500101137, Clang job152388087559 and MSVC job152388087247 both failed. Both native libraries and qualification probes compiled; Clang ABI audit 304 signatures, 39 structures, 274 fields passed. The handover gate failed at line32 `!origin.empty()&&stage591_setup(n)&&n->items.size()==8`; fault gate failed at line92 `stage591_setup(world.get())`. The shared fixture returned false before any migration or allocation sweep was executed. Exact failing setup operation was not logged. No root cause or production defect is proven. All 89 other triggered workflows, including Stage590 run49500100979, passed.

## Recovery change
Keep the original full seven-peer geometry, eight typed root sites, 500-tick setup limit, supply sequence, all migration, reconstruction and exhaustive fault criteria. Split chained setup into individually logged operations: journal, modes, enable, preflight, root admission, peer admission, root acquisition, activation, supply, per-tick progress, completion and audit. Failure emits project/request state, physical worksite/provenance/lease, item ownership and worker locations/health. Preflight observations do not bypass admission. Add independent root-only and historical Stage589 two-peer controls alongside full seven-peer setup, each in a fresh world, with complete root and exact checkpoint/replay requirements. All three controls must pass; controls never replace the full fixture used by handover and fault modes. Workflow runs all three modes on both compilers and preserves failure logs. No production edits or qualification weakening.

## Remaining blockers
Local git ls-remote was attempted but failed DNS resolution for github.com; no local engine build. Remote CI pending. This is diagnostic isolation, not a claimed fix. Global arbitration/public ABI remains gated. Feature227, ABI1, exports304, envelope174 and journal218–228 unchanged; frozen closure unchanged.

## Next
Inspect the detailed Stage591 setup logs. Fix the first demonstrated failing setup operation or production invariant; rerun all three modes on both compilers. Only after physical migration and exhaustive rollback pass may globally eligible arbitration proceed.
