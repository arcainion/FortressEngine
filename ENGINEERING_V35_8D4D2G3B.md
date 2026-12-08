# v0.35.8d.4d.2g.3b — Graph-aware physical structural failure

Baseline: v0.35.8d.4d.2g.3a. Feature 85, ABI 1, save envelope 63, journal 89. No new API or save fields. Existing opt-in graph mode enables the corrected behavior. Legacy non-graph worlds retain the previous behavior.

## Production change

During surface invalidation, newly disconnected completed columns are recorded in the existing persistent destroyed-column set. Still-solid failed column cells are cleared to open volume, tile revisions are incremented, burial and concurrent-rescue reservations at the opened tile are reconciled, and existing topology-added processing is invoked for each cleared cell. This rechecks dependent surfaces, invalidates navigation, and refreshes physical item accessibility. Existing gravity processing then releases affected worker assignments, applies impact damage and lands original physical resources. Only newly destroyed columns are removed; previously recorded destroyed coordinates are not repeatedly erased. This is a gameplay destruction transaction, not a mechanical fracture model: the consumed construction material is not converted into debris or salvage. No water is discarded by this transaction because solid cells contain no water in the supported combined configuration.

## Executable qualification

New `structural_graph_failure_tests` (CTest 110), two branches, dry and wet. Both use public commands to construct one column and two dependent platforms, remove direct support, verify survival through the alternative lateral path, reject an unsupported platform designation without changing checkpoint bytes, supply an original pickaxe and wait until a worker autonomously carries it on the platform, remove the remaining lateral anchors without excavating the column itself, check that the column is physically removed and both surfaces destroyed, step gravity and verify worker descent, damage, released hauling, original item UID and loose landing state. Wet test checks seven water units and no water inside solid cells. Both check ownership audits, exact checkpoint restore, malformed valid-checksum envelope 63 rejection and deterministic public-command replay. A separate direct predicate fixture on a restored copy clears surface destruction markers to exercise the unanchored two-surface cycle; both support queries must reject it. Both branches passed at tick 132. Initial public unsupported-construction fixture failed because the chosen tile did not satisfy its preconditions; a deterministic search for eligible staging corrected the fixture. Failure and retry logs retained.

Release configuration: -O1 -DNDEBUG. Final CTest: 14/14 selected suites passed, 2.85 seconds, including all 13 previously selected suites. Standalone Linux shared library compiled and loaded, ABI 1 and feature 85 confirmed. A combined build invocation timed out after all four requested executables were linked; final CTest run was separate and successful. Full 110-suite run, Windows and Unity runtime not executed.

## Acceptance and limitations

- PASS: newly failed column physical removal, dependent platforms, actual worker/item gravity, unsupported public construction rejection, cycle rejection (predicate fixture), water conservation, ownership audit, malformed checkpoint, checkpoint/replay, shared library, 13 compatibility retries.
- NOT RUN: graph-enabled autonomous rescue and industrial production resumption after graph-induced failure (earlier regression suites cover these without generalized graph enabled).
- NOT IMPLEMENTED: localized support invalidation or incremental support graph cache/reference comparison; full topology invalidation remains conservative. Natural terrain walking support is unchanged; mechanical loads, span limits, debris, salvage and independent structural failure events remain outstanding.
- No migration of already-destroyed solid column cells loaded from older graph saves; historical replay involving column failure may differ. Cross-version behavioral replay unqualified. Column removal during all possible geological execution paths and burial within failed columns are not independently qualified.

Next: close graph-enabled rescue and industrial recovery and incremental/reference graph consistency before expanding multi-cell bridge construction.
