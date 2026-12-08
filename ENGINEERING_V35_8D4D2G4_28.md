# v0.35.8d.4d.2g.4.28 — physically grounded natural staircase access

Status: TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN. Feature 198, ABI 1, 258 exports, checkpoint envelope 147, journal activation 180. `df_enable_natural_stair_recovery` requires terrain-access recovery. Existing modes remain opt-in.

## Production changes
The existing single-barrier planner can now select a vertical carve: one natural stone/soil barrier, a reachable lower horizontal work face, an initially walkable cell immediately above and an independently grounded horizontal upper exit. It applies the existing conservative terrain and occupation checks, rejects ore, designated or structurally claimed terrain, and requires a continuous unprovenanced solid footing column to level zero. It searches for both original remote unclaimed kits from the upper landing. The worker walks to the work face and performs ten work ticks before the carve. The scoped final mutation changes the lower cell to an up-stair and the upper landing to a down-stair, invalidates both topologies and stores the lower-cell provenance in a separate set. No masonry kit is created or consumed. The new mode permits 16 live pairs; the existing radius-eight, 64 candidate-kit and 4096 route-expansion bounds remain. A missing or unsuitable foundation removes the pair and its directional geometry through the topology invalidation mechanism. Existing surface gravity remains authoritative. This is a voxel abstraction, not continuum rock-stress validation.

Envelope 147 carries the bounded ordered natural-stair record set after the terrain-dig record. A vertical dig uses the existing record layout with far equal to the upper landing. Nested legacy loading admits directional geometry only if it has constructed provenance or matches the outer natural pair set; the outer loader validates pair geometry and footing. Existing checkpoint/journal forms are unchanged. The route preflight discards partial derived connectivity caches on allocation failure for the new mode; final carve uses scoped DFWorld rollback.

## Executed evidence
- Original donorless vertical-only checkpoint from stage418, worker 1 unavailable and original spare kit UIDs 8/9 still in tile 432. Existing physical provision and cooling procedures retained; no extra masonry kit and no material relocation. The sole survivor excavated natural pair 302/398 at recovery tick 102. Both original spare kits became connected; actual ascent observed. All three original supports and four original deck kits were reinstalled in 387 recovery ticks (final tick 737). Worker 2 health 9909, food 9525, drink 6890. Every tick checkpoint restored byte-identically, final journal replay matched. The retained older negative control without new activation remains blocked at 1400 ticks.
- New user stockpile at prospective upper landing cancels pending carve with terrain unchanged. Actual footing excavation on a branch after completion removes both natural stair directions and passes logistics audit and canonical checkpoint restoration. Checksum-valid malformed pair and invalid activation command rejected.
- Final carve fault sweep: 616 injected allocation rejections, no absorbed allocation, byte-identical checkpoints and successful same-world retries. Initial loader rejection and retry failure logs retained; fixes verified by final run. No whole-tick or support-loss rollback claim.
- 154/492 native cases freshly passed: all 153 previously qualified cases plus one new. Native regression evidence includes 152 retained cases rebuilt against current source/library, a separately rebuilt physical staircase case and the new CTest case. 51/369 independent replays passed. 258 C/C# signatures, 39 structures, 274 fields, 258 native exports. Probe passed 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Synthetic platform auditor 14/14. 1365 frozen inputs verified. Windows/MSVC and licensed Unity NOT_RUN.

## Open gates
Generalized multi-wall and multi-level route planning, excavation-produced materials, persistent project footprints, occupied-stockpile drain atomicity, excavation publication and support-loss allocation atomicity, bottom-up interruption, nutrition interruption, large-world rollback memory/latency and full native/replay/platform gates remain open. No global feasibility guarantee. The positive fixture is the original controlled donorless starting topology, not a newly simulated fatal accident. Natural stairs do not own masonry-kit provenance and do not serve as anchors for arbitrary constructed stair stacks.

## Reproduction
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe
ctest --test-dir build -R 'physical_bridge_(natural_vertical|terrain_pocket|terrain_blocked)_tests' --output-on-failure
build/fortress_platform_probe
python validation/stage433/replay-batch.py build/libFortressEngine.so validation/stage433/replay-inputs.txt
```
