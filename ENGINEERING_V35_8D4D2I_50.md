# v0.35.8d.4d.2i.50 — Maximum-world automatic due-tick qualification

**QUALIFICATION CANDIDATE / CI PENDING.** Parent cd8de5b37eaac2abec60a9c93e2466437b7cb386: 92/92 push workflows succeeded; Stage593 run 49998638279, Clang job 154119278345 and MSVC job 154119278263, all26 modes each (52/52). Automatic scheduler boundary faults: Clang6/6 and MSVC12/12 exact rejection and retry; automatic lifecycle four projects/four distinct kits, max active2, first completion and dependent activation tick43, peer activation tick44 after explicit migration tick43, final tick91, 13 changed ticks, seven water commands, 13 reloads, zero duplicate automatic commands, replay PASS on both.

## Scope

New mandatory auto_maximum mode uses the same maximum-capacity prepared history as receipt_maximum: 256×256×64 (4,194,304 cells), four workers, 126 cancelled historical projects, two queued 32-member groups, 4096 requests/128 projects. Actual public df_step first ordinary tick and automatic due tick (period2, credit1000000) must lease and activate project127; project128 remains queued/draft. Verify 32 real worksites, registry/ownership audits, cleared transient storage, credit, no duplicate journal entries.

The clean timed control performs no serialization before measuring ordinary tick and due tick. Record process high-water marks before due tick, immediately after the prepared outer image, after ordinary work with the outer image live, and after completion; time ordinary tick, inclusive due tick, entry plus backup, ordinary due-tick work, and scheduler plus exit; count scheduler-boundary scalar/array allocations and array peak. Two FE_GLOBAL_SHARED_FAULT_TRACE-only hooks count prepared rollback images: automatic due tick must have exactly one outer and zero receipt images; explicit receipt_maximum must observe exactly one receipt image. These are process high-water marks and inclusive phase times, not exclusive rollback-image bytes or a hard latency limit. The four-worker scope is not maximum population. Report canonical serialization separately.

## Transaction acceptance

Exact maximum-world canonical bytes from independent prepared control/baseline. Cold load at tick1, first outer backup allocation fault, first scheduler allocation fault, sampled final observed scheduler allocation (rejection with retry or exact recovered outcome), same-world retry vs control, two-tick committed prefix on first scheduler failure, deterministic replay from the prepared tick1 checkpoint. Historical cancelled entries are prepared through private registries as in receipt_maximum; replay is from that checkpoint, not a journal reconstructing synthetic history from genesis. This is a sampled maximum-world transaction gate, not exhaustive ordinary-tick fault coverage or physical completion of 32 members. The prior small exhaustive boundary and sustained physical fixtures remain mandatory.

Only diagnostic-guarded production-source probes added; normal production behavior, native feature227, ABI1, exports304, envelope176/journal231 and frozen v2h.51 remain unchanged. No local full-engine compilation or execution claimed: network access for local clone unavailable. New mandatory gate on Clang and optimized MSVC; 54 Stage593 runtime modes across both compilers and all92 workflows required before acceptance.

## Next

Verify actual max-world resource and rollback receipts and resolve any load/fixture/production defect. Then qualify long-horizon service and bounded deterministic acquisition-work reuse across checkpoints, including resource pressure, before stable public scheduler ABI and Unity wiring. Automatic migration and material supply are still explicit.
