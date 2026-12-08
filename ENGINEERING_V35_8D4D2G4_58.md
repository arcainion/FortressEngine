# v0.35.8d.4d.2g.4.58 — Bounded native and replay qualification convergence

Status: `TARGETED_VALIDATED_BOUNDED_REGRESSION_PARTIAL_SERIES_OPEN`. Not a final closure candidate. No production engine, header, Unity binding, CMake, test source or fixture change. Baseline ZIP CRC and all 1,576 frozen input hashes verified. The fresh Clang `-O1 -DNDEBUG` build was interrupted before producing a library. Fresh Clang `-O0 -DNDEBUG -w` library and selected native executables compiled successfully. The optimization downgrade is explicitly limited to this qualification build; no production build setting was changed.

## Executed qualification

- Four standalone structural/rescue tests passed through CTest (clean JUnit receipts).
- Of 60 cases registered to the physical_bridge_atomic_tests executable, 44 passed with clean individual process exits, eight distinct cases timed out, and eight lack a completed receipt. No assertion failures reported. The first batch completed 20 passes; the second batch logged 24 passes and seven timeouts before external interruption. Retry logged eight timeouts before external interruption, seven of them repeated. Only distinct completed passes are credited.
- The four structural tests and 44 bridge cases were outstanding in v4.57; no overlap with its 109 fresh native passes. The two revisions therefore cover 157 distinct native cases at the source level, but not on one binary or optimization configuration. Do not sum these results to declare optimized regression acceptance.
- 128/433 independent shared-library replays passed with exact child PASS markers and zero child exits; batch 1 passed 48, batch 2 recorded 75 before interruption, and the five missing cases passed on retry. The full-queue isolated retry timed out at 25 seconds (no fresh pass). 304 further fixtures have no fresh result. Historical v4.56 all-433 assertions remain historical, including one missing clean receipt.
- Native ABI consumer passed 284 exports, x64 ABI/feature checks, 100 checkpoint cycles, 20,000 paired ticks and 10,000 continuous ticks on the fresh O0 library.
- Platform evidence auditor passed 14/14 synthetic cases; actual Windows and licensed Unity execution not performed.

Evidence: `validation/stage463/` contains per-case native logs/receipts, replay batches, fresh and outstanding inventories, build logs, native consumer output, freeze manifest and release gates. `native-batch.py` executes exact registered cases using an actual CTest inventory, bounds each case, and writes individual logs and executable hashes. It rejects cases requiring special CTest semantics instead of treating them as plain subprocesses. Both runner smoke cases passed; those duplicate passes are not counted again. `replay-batch.py` now checks the exact PASS marker as well as exit status, supports configurable parallelism and timeout, validates fixture lists, requires enabled Python assertions and returns a nonzero batch exit on any non-pass. Two selected replay smoke cases and an intentional short-deadline negative control passed; duplicate receipts and intentional timeouts are excluded from qualification counts. These scripts do not create a guarantee that the full suite will fit within a particular execution budget.

## Reproduction (Linux)

For final acceptance prefer a single optimized build on a host with adequate execution time:

```bash
cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE='-O1 -DNDEBUG'
cmake --build build -j2
ctest --test-dir build --show-only=json-v1 > build/inventory.json
ctest --test-dir build -C Release --output-on-failure --output-junit "$PWD/build/native-ctest.xml"
python validation/stage463/replay-batch.py build/libFortressEngine.so validation/stage463/replay-qualified-paths.txt --timeout 300 --jobs 2
python validation/stage463/replay-batch.py build/libFortressEngine.so validation/stage463/replay-outstanding-paths.txt --timeout 600 --jobs 2
```

To run bounded subsets on a freshly built tree, use the native runner with a fresh evidence directory. For example:

```bash
python validation/stage463/native-batch.py build/inventory.json validation/stage463/atomic-cases.txt build build/atomic-evidence --timeout 300 --jobs 2
python validation/stage463/replay-batch.py build/libFortressEngine.so validation/stage463/replay-final-receipt.txt --timeout 900 --jobs 1
```

Use CTest itself for cases with special outcome/fixture/environment semantics. Regenerate its inventory after compilation. These are reproducible commands, not claims that the optimized acceptance run was performed. Larger timeout values are proposed local qualification bounds, not measured completion times.

## Open closure gates

Optimized build in this increment; complete native suite on one accepted build; complete fresh replay suite with clean full-queue receipt; maximum-world canonical rollback and actual active-project resource qualification; genuine mutual topology conflict reproduction/resolution or explicitly approved scope boundary; Windows/MSVC and licensed Unity acceptance. No new mutual-deadlock fixture, resource qualification or policy change was attempted in this increment. Existing fail-closed guard and historical resource boundaries remain. Do not declare formal series closure. Next v4.59: qualification on a stable optimized build, remaining native suites and long replay receipt, final resource/liveness acceptance and platform evidence.
