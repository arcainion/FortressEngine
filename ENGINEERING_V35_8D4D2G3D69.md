# FortressEngine v0.35.8d.4d.2g.3d.69 — Integrated disaster resilience

## Release disposition

TARGETED_VALIDATED and selected COMPATIBILITY_VALIDATED. Not full series closure. Baseline `FortressEngine-0.35.8d.4d.2g.3d.68.zip` SHA-256 `b19707ca1de71247177fb4365c0435ea5f7c26bdf2fd9db77a55a4feefb421eb`. Feature 156, ABI 1, highest envelope 111, activation command 142, 212 exported df_ functions, 302 registered CTest entries. All previous 211 native exports retained. 62 selected native entries passed (5 new, 6 previous freshly built direct-source, 51 reused ABI-linked executables explicitly loading feature 156). 121 selected replay fixtures reproduced byte-for-byte (116 baseline + 5 new). 240 current-version CTest entries not run. Full historical corpus, Windows/MSVC, Unity runtime, allocation-failure and large-world qualification not run.

## Production change

`src/engine.cpp`: new opt-in `impactRecovery` flag, activated by `df_enable_impact_recovery(DFWorld*)`. Requires both fatal recovery and hazard evacuation; returns -1 null, -2 missing prerequisites, 0 success/idempotence, -3 journal allocation failure. Command 142 with three zero operands. In `resolve_surface_gravity`, on actual displacement of a living non-buried worker, reset that worker's demolition reservation (worker, progress, face), erase the transient demolition-work marker and erase remaining evacuation route **before** existing falling-rescue, haul, nutrition, construction and task release. This closes the stale ownership interval at the gravity phase, including gravity after ordinary worker updates. No new worker scheduling or material identity scheme. Existing end-of-tick reconciliation already addresses many such stale reservations; no claim that the old scheduler always fails to replace workers. The comparison tests directly isolate this phase. Earlier modes retain behavior. Envelope 111 uses the identical envelope-110 route payload with a distinct version and requires fatal recovery in the inner world. Existing envelope-110 state and activation remain valid. Public header and C# P/Invoke/managed wrappers updated; Unity runtime not executed. No new structures or ABI layout changes.

## New executable qualification

`tests/structural_integrated_disaster.cpp`, registered five scenarios. All final runs passed (`validation/stage369-tests-complete.log`).

### Industrial bank/bridge collapse, two-input smelting

16x16x8, 2 workers, seed 42. Public commands physically construct bank wall UID 1 and bridge UID 2. Smelter on near side, ore UID 3 and coal UID 4 supplied at far bank. No staged worker positions, needs, progress or internal material changes. At tick 93, worker 2 is carrying an original input across the bridge; other input is exclusively held (state 13) on the far bank. Public excavation destroys the physical bank and dependent bridge. Two ordinary salvage stockpiles are publicly designated **after** collapse, before the next tick; no materials or terrain repair are supplied after the disaster. Both the worker and inputs actually fall, and the existing industrial reservation is released. After tick 94, both inputs are loose at landing indices 1143 and 1144, their original UIDs unchanged. Worker survived. Checkpoint of damaged state is loaded independently and every subsequent tick compared byte-for-byte. Bank rebuilt tick 137 using UID 1; original ore and coal consumed and iron bar UID 5 created at workshop tick 168; bridge rebuilt tick 178 using UID 2. Output then stored in ordinary stockpile (final tile 1159). Final ownership audit, canonical restore, public-command journal replay from initial tick 0 and actual native shared-library replay passed. The test demonstrates combined structure/industrial recovery, not production that requires bridge repair: smelting completes before bridge rebuild. It also requires configured salvage destinations and does not establish automatic creation of stockpiles.

Exploratory failures retained: first run completed production at 163 but both structures remained unrepaired at tick 744 without salvage stockpiles. Adding the two public designations reproduced bank and bridge recovery. A subsequent assertion assumed the output must remain at workshop after completion; final test checks creation at workshop and accepts valid later storage. No production behavior was altered to force these outcomes. Automatic salvage-destination provisioning remains outside the selected scope.

### Fatal and nonfatal demolition work-face failure

Actual physical wall target UID 1, 2 workers. Initial positions and physiological state staged; ordinary ticks admit worker 1 and achieve service progress 2. Health and worker 2 sleep staged before disaster checkpoint. Public excavation removes ordinary terrain support directly beneath worker 1's work face, not the physical wall being demolished. At isolated actual gravity-helper boundary, a legacy envelope-110 copy retains worker 1/progress 2 and transient worked marker; feature 156 releases these immediately. This helper comparison stages the transient worked marker to represent a late gravity phase and is not a full natural late-phase failure test. The main scenarios execute actual `df_step` calls: excavation tick 39, fall tick 40 (one level; fatal health 0, nonfatal health 9750), worker 2 acquires the job tick 40, physical demolition completes tick 44. Original kit UID 1 remains available and target ownership is released. Checkpoints/audits and journals from the staged pre-impact checkpoint passed in both scenarios; native library replay also passed. This is distinct replacement following actual work-face support failure, not merely physiological interruption.

### Persisted evacuation route invalidated by actual fall

Two physical directional staircase endpoints constructed. Idle worker's initial position staged; queues designated through public commands, real tick moves worker onto second queued stair, retaining a two-point persisted route. Public excavation removes support beneath that worker. Independent helper comparison: feature 156 removes route at gravity boundary, legacy envelope-110 retains route until later reconciliation. Actual subsequent tick 83 displaces worker alive and clears route; checkpoint, audit and public journal replay from staged starting checkpoint passed. No full integrated thermal route qualification.

### Activation / format

Null and prerequisite rejection, idempotence, valid envelope 111 save/load, count corruption and malformed command 142 rejection. Independent ctypes test (`stage369-impact-abi.py`) verifies native activation on a retained active-route checkpoint, missing-fatal prerequisite rejection, two successful activations journaled (fatal then impact), route retained on activation, byte-identical loading, checksum-valid forged 111 missing fatal prerequisite rejected, all five new final checkpoints canonical and audited. No old export removed.

## Qualification and reproduction

GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, Linux Release `-O1 -DNDEBUG`. Build commands run separately. Example from archive root:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_integrated_disaster_tests -j1
cmake --build build --target structural_emergency_closure_tests -j1
cmake --build build --target structural_hazard_evacuation_tests -j1
mkdir -p validation/stage369-fixtures
FE_EXTENDED_HYDRAULIC_FIXTURES="$PWD/validation/stage369-fixtures" ctest --test-dir build -R '^structural_integrated_disaster_' -V
ctest --test-dir build -R '^structural_(emergency_closure|hazard_evacuation)_' --output-on-failure
python validation/stage369-native-replay.py build/libFortressEngine.so
python validation/stage369-impact-abi.py build/libFortressEngine.so
```

ABI-linked run reused `/mnt/data/build66` test executables and CTest registry (51 previously ABI-linked entries selected by `validation/stage357-abi-linked.regex`), explicitly set `LD_LIBRARY_PATH=/mnt/data/build69` and verified with `ldd`; all passed. To reproduce on a clean environment build the corresponding targets from the current CMake project and use the regex to select entries. Logs `stage369-abi-link.txt`, `stage369-abi-tests.log`, `stage369-previous-tests.log`, `stage369-native-replay-final.log`, `stage369-native-exports.txt`, `stage369-impact-abi.log`, and build logs retained. Direct-source test executables were freshly compiled. All five new fixtures are under `stage369-fixtures`. The earlier full 64-site test was not rerun in this increment.

## Unresolved gate and decisions

Combined victim recovery specifically dependent on physical foundation reconstruction remains OUTSTANDING. Prior fatal foundation replacement and staircase-reconstruction-dependent rescue are separate tests; both retested successfully. No new combined dependency proof attempted in this increment. Prioritize integrated industrial recovery, impact replacement and persistent route cancellation; do not relabel partial success as full emergency closure. Thermal mode incompatibility remains: `df_enable_populated_thermal` rejects structuralEnabled, confirmed by source and previous activation test retested. Explicitly defer structural/populated thermal integration beyond the 3d series as a proposed scope decision, subject to user approval; no changes to activation restriction. Dry route safety remains qualified. Full combined magma/thermal/collapse scenario NOT_RUN. Other outstanding items: scheduler fairness under adverse load, structural preview profiling, asynchronous geological destruction provenance, complete native and historical replay corpus, Windows/Unity platform qualification. Feature freeze at planned v3d.71; target v3d.73 final release remains conditional on release-blocking gaps. Carry combined foundation dependency into closure gate rather than expanding scope. Next v3d.70: scheduling and performance closure with bounded/adversarial regression and provenance, retry critical combined foundation-dependent scenario if feasible. No claims of full 3d completion.
