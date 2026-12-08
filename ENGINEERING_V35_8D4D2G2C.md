# v0.35.8d.4d.2g.2c — Industrial recovery closure (partial emergency qualification)

Baseline: v0.35.8d.4d.2g.2b. Feature 78; ABI 1; envelope 60; journal 87. No new API or serialization fields.

Production change: resilient hauling reconciliation checks connectivity of every held input to its workshop when surface navigation is enabled. A disconnected held input cancels the entire transaction via the existing drop_haul mechanism, retaining resource identities and outstanding manual orders.

The extended emergency gravity regression uses public commands to restore complementary legacy stairs after a remote held input falls. The existing scheduler completes the original order without new supplies, consuming all three original UIDs and producing exactly one masonry kit at tick 163. Checkpoint and replay equality pass. A second regression isolates a supported held input with four walls, verifies cancellation without falling, reopens access and completes production at tick 123; audit, checkpoint and replay pass. Malformed envelope 60 with recomputed outer checksum is rejected (wrong nested version). Existing fatal health fixture, reserved-input fall and flooded/bottom landing predicate tests pass.

Build: CMake Release with -O1 -DNDEBUG. Separate compilation targets. Final CTest: 5/5 passed, 0.17 seconds (validation/ctest-recovery-all.txt). Initial disconnected-input fixture failed to select a source clear of other items; revised site spacing resolved this fixture issue. Logs retained.

Outstanding: actual naturally scheduled rescuer falling and replacement; actual flooded entity landing; physical directional staircase traversal under gravity (legacy stairs used in recovery); full 105-suite run; standalone shared library, Windows and Unity runtime qualification. No cross-version replay guarantee for changed reconciliation behavior. No new registered test target; existing suite extended.

Next target: close actual rescue interruption/reassignment, flooded entity landing and directional staircase integration before expanding structural engineering.
