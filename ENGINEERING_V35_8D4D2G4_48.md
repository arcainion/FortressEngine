# v0.35.8d.4d.2g.4.48 — Competing original repair objectives and bounded fair recovery

## Production implementation

Opt-in `df_enable_fair_goal_recovery` (feature 215, envelope 164, journal command 198) requires deep-descent recovery and no active terrain project. Envelope 164 adds three little-endian words: deferred original kit ID, completed unsuccessful search count, and remaining deferred search opportunities. Older modes retain their original policy. No public ABI structure layout change. A deferred goal remains an original-material provenance claim, not a new physical reservation. Both the current and deferred original targets are protected against substitute material installation. Explicit terrain-project cancellation clears both scheduling intentions, not their physical provenance.

After three unsuccessful scheduled terrain searches for the pinned goal, defer it for six completed scheduled search opportunities. No additional search is performed in the same attempt. A viable alternative original goal may be selected while the prior goal is deferred. An expired deferred goal regains priority when no other goal is pinned; if another pinned goal also reaches its miss limit and the deferred slot is eligible, the two exchange roles. Active routes are not preempted. Successful route replacement keeps the active original goal. Spare-material searches remain excluded while an original goal is pinned or deferred. Search and live validation remain bounded by the existing budget; a bounded miss is not proof of permanent obstruction. This is bounded one-slot deferral for a single survivor, not a general starvation-free multi-worker scheduler. Cooldowns are counted in completed search opportunities, not elapsed ticks.

## Executed controlled fixtures

All three fixtures are prepared before journal recording, with actual physical original kit identities. The two competing-goal fixtures prepare an alternate supported bank connection at row 2 and move the opposite-bank construction-stage ownership from 389 to 391; the first attempted support placement was rejected. Both candidate routes are evaluated independently from the same worker origin. Initial kit 4 route uses barrier 318; initial kit 5 route uses barrier 317. Heating barrier 318 leaves both objectives independently viable (replacement candidate barriers 374 and 308 respectively). The scheduler retains kit 4 and publishes its replacement at tick 510, installs kit 4 at 669. In the obstruction case, repeated recorded heating of kit 4's source prevents recovery while kit 5 remains viable. The active objective remains pinned until the third unsuccessful scheduled search, at which point it is deferred. Kit 5 publishes and installs; kit 4 is subsequently cooled and reinstalled. No post-recording teleportation or substitute kit installation. Canonical checkpoints every tick and byte-identical replay pass.

| Event | Single goal deferral | Two competing goals | Viable replacement |
|---|---:|---:|---:|
| Original goal 4 published | 509 | 509 | 509 |
| First unsuccessful scheduled search | 519 | 519 | — |
| Second unsuccessful scheduled search | 529 | 529 | — |
| Goal 4 deferred | 539 | 539 | — |
| Kit 5 published | — | 549 | — |
| Kit 5 installed | — | 647 | — |
| Deferred cooldown exhausted | 599 | — | — |
| Goal 4 retried | 609 | — | — |
| Goal 4 route replacement | — | — | 510 |
| Goal 4 installed | 762 | 814 | 669 |

Scoped allocation faults: 356 deferral-preflight rejections, one activation journal rejection, one cancellation journal rejection; checkpoint preservation and same-world retry verified. Malformed deferred slot/cooldown/miss/duplicate-goal records rejected. No whole-tick guarantee.

## Qualification

Clang Release -O1 -DNDEBUG production shared library and native probe compiled. Four new CTest cases passed (fault case retried separately after grouped command interruption). Five historical natural-access CTest cases passed, including previously interrupted capacity-frontier test (162 publication and 649 final-carve rejections, all seven original kits restored). Nine of 548 fresh native tests passed; 539 not run. Independent shared-library replay: 93 of 407 fixtures passed; 314 not run. ABI 1, 276 exports, 39 public sequential structures and 274 managed fields audited. Native consumer passed 100 checkpoint cycles, 20,000 paired ticks and 10,000 continuous ticks. Synthetic platform auditor 14/14; Windows/MSVC and licensed Unity NOT RUN. See `validation/stage453/release-gates.json` and logs. Freeze inventory contains 1,488 input files.

## Closure target

Next v4.49: global staircase capacity reservations and competing recovery project admission. Establish explicit reservation authority across installed and pending vertical stages, deterministic admissibility at the 16-pair limit, release on completion/cancellation/hazard, rejection of overcommitted or malformed checkpoints, and scoped transactional rollback. Keep full multi-worker coordination as a follow-on increment; do not imply this one-slot single-worker policy guarantees fairness for arbitrary goals. Complete historical native/replay/platform and large-world memory/latency qualification before formal series closure. No unrelated 5-series expansion.
