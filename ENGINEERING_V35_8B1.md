# v0.35.8b.1 — strict burial occupancy validation

Extends the standalone BurialLedger with validate_world and decode_world. The strict path checks every worker's authoritative position, solid terrain membership, matching burial record and absence of active ordinary assignments for buried workers. Existing decode and encoded format remain unchanged. Callers must supply valid authoritative callbacks.

Validation: CMake Release configuration and structural_burial_ledger_tests build and CTest passed. Expanded tests cover missing individual/all records, active buried worker, out-of-range position, mismatched coordinates, and ordinary active workers. See validation/*v358b1.txt.

Scope: standalone persistence prerequisite only. DFWorld, ABI, world save loader, automatic burial, damage and rescue remain unchanged. Full regression, Windows and Unity not run. Next: wire strict ledger into authoritative loader and collapse transaction.
