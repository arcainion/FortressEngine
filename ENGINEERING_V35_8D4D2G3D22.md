# FortressEngine v0.35.8d.4d.2g.3d.22 — Hydraulic debris burial and flooded emergency recovery

Baseline: cumulative v0.35.8d.4d.2g.3d.21. Feature 109; native ABI 1; optional outer save envelope 75; activation journal command 101. Native and managed entry point: `df_enable_hydraulic_debris_burial` / `EnableHydraulicDebrisBurial`.

## Production changes

- Opt-in at tick zero, requires flooded debris impact and therefore unrestricted hydrology, structural debris and rescue prerequisites. Repeated activation is idempotent. Existing modes keep their existing formats and behavior. Thermal modes are incompatible with structural simulation; this mode explicitly rejects thermal activation and thermal saves.
- For eligible flooded, directly ground-supported, occupied landing cells, preflight the entire water displacement into at most five adjacent cells (above, then the established horizontal neighbor ordering). Exclude solid and hydraulic boundary cells; respect capacity. No mutation if total capacity is insufficient. Preserve legacy wet injury-only handling for ineligible or saturated landings. Use ordinary water transfer accounting, then the existing burial ledger, cancellation and rubble creation logic; no duplicate inventory item. Existing gravity and rescue order is unchanged.
- Wrapper 75 is outermost; validates checksum, length, canonical nested envelope 67–74 and flooded-mode prerequisite. New journal command 101 validates zero arguments. ABI 1 and all existing 158 df_* exports preserved; one new export. Unity declarations added, Unity consumer not compiled.

## Verified executable evidence

Release GCC 14.2.0, `-O1 -DNDEBUG`. Build separately with `cmake --build <build-dir> --target <name> -j1`. Run `ctest --test-dir <build-dir> --output-on-failure -R '^structural_(hydraulic_debris|clearance_index|recipe_readiness|debris_disaster|hydrology|rescue_gravity)_tests$'`.

Six of six selected suites passed (23.86 s); 132 registered tests total. See `validation/ctest-hydraulic-debris22.txt`. Full suite, Windows/MSVC and Unity integration not run.

- `structural_hydraulic_debris_tests`: partial depth 3 and full depth 7; actual falling supplied masonry, victim rescued and original cargo and masonry stored at tick 28, volume conserved, no solid-water cells; byte-identical restored continuation and journal replay. At full depth public water supply can interrupt a haul before the impact; the partial-depth case has an active haul. Saturated neighbor fixture retains injury-only behavior with eight water units conserved. Malformed wrapper length with valid recomputed checksum rejected. Activation prerequisite and thermal rejection checked.
- `structural_clearance_index_tests`: requalified all old cases; wet mixed scenario has two actual constructed staircase collapses, 3+7 units at landing cells, two buried haulers rescued, 512 workers alive, four walls and four three-input recipes complete by tick 339. The interrupted kit is loose at that point because alternate salvaged masonry is selected; six further walls consume all remaining kits (including both stair kits and interrupted UID 16) without new supplies, completion tick 480, all 10 units conserved. Warm-versus-restored continuation, audits and replay verified. Initial attempt incorrectly required the interrupted kit to be used in the first batch; final test establishes subsequent physical reuse.
- `structural_recipe_readiness_tests`: requalified prior recipe and replacement rescue tests; flooded version has two actual stair collapses, plus supplied falling masonry hitting an assigned rescuer in a shallow flooded cell. Three concurrent rescue jobs, three recoveries, 512 survivors, eight three-input orders complete tick 511; 13 total water units conserved during checked recovery steps. Third impact is not destruction of a third completed structure.
- Legacy debris disaster, structural hydrology and rescue gravity suites pass.

## Native compatibility

`validation/stage322-legacy-replay.log`: actual feature-108 and feature-109 libraries, 13 historical fixtures, exact canonical bytes in three trials each. No universal performance claim. The historical journal fixture directory used for this comparison was the prior release's combined fixture directory; all individual historical fixtures remain in cumulative validation folders.

`validation/stage322-native-new.py` with `validation/stage322-fixtures`: both new wet journals match their expected bytes through native feature 109. Feature 108 rejects both new saves and journals. `stage322-exports-108.txt` / `stage322-exports-109.txt` establish complete existing symbol preservation. Reproduction: set `FE_EVENT_FIXTURES` to an existing directory, execute `structural_clearance_index_tests` and `structural_recipe_readiness_tests`, then run the script with that directory and old/new library paths.

## Limits and next work

This is a discrete gameplay approximation, not porous rubble, pressure-aware fracture, underwater breathing, or a continuously submerged solid voxel; burial displaces water away from the obstructed tile. Rescue uses the existing safe-access route and excavation mechanism, not swimming. The bounded adjacent displacement rule intentionally does not search arbitrarily distant liquid capacity. Full mechanical mass/energy accounting and thermal coupling remain open. The three-impact fixture still uses supplied masonry for the third impact. Complete terrain-blocked candidate indexing, fully incremental ordinal maintenance, and structural worklist timing optimization were not modified. Initial saturated fixture attempted hydraulic barriers, which are disallowed in structural worlds; final fixture uses solid horizontal neighbors and a saturated upper cell. An initial combined compile/run command timed out; the separate retry and final CTest completed successfully. See retained validation logs.
