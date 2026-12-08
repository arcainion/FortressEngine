# v0.35.8d.4d.2g.4.27 — donor-independent one-wall terrain access

Status: TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN. Feature 197; ABI 1; 257 exports; envelope 146; journal activation 179. `df_enable_terrain_access_recovery` requires hardened deck recovery. Existing feature modes remain opt-in.

## Production changes
A sole living worker during bridge disaster recovery can identify a single conservative horizontal natural stone or soil barrier connecting its reachable component to a remote pair of existing unclaimed masonry kits. The search is bounded by radius eight, at most 64 available-kit entries and 4096 route expansions per invocation. The worker walks an actual safe route to the work face, then excavates across ten work ticks. The operation uses the existing emergency-style terrain removal and structural invalidation, creates no new items and permits no implicit vertical edges. The record persists the barrier, opposing faces, two existing kit IDs, worker and progress. Terrain, structural ownership, foundation, heat, occupation and both material routes are revalidated before movement or work. Final removal uses a scoped DFWorld rollback backup. A bounded miss is not a global impossibility proof.

## Executed evidence
- `bottom_terrain_pocket`: controlled original disaster checkpoint, worker 1 unavailable, existing spare UIDs 8/9 relocated during setup to a pocket at 368 separated by natural soil barrier 367, work face 366. Setup opens the pocket with a terrain command before journaling. Physical nutrition provisions and cooling retained. No additional masonry kits. Actual autonomous excavation completes after 104 ticks; bottom-up access project published after 120 ticks. Worker 2 physically ascends and reconstructs all seven original structural components in 514 ticks (final tick 864, health 9909). Every tick restored byte-identically and replay matches. Checksum-valid malformed progress and invalid activation 179 rejected.
- Scoped cancellation probe: user designates a new stockpile above the barrier while excavation is pending; production step rejects it, clears the excavation record and leaves barrier intact.
- Scoped final excavation allocation sweep: 570 injected allocation failures, unchanged checkpoints, authoritative audits and same-world retries matching reference. No whole-tick guarantee.
- `bottom_terrain_blocked`: original donorless topology, no kit relocation or extra kits; 1400 ticks without admitting a dig or reaching original spare kits at tile 432. Living worker 2 remains healthy (9909); complete reconstruction fails. The registered negative case passes because no route is invented; it does not qualify recovery. Checkpoints and replay match.
- 153/491 native cases freshly passed, including 151 previous cases and two new. The old stair-support target build was interrupted and is not counted; staircase target rebuilt and passed. 50/368 replay fixtures independently passed. 257 native exports; 257 C/C# signatures, 39 structures, 274 fields; native smoke 20,000 paired ticks, 10,000 continuous ticks and 100 checkpoint cycles. Windows/MSVC and licensed Unity NOT_RUN.

## Open gates
Generalized multi-wall and vertical excavation, original donorless vertical-only recovery, persistent footprint reservation, occupied-cell drain atomicity, excavation publication atomicity, full nutrition interruption, whole-tick and complete large-world rollback remain outstanding. 338 native and 318 replay cases not freshly rerun.

## Reproduction
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R 'physical_bridge_terrain_(pocket|blocked)_tests' --output-on-failure
build/fortress_platform_probe
python validation/stage432/replay-batch.py build/libFortressEngine.so validation/stage432/replay-inputs.txt
```
