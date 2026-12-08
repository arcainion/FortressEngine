# v0.35.8d.4d.2g.4.76 — direct chunk connectivity traversal and retry safety

Baseline 988aba5b0d94301c9659d0cec7438ce87ca4d765. Stage480 all 31 jobs passed; exact 589/589 Linux, 433/433 historical replay, 27/27 targeted Windows. Recovered maximum paired benchmark: cold 604.531 -> 347.969 ms, peak requested 33660928 -> 1303728 bytes, warm 0.480007 -> 0.489041 ms; 235 operations, 139 recovery ticks, original kits and replay PASS.

Production traversal optimization: read const chunk storage directly and apply exactly the existing pass/support/stair rules, including cross-chunk lower support. Use rebuilt local labels for intra-chunk edge eligibility (same ascending cell/positive edge merge order), compute boundary membership from chunk/world bounds, and skip non-crossing portal edges before expensive physical edge checks. Retain DSU IDs, topology invalidation, global component reconstruction, counters and save/ABI layouts. On allocation failure discard incomplete derived connectivity, restore graph/nav counters, retry cold. This does not introduce an unsafe sparse dirty frontier or change the work budget. Global region union remains complete.

New exact differential probe retains prior traversal as reference, compares every local/global DSU label, boundary and region vector and graph counters across partial chunks, legacy/surface modes, 96 edits at seams, flood/stair/support changes. Five interleaved cold and dirty measurements per generated populated scale; six sampled ordinary scalar allocation failures per scale, authoritative checkpoint unchanged and exact reference retry. Separate unchanged Stage480 paired full autonomous publication probe, safety controls, all 589 Linux, 433 historical replays and 27 Windows selected cases. No new performance or acceptance claims before CI completes. Full Windows and licensed Unity remain outstanding. Master unchanged.

## First traversal execution correction

Stage481 run 48188105666 partial-chunk exact graph equivalence passed 96 edits. Initial 128-side repeated cold/dirty exact labels passed but canonical fault fixture restore rejected at control initialization: prepared diagnostics set surfaceNavigation directly without required persisted feature chain. Create a separate legal populated surface world through public enablement APIs, restore the exact same checkpoint before each fault injection, and retry only traversal jobs. Production source unchanged; original native/replay/benchmark jobs remain independently applicable.

## Observed stage481 acceptance

Optimized production source compiled on Linux and MSVC. The first prepared traversal jobs matched all 20 measurements per scale but failed canonical restore because they enabled surface navigation without its persisted prerequisite chain; test-only correction 1a24396 followed, no production changes. Corrected 96 partial-chunk edit differential gate and both populated traversal gates passed. Maximum-world median of five pairs: cold 322.939 -> 62.6659 ms; dirty 34.6535 -> 8.46877 ms. Six sampled cold rebuild allocation failures each at 524288 and 4194304 cells preserved authoritative bytes and retried to identical reference graphs. Scope is derived rebuild, not whole-tick rollback. Large-world paired full publication 50.1154 -> 9.56363 ms, same 235 operations and 139 autonomous ticks, original kits and replay passed. Maximum paired publication remains pending at snapshot. Own-route certificate and 12 replan fault trials passed. Fresh exact native 446/589, replay 433/433, Windows 27/27. No complete acceptance or series closure claimed. See stage481 receipts.

Next: reconcile remaining native and maximum publication; investigate global portal reassembly for many dirty chunks and concentrated seam changes; broaden Windows/Unity qualification and document residual scope before formal closure.

## Handoff evidence reconciliation

Fresh exact native 514/589 (75 outstanding), 433/433 replay, 27/27 Windows. Maximum paired publication not completed at observation. 0 receipt errors. Full Windows and licensed Unity gates remain outstanding. Series open.
