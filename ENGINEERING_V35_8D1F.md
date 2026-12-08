# v0.35.8d.1f Integrated emergency hauling qualification

New test structural_hauling_integrated_tests, registered as CTest 81. No production changes. Uses the real DFWorld and df_step in an 8x8x8 world with five workers, seed 42, one pickaxe and one protected destination. After autonomous pickup, place a wall immediately above the carrier; a real structural tick buries the worker and item. Verify cancellation, original item ID and indexes, and geological inventory conservation. Enable adaptive rescue only after observing burial, then advance original and restored worlds in lockstep until delivery. Account for exactly one excavated rock in the geological inventory. Reject a checksum-corrected envelope 44 with a zero owner on a carried item. Replay the entire command journal from initial checkpoint.

Release CMake build and CTest 81 passed (0.02 s); complete scenario ended at tick 30. See validation/configure-integrated.txt, build-integrated.txt and ctest-integrated.txt.

Limitations: does not separately qualify evacuation, collapse while approaching collection, or reassignment of a different active hauler to rescue. Rescue is enabled after the burial observation. No Windows/Unity execution or full regression run. Existing native feature 54, ABI 1, envelope 44 unchanged.
