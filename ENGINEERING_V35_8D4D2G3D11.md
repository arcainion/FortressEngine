# v0.35.8d.4d.2g.3d.11 — Deterministic construction scheduling and staged material preference

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.10.zip`, feature 97. Candidate feature 98; native ABI 1 retained; opt-in save envelope 70 and journal command 96. Linux GCC 14.2, C++17, Ninja Release `-O1 -DNDEBUG`.

## Verified diagnosis and production changes

The historical 24-order pressure fixture had 16 completed structures and eight ready, pending orders after 500 ticks. All eight pending entries were free and terrain/material-clear; zero occurred in the first 16 entries of the legacy worker-1 probe window at tick 500. The legacy scan rotates using `(tick+worker_id)%tile_count` as a workshop-map lower-bound key, not a workshop ordinal, and completed entries count against its 16-entry limit. With the original fixture's staging tile IDs well above that rotation range, later ready jobs are hidden behind completed records. This is a verified explanation for the observed fixture, not a universal claim about every incomplete construction order.

The new opt-in `df_enable_fair_construction_scheduling` requires staircase support mode and tick zero on initial activation, and is idempotent. Under this mode, the production workshop iterator starts at ordinal `(tick/5+worker_id/5)%workshop_count` (64-entry maximum), and examines at most one complete cycle if no reservation succeeds. Existing eligibility, target clearance, support, connectivity, free destination, recipe and exclusive reservation rules are retained. This rotation applies to the shared structural production workshop selection, including non-construction recipes. For single-input physical construction jobs, the engine first checks `itemsByTile` at the staging tile and selects an eligible available local input in item-index order. Otherwise the original 16-item rotating material probe remains. The local preference changes choice, not material identity or accounting. No changes to the structural failure worklist algorithm, workshop capacity or routing budgets were made.

Activation is persisted by envelope 70, a 16-byte wrapper around envelope 69; checksum, exact length and nested-version validation are mandatory. Command 96 records activation with zero arguments. Existing envelopes/journals do not implicitly activate the new mode. No persistent scheduling cursor or counter is required. New C ABI declaration and C# P/Invoke/managed activation method are provided. Feature 97's 153 native `df_*` exports are retained; one new export is added. The default remains disabled.

## Executable qualification

`structural_construction_scheduling_tests` uses public commands for activation, construction designations, item supply, support excavation/repair and simulation. All scenarios audit logistics every tick; compare immediate checkpoint bytes, deterministic replay, and five additional restored continuation ticks. The pressure scenarios cover all eight construction recipes, exact per-construction staging kit provenance and no item duplication. Each uses a 500-tick completion budget.

| Mode | World | Workers | Jobs | Complete | Pending | Living | Embedded | Completion tick |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Legacy | 64 x 32 x 8 | 64 | 24 | 16 | 8 | 64 | 16 | Not completed at 500 |
| New | 64 x 32 x 8 | 64 | 24 | 24 | 0 | 64 | 24 | 65 |
| New | 64 x 32 x 8 | 128 | 32 | 32 | 0 | 128 | 32 | 89 |
| New | 64 x 64 x 8 | 256 | 64 | 64 | 0 | 256 | 64 | 135 |
| New | 64 x 64 x 8 | 512 | 64 | 64 | 0 | 512 | 64 | 140 |

All 184 supplied kits in the four completed new-mode scenarios were embedded in their intended construction; exact item indices and original UIDs verified. No missing or additional materials. Across the independent four cases, all 960 workers survived. Malformed envelope 70 length and nested version with recomputed outer checksum were rejected. Activation without prerequisites was rejected. A further public-command test selected local UID 2 over distant UID 1, then reserved UID 1 for another staircase; removing its foundation interrupted the live transaction and released that UID. Original and restored active checkpoints matched through the disruption and subsequent repair. Autonomous completion with original UID 1 at tick 100, ownership audit, save and journal replay passed. Recorded elapsed wall-clock times are incidental measurements and not a population scaling or structural speedup benchmark.

Seven freshly compiled CTest suites passed: structural_construction_scheduling_tests, structural_failure_worklist_tests, structural_stair_support_tests, structural_construction_clearance_tests, structural_resilient_logistics_tests, structural_logistics_audit_tests and structural_debris_disaster_tests. CTest total 8.28 seconds. There are 121 registered suites; 114 were not run in this increment. The native feature-97 and feature-98 shared libraries independently replayed the three previous journals (`mixed`, `populated`, `pressure`) to byte-identical canonical checkpoints, also matching the recorded feature-97 expected states. See `validation/fe311-cross-version.txt`, `fe311-native-exports.txt`, `fe311-scheduling-run.txt`, `fe311-ctest.txt` and compile logs. This is targeted compatibility, not an exhaustive historical proof.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_construction_scheduling_tests -j1
build/structural_construction_scheduling_tests
ctest --test-dir build -R '^structural_construction_scheduling_tests$' --output-on-failure
```

For historical comparison, regenerate `mixed`, `populated`, `pressure` fixtures using the unmodified feature-97 `structural_failure_worklist_tests` with `FE_WORKLIST_FIXTURES` pointing to an existing directory; run `validation/fe310-compare-replay.py` with this directory and the two compiled libraries.

## Remaining work / design choices

- The scheduler mode is opt-in for journal compatibility. The legacy stall is intentionally retained when disabled. New mode changes reservation order and may alter industrial scheduling; broad mixed industrial workload qualification with it enabled remains open.
- Construction preference is only for eligible on-staging inputs. The fallback still has the legacy bounded nonlocal material search, and target clearance and ordinary hauling retain their existing probes. No universal starvation-freedom or throughput guarantee is claimed. A complete workshop cycle has a larger worst-case probe budget than the legacy 16 entries. A separate indexed pending/ready registry or component-aware material admission may improve this cost.
- The 64-workshop capacity remains; the largest fixtures use all 64 records but not more. The 512-worker qualification is construction throughput, not a 512-worker simultaneous disaster/rescue stress test.
- Structural worklist wall-time overhead, reverse staging lookup optimization, underwater debris burial and mass-conserving mechanical fracture remain outstanding. Windows/MSVC, Unity execution and remaining 114 suites are not qualified here. No new mechanics or performance claims beyond the recorded tests.
