# FortressEngine 0.35.8d.4d.2g.4.8 — Autonomous physical salvage access and serial thermal recovery

Cumulative baseline: v0.35.8d.4d.2g.4.7. Feature 178, ABI 1 (additive export 238), bridge envelope 127 and activation journal command 160. Existing envelopes and commands retain their formats. The new planner is opt-in via `df_enable_automatic_salvage_access` after automatic bridge spans, general reconstruction and staircase support are enabled. C# Native and FortressSimulation bindings updated.

## Production changes

- Detect a live, loose/stored original deck kit one level below an active registered span, disconnected from workers who can reach either bank. Search a deterministic bounded local diamond (Manhattan radius four) for an existing open, dry shaft with a supported lower tile, safe route to salvage, and two distinct supported upper staging ledges.
- Install a lower up-stair (recipe 8) from an adjacent upper ledge, using ordinary construction work and real masonry. Extend construction geometry and nested checkpoint validation only for that cross-level form under the opt-in mode. Install the upper down-stair (recipe 9) by the standard same-level construction path. Existing authoritative material ownership, progress, topology, structural support, hauling, and provenance remain in force. No teleportation, free materials, or terrain excavation. Planner emits no external command; activation is journaled and automatic work is deterministically derived.
- Avoid bridge footprints, existing services/stockpiles/construction, unsafe thermal/fluid terrain, demolition hazards/faces and active rescue/access reservations when choosing sites. Require safe dry route searches (up to 4096 pops each), initially two accessible unclaimed masonry kits, and one in-progress ledge stair or its associated upper stair globally. Recheck lower ledge construction safety live. Defer spare substitution when an original bridge/support kit is live but disconnected. Reuse prior bridge material claims to exclude salvage from competing stair/wall construction.
- Envelope 127 records opt-in mode and span intent, including an empty plan set. Prior mode remains unchanged. Valid-checksum invalid span intent is rejected. Automatic lower stair is represented by the existing explicit construction mapping; its geometry is admitted only when opt-in mode is active. Public explicit designation does not admit cross-level staging.

## Executed Linux qualification

- Autonomous access: no construction with zero spare masonry; lower UID 6, upper UID 5, original kit carried at lower level and installed. Pending lower and both completed stairs round-trip checkpoint. Replay byte equality tick 320.
- Competing wall: original kit protected before spare supply, lower UID 5, upper UID 6, wall consumes a distinct spare. Replay tick 390. Both simple cases reject a recomputed-checksum envelope 127 with illegal intent.
- Two serial four-segment spans across separate trenches: simultaneous heat exposure destroys two actual installed deck segments, confirmed by two structural strength failures and six surviving segments. Both original materials retain provenance. Heat is explicitly removed and clearance stockpiles explicitly designated. Both repair intents reactivated without staircase commands; first connection alone is insufficient for iron production. Four physical access stairs built from four spare kits. All eight original deck UIDs restored; original ore 9 and coal 10 traverse both spans and are consumed; iron UID 15 produced. Ownership and item energy audits run every tick; byte-identical journal replay and checkpoint tick 945.
- 93 native CTest cases passed, including all 90 freshly qualified in v4.7, zero failed; 327 of 420 registered cases not executed. See stage413 logs and XML. Native probe and corpus result recorded separately in release-gates.json.

## Limits / next target

This is a conservative one-level, existing-shaft implementation, not autonomous excavation, multi-level access, or a general rescue/transport planner. The user must supply real spare kits and may need to provide clearance stockpiles or remove conflicting designations. Two free ledges are required; the initial serial fixture placed a clearance stockpile on one ledge and stalled at seven segments. Moving the fixture's clearance stockpile away from that ledge resolved the conflict; production does not automatically relocate that stockpile. A lower project can remain pending if its ledge becomes unsafe, a second kit is diverted, or access demand disappears; automatic cancellation, retargeting and material budgeting across such interruptions are not qualified. The planner derives support-kit protection but selects access demand from deck provenance only. No independent fault-injection, large-world planner budget, or full regression qualification claimed. Windows/MSVC and licensed Unity remain NOT_RUN; C# source ABI audit is not managed runtime qualification.

Recommended next v4.9: explicit access-project ownership and lifecycle (two-kit reservation, cancellation/retargeting under ledge damage, pause/retire/abandon, multi-demand fairness, support-column salvage access), then autonomous safe shaft excavation and multi-level access with bounded work and fault/replay tests. Continue full native and Windows/Unity platform qualification before closing the 4 series.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON -DFE_PLATFORM_QUALIFICATION=ON -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target physical_bridge_salvage_access_tests fortress_platform_probe --parallel 2
ctest --test-dir build -R '^physical_bridge_(autonomous_salvage_access|salvage_access_contention|thermal_serial_access)_tests$' --output-on-failure -V
build/fortress_platform_probe --fixtures validation
python3 validation/stage413/verify-evidence.py
```

Historical frozen manifests describe their original releases, not the modified v4.8 source. Use the stage413 manifest for current qualification.
