# FortressEngine v0.35.8d.4d.2g.4.32

# Current v0.35.8d.4d.2g.4.32 — Autonomous staged terrain-access projects

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 202, ABI 1, envelope 151, command 185; 263 exports. Fresh native 161/499 and replay 58/376. Explicit upward-stage masks and bounded iterative-depth search now qualify autonomous horizontal/upward/horizontal reconstruction in 554 ticks, and a four-stage two-upward-transition reconstruction in 549 ticks. Both preserve all seven original structural kits and checkpoint at every tick. Original mixed fixture protection attempt remains a failed diagnostic. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_32.md` and `validation/stage437/release-gates.json`.

**Next:** v4.33 — Staged terrain-project transactional hardening, later-stage alternative route replanning, support-loss atomicity and generalized transit between excavation stages. Qualify capacity, large-world latency and peak rollback memory; expand native and replay coverage. Keep series open.

## Production scope

- `df_enable_staged_terrain_recovery` requires exclusive recovery and no active terrain project. Journal command 185; save envelope 151 includes explicit upward flags. Existing envelope/replay semantics are preserved when disabled.
- Iterative-depth search combines horizontal and upward stages; spends a bounded share of the route budget and reserves a share for live preflight. The remaining work face advances to the upper landing on an intermediate carve. Reject duplicate cells, invalid stage flags, and planned barriers intersecting upward-stage footings.
- The existing exclusive footprint is derived from persisted route cells and their overhead cells. No free resources or implicit connectivity.

## Executed scenarios

| Scenario | Route | Result |
|---|---|---|
| Autonomous intermediate carve | 379 horizontal, 380→476 upward, 477 horizontal to pocket 478 | 554 recovery ticks, seven original structural components |
| Autonomous double carve | 379,380 horizontal; 381→477 upward; 478→574 upward | 549 ticks, seven original structural components |
| Original mixed diagnostic | alternative protection overlaps feasible route footprint | FAIL during controlled setup, retained as diagnostic |

Both positive scenarios use controlled terrain preparation and original kit relocation before recording, physical provisions and cooling. Both verify byte-identical checkpoint restoration at every tick, deterministic replay and actual worker ascent. Activation is journaled; invalid activation and malformed stage mask rejected. Existing registered exclusive terrain regression re-executed; its previous scoped fault sweeps do not qualify new staged transactions.

## Qualification

Native 161/499, 0 targeted failures, 338 NOT_RUN; 159 prior cases and 2 new cases. Independent replay 58/376, 318 NOT_RUN. C/C# 263 signatures, 39 structures, 274 fields; native smoke 20,000 paired ticks, 10,000 continuous ticks and 100 checkpoint cycles. Synthetic platform auditor 14/14 (not Windows/Unity execution). Frozen input hashes 1386/1386. See stage437 logs and release-gates.json.

## Open

General open-space transit between stages, downward/mixed longer routes, final-barrier replanning, staged publication/commit allocation atomicity, natural stair support-loss rollback, excavation-produced materials and large-world transaction memory remain open. Windows and licensed Unity not executed.
