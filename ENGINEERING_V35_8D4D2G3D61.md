# FortressEngine v0.35.8d.4d.2g.3d.61 — Connected demolition-region evacuation and full natural queue saturation

Baseline v0.35.8d.4d.2g.3d.60 ZIP SHA-256 `e6accb9709a4b34d91068a74e6d5577e61e88992812c3e4787a3846fd6f78180`. Native feature 148, ABI 1, opt-in envelope 104, journal command 135. TARGETED_VALIDATED and selected COMPATIBILITY_VALIDATED, not fully qualified.

## Production implementation

`df_enable_region_evacuation` requires existing demolition evacuation mode; first activation records command 135, repeated activation is idempotent. Envelope 104 has the same demolition reservation payload as envelope 103. Earlier modes retain their previous behavior. Native API and corresponding Unity managed binding added.

The previous direct evacuation rule required an immediately adjacent safe nonqueued exit. The new mode performs deterministic breadth-first search over the connected region of queued demolition targets, using the existing neighbor order and checking live directional edges, structural walkability, overhead clearance, dry terrain and thermal safety. The first edge on the shortest discovered exit route is executed, one actual movement per tick. Search is recomputed on subsequent ticks, not serialized. A fixed 64-node queue matches the maximum number of pending demolition sites, and each node expansion consumes the existing shared 4096 escape budget. If there is no exit or budget remains insufficient, evacuation defers rather than forcing movement. Existing active work, rescue and physiological priorities are unchanged. Commit-time deconstruction safety checks remain mandatory. This does not evacuate occupants of arbitrary dependent structures or prevent all later entry into the region.

## Qualification

Linux GCC 14.2.0, CMake and Ninja, Release `-O1 -DNDEBUG`. Native shared library and selected tests freshly compiled. 58/58 selected native CTest entries passed (two new, five previous evacuation, 51 ABI-linked), 275 registered, 217 not run. 91/91 selected native-library replay fixtures byte-identical (89 previous plus two new). 201 native exports, all 200 previous retained.

| Scenario | Evidence |
|---|---|
| Connected two-site evacuation | Two physically constructed adjacent stairs, blocked direct exits and staged idle worker positions. From a loaded envelope-103 checkpoint the previous evacuation helper could not find an exit. Public activation of feature 148 then actual ticks move the worker across the other queued site and out by tick 83. Both demolitions complete tick 94, both original kits conserved, logistics audited each tick. Checkpoint round-trip at the intermediate position, final checkpoint and replay match. Malformed activation command with nonzero argument rejected. |
| Full natural demolition queue | 48 x 48 x 8 world, 65 workers, scalable workshop scheduling enabled at tick zero, 65 physical walls autonomously built by tick 159 using 65 supplied kits. Public requests fill 64-site queue; 65th live wall rejected with unchanged checkpoint and journal. Actual scheduling reaches 64 distinct concurrent worker reservations. All 64 queued sites demolished in 61 ticks (tick 220), unqueued wall remains live, all 65 physical item records retained, ownership audited every tick. Full 203-command public sequence replay byte-identical. No staged positions, physiological state, or work progress. |

The queue scenario took 22.41 seconds as a CTest entry including construction, auditing, checkpoints and replay; this is not a per-tick performance benchmark. Demonstrates capacity and completion under the tested geometry, not general starvation freedom. Two-site evacuation qualification uses staged initial worker positions and a controlled constructed corridor; no natural arrival claim. No new allocation-failure tests or exhaustive evacuation boundary proof.

## Engineering decisions and outstanding work

Prioritized connected queued-region evacuation and full 64-site capacity qualification. Active-rescue physical foundation collapse and reconstruction-dependent recovery remain outstanding, as do dependent-structure hazard-region evacuation, persistent evacuation routes, actual impact-induced demolition replacement, preview profiling/optimization, cause-specific lifecycle history, persistent alternative-prefix rescue search, precise topology invalidation and combined industrial disaster recovery. Full suite, complete historical replay corpus, Windows/MSVC and Unity runtime not run. Unity bindings are source only. Earlier binaries cannot load envelope 104 or replay command 135.

Exploratory test compilation failed due to ambiguous helper name `saturation`; renamed. Initial fixture tests failed because stair staging overlapped the next target and construction exceeded the legacy 64-workshop capacity; corrected staging and enabled scalable workshop mode via public commands. Initial ABI target extraction included closing parentheses and failed before compilation; corrected target list. Final selected regressions passed. Logs are retained. Streaming execution unavailable; compilation ran via separate non-streaming commands.

See `validation/stage361-*` logs, replay script, fixture triples and reproduction commands. Native ABI audit compares sorted exports to stage360. No compiled binaries included in cumulative source archive.
