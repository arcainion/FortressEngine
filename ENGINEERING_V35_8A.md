# v0.35.8a — Standalone burial ledger

New header-only C++17 BurialLedger and CTest suite. Records map stable 1-based worker IDs to solid tile indices. Canonical ordered uint32 word encoding validates version, dimensions, count, ordering, worker position and solid terrain on decode. Recovery removes records only when the caller reports the excavated tile is open. Damage helper caps a provisional 50 HP/tick at current health. The caller owns terrain, health and worker movement; no production DFWorld integration or native save-envelope change has been made.

Executed Linux Release CMake target structural_burial_ledger_tests: 1/1 passed (CTest #46). Test uses standalone StructuralGrid and checks displacement conservation, duplicate IDs, deterministic ordering, encode/decode, malformed duplicate records, rejection after terrain changes, bounded damage and two-worker recovery. See validation/burial-v358a.txt. No full regression, Windows or Unity run in this increment.

Next: integrate ledger into authoritative collapse transactions and the nested loader, restrict solid-tile occupancy exceptions to validated burial records, suspend worker updates, add excavation recovery and replay regressions. Preserve legacy behaviour with opt-in activation.
