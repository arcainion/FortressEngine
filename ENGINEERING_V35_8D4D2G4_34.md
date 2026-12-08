# Current v0.35.8d.4d.2g.4.34 — Dynamic terrain-project interruption recovery and foundation protection

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 203, ABI 1, envelope 152, command 186; 264 exports. Fresh native 164/502 and independent replay 61/379. Seven prospective foundation cells and installed first-stair footing protected while a project was active; cancellation releases protection and journaled footing removal replays. The two-ascent route restores all seven original structural components in 549 ticks. After the first excavation, the original final wall was heated and the alternative approach made available by removing a user stockpile: replacement selected next tick and physical material access restored in 11 ticks. Unchanged-topology final-wall diagnostic failed after 160 ticks. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_34.md` and `validation/stage439/release-gates.json`.

**Next:** v4.35 — Generalized open-space stage transit, autonomous final-barrier replanning without user clearance, vertical capacity exhaustion and replacement transaction atomicity; environmental foundation-loss safety, large-world rollback measurements and outstanding regression/replay qualification. Keep series open.

## Production modifications

`df_enable_dynamic_terrain_recovery` requires staged mode with no active project. The feature is encoded by envelope 152, with journal activation command 186. ABI remains 1. Explicit planned vertical foundation columns are included in the active exclusive footprint. Existing natural staircase footings are protected against conflicting edits during active terrain work and are excluded from automatic recovery-barrier selection. Pending foundation protection is derived from the route and staircase records rather than a redundant ledger. Capacity preflight counts all remaining upward stages. If active preflight fails, replacement preflight is attempted before discarding the old record within the same budget. Previous modes retain their semantics.

## Qualification

- `physical_bridge_staged_dynamic_tests`: prospective seven-cell footprint rejection, installed footing protection and cancellation release, checkpoint and replay of subsequent footing removal; original two-ascent route at 549 ticks, seven original materials restored.
- `physical_bridge_staged_replan_tests`: starts from retained turning fixture; after wall 367 is excavated, user removes the stockpile at (7,7,4) to make the alternate approach available and heat is applied to wall 368. Scheduler selects wall 379 on the next tick and restores access in 11 ticks while preserving both completed and blocked walls. Checkpoint at every tick and replay pass. The original unchanged-topology failure at 160 ticks is retained separately.
- 162 prior native cases and two new CTest cases passed, no failures among executed registered cases. 59 prior and two new independent replay fixtures passed. ABI probe: 264 exports, 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Source-level C/C# audit: 264 signatures, 39 structures, 274 fields. Synthetic auditor passed; no actual Windows or Unity execution.

## Remaining gates

- New mode is opt-in; old envelopes and journal semantics remain unchanged. Activation requires no pending terrain project. Foundation protection is derived from the active project and installed natural stairs; protection of installed footings against explicit edits ends when the project is cancelled or completed.
- The original final-barrier thermal diagnostic failed without changing the surrounding topology. The passing branch explicitly removes an existing user stockpile above the alternate wall, then heats the original final wall. It qualifies scheduler-driven replacement and physical material access, not full reconstruction along that replacement route.
- The new total planned vertical-stage capacity guard is implemented but not independently exercised at the 16-pair limit. No new allocation-failure sweep for the replacement transaction, no generalized transit, downward transitions or excavation materials.
- 338 native cases and 318 replay fixtures not run. Windows, licensed Unity, environmental support loss, large-world transaction latency and peak memory remain unqualified.
