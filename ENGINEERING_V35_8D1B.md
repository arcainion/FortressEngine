# v0.35.8d.1b — Structural spatial resource index

Derived ordered tile-to-item-slot map maintained on structural item creation, with rollback if insertion fails, and reconstructed on envelope-42 load. Terrain refresh looks up only the affected tile. Ordinary economy indexing is unchanged. This is scoped to the current isolated append-only structural resources; movement/retirement hooks must be implemented before enabling hauling or slot reuse in structural worlds.

Release CMake test 77 passed. It extends the previous accessibility fixture with independent spatial-map equality, repeated burial/recovery, checkpoint and journal replay, and 1,000/10,000/100,000 item placement and checkpoint tests. Timing measures 10,000 repeated refreshes of a passable tile containing one item (not collapse or full tick latency). Most items are colocated elsewhere. No matched baseline timing or dense affected-tile timing was performed.

No ABI, feature or save format change. Full regressions, native shared-library build, Windows and Unity runtime not qualified in this increment.
