# v0.20 — Deficit-triggered brewing priority

## Implementation
In physical nutrition worlds with more than 32 configured dwarves and at least one automation policy, each tick derives a drink deficit when available brewed drinks are fewer than living dwarves. If crops are available, collect unassigned brewing orders in canonical map order. Idle construction/production searches probe up to 16 rotating brewing candidates before the existing 16-candidate search. Already assigned work is not preempted. Candidate list is a per-tick snapshot; assigned or erased orders are skipped. No recipe costs, needs rates, scenario provisioning or navigation budget changed. The threshold is a heuristic, not a calibrated forecast. The scan and extra probes are outside the navigation expansion budget. The existing Unity API is unchanged; nutrition stats expose available drinks and population. Save encoding 10 and ABI 1 remain unchanged; derived scheduling state is recomputed each tick. Cross-version replay is not guaranteed.

## Qualification
Linux Release build: 21/21 CTest suites passed. Added sustainability_recovery_tests (3 provisions/type), including byte-identical save/load at tick 4000 and continuation through 4100, and complete command replay to tick 10000. All sampled resource accounting checks passed, and abstract nutrition inventory was unchanged. See validation logs for precise measurements.

| Starting provisions per dwarf per type | v0.19 survivors | v0.20 survivors | v0.20 harvests | v0.20 consumed | Result |
|---|---:|---:|---:|---:|---|
| 0 |149|396|21105|7460|FAIL|
| 3 |569|1000|28054|18000|PASS|
| 5 |762|1000|18560|17998|PASS|

Three-provision run final available crops/meals/drinks: 14205/82/1590; no hungry or thirsty dwarves at sampled final checkpoint. Initial 6000 consumables, total 18000 consumed, so at least 12000 consumption events used renewable outputs. No post-start provisioning. P95 0.637 ms, max 29.601 ms (separate replay qualification run max 5.312 ms). These are native step times only. Mining and hauling regression retained completion ticks 277/348 and all deliveries first sampled at 630. No changes to Unity bindings required; Windows and Unity execution unverified.

## Limits and next target
Zero-provision startup remains failed (first death 893). Full survival for 10000 ticks with explicit provisions is qualified for seed 42 and this layout only, not indefinite sustainability. Forecasting, detailed cumulative recipe/stage telemetry, spatial indexing and adaptive workforce assignment are incomplete. Existing item lifetime cap of 100000 remains; consumed records are not reclaimed. Next: long-horizon sustainability, consumed item reclamation with stable IDs, production telemetry, reserve targets and startup readiness; qualify multiple seeds/layouts and 50000+ ticks with no further provisioning. Preserve all failed scenarios.
