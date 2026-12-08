# v0.35.8d.4d.2g.4.26 — scoped dependency-repair transaction hardening

Status: TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN. Feature 196; ABI 1; 256 exports; envelope 145; journal activation 178. `df_enable_hardened_deck_recovery` requires dependency-aware deck recovery. Historical modes remain opt-in and preserved.

## Production changes
The previous frontier policy treated any reachable pending deck stage as sufficient to block other original repairs, even if its original kit was unreachable. New pending-readiness evaluation checks supported and accessible staging, terrain and original-material availability, including existing in-flight or delivered ownership. A scoped frontier operation selects at most one eligible repair, performs route/support preflight before the fallible pending-provenance insertion, then updates order state and nonthrowing cache membership. Duplicate provenance is rejected. Exceptions during preflight invalidate derived caches. Non-deck reopening remains legacy behaviour; no whole-tick rollback guarantee.

## Executed evidence
- `deck_reopen_atomic`: exact v4.24 saved access milestone. 123 injected allocation rejections, unchanged checkpoints, authoritative audits and successful same-world retry matching the reference result. A controlled probe preserves stage accessibility while relocating the original loose kit to disconnected tile 403; the checkpoint remains valid and pending-readiness correctly rejects it. This independently tests the predicate, not a generalized multi-span dependency graph. Envelope 145 restoration and invalid command 178 rejection pass.
- `deck_hardened_saturated`: controlled original 32-cell disaster checkpoint, physical provisions, cooling and additional permanent storage as in v4.25. All three original supports and four deck segments restored in 539 recovery ticks; original staircase kits 8 and 9 installed. No new staircase kits. Original kit mapping and deterministic replay verified.
- `bottom_single2_donorless` diagnostic: all latest feature modes enabled; worker 1 unavailable, worker 2 survives 1400 ticks with health 9909. Both spare masonry kits remain at tile 432, outside the worker's component. Reconstruction fails and is not counted as a passing registered test. No donor-independent access solution introduced.
- 152/489 native cases freshly passed, including 150 previous cases and two new. 49/367 replay fixtures freshly passed (48 prior plus one new). 256 native exports, C/C# signatures; 39 structures, 274 fields; native smoke 20,000 paired ticks, 10,000 continuous ticks and 100 checkpoint cycles. Windows/MSVC and licensed Unity NOT_RUN.

## Open gates
Donorless access feasibility remains first priority. A physical route cannot be assumed when materials are unreachable; investigate safe existing terrain routes or valid excavation, without teleportation or fabricated materials. Persistent staircase footprint reservation, occupied-cell drain atomicity, bottom-up cancellation, nutrition interruption, whole-tick and complete large-world rollback remain outstanding. 337 native and 318 replay cases not rerun.

## Reproduction
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R 'physical_bridge_deck_(reopen_atomic|hardened_saturated)_tests' --output-on-failure
build/physical_bridge_atomic_tests bottom_single2_donorless validation/stage418/fixtures/clearance-publication.checkpoint # known failing diagnostic
python validation/stage431/replay-batch.py build/libFortressEngine.so validation/stage431/replay-inputs.txt
```
