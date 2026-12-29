# FE-028 / A03.25 — Native rescue reservation lifecycle and focused CI

## Baseline qualification

FE-027 master `b1aa22cb1a7a021d090e3999ab3196e592cec38d`: recovery
run 52424350452 passed its Linux job (52/52 CTests); Windows was
cancelled, not a demonstrated test failure. Stage496 run 52424348901
passed all 16 MSVC shards, Windows ABI and aggregate. The push run
listing returned its maximum 100 runs (99 successful, one cancelled).

## Implemented authority

- Add opt-in native receipt kind 14 and `df_step_rescue_production_trace`
  for concurrent direct rescue reservation acquisition, progression,
  release, replacement and completion in chronological native order.
  Add `df_copy_rescue_reservations` for read-only typed observation.
- Unified operation 18 validates initial/final native reservation
  inventory, worker/site identity, exclusivity and progress. Rescue
  victim epochs occupy a separate signed namespace from positive item
  UIDs; cross-seal continuity includes prior progress, not just ownership.
  Native nutrition and production receipts retain their existing domains.
- Archive and durable attempt support op18, including exact replay and
  independent archive grammar/predecessor checks. Feature 241, ABI 1;
  332 exports, 42 sequential structures, 299 managed fields.
- Scope: concurrent direct rescue jobs in the coupled world. Not yet
  universal emergency/corridor excavation custody or cross-command
  environmental rescue trace coverage. A mismatched live observation or
  predecessor fails closed. Earlier archive and ABI formats are retained;
  old readers cannot interpret the new actor epoch namespace.

## Qualification

Local GCC Release (-O1 -DNDEBUG) direct builds: native enthalpy fixture,
shared library, durable attempt executable and ABI probe. Full rescue allocation sweep covered all 620 allocation points; all
injected failures rejected atomically and the exact retry succeeded. Acquisition/progress/completion, cold
restore, same-tick hazard release and replacement, separate victim/item
UID 1 epochs, and independent rehashed cross-seal forgery rejection pass.
Prior nutrition scoped shard (9 of 575), hazard and nutrition oracles,
and FE-026 9,000 native merges/two turnovers and independent oracle pass.
Focused durable attempt oracle passed actual process exits before and
after archive CAS for nutrition and rescue, immutable conflict rejection
and exact retry. Native smoke: all 332 exports, feature 241/ABI 1, 100 checkpoint cycles,
10,000 continuous and 20,000 paired-world ticks. Full CMake/CTest and MSVC
qualification remain remote; this host does not have CMake/MSVC.

## CI workload correction

134 inherited workflow files; 133 had push triggers, 114 included master.
The 131 broad historical push triggers are now manual rather than
per-change. The focused development gate is the only ordinary engine-push
workflow, with GCC and MSVC jobs. Roblox integration changes separately
trigger its own gate; the guarded one-time cleanup remains path-specific.
Full FE recovery is weekly and Stage496 full portability is monthly;
both also manually dispatchable. Historical test jobs remain available
manually. FE recovery timeouts increased from 60 to 120 minutes rather
than relaxing checks. See validation/ci/README.md. New gate qualification
is pending the remote run; historical full suites aren't run on each push.

## Recommended next target

FE-029 / A03.26 — Environmental and access-path rescue reservation
authority, including trace coverage for external environmental
invalidations and corridor/emergency reservation types. Changed imported
mass across geological turnovers and exhaustive/nonempty operation 16
allocation/process-loss qualification remain open. A03/GATE-2 remains
open; review focused FE-028 GCC/MSVC gate and scheduled full regression.
