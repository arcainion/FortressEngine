# v0.35.8d.4d.2g.4.55 — Physical terrain commit resource qualification

Status: `TARGETED_VALIDATED_TERRAIN_COMMIT_RESOURCE_SERIES_OPEN`. Baseline v4.54: archive CRC and all 1,561 frozen input hashes verified. This is a qualification increment: no new public feature, journal command or checkpoint format. Feature 221, ABI 1, envelope 170, last command 205, 284 exports retained. The series is not closed.

## Production refactoring and scope

Extracted the existing scoped backup/reservation/physical carve/rollback path into internal `DFWorld::commit_terrain_carve`. The scheduler still performs the same live route, capacity, footprint and peer-safety checks before invoking it; no new bypass in public API, and no changed peer conflict policy. This permits measurement of the exact terrain mutation code rather than only backup construction. No genuine mutual two-sided deferral fixture was established in this increment. It would be unsafe to introduce forced excavation or unqualified arbitration, so mutual conflict liveness remains OPEN. Sustained independent hazard recovery and exhaustive cross-level descent publication remain OPEN.

## Executed resource qualification

The controlled probe creates populated structural and thermal worlds, clears the two soil work-face/landing cells through public excavation, positions the test worker at the prepared work face, checks supported natural barrier and footprint eligibility, and calls the same scoped commit function used by the scheduler. The synthetic fixture does not have an active bridge recovery project or full concurrent terrain policy chain. This is a real horizontal terrain mutation and rollback component test, not an autonomous route, a complete excavation transaction with live peer state, or a whole-tick atomicity proof. Production preparation and clone creation are outside the measurement interval. No public benchmark API added.

Final Release CTest results (Clang -O1 -DNDEBUG, five samples at each size):

| Cells | Workers | Source | Peak requested bytes | Median ms | Maximum ms | Allocation calls |
|---:|---:|---|---:|---:|---:|---:|
| 12,288 | 10 | canonical restored checkpoint | 2,021,744 | 0.040421 | 0.045609 | 41 |
| 524,288 | 100 | populated capacity-preserving copy | 4,904,992 | 0.191558 | 0.686493 | 291 |
| 4,194,304 | 1,000 | populated capacity-preserving copy | 25,925,408 | 0.678471 | 2.74065 | 2,083 |

At the small size, repeated output checkpoints are identical and every checkpoint is canonically restored. Six distinct sampled allocation positions (0, 1, quartile positions and final position) per size fail and retry successfully. At both larger sizes the tests check the original source remains solid after success, physical removal and walkability in the clone, mining increment, logistics/capacity invariants on success, unchanged local wall/mining and logistics state on failure and successful same-world retry. These are **not** canonical whole-world rollback comparisons on the larger worlds. Eighteen sampled injection positions in total, not exhaustive. The medium repeated checkpoint restore run was interrupted with no completed sample. The exploratory in-memory copy probe initially shrank spare vector capacities; the final test explicitly preserves all seven capacities reserved by the transaction before starting the timed scope. The lower preliminary allocation counts must not be used as final measurements. The final results are in `validation/stage460/profile-final.csv` and `ctest-profile.log`.

Allocation probe measures ordinary global new/new[] requested bytes, not allocator overhead, aligned allocations, malloc, RSS or total process memory. Larger worlds have no live bridge/peer state. No performance SLA, maximum-world canonical restore, maximum-world live-project resource budget, or whole-tick guarantee is established. The source is `tests/large_world_terrain_commit_profile.cpp`. Reproduce with `cmake --build build --target large_world_terrain_commit_profile` and `ctest --test-dir build -R '^terrain_commit_resource_' -V`. Cases are registered serially to avoid combining peak memory across large probes. For manual execution: arguments `0`, `1 copy`, `2 copy`. The no-copy mode attempts canonical restoration and may be slow at larger sizes.

## Compatibility and closure inventory

Three new profiling cases and two historical recovery cases passed in fresh optimized native executables. Primary death recovered both kits at tick 706; actual burial recovered both at tick 926, with identical recorded replay. 5/582 native registered cases freshly passed, 577 not run. Independent rebuilt shared library: 24/429 distinct replay fixtures passed (four current recovery fixtures and twenty previously outstanding in v4.54); 405 not freshly run. No observed mismatches. Previous release pass counts do not establish freshness. ABI 284 exports, 100 checkpoint cycles, 20,000 paired ticks, 10,000 continuous ticks. C/C# signature audit 284 signatures, 39 structures, 274 fields. Updated freeze/Windows registry and 14/14 synthetic platform evidence tests passed, not Windows/Unity execution. 1,562 frozen inputs. See `validation/stage460/release-gates.json` for current evidence.

## Next engineering target

v4.56: construct a genuine mutual topology deferral fixture, establish deterministic safe arbitration with both original identities and delivery connections preserved, qualify sustained independent hazard recovery and complete the large-world active-project canonical rollback gate; then expand native and replay acceptance. No unrelated functionality. Formal closure remains blocked by these gates, full native/replay qualification and Windows/MSVC and licensed Unity runtime execution.
