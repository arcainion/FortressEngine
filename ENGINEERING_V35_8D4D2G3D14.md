# v0.35.8d.4d.2g.3d.14 — Expanded workshop capacity and indexed scheduling

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.13.zip` (feature 100). Candidate feature 101, ABI 1, envelope 73, journal activation command 99. GCC 14.2, C++17, Release `-O1 -DNDEBUG`.

## Production changes

- New opt-in `df_enable_scalable_workshop_scheduling` requires indexed material scheduling and activation before stepping. Idempotent; matching managed P/Invoke and activation method. Both structural workshop and explicit construction designations use the 256-entry limit when activated; legacy limit is 64.
- Envelope 73 wraps exactly envelope 72. The capacity context is passed explicitly into all 43 pre-existing recursive `load_world` calls. Eight workshop-related count validators and the multi-input hold count validator use that context. Multi-input limits are 1 or 7 held entries per permitted workshop according to the existing envelope version. Existing nested version, checksum, size, ownership and semantic checks remain. Unwrapped legacy envelopes retain the 64-entry limit.
- Pending-workshop snapshot is derived lazily once per simulation tick after planning and staging changes. Selection rotates in pending-order ordinal space; live orders, free destination, construction readiness, connectivity and physical input availability remain checked at selection time. No cache bytes serialized. Completed orders within the same tick remain in the snapshot but are skipped by the live order check. Existing selection logic remains unchanged when the mode is disabled.
- Warm material groups support incremental insertion if connectivity is clean. New supply passes the intended tile explicitly before item-vector insertion. Reservation release and production output use the same insertion helper. Derived allocation failure invalidates the group; authoritative available item membership remains. Material movement still invalidates a type and topology changes still invalidate connectivity groups.

## Executable qualification

`structural_scalable_workshop_tests`:

| Fixture | Result |
| --- | --- |
| Registry limit | 64 legacy accepted, 65th rejected; 256 expanded accepted, 257th rejected; idempotent activation, prerequisite rejection |
| Expanded saves | Envelope 73 roundtrip, replay; envelope 72 stripped from enlarged state rejected; malformed wrapper length/version rejected; nested 49/54/55/68 count corruption rejected with all enclosing checksums recomputed |
| Warm material supply | 100 incremental insertions, zero additional pool examinations; component split and merge; checkpoint and replay |
| 128 wall orders | 512/512 alive, 128/128 completed, original kits embedded; tick 145; snapshot visits 15,744, candidate visits 405,472 |
| 256 mixed orders | 128 walls and 128 three-input industrial orders, 512/512 alive, 256/256 completed; tick 601; 512 original inputs accounted for, 128 outputs; peak held inputs 256; snapshot visits 148,992, candidate visits 3,160,339 |
| Active expanded transaction | Checkpoint taken with >64 held inputs; byte-identical one-tick continuation; ownership audit; final checkpoint and replay equality |

The tests use public designation/supply/step commands, read-only internal state and counters, and explicit save mutations for rejection tests. No synthetic production state injection. Ownership checks are periodic (every ten ticks in large fixtures) and final, not exhaustive every-tick audit. The active held-input count is >64 but not >448; the expanded maximum held-record limit is not fully stressed. Reconciliation envelope 54 holds 256 workshop records in the capacity fixture, with no autonomous deficit workload in that particular fixture.

Five freshly compiled CTest suites passed (16.78 seconds): scalable workshop, indexed material, construction scheduling, quantity crafting, industrial reconciliation. 124 registered suites, 119 not executed. Actual compiled feature-100 and feature-101 native libraries replayed historical mixed structural collapse, populated recovery and construction pressure journals byte-identically against expected outputs. All 156 existing df_* exports retained; one added. See `validation/fe314-*`.

## Reproduction

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target FortressEngine -j1
cmake --build build --target structural_scalable_workshop_tests -j1
ctest --test-dir build -R '^structural_scalable_workshop_tests$' --output-on-failure
```

## Limits and outstanding work

Opt-in mode changes scheduling order, not legacy replay semantics. Pending snapshot still requires one registry traversal per queried tick; full ready-workshop/destination indexes are not implemented, and active/infeasible pending jobs still require checks. Candidate visits remain substantial in the 256-order workload; no comparative execution-time speedup claimed. Incremental insertion is verified for public supply; dedicated warm reservation-release fixtures and movement-local index updates remain open. Stockpile destination indexing, large simultaneous disaster recovery, nutrition starvation, structural worklist timing optimization, underwater burial, full native regression, Windows/MSVC and Unity consumer runtime verification remain outstanding. Targeted native qualification only.
