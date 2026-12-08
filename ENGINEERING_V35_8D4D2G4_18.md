# v0.35.8d.4d.2g.4.18 — Generalized autonomous saturation recovery and rollback-scale qualification

## Production changes
- New opt-in `df_enable_fair_clearance_recovery` (command 170, envelope 137, feature 188) requires exhaustion recovery; C ABI remains 1 and Unity bindings updated.
- Round-robin scheduling cursor advances on successful clearance publication. At saturation, donor selection protects any still-useful cell reachable by a blocked published construction job, so capacity cannot be stolen merely because its registered owner differs.
- Project-clearance checkpoint loading accepts ordinary-to-ordinary stored-input drainage reservations with the existing source and destination ownership checks. This also repairs restoration of such valid envelope-136 checkpoints.

## Linux qualification
Release `-O1 -DNDEBUG`: 148 previously qualified native cases and two new cases passed (150/469); 319 not run. Independent replay 33/351, including new saturated exchange fixture, 318 not run. ABI probe: 248 exports, 100 checkpoint cycles, 20,000 paired ticks and 10,000 continuous ticks. Source-level C/C# binding audit and synthetic platform auditor passed. Windows and Unity were not executed. Exact inventory and evidence are in `validation/stage423`.

### New scenario evidence
- Controlled saturated checkpoint with 32 occupied temporary destinations, unrelated incomplete span, physical drainage and no manual adoption. Normal scheduler ticks exchange capacity after 61 ticks; never exceeds cap; authoritative checkpoint round trips every tick, including stored-input haul and legacy envelope 136. New activation replay and invalid activation checks. Independent replay triple retained. 54 allocation rejections with unchanged checkpoint and successful same-world retry.
- Useful donor protection in controlled competing-wall clone: three repeated blocked attempts preserve checkpoint and donor. Previous policy would recycle it. This is a focused regression, not a proof of general scheduling fairness.
- Source-reserved upper stair retarget: 94 allocation rejections, unchanged checkpoints and retry PASS.
- Scale benchmark: backup-copy and reserve path, five iterations per populated structural world, 32 workers; 65,536 / 262,144 / 1,048,576 tiles; mean 25.54 / 71.73 / 294.88 us, maximum 31.38 / 115.22 / 401.21 us; maximum requested bytes 361,992 / 1,439,304 / 5,762,952. Process maximum RSS 21,192 / 76,552 / 198,264 KiB. Byte-identical copy and move-restore. Requested allocation totals are not isolated peak live rollback bytes; RSS is whole-process peak. Not a complete active large-world cancellation or whole-tick benchmark.

## Open diagnostic
The unregistered `fair_exchange_full_diagnostic` test mode intentionally probes complete recovery beyond the passed cap exchange. Initial run remained incomplete at 1,600 additional ticks; competing span consumed spare stair kits. A follow-up adding four physical kits and cooling completed the unrelated span, but both workers died and the original span remained incomplete. Preserve failing logs; do not classify as a passed recovery. Build interruption on six extra historical targets means those tests remain unqualified. Complete single-worker reconstruction and prolonged permanent storage exhaustion are untested.

## Reproduce
Configure `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"`, build, then run `ctest --test-dir build -R "physical_bridge_(fair_exchange|source_upper_atomic)_tests" --output-on-failure`. Run `build/physical_bridge_atomic_tests benchmark_rollback_copy 64` (also 128, 256). Run `build/physical_bridge_atomic_tests fair_exchange_full_diagnostic validation/stage418/fixtures/clearance-publication.checkpoint` for known open diagnostic. Replays use `validation/stage423/replay-batch.py` and its recorded input inventory. Platform gates remain open; use `Qualify-WindowsUnity.ps1` on the qualified Windows environment.

## Recommended next target — v4.19
Protect critical recovery material from competing spans during saturation; investigate worker death and ensure physical survival logistics, then execute complete saturated reconstruction and single-worker reconstruction with deterministic replay. Expand multi-span fairness under prolonged exhaustion and qualify full cancellation memory/performance on large populated worlds. Continue native and replay backlog.
