# FortressEngine v0.35.8d.4d.2g.3d.21 — clearance indexing and mixed structural disaster qualification

Baseline: v0.35.8d.4d.2g.3d.20, native feature 107. Candidate feature 108, ABI 1, maximum save envelope 74, latest journal command 100. No native API or persisted field changes. Production engine and test registration changed; Unity bindings retained unchanged.

## Production changes

- Derived ordered index of explicit pending construction staging keys whose targets contain physical items. Reverse target/stage mappings permit local updates on item supply, movement, removal, retirement and structural salvage. All structural spatial mutations are routed through common insertion/erasure helpers (bulk load invalidates the cache). Empty spatial buckets retained where the baseline retained them.
- Pending membership changes are applied lazily by key, removing old stage mappings before installing new ones. This preserves staging relocation and deterministic sorted clearance priority. Allocation failures invalidate derived state rather than silently marking incomplete groups valid.
- Clearance candidate traversal in component-readiness mode visits only occupied pending explicit targets. Live order, terrain, water, support, item state, connectivity and exclusive ownership checks still run. No change to clearance semantics for legacy modes. Production selection avoids a duplicate terrain/support check for explicit targets. Derived data are not serialized.

## Qualification

GCC 14.2, CMake Release `-O1 -DNDEBUG`. Eight freshly compiled CTest suites passed, 26.30 s total (see `validation/stage321-ctest-final.log`). Native library compiled and loaded. 158 `df_*` exported symbols identical to baseline. Thirteen journal fixtures independently replayed through native features 107 and 108, three trials each, against expected byte-identical checkpoints and logistics audits. All passed. See `validation/stage321-replay.log`. Three new fixtures included under `validation/stage321-fixtures`.

### Clearance index

128 workers, 32 wall orders. 32 initial registry visits; zero clearance candidate visits during 20 idle ticks. Two public physical blocker supplies updated warm index, controlled internal relocation round trip updated both source and destination, both original blockers delivered by tick 65. 20 local spatial updates, no subsequent full registry scans. All 32 exact original wall kits embedded by tick 157; 32 incremental membership removals. Ownership audit, restored continuation and journal replay passed.

### Dynamic staging

Warm empty index accepts a new explicit target and blocker. Public wall placement above its staging tile causes geological settling, forcing staging reassignment. New staging key retains target membership; original blocker stored and UID 2 embedded in target wall at tick 60. Four changed-key examinations, zero full registry visits in warm world. Checkpoint continuation and replay passed.

### Mixed structural interruption

512 workers, two constructed staircases, four three-input industrial orders and four wall orders (construction demand introduced 16 ticks after industrial demand to overlap pickup windows). At tick 199, worker array indices 166 and 180 carried industry and construction inputs at distinct stairs. Two public excavations remove supports before next simulation tick. Both original staircase kits released; both workers buried at tick 200, hauling cancelled, held industry inputs released. Two concurrent rescue jobs, both victims recovered, all 512 alive and all eight orders completed by tick 339. All 12 original industrial inputs consumed, four walls completed, interrupted construction UID 16 embedded in a wall, 22 total item records (2 stair kits, 12 industry inputs, 4 construction kits, 4 industrial outputs). No replacement supplies after disaster. Exact interrupted order-to-kit pairing not required; recovered kit reused in one of the four walls. Ownership audit, same-version replay and active-disaster checkpoint continuation passed.

Initial mixed fixture with simultaneous demand failed to align the worker pickup windows, as did tested delays 4, 8 and 12. Logs retained; 16 tick offset chosen empirically. This is a controlled regression rather than population survival statistics. Initial multi-target compile batch timed out during dynamic staging; isolated retry and remaining individual builds succeeded.

## Performance and remaining work

Median 3-trial native replay times: indexed clearance 73.992 -> 71.902 ms; mixed interruption 148.014 -> 146.055 ms; staging reassignment 7.598 -> 8.202 ms. Other results mixed (multi-site replacement rescue 199.295 -> 208.528 ms). No general speedup claimed; measured clearance visit reduction is fixture-specific. Full terrain/clearance blocked-order readiness across all production candidates remains outstanding: this index only accelerates discovery of occupied explicit pending targets. Structural support and water still checked live. No third actual structural collapse onto assigned rescuer or underwater burial implementation in this increment. Full ordinal index optimization, mass-conserving fracture, whole-engine timing, full 131-suite run, Windows/MSVC and Unity execution remain outstanding.

## Reproduce

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG"
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_clearance_index_tests -j1
ctest --test-dir build -R '^structural_clearance_index_tests$' --output-on-failure
```
Generate new binary fixtures by setting `FE_EVENT_FIXTURES` to an existing directory and running `structural_clearance_index_tests`. Compare through baseline and candidate shared libraries using `validation/fe317-compare-replay.py`. The baseline source package is the prior cumulative archive; compiled binaries are not included.
