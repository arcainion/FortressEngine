# v0.35.8d.1a — structural resource accessibility

Structural placement uses create_loose; topology hooks refresh affected tile membership in looseItems/materialAvailable; envelope 42 loader rebuilds accessibility. Derived indexes are not serialized. Stockpiles and hauling remain disabled in structural worlds. Refresh currently scans items per changed tile (O(N)); tile reverse index and dense stress pending.

Release CMake test 76 passed: initial placement, collapse, partial/full excavation, three repeated collapse/recovery cycles, exact index reference checks, malformed save rejection, checkpoint and journal replay. Initial repeated-cycle fixture attempted direct wall placement on items, correctly rejected by existing API; corrected to falling rock from above. Shared library/legacy test build timed out; not qualified in this increment. ABI 1, feature 52, envelope 42 unchanged.
