# v0.10 — Hierarchical portal route query

Based on the cumulative v0.9 archive. Additive ABI 1, feature 10, save format 2. The existing worker A* and replay logic are unchanged.

## Implementation
`df_plan_route` searches the implicit graph of chunk-local DSU regions. An edge is a legal crossing between boundary tiles in adjacent chunks. A FIFO graph search minimizes region hops (equivalent to unit-edge Dijkstra / zero-heuristic A*); deterministic iteration for an unchanged in-memory graph chooses the first crossing. Local BFS refines each portal segment within its chunk, then appends the crossing. The route includes both endpoints. This is not globally shortest weighted tile routing. No persistent explicit adjacency table is built; outgoing edges are enumerated from boundary lists on demand.

The query returns a positive point count on success, -1 invalid arguments or short output, -2 unreachable, -3 internal failure, -4 exhausted budget. Null output and zero capacity computes the required count; calling again computes the route again. No partial output on failure. Limit 1..1,000,000 counts boundary candidates and local BFS pops, each with at most six neighbor checks. Connectivity reconstruction, allocations, path assembly and output copying are outside that count. No persistent query memory; temporary memory depends on visited nodes and output size. The caller must not use the same world concurrently. Unity callers should treat routes as snapshots and replan after topology changes. C# PlanRoute wrapper uses the two-call pattern.

## Evidence
Linux Release: 10/10 CTest suites pass. Portal test: 500 queries against existing exact connectivity (itself qualified against independent flood fill in v0.9); 477 reachable paths verified for legal adjacency, passability, stairs, endpoints, repeatability and short-buffer protection; 23 rejected. Separate disconnected, exhausted budget and stair removal checks. Stress: 1000 dwarves, 1000 mining jobs, 10000 ticks, all complete at tick 277, 505960 navigation operations, mean 0.123056 ms, p95 0.188496 ms, max 11.7196 ms. Stress uses the existing worker planner, not the new query planner.

## Outstanding
Autonomous hierarchical navigation, resumable portal search, weighted/heuristic routing, canonical portal order across equivalent reconstructed graphs, selective invalidation, aggregate memory limits, sustained mixed workloads, Windows and Unity runtime tests are not implemented or qualified. Existing save/replay suites pass; route queries are derived and are not serialized. Next: integrate a canonical, resumable portal planner into the worker checkpoint state with explicit memory and work budgets, then qualify sustained job throughput before physical economy.
