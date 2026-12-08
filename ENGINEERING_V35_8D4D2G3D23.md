# FortressEngine v0.35.8d.4d.2g.3d.23 — Extended hydraulic displacement and actual structural rescuer interruption

Baseline: v0.35.8d.4d.2g.3d.22. Feature 110; ABI 1; optional outer save envelope 76; activation journal command 102. Native/managed entry point: `df_enable_extended_hydraulic_displacement` / `EnableExtendedHydraulicDisplacement`.

## Production changes

- Opt-in tick-zero mode requires hydraulic debris burial. Legacy immediate-neighbor order and outcomes retained when disabled. Extended mode searches eligible connected capacity in deterministic breadth-first order (above, horizontal neighbors in existing order, below), visiting at most 4,096 cells including origin. It propagates through cells that are saturated or would be saturated by the proposed displacement. Solid, hydraulic boundary and zero-capacity cells are excluded. A fixed seven-entry transfer plan is sufficient because source depth is at most seven units. No movement is committed unless the whole displacement fits. Insufficient capacity or search-budget exhaustion falls back to existing wet injury-only behavior. Net transfers use existing hydraulic accounting. This is not a pressure, porous-rubble or momentum solver.
- Canonical outer envelope 76 wraps envelope 75, validates length, checksum, nested version and prerequisites. Journal command 102 validates zero arguments. Existing 159 df_* exports retained; one new export. Unity declarations updated; Unity consumer not compiled.

## Verified executable evidence

GCC Release `-O1 -DNDEBUG`. Build targets separately with `cmake --build <build-dir> --target <name> -j1`. Run `ctest --test-dir <build-dir> --output-on-failure -R '^structural_(extended_hydraulic|hydraulic_debris|hydrology|rescue_gravity|debris_disaster)_tests$'`.

5/5 freshly compiled selected suites passed, 1.35 seconds CTest time; 133 registered tests. See `validation/ctest-extended-hydraulic23.log`.

New `structural_extended_hydraulic_tests`:
- Public legacy control: occupied landing with all immediate capacity saturated, injury only; 10 units conserved, tick 9.
- Extended mode: remote receiving cell two levels above occupied landing, 10 units conserved, actual burial. Opening side walls via public excavation provides access; autonomous rescue tick 18, surviving victim health 8550. Original item identities retained. Restored world advances byte identically. The first fixture with only one opened side failed to establish recovery; revised fixture opens all side walls, no direct excavation of victim. No claim of autonomous tunnelling through sealed walls.
- Sealed control: partial free capacity but inadequate total (nine units), direct preflight returns false and entire checkpoint remains byte identical; public gravity subsequently causes injury without burial; nine units conserved. Controlled internal preflight is not a journal command and has no authoritative mutation. Invalid outer length and wrong nested envelope version with recomputed outer checksum rejected; nonzero activation argument rejected.
- Eight-worker actual structural rescuer interruption: physical staircase constructed, initial victim buried by supplied masonry, active rescuer stands on staircase at tick 41. Foundation excavation destroys completed staircase, releases original kit, three water units supplied to landing, actual fall and burial of rescuer, reservation cancelled. Public side excavation opens alternative access. Replacement rescuer verified; two living recoveries by tick 48; all three original physical items stored by tick 72. Per-tick audits, volume conservation, checkpoint continuation, original UID and replay assertions pass. This is not a combined three-structure 512-worker collapse; initial burial uses supplied masonry. Third structural collapse in the larger multi-site scenario is open.
- Prior hydraulic debris, hydrology, rescue gravity and debris disaster regressions passed.

Initial test build had nested main conflict, fixed with entry-point guard. Initial containment placement attempted an occupied spawn tile and was rejected; corrected to active hauler location. Intermediate single-side access recovery failed, then all side walls were opened. Logs preserved.

## Native compatibility

`validation/stage323-native-compare.py` with actual feature-109 and 110 compiled shared libraries: 15 unique historical journals and one new legacy control byte identical in both versions. Three new-mode journals exactly reproduce expected checkpoints; previous engine rejects new command and save. Two historical 512-worker flooded disaster journals also replay with command 102 inserted; entire inner checkpoint payload equals original envelope 75, repeated replay exact. These fixtures have sufficient local displacement capacity; they do not qualify extended-distance hydraulic displacement with 512 workers. Export lists in validation directory. No general performance claim; no full-suite, Windows/MSVC or Unity execution.

## Outstanding

- Actual third constructed structure collapse in combined 512-worker multi-site replacement-rescue scenario; large-volume remote displacement stress including exhaustion of the 4,096-cell budget and competing multiple displacements.
- Pressure gradients, porous rubble and submerged rescue physics; mass-conserving mechanical fracture.
- Persistent terrain-blocked workshop registry, incremental ordinal maintenance, structural worklist execution-time optimization.
- Full native qualification and Windows/MSVC + Unity consumer qualification.
