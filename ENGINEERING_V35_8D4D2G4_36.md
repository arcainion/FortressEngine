# Current v0.35.8d.4d.2g.4.36 — Terrain-access feasibility, capacity exhaustion and recovery

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 204, ABI 1, envelope 153, command 187; 265 exports. Fresh native 170/505; independent replay 126/383. Dynamic persisted routes must not overbook the 16-pair limit. Controlled 14/15/16-pair checkpoints and overbooking rejection pass; public footing excavation releases two slots, followed by autonomous publication at 89 ticks and refilling both slots at 114 ticks. Every scheduler checkpoint restores and both new fixture triples replay. Original final-wall obstruction still fails after 160 ticks; relaxed static search visits 138 cells and 47 safe barriers without reaching pocket 380, with overhead stockpile protecting alternate 379. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_36.md` and `validation/stage441/release-gates.json`.

**Next:** v4.37 — Investigate environmental support-loss and actual partial vertical-route collapse, autonomous reconstruction following capacity release and alternative access respecting existing user storage; scoped rollback memory/latency, additional native and replay qualification. Keep series open.

## Implementation and evidence

- `terrain_access_record_valid()` now checks remaining vertical capacity using `terrain_stair_capacity()` for persisted dynamic staged routes, including authoritative logistics auditing. No changes to live planner or ABI.
- Registered `physical_bridge_terrain_capacity_tests`: prepared valid 14, 15 and 16 natural pairs below recovery elevation; overbooked pending checkpoint rejected; two journaled footing edits release slots and remove corresponding directional geometry. Controlled preparations are not autonomous construction.
- `validation/stage441/capacity-scheduler.py`: public ABI from released checkpoint, normal steps select route and carve two new pairs at 114 ticks, checkpoint equality at each tick and independent replay. This is capacity reuse, not complete bridge reconstruction.
- Original final-barrier diagnostic remains failed (exit 1). Relaxed graph is diagnostic only, not a new production planner, and evaluates current safe barriers and existing open navigation; ignores ordinary stage/transit limits and combined footprint constraints. Does not establish infeasibility of every possible future terrain edit.
- All 169 prior native cases plus new capacity case passed. Direct staircase test rebuilt and rerun; three header-only tests have unchanged inputs. All 111 previously qualified independent replays, 13 additional historical fixtures, and two new fixtures passed. Native ABI smoke 265 exports, 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles.
- First capacity fixture placement disturbed route availability; corrected fixture restricts prepared pairs to x<4. First replay batch timed out; only completed passes retained, 12 more historical replays separately run. First native batch interrupted; final nine rerun, all passed.

## Remaining

Environmental foundation-loss rollback, full reconstruction after released capacity, original obstruction without user intervention, larger search bounds, full native and replay qualification, large-world rollback memory/latency, Windows and licensed Unity remain open.
