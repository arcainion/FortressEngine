# v0.6 — Incremental connectivity

Based on the v0.5 archive. The current mutation API only adds traversable tiles (mining) and edges (paired stairs). Replace repeated flood fills with union-by-size disjoint sets and path compression. Build the index once on creation and after decoding a save, outside simulation ticks. Each successful excavation or new stair checks at most six neighbors and unions connected regions. Route cache invalidation remains conservative. Blocked tiles have an INT32_MIN sentinel; component counts remain exact. Future terrain closure, stair removal or water blockage must invalidate/rebuild the index or introduce a dynamic deletion-capable graph. No such mutation API currently exists.

ABI and save format remain version 1; feature version is 6. Derived connectivity is not serialized. Existing Unity bindings remain unchanged. Windows and Unity have not been tested. Cross-version replay equality has not been established.

Six native Release suites passed. The new test exercises non-aligned chunk dimensions, paired stairs, excavation, absence of repeated full rebuilds, and save/load equivalence. See validation/linux-v06.txt and incremental-v06.txt.

The existing 128x128x32, 128-job, 100-tick benchmark was repeated; see scalability-v06.txt. Timing excludes initial world construction and connectivity setup. Historical v0.5 timing is not a controlled paired comparison. Only eight of 128 jobs completed at population 1000 during this short test; throughput is not qualified. The 1000 active jobs / 10000 ticks target remains untested.

Deferred: portal graph, hierarchical routing, resumable search, persistent cache, stable production IDs, full workload accounting and underground stress qualification. Next: implement chunk portal routing and budgeted resumable refinement, with deterministic checkpoint representation or equivalent reconstruction; measure actual job throughput. Do not assume a bounded A* failure implies unreachable terrain.
