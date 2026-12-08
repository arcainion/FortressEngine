# v0.35.8d.4d.2g.4.22 — Physical deck-access recovery and bottom-up stairs

## Production change
Additive opt-in `df_enable_bottom_up_recovery` (feature 192, ABI 1, envelope 141, journal 174; requires cross-claim recovery). Existing bridge recovery policies are preserved when not enabled. The project records reuse the existing lower/first/second/kit1/kit2/span fields. For bottom-up projects, both distinct staging cells are horizontal neighbours of the lower stair. The upper down-stair is constructed from an adjacent lower-level ledge only after the original lower up-stair is installed. Both staging cells must be free, grounded and safe; routes to both reserved unclaimed physical kits must exist. The upper exit must connect to the actual published repair stage (or a relevant bank if no stage is published). The previous deck-served check now uses the actual published repair stage instead of merely reaching either bank. The loader validates the new geometry while preserving legacy envelopes. New native and Unity bindings added.

## Executed qualification
- Linux Release `-O1 -DNDEBUG` production library and scoped test executable compiled.
- Worker-1-only baseline: all seven original structures reinstalled in 397 recovery ticks, final tick 747. No material changes beyond the existing nutrition and cooling commands. Checkpoint and journal replay matched.
- Worker-2-only with physical supplies: two additional unclaimed masonry kits explicitly supplied at depot 378, in the worker's component, along with the existing provisions and cooling. Actual bottom-up project selected lower 327, stages 328 and 315, reserved kit UIDs 16 and 17. Lower and upper stair installation, actual ascent, original kit ownership, all seven original support/deck repairs and replay verified. Final tick 808, 458 elapsed recovery ticks, health 9909. Every in-flight bottom-up checkpoint was restored byte-identically. A checksum-valid malformed project second-stage index and invalid journal command 174 were rejected. The unavailable worker is set in a controlled starting checkpoint; this does not simulate the initial fatal event.
- Both new registered native regressions passed. 153/482 fresh selected cases passed (151 of the 161 previously passing cases plus two new); 329 not run. The historical build of additional static test executables was stopped to focus on all linked bridge regressions; ten previously passing cases were not rerun. No executed registered failure. See `validation/stage427/native-rerun-results.json` and the logs.
- Independent native replay: 43/361 (41 previously selected and two new); 318 not rerun. Source-level C/C# audit: 252 signatures, 39 sequential structures, 274 fields. Native probe: 252 exports, 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Windows/MSVC and Unity runtime NOT_RUN. Platform auditor: 14 synthetic cases, not execution evidence.

## Retained failed diagnostics and limitations
The unchanged 32-cell saturated checkpoint remains incomplete after 1800 recovery ticks. Original deck target 390 at staging tile 389 remains inaccessible; original UID 5 is physically buffered at tile 376. Spare UIDs 8 and 9 at tile 432 are reachable only by worker 1, whereas UID 5 is reachable only by worker 2. No new bottom-up project can be started from the isolated lower component without reachable spares. The complementary worker-2-only case without the two supplied kits fails after 1400 recovery ticks. Both diagnostics are retained and excluded from passing regression counts. A safe shaft and staging ground must exist; no excavation, transfer by gravity, remote crafting, or multi-level access is introduced. Bottom-up-specific allocation fault injection and lifecycle interruption/retargeting are not independently qualified. New prospective-support buffer reclamation, nutrition interruption atomicity, and large-world cancellation measurements were not completed.

## Reproduction
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R '^physical_bridge_bottom_.*_tests$' --output-on-failure
build/fortress_platform_probe
python validation/stage427/replay-batch.py build/libFortressEngine.so validation/stage427/replay-inputs.txt
python validation/stage427/replay-batch.py build/libFortressEngine.so validation/stage427/new-replay-inputs.txt
# Known failed diagnostics (nonzero expected):
build/physical_bridge_atomic_tests bottom_exchange validation/stage423/fixtures/fair_exchange.initial
build/physical_bridge_atomic_tests bottom_single2 validation/stage418/fixtures/clearance-publication.checkpoint
```

## Recommended next target — v4.23
Physically supply isolated recovery components from existing material stocks without teleportation: qualify bounded safe gravity-assisted material delivery or an independently traversable alternate route; integrate reservation/provenance and destination safety. Recover original UID 5 and complete saturated deck reconstruction and the worker-2-only fixture without extra supplies. Qualify bottom-up publication, interruption and cancellation atomicity, prospective-support buffer reclamation, nutrition interruption, large-world transactions and outstanding regression/replay/platform gates. Series remains open.
