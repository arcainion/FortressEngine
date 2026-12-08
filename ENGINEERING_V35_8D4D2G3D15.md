# v0.35.8d.4d.2g.3d.15 — Ready-workshop availability and component stockpile indexing

Cumulative baseline: `FortressEngine-0.35.8d.4d.2g.3d.14.zip`, feature 101. Candidate feature 102, ABI 1, envelope 73, latest journal activation 99 unchanged. GCC 14.2, C++17, Release `-O1 -DNDEBUG`.

## Production implementation

- In scalable workshop mode, derive a sorted set of free destination ordinals alongside the existing per-tick pending snapshot. Retain the original rotation over the full pending snapshot, selecting free ordinals in the same cyclic order. Authoritative terrain, construction clearance, connectivity, recipe quantity, order and ownership checks remain. Destination reservation/release updates this subset; completed orders are removed within the same tick. If insertion into the derived set fails, the scheduler falls back to full pending traversal. No new serialized state or API.
- Reusable ordinary destination groups by navigation root, excluding workshop staging locations. Ordinary hauling and construction clearance traverse the reachable group in the original cyclic tile-ID order. Kitchen and construction eligibility checks remain live. Free destination removals update warm groups incrementally; new ordinary destination insertions, connectivity rebuilds and staging remaps invalidate conservatively. All free-set insert/erase calls, including load reconstruction, now pass through helpers, but legacy behavior remains unchanged when scalable mode is off.
- The previous incremental material insertion mechanism is additionally qualified for actual reservation cancellation, using public stockpile removal with a warm material index; no extra pool examination required. The original stair kit also returns to availability following support loss and is reused after repair.

## Qualification

| Fixture | Result |
| --- | --- |
| 25 destinations across two components | 32 warm queries with no additional destination-pool visits; reservation removal, material release, re-designation, split/merge and original UID delivery at tick 24 |
| Warm material release | One incremental insertion; no additional full-pool examination |
| Active staircase reservation interruption | Original kit released after foundation failure; original UID embedded after repair at tick 65 |
| 64 wall orders / 512 workers | 64/64 completed at tick 142; 64 candidate visits |
| 128 wall orders / 512 workers | 128/128 completed at tick 145; 128 candidate visits versus 405,472 recorded in feature 101 |
| 256 mixed orders / 512 workers | 256/256 completed at tick 601; 4,656 candidate visits versus 3,160,339 recorded in feature 101 |
| 256 three-input industrial orders / 512 workers | 256/256 completed at tick 631; 512 peak held input records, 768 original inputs consumed, 256 new masonry outputs, all workers alive |
| Expanded held-input checkpoint | Actual checkpoint >448 held records, byte-identical restoration and one-tick continuation; nested envelope 52 count 1793 rejected after valid enclosing checksums recomputed |
| Historical journals | Three byte-identical feature-101/102 native replays |
| New-mode journals | Six byte-identical feature-101/102 native replays, three trials per library, including held-input workload |
| Exports | 157/157 df_* names retained, no additions |

Original workload candidate counts are taken from the archived feature-101 qualification for the identical fixtures, not a fresh candidate-counter measurement. In this release, the 128- and 256-order registry snapshot visit counts remain 15,744 and 148,992. There is no assertion of fully incremental pending/ready indexing across ticks.

Median elapsed seconds for three alternating-order native replay trials (includes replay, ownership audit, save serialization; excludes executable compilation and fixture generation):

| Workload | Feature 101 | Feature 102 |
| --- | ---: | ---: |
| 64 walls | 0.186799 | 0.179899 |
| 128 walls | 0.543214 | 0.566215 |
| 256 mixed | 2.927548 | 2.733531 |
| 256 industrial | 1.159127 | 0.959109 |

Timing is fixture- and environment-specific, with only three samples per library. The 128-wall run was slower; no universal runtime improvement claimed.

Five freshly compiled CTest suites passed in 18.61 seconds: ready workshop, scalable workshop, indexed material, construction scheduling, industrial reconciliation. 125 registered suites; 120 not executed. All production fixture changes are through public commands; tests read internal counters and explicitly mutate copies of checkpoint bytes only for malformed-save rejection. Large-workload audits periodic every ten ticks and final. See `validation/fe315-*`.

## Reproduce

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_ready_workshop_tests -j1
cmake --build build --target structural_scalable_workshop_tests -j1
ctest --test-dir build -R '^structural_(ready_workshop|scalable_workshop)_tests$' --output-on-failure
```

To regenerate comparative fixtures, create an output directory, set `FE_READY_FIXTURES` to it and run both executables directly. Execute `python validation/fe315-compare-replay.py <fixture-directory> <feature-101-library> <feature-102-library>`. Historical fixtures can be generated using the existing `FE_WORKLIST_FIXTURES` workflow.

## Remaining work

- Pending snapshot still scans registry each queried tick. Reserved/completed orders skipped; fully component- and recipe-ready worklists and blocked-order dependency tracking remain outstanding.
- Destination insertion and topology changes rebuild conservatively, and material movement may invalidate a whole material type. Nutrition still has its own candidate limitations.
- Expanded held records above 448 are qualified, but the format's theoretical 1792-record capacity is not saturated by current three-input recipe fixtures.
- No new 512-worker simultaneous structural disaster fixture, full mechanical fracture or underwater burial implementation. Structural worklist timing, full native suite, Windows/MSVC and Unity runtime qualification remain outstanding.

Targeted native qualification passed; full production qualification remains open.
