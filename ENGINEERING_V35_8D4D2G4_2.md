# v0.35.8d.4d.2g.4.2 — Persistent bridge lifecycle and multi-span logistics

## Production and scope

Baseline v4.1 verified against every archive entry. Added `df_set_bridge_span_intent` and `df_get_bridge_span_intent` (interior cell coordinate; states active=0, paused=1, retired=2). Pause drains pending work; retire is idle-only and preserves geometry, completed support, and material records. Reactivation is explicit. Existing geometry remains registered and consumes a slot. Nonactive plans block new manual construction and general repair queues as well as automatic scheduling. The general reconstruction path now respects support and one-pending-job limits for automatic spans. Legacy automatic mode and old checkpoints/journals still supported: envelope 126 persists nondefault intent, active-only worlds retain 125; journal 158 records transitions. Feature 176, ABI 1, 236 native exports. Unity declarations and wrappers provided; Unity not executed.

## Executed evidence

- 11/11 bridge tests, 52/52 historical linked tests; 63/401 fresh native passes; 338 not run.
- 306/306 native replay paths (303 prior + 3 new); native consumer 236 exports, 100 checkpoint cycles and 30,000 simulation ticks; exit 0.
- Lifecycle tick 598: pause with a pending job, retire only after drain, other plan completes, reactivation, retired deck removal, real lower-level salvage via explicitly designated paired stairs, reuse of kit UID 1, all eight UIDs accounted for. No substitute kit supplied.
- Concurrent two-worker spans complete at tick 194 using eight distinct original kits. Actual loss of both bank supports on retired span leaves the other span intact; active unsupported span waits for support, tick 314. Canonical restoration and byte-identical journals all pass.
- Allocation rejections: registration 8; activation 1; pause 2; retire 1; reactivate 1; single-plan scheduling 22; two-plan scheduling 32 (10 preserved first-plan prefix). All successful same-world retries. No global atomicity claim. Checksum-valid invalid intent and malformed replay rejected.
- ABI source audit 236 signatures, 39 layouts, 274 fields; 14/14 synthetic evidence auditor tests. Updated platform runner requires 401 exact cases and 306 fixtures.

## Corrections and limitations

Initial lifecycle test found unreachable salvage in the trench. The scenario adds actual paired stair access, not a teleport or replacement resource. General reconstruction could bypass pause/retire and reopen multiple pending jobs; production now guards those paths. The first linked rebuild attempted a CTest name rather than an executable target; corrected using the executable group inventory. Initial manifest-generation attempt encountered missing command fields for unbuilt targets; registry derived from prior group mapping and checked against exact CTest names. The full final runs passed. The retired damage scenario qualifies a safe wait, not autonomous restoration of a missing bank. Plan retirement is non-destructive and reversible, not immediate abort of an active job or removal of plan geometry. No universal multi-span fairness, automatic access creation, competing original-kit preference, actual replacement-worker, planned bridge thermal damage, or physical load-capacity claim. Windows/MSVC and Unity require current-source execution; 3d formal closure remains unchanged.

## Next target

v4.3 — Actual worker/task interruption and replacement, fallen-kit retrieval under competing material availability, physical support restoration after damage, actual thermal damage to deck/pier, and further multi-span contention/qualification. Do not claim completed full-series native or platform gates until executed.
