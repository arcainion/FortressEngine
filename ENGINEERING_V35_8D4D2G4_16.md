# v0.35.8d.4d.2g.4.16 — Saturation exhaustion and per-project clearance reclamation

Status: TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.

## Production changes

Opt-in `df_enable_project_clearance` (feature 186, ABI 1, envelope 135, journal command 168, 246 exports). Newly published temporary stockpiles record their registered bridge-span start. Previously owned cells migrate to a conservative global sentinel (`-1`), never guessed. Checkpoint loader checks owner existence, count, uniqueness, cell ownership, and checksum. User adoption and removal erase both ownership indexes. Completed spans independently retire empty unreserved cells even when another span is incomplete. Existing incoming/source/held reservations, occupants and living workers prevent retirement. Completed temporary destinations are excluded from new ordinary clearance/general deliveries. After ordinary production scheduling, workers may physically transfer stored items from completed temporary sites into a safe reachable empty permanent stockpile using the existing hauling state machine. Nothing is teleported or force-drained.

## Executed Linux qualification

- Release `-O1 -DNDEBUG`, shared engine and direct-source atomic executable rebuilt.
- Integrated cascade and industrial recovery: all seven original structural kit identities, two stair components, ticks 651 and 730, iron UID 12. Independent retirement despite a second incomplete span; user adoption preserved. Both checkpoint and journal replays passed.
- Controlled 32 occupied-cell fixture: refused further publication, unchanged checkpoint; user adoption released one slot and new publication reached 32 again. Controlled no-candidate fixture blocked 13 suitable cells; no change. Invalid owner in checksum-valid envelope 135 rejected.
- Controlled stored ore UID 10 physically reserved, picked up, moved and delivered by worker 2 to ordinary permanent storage; source retired in 21 ticks. Checkpoint continuation and replay identical.
- Controlled stored ore and coal then actual smelting source and held-input reservations: retirement protected the reserved cells, original inputs consumed and both temporary cells retired in 311 ticks; replay identical.
- Scoped publication fault injection: 39 allocation rejections; legacy activation migration: 3. Unchanged checkpoint, audit and same-world retry for each. Migration replay passed.
- 143/462 native cases freshly passed (136 previous + 7 new); 319 not run. 32/348 independent replays passed, 316 not rerun. ABI 246 signatures/exports, 39 layouts, 274 fields; 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Auditor 14/14 synthetic cases. Windows/Unity NOT_RUN.

## Limitations and decisions

Cap/no-candidate and initial stored-item states are controlled checkpoint-valid fixtures, not naturally accumulated 32-cell saturation. The cap was reopened by user adoption; autonomous resolution with all projects incomplete remains open. Ownership is by registered span, not arbitrary construction project; legacy sentinel retirement remains global. Draining requires an available safe permanent destination and is only enabled for completed spans. No whole-tick rollback, drain-reservation fault sweep or large-world memory/latency qualification. The 40-tick previous-carrier preference is unchanged. Actual replacement-worker reservation atomicity, source-reserved upper retargeting and no-alternate fallback remain open. Historical replays and native cases not selected are not claimed as freshly qualified.

## Next engineering target: v4.17

Complete access-project reassignment and exhaustion recovery: actual replacement reservation atomicity, source-reserved upper-stair retargeting, no-alternate fallback, autonomous capacity recovery with an incomplete unrelated span, no-permanent-destination recovery when physical capacity later becomes available, drain reservation atomicity, large-world rollback memory/latency, and additional historical regression/replay qualification. Then progress to generalized multi-level salvage access and excavation.
