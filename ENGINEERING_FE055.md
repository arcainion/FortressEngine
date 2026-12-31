# FE-055 / A03.52 — Durable dry-window bridge readmission races and integrated connected multi-input and direct rescue arbitration

## Baseline

FE-054 master 00a9e7856f387eb9da33ba10ab2052bdab463948, tree
d12bd09f689254f65bcf4d158ecea344bd73074e. Reviewed development gate
52931197066: Ubuntu and Windows both succeeded, including build,
native regression, archive proof and crash recovery. No failed job
repair or rerun was needed.

## Engineering and targeted qualification

- Add optional exact native bridge-kit expectation to
  PhaseRedistributionTick: identity, worker, prior state and destination,
  kit type, and admitted destination are checked against the phase-eight
  hub event's immediately following reservation. A kit expectation
  without an admission epoch is invalid. Wrong kit rejects the candidate.
  Existing commands and replay dialects remain unchanged.
- Seal the authenticated predecessor after four autonomous fluid ticks
  in the FE-054 original ledge fixture; submit tick 359, prior epoch 2,
  kit UID 8, worker 1, free state 0, no previous destination, and zero
  before/after liquid or vapour on ledge (1,4,4). Actual native readmission
  advances the hub to epoch 3 with no external drain. Exact native
  checkpoint parity and independent proof of the four-tick predecessor.
- Durable publication of the readmission uses a fixed, non-rebasing
  client guard. Exercise process exits before and after CAS, immutable
  attempt recovery, duplicate publication rejection, and a competing
  environmental water addition with ordinary and interrupted pre-CAS
  publication. Inspect recovered native receipt and hub lifetime.
- Connected intervention retains the eight-world adapter capacity.
  Use a native free-coal contender world rather than a separate stone
  completion world and direct rescue rather than a second general
  corridor profile. One nine-command atomic prefix performs geological
  harvest, bridge retirement, exact multi-input acquisition, native smelt
  completion, nutrition/access/direct-rescue releases, arrival and
  cancellation. Reject a stale late rescue epoch and altered earlier
  acquisition order with whole-prefix rollback. Independent oracle
  validates command chronology, native event ordering, epoch increments
  and escrow settlement.
- The original FE-052 comprehensive corridor fixture and FE-054
  multi-input/full recipe and direct-rescue fixtures remain registered.
  No C ABI, archive format, scheduling semantics or workflow triggers
  changed. The ordinary push policy remains one workflow; the historical
  scheduled/manual suite contains the additional cases.

## Scope and next target

Local direct GCC C++17 Release (-O1 -DNDEBUG) build; CMake and MSVC
are unavailable in the local environment. Cross-platform full focused
qualification is delegated to the existing development gate.
The dry-window fixture qualifies this exact native lifetime, not
general fairness across arbitrary fluid and scheduling conditions.
Full durable CAS qualification of the integrated nine-command
intervention and connected legacy emergency/corridor dialects remain
future work; previous native profiles remain separately qualified.

FE-056 / A03.53 — Durable integrated arbitration and repeated native
dry-window contention. Add actual pre/post-CAS and competing settlement
publication for the FE-055 integrated prefix; qualify the subsequent
hazard-driven coal release, forge acquisition and native product
provenance together with direct rescue replacement. Investigate
repeated short dry-window scheduling and the fixed eight-world
capacity without changing existing archive/replay semantics or
increasing ordinary push-triggered workflows.
