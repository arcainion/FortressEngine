# v0.35.8c.6b.5 — Deadline-aware rescue reassessment

Production changes apply only to adaptiveRescue. At admission, filter impossible victim/worker pairs using Manhattan distance to a safe horizontal face and 2*hardness excavation ticks. Active reservations use remaining excavation progress when adjacent. After BFS finds a route, compare the remaining exact route length plus excavation against ceil(health/50). Equality is allowed because rescue runs before burial damage. Rejected active reservations release ownership for subsequent admission. Pending BFS uses a lower bound, not a prediction of remaining search work. No additional serialized state, API, feature version, journal command or envelope change; older adaptive journals may replay differently. No multi-tick reassignment hysteresis or event telemetry is implemented; repeated failed searches remain possible.

## Evidence
- Direct GCC -O2 benchmark: 51 recovered, 49 deaths; 85 observed assigned; peak 58 jobs and 4096 expansions; p95 4.08008 ms, max 15.2353 ms (validation/deadline.csv).
- CMake Release -O3 -DNDEBUG, test 71: PASS, including deadline arithmetic, final living tick, partial excavation, release/reassignment, actual wall-detour rejection, 300 full ticks, checkpoint restoration and replay. 51 recovered, 49 deaths, p95 3.60744 ms, max 12.0037 ms.
- Existing baseline Release executable rerun: 39 recovered, 61 deaths, p95 3.98482 ms, max 27.261 ms; same optimization flags. One matched timing run, not statistical performance qualification.
- Compatibility build attempted but timed out; full suite, Windows/Unity not qualified.

## Next
Localize frontier invalidation conservatively; preserve unaffected routes only when correctness and deterministic restoration are guaranteed. Add lifecycle instrumentation and persistent failed-pair cooldown if repeated searches are measured. Do not relax burial damage or movement speed.
