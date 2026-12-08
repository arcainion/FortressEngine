# v0.35.8d.4d.2g.4.31 — Exclusive terrain-project footprint ownership

**TARGETED_VALIDATED / REPLAY_SWEEP_PARTIAL / SERIES_OPEN**

Feature 201, ABI 1, 262 exports, envelope 150, activation command 183 and cancellation command 184. The v4.30 baseline's 1,377 frozen inputs were verified before editing.

## Production changes

`df_enable_exclusive_terrain_recovery` is opt-in after `df_enable_turning_terrain_recovery`. `df_cancel_terrain_access_project` explicitly releases the active project, journal-first. Both have additive Unity declarations and wrappers. The footprint is derived from the authoritative persisted pending record: active face, remaining barriers, overhead cells and terminal landing. Publication rejects existing conflicting designations. Explicit construction/stockpile/workshop/kitchen placement, material placement, bridge designation and terrain edits check ownership; ordinary construction staging recovery, automatic clearance provisioning and salvage placement respect the same reservation predicate. Selected access kits are protected from ordinary consumption and generic storage hauling. The footprint shrinks as work advances; cancellation leaves committed excavation intact. Dead-worker cleanup releases the record. Environmental hazards and emergency safety can still invalidate a route. Ordinary navigation is not exclusively reserved. Existing modes retain their historical behavior. Envelope 150 stores the same route encoding as 149 with the new activation flag represented by the version.

## Executed qualification

- `physical_bridge_exclusive_terrain_tests`: normal simulation selected face 342 and the four barriers 343/344/356/368 toward pocket 380 at recovery tick 89. All 10 footprint cells rejected stockpile/workshop/material placement; solid cells rejected direct excavation; construction publication rejected the conflicting footprint. All rejected commands left the checkpoint unchanged. Explicit cancellation rejected one injected journal allocation, preserved the checkpoint, then released every footprint cell and both kit claims on same-world retry. Cancellation replay and invalid cancellation operands checked. Checksum-valid malformed duplicate route rejected.
- Publication 717 fault rejections; each of the four individual wall commits 572 rejections; explicit cancellation 1 rejection. Total 3,006 injected rejections, unchanged checkpoint and same-world retry. No whole-tick rollback claim.
- The four barriers were removed at recovery tick 135, all seven original structural components reconstructed at tick 519, worker 2 health 9909. No extra masonry kits. Checkpoints each tick and deterministic replay passed. The controlled starting pocket uses the existing spare kit identities and physical provisions/cooling as in v4.30.
- Explicit cancellation followed by user protection of the first barrier permitted normal scheduler selection of replacement route 355/356/368 at 10 ticks and restored material access at 48 ticks. Complete reconstruction on the replacement branch was not independently tested.
- Autonomous mixed-route diagnostic attempted to protect direct-carve alternatives, but after seven such designations no mixed route was found by the bounded planner; diagnostic exit 1 is retained. This does not establish physical infeasibility. The previous controlled mixed route remains compatible; normal mixed-route publication and multiple vertical transitions remain open.
- Fresh native 159/497 (158 previously qualified cases plus one new); all 56 selected independent replay fixtures (55 historical plus one new) pass. ABI smoke 262 exports, 20,000 paired ticks, 10,000 continuous ticks, 100 checkpoint cycles. Source audit 262 C/C# signatures, 39 layouts, 274 managed fields; platform auditor 14/14 synthetic tests. Frozen input inventory 1,380. No actual Windows or Unity qualification.

## Remaining gates

Autonomous mixed-route selection, intermediate and multiple vertical transitions, final-barrier alternative replanning, full transit/footing ownership policy, natural staircase support-loss atomicity, excavation material production, complete large-world rollback qualification, broader native/replay coverage and actual Windows/Unity execution remain open. Scoped footprint protection does not prove every possible competing emergency operation is conflict-free.

## Reproduction

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build --target FortressEngine physical_bridge_atomic_tests fortress_platform_probe structural_staircase_tests
ctest --test-dir build -R '^physical_bridge_exclusive_terrain_tests$' --output-on-failure
build/fortress_platform_probe
python validation/stage436/replay-batch.py build/libFortressEngine.so validation/stage436/replay-inputs.txt
```

See `validation/stage436/exclusive-final.log`, `mixed-autonomous.log`, `new-ctest.log`, `combined-native-results.json`, `release-gates.json`, and fixture triples.

## Next increment

v4.32 — Autonomous mixed and intermediate vertical terrain-route selection. Investigate search-budget exhaustion and the failed mixed fixture; implement explicit stage types and independently supported intermediate vertical transitions; qualify autonomous mixed selection, alternative replanning after later barriers, natural-stair support-loss atomicity, and representative rollback-scale metrics. Preserve exclusive ownership and physical provenance. Retry outstanding native/replay and platform gates.
