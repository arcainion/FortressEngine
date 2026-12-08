# v0.35.8d.4d.2g.3d.3 — Localized structural navigation and repeated surface salvage

Baseline: FortressEngine-0.35.8d.4d.2g.3d.2.zip. Feature 90, ABI 1, save envelope 65, journal command 91. No new serialization or API. All legacy navigation modes retain their prior full invalidation policy. In generalized graph mode, terrain edits mark the edited chunk and the chunk of its cell directly above; newly destroyed surfaces also mark their chunks and upper neighbors. Activation still invalidates all chunks. Global connectivity stitching and route clearing remain conservative; infrastructure scans are not localized. This is not a reverse dependency index or localized rescue path rebuild.

## Executed evidence

- `structural_graph_cache_tests`: 32x32x32 (8 chunks) public excavation and restoration across Z=15/16 rebuild two chunks per edit. Compares walkable membership across all 32,768 cells and connectivity to a selected reference cell on a newly restored full-rebuild world. Save/replay identical; cached queries not authoritative state.
- Same executable: 2,000 reference queries 1,703,402 us, 2,000 warm-cache same-cell queries 10 us in `validation/run-debris3-cache.txt`. A synthetic repeated-cell benchmark, not a general engine speedup; timing resolution and workload dependence apply.
- `structural_surface_debris_tests`: original floor/platform kit IDs 2 and 3 are autonomously reused in two new floors. Construction at ticks 145 and 171; support excavation causes second release of both original kits; checkpoint/replay and audit at tick 172. Original four item records retained; no additional item allocation. Public terrain commands restore access. Initial fixture failed because a loose salvaged item fell onto the next construction target; retry allowed gravity to settle before selecting targets and opened sufficient supported area. Failed and passing logs retained.
- All 18 previously selected targets individually rebuilt with Release -O1 -DNDEBUG and executed together, 18/18 passed, 5.10 seconds CTest runtime (see validation/ctest-debris3-all-final.txt). Standalone Linux library compiled and loaded (ABI 1, feature 90).

## Remaining scope

No debris impact, graph-induced burial or causal rescue scenario added. No wall/staircase provenance or bridge-salvage-specific reuse scenario. No reverse dependency index, full component-pair exhaustive reference check, remote multi-chunk cascade regression, or representative dense-world performance benchmark. No Windows or Unity build, no complete 114-suite run. Existing save format and ABI retained. Checklists in chat are not evidence of executed acceptance gates.
