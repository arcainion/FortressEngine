# v0.35.8d.4d.2g.3d.90 — Resumable shared thermal evacuation

Status: **CLOSURE_RESUMABLE_EGRESS_128_TARGETED_VALIDATED_QUALIFICATION_OPEN**. Series OPEN, feature freeze deferred. Feature 173, ABI 1, checkpoint envelope 123, journal command 155, 231 native exports. Baseline v3d.89. 138/383 registered native regressions passed; 0 failed, 0 timed out, 0 errors, 245 not rerun. All 296 retained replay paths passed in one final shared-library consumer execution, including the new wide-region fixture. Native 30,000 ticks and 100 checkpoint cycles passed. Windows/MSVC and licensed Unity runtime not run.

## Production correction

`df_enable_resumable_thermal_egress` is opt-in after shared thermal egress. Old envelope 122 and command 154 retain the old shared scheduler; fair and older modes remain unchanged. The bounded discovery queue and its chronological parent indices, head cursor, up to 16 refuge seeds, and one historical refuge-to-origin path hint are serialized in envelope 123. The visited set is rebuilt from the queue on load; loader rejects out-of-range, duplicate, non-adjacent, invalid parent and invalid cursor records. Paths and seeds are hints, never authority: the current phase validates the refuge and each retained path edge from the refuge outward; reverse expansion uses only live directional edges and traversable supported terrain. Every published step leads through already verified entries to a current refuge.

The original 1,024-pop cap and tick-local cache prevented wide-region seed discovery. The first resumable implementation fixed 64x64 (46 ticks), but 96x96 failed because reverse expansion could not reach the origin. Adding historical parent-chain hints fixed 96x96 but 128x128 still oscillated between seed directions. Final implementation revalidates old paths before new discovery, expands existing routes while reserving 1,024 of the remaining expansion budget for uncovered pending roots, and cancels pending discovery when the origin is covered or no longer supported/exposed. It retains the 4,096 expansion limit. Fresh exhaustive search may classify the *searched origin* as currently unreachable; resumed exhaustion cannot prove infeasibility because geometry/hazards may change. Classification is internal, transient and origin-scoped, not a public per-worker persistent status. Storage exhaustion and budget deferral remain separate outcomes.

## Acceptance, final source

| World | Population | All first safe arrival by tick | Alive | Canonical restoration and journal replay |
|---|---:|---:|---:|---|
| 32x32x12 retained population | 1000 | 50 | 1000 | PASS |
| 64x64x12 unchanged stage389 hazard geometry | 1000 | 45 | 1000 | PASS |
| 96x96x12 wider region | 1000 | 63 | 1000 | PASS |
| 128x128x12 wider region | 1000 | 86 | 1000 | PASS |

All cases retain 128-tick acceptance, actual full simulation ticks, initial energy ledger, and test-only frozen reachability oracle in the wide cases. The 128x128 test observed a queue of 4,280 entries and a head of 4,096; an unfinished frontier checkpoint was restored. Separate forced-small-budget state regression compares restored and live full-tick continuation, activation allocation rejection, idempotence, malformed checksummed cursor/tile/duplicate/root-parent rejection. Flooded-origin directed route, stale stair direction, fresh current unreachability agreeing with sealed oracle, reopening and stale refuge rejection passed. Three scoped rollback profiles and the 51-allocation whole-collapse sweep passed on final source. The new narrow-mode run is slower than legacy shared-mode tick 26; this is an explicit tradeoff, not a universal speed improvement.

## Limitations and decisions

The bounded route search does not establish universal evacuation liveness for arbitrary world sizes, multiple disconnected hazard regions, constantly changing hazards, or routes beyond a tick's validation budget. The persistent queue cap is 65,536 records and only one last path hint is retained; 16 refuge hints are bounded. Path reconstruction and fixed local neighbor probes are bounded but not included in the queue-pop counter; maximum-world memory and latency are not measured. Fresh search classification is current frozen-graph evidence only. Structural rollback is scoped to the coupled structural phase, not whole-tick atomicity; new discovery allocations beyond activation and all maximum-world conditions are not fault-swept. All old fixtures passed; only the 64x64 new scenario is added to the public shared-library fixture corpus. Wider, state and invalidation tests use the direct-source executable. No Windows or Unity qualification is claimed.

## Reproduction and next target

`bash validation/stage390/qualification-linux.sh` runs the complete native and retained-replay gates, fail closed. `bash validation/stage390/qualify-selected-linux.sh` rebuilds selected closure and coupled-phase tests. `./Qualify-WindowsUnity.ps1 -UnityEditor <licensed Unity.exe path>` runs the full 383-case Windows native gate, public ABI, 296 replays and managed activation/runtime checks. Actual final-source test counts and command provenance are in `validation/stage390/test-results.json`; only final priority logs count. Intermediate failures (96x96 before parent hints and 128x128 before route-priority correction) are retained as evidence.

Next v3d.91: freeze additional feature development; execute remaining native tests on the final source, maximum-world rollback/resource measurements, targeted multi-region contention and licensed Windows/Unity qualification. Correct demonstrated defects only; close the series only after mandatory gates pass.
