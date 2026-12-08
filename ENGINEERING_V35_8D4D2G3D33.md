# FortressEngine 0.35.8d.4d.2g.3d.33

## Release scope
Baseline: FortressEngine-0.35.8d.4d.2g.3d.32.zip. Native feature 120, C ABI 1, opt-in save envelope 82 wrapping envelope 81, activation journal command 108 (`df_enable_dynamic_access`). The native header, Unity P/Invoke and managed activation wrapper are updated. Activation requires persistent access and tick zero; it is idempotent. Existing modes retain historical scheduling decisions.

## Production changes
- Record canonical popped-node order as a derived vector of node indices; reconstruct it during existing envelope 81 replay. Audit its size against the authoritative pop count. No additional per-frontier serialized fields.
- In dynamic mode, revisit settled candidate locations in canonical pop order against current worker positions. Bound actual worker attempts to 128 per victim attempt and charge these against the existing aggregate 4,096-probe limit. Count settled-node scans separately (at most 724 per frontier); do not represent the charged probe limit as a bound on every internal operation.
- If the canonical route fails live validation, attempt a cost-ordered, safety-filtered alternative to the candidate worker. Share a 256-neighbor-probe allowance per victim per scheduling attempt; all probes also count against the aggregate budget. A worker receives at most one alternative-search attempt per victim attempt. Check current terrain, support, occupancy, existing route reservations, deadlines and geometry before admission. Use `(tile,wall count,depth)` deduplication and an eight-step/three-wall limit. Keep geometry-only persistent frontier construction and mask invalidation unchanged.
- Envelope 82 has 16 bytes of wrapper overhead and requires a checksummed envelope 81 payload. Legacy feature 119 rejects new saves and command 108. All 165 previous exported native functions preserved; one added.

## Executable evidence
All commands compiled in separate non-streaming invocations, GCC 14.2, C++17, Release `-O1 -DNDEBUG`. 19 of 156 registered CTest entries executed, all 19 passed: six new (10.67 s) and thirteen adjacent (18.95 s). Native library built. Warnings from the existing compact C++ style remain; no full Windows/MSVC or Unity runtime build attempted.

| Fixture | Result |
|---|---|
| Reconsider previously popped worker position | 11 settled-node visits, 1 attempt/admission; admitted tick 2, legacy control no assignment that tick; victim recovered tick 13 |
| Unsafe canonical route / live alternative | 11 settled-node visits, 1 recheck admission, 36 alternative probes, 1 alternative admission; unsafe barrier left intact; victim recovered tick 13 |
| 512-worker two bent corridors | Both recovered tick 26, two concurrent jobs, two original items stored tick 152; same completion ticks as feature 119 |
| Actual structural interruption | Completed staircase lost foundation beneath active excavator at tick 56, burial and distinct replacement; both victims recovered tick 80, three water units and both original physical items accounted for |
| Search saturation | 36 buried victims, 32 unfinished frontiers at 4096 charged probes tick 1; 32 resumed at 4093 probes tick 2; deferred victim 36 recovered tick 13; other victims deliberately inaccessible |
| Integrated 512-worker workload | Two simultaneous access routes overlap construction hauling and held industrial inputs; four walls and four recipe-6 orders completed, both victims recovered, 512 alive, 12 industrial inputs consumed, all 22 item records retained, completed tick 172 |

The reconsideration and alternative fixtures control the worker's arrival position between checkpoints (not autonomous movement into that position). All continuation operations after that checkpoint execute through the normal scheduler and journal replay. The integrated fixture uses supplied falling masonry for initial burials and concurrent production; it does not establish that those industrial and construction transactions were themselves interrupted by the same structural disaster. The actual staircase interruption uses eight workers and is a single collapse beneath the access excavator, not repeated collapse beneath replacement workers.

## Native compatibility and restoration
`validation/stage333-native-compare-final.log`: 48 historical journal fixtures reproduce exact expected bytes through actual feature 119 and 120 libraries. Eight new-mode fixtures reproduce expected bytes through feature 120 and are rejected by feature 119; six new dynamic-access tests and two historical three-structure fixtures with the new mode activated. The latter two retain exact inner payloads after removing the six access wrappers (ticks 300 and 599); ordinary rescue takes precedence, so these do not prove new-mode digging during that historical industrial scenario. Both older extended hydraulic activation comparisons and the original active three-structure checkpoint restoration passed. Envelope mismatch and length corruption, malformed command and invalid prior-version activation rejected in targeted tests. All tested active checkpoints continue byte-identically.

## Remaining qualifications
No global optimality or starvation freedom claim: the bounded alternative search may miss safe paths, deduplication merges paths sharing a state, and the first 128 matching settled candidates may repeatedly exhaust their per-victim allowance. Persistent support-dependency certificates for excavation routes, vertical tunnelling, repeated completed-structure failures beneath replacement excavators, and a single large scenario combining actual structural interruption of industrial/construction transactions with autonomous access digging remain outstanding. No general wall-clock speedup measured. 137 other CTest entries not executed for this release. Windows/MSVC and Unity runtime unqualified.

## Reproduction
```
cmake -S . -B build-333 -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build-333 --target FortressEngine -j1
cmake --build build-333 --target structural_dynamic_access_tests -j1
cmake --build build-333 --target structural_persistent_access_tests -j1
cmake --build build-333 --target structural_cost_aware_access_tests -j1
cmake --build build-333 --target structural_general_access_tests -j1
cmake --build build-333 --target structural_persistent_rescue_tests -j1
ctest --test-dir build-333 -R '^structural_dynamic_access' --output-on-failure
ctest --test-dir build-333 -R '^structural_(persistent_access|cost_aware_access|general_access|persistent_rescue)' --output-on-failure
python validation/stage333-native-compare.py /path/to/feature119/libFortressEngine.so build-333/libFortressEngine.so
```
