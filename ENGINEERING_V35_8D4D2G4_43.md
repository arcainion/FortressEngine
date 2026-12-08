# Current v0.35.8d.4d.2g.4.43 — Persistent multi-stage downward terrain access

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN.** Feature 210, ABI 1, envelope 159, journal command 193; 271 exports. Fresh Linux CTest 51/526 (46 Release `-O1 -DNDEBUG`, five separately rebuilt Clang `-O0 -DNDEBUG`), independent replay 41/395. Two-stage physical descent, original-kit reinstallation, hazardous pending-stage replacement, 15/16 and 16/16 saturation rejection, and scoped rollback passed. Windows/Unity NOT_RUN. See `validation/stage448/release-gates.json`.

**Next:** v4.44 — Full-capacity horizontal-only original-material recovery and mixed-direction staged recovery. Qualify actual end-to-end original structural kit reconstruction at 16/16 staircase capacity, extend the stage representation to allow mixed downward/horizontal/upward operations, qualify three- and four-stage routes, and preserve the persistent original goal during hazard-triggered replanning after a completed stage. Extend capacity and fault qualification to competing goals and then multiple workers. Do not close the series without broader replay, native and platform evidence.

## Production implementation

`df_enable_multistage_downward_recovery` is opt-in, idempotent, requires capacity-aware recovery and no active terrain project. Journal command 193 has zero arguments; envelope 159 uses the existing fixed-size staged record and reserves mask value 16 exclusively for downward stages. Envelope 158 and earlier reject that marker; historical upward masks retain their original meaning. No public ABI layout changes. C# P/Invoke and `EnableMultistageDownwardRecovery()` added.

The planner first retains the historical single-descent original repair search, then considers bounded two-to-four-step descent to reverse original repair goals before other frontier or spare searches. Candidate stairs have distinct grounded columns; intervening transit is limited to four safe horizontal steps from a hypothetical carved lower root. Every stage, upper work face and supporting column is included in the exclusive footprint, and the remaining stage count must fit the 16-pair capacity. The live preflight verifies every pending barrier, transit, final landing and original repair objective, and routes the worker to the current upper face. Each carve installs both directional stair cells under the existing scoped rollback operation; the persisted tail advances without changing the original kit ID or final landing. Worker descent uses ordinary navigation. Hazards invalidate the current plan and may trigger bounded replacement search. This is neither an exhaustive optimizer nor a global multi-project allocation system.

## Executed qualification

- All 1,440 baseline frozen input hashes and archive CRC match. Current freeze 1,447 inputs and registry 526 cases, 395 retained fixture triples.
- Controlled two-stage fixture derived from the retained 4.42 disaster at absolute tick 499. Before recording, clear the old project, prepare grounded lower ledge 281, move original kit 4 to it, and set lower barrier 280 to an eligible hardness. These are explicit fixture setup operations, not runtime recovery actions. No new kit supply or manual relocation after journal recording. Planner publishes 374/470 then 280/376 at tick 509, actual first descent 527, actual second descent 591, original kit 4 installed at tick 675. Checkpoints round-trip every tick; byte-identical replay and logistics audit pass. This modified fixture qualifies the original kit selected, not all seven structural identities or a naturally generated multi-level disaster.
- Separate hazard control prepares a second eligible column 269 before recording. After publication, a journaled heat command makes pending barrier 280 unsafe; replacement 374 then 269 selected at 510, physical descents at 527 and 589, original kit 4 installed at 675. Replay is identical. Replan occurs before the first carve, not after an earlier stage has completed.
- Actual retained 16-pair checkpoint and its valid 15-pair derivative reject a new two-stage search without consuming budget. Malformed face and old-envelope marker rejection pass. Pending footprint is verified; capacity reservation is scoped to the engine's single pending terrain project.
- New-mode scoped allocation sweeps: publication 223, first carve 705, second carve 731 rejections, unchanged checkpoint and same-world retry pass (1,659 total). No whole-tick atomicity claim.
- Clang Release shared engine and 46 CTest cases pass; five natural-frontier tests rebuilt under Clang O0 after grouped build timeout and pass. Initial grouped O0 test rerun timed out during second-carve sweep; all five new Release cases subsequently passed, and each Release fault sweep independently reproduced its count. 475 native cases not freshly executed.
- Shared-library replay 41/395, including both new fixture triples and the previous 39 selected historical cases, canonical restore and logistics audit pass. 354 not run. ABI probe resolves 271 exports; 100 checkpoint cycles, 20,000 paired simulation ticks and 10,000 continuous ticks pass. C/C# source audit 271 signatures, 39 records and 274 managed fields. Platform auditor synthetic self-tests 14/14. No Windows/MSVC or licensed Unity execution.
- Windows qualification pins and inventory corrected to current stage448 manifest, registry and 1,447 inputs. Static inventory parity checked; PowerShell execution remains unqualified.

## Outstanding

Three/four-step and mixed-direction descent, full-capacity horizontal-only reconstruction, post-first-carve hazard replan, spare-material multi-stage routes, global allocation across competing projects, multi-worker scheduling, large-world rollback memory/latency, full native/replay suites and Windows/Unity. No formal 4-series closure.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_CXX_FLAGS_RELEASE='-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine multistage_downward_tests -j1
ctest --test-dir build -R '^physical_bridge_multistage_downward' --output-on-failure
python validation/stage448/replay-batch.py build/libFortressEngine.so validation/stage448/replay-inputs.txt
cmake --build build --target fortress_platform_probe -j1
build/fortress_platform_probe
```
