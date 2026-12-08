# Current v0.35.8d.4d.2g.4.37 — Natural staircase geometry transactions and undermined structural collapse

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 204, ABI 1, envelope 153, command 187; 265 exports. Fresh native 113/509 (109 prior and four new; 61 previously qualified direct tests not freshly rebuilt), independent replay 130/387. Installed natural stair geometry is protected during active projects. Removal of either half passes 1,128 allocation rejections. Explicit undermining prunes both halves; actual gravitational collapse moves two terrain voxels in one tick and the scoped phase passes 423 allocation failures. Earlier replacement-route continuation restores all seven original kits in 384 additional ticks. Capacity refill passes at 114 ticks, but complete reconstruction remains a failed 1,400-tick diagnostic. Spontaneous natural-footing destruction is not modeled. Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_37.md` and `validation/stage442/release-gates.json`.

**Next:** v4.38 — Diagnose post-capacity-refill material routes, recover deck construction without extra kits, qualify actual vertical access recovery following footing loss, define opt-in geological degradation semantics before environmental failure implementation, and broaden outstanding regression/replay and rollback-scale qualification. Keep series open.

---

## Evidence and reproducibility

- `validation/stage442/release-gates.json` records the exact scope and limitations.
- Build production Release with `-O1 -DNDEBUG`. CTest `physical_bridge_(natural_geometry_atomic|capacity_protection|undermined_collapse|replacement_complete)_tests` exercises new tests.
- The failed capacity diagnostic is reproducible using `natural_access_recovery_tests capacity_complete validation/stage441/fixtures/capacity_release.expected`.
- `replay-batch.py` accepts the built library and `replay-qualified-paths.txt` for independent byte comparison.
- The physical collapse follows explicit foundation removal; a valid grounded natural column cannot spontaneously fall under current rules. No geological degradation law was invented.
- Full historical direct-test compilation was interrupted; do not count old executables as fresh.
