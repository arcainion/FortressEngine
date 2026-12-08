# v0.8 — Dynamic topology

Cumulative update of v0.7. Adds immediate terrain editing via df_place_wall and df_remove_stairs, journal kinds 6 and 5 respectively, with C# bindings and simulation wrappers. Walls reject any dwarf position (including dead dwarves), stairs and nonzero water. No resource consumption or autonomous construction. Repeated stair removal on a passable tile is a successful no-op. Chunk revisions update on actual changes only.

Removal clears all route checkpoints and marks DSU dirty. The next connectivity query rebuilds exact connectivity; subsequent additions use the existing incremental union algorithm. This avoids stale connections and keeps the existing v2 save format and ABI 1. All routes must currently be invalidated because restoration reconstructs search frontiers from the current topology. Old journals are not guaranteed cross-version equivalent.

Validation: see validation/linux-v08.txt and validation/navigation-stress-v08.txt. Topology suite checks paired stairs, splitting a horizontal region, mining a connecting tile, occupied/stair tile rejection, save continuation and journal replay. Stress benchmark is the previous mining-only workload; it is not a topology-removal performance qualification.

Remaining: chunk portal graph, hierarchical A*, bounded deletion reconstruction, selective invalidation, aggregate search memory limits, stable job IDs, continuously replenished workload and Windows/Unity runtime validation. Next stage should implement chunk-local connected regions and portal graph before introducing construction workload at scale.
