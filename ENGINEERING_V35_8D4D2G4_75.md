# v0.35.8d.4d.2g.4.75 — sparse connectivity cache and final carve certificate

Baseline dd1b5e53254bed062f72c8a54fec87d0b6eeb97e, v4.74: 589 native, 433 replay, 37 targeted Windows passes on unchanged v4.73 source. Maximum publication 591.514 ms, peak requested 33,660,928 bytes, 235 operations. Source inspection identifies cold derived connectivity initialization as a likely cause: two world-sized integer DSU tables, plus full chunk reconstruction. This attribution requires paired cold/warm measurement.

Production optimization: add explicit shared uniform initialization to RollbackPages; use it only for local and global connectivity sentinel labels. Preserve existing copy-on-write detachment on mutable access, strong initialization failure safety, DSU representative order, graph counters and serialization. During chunk rebuild, evaluate walkability once and skip stores of unchanged initial labels. No new persisted fields or feature/ABI changes. Scope is broad derived navigation, so full clean native and replay requalification is mandatory. No performance claim before measurement.

Stage480 adds page alias/isolation and allocation rejection tests; prepared post-publication own-certificate negative control (original kit repositioned on a test clone, ordinary live and peer guards must pass while own guard rejects, physical support-removal oracle and canonical restoration). This is not a naturally occurring live journaled topology edit. Also repeat fault, hold and interruption recovery. Compare exact baseline and candidate source with identical probe on same runner, cold and prewarmed cache with authoritative equality; full-tick autonomous reconstruction and replay for 524288/100 and 4194304/1000. Single paired timing per scale, not a statistically robust benchmark. Execute all 589 Linux, 433 replay, and 27 selected MSVC tests on changed source. Licensed Unity external; full Windows acceptance and series closure not claimed. All results pending CI.

## Verified targeted execution

Run 48184842679: optimized shared library compiled, SHA-256 985abd6f37108e82cc2eed857b23d8d0d2ff048d1d83bb92f047ef2dad927548. Isolated own-route certificate negative control twice returned live=1, peer=1, own=0, remaining=4019. Actual commit deferred, original identity and barrier preserved, independent physical connectivity oracle and canonical restore passed. Prepared item repositioning is not a natural/journaled edit. Uniform-page alias isolation and allocation rejection passed. Twelve sampled replan allocation failures rolled back and retried successfully. Hold and both interruption recovery modes passed twice. Full-scale paired benchmarks and clean regressions pending, no performance or complete acceptance claim. [CI run](https://github.com/arcainion/FortressEngine/actions/runs/48184842679).

## Benchmark and regression snapshot

Side 128: baseline cold 88.3669 ms / 4207616 peak requested bytes, candidate 55.6252 ms / 452016 bytes; warm 0.455074 vs 0.465595 ms. Cold/warm canonical publication equality, full recovery and replay PASS.

Fresh exact native 0/589, Windows 27/27, replay 325/433. 0 receipt errors; pending jobs not counted. No full acceptance claim.

## Updated evidence

Fresh exact native 36/589, Windows 27/27, replay 433/433; verified benchmarks 1/2; 0 receipt errors. No pending work credited. Next: reconcile outstanding CI, profile residual cold rebuild cost, retain safety checks and complete Windows/Unity gates. Series remains open.

## Qualification handoff

Fresh exact native 350/589, Windows 27/27, replay 433/433; verified paired benchmarks 1/2; 0 receipt errors. Side 128: cold 88.3669 -> 55.6252 ms, peak requested 4207616 -> 452016 bytes; both replays pass. Outstanding jobs not credited. Next: reconcile native and maximum-world receipts; profile residual cold cache traversal, preserve deterministic behavior, expand Windows acceptance, and obtain licensed Unity evidence. Series remains open.

## Final observed acceptance snapshot

Fresh exact native 514/589, Windows 27/27, replay 433/433; verified paired benchmarks 1/2. 0 receipt errors. Side 128: cold 88.3669 -> 55.6252 ms, peak requested 4207616 -> 452016 bytes. No pending jobs credited. Series remains open.
