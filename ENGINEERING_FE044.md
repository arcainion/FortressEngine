# FE-044 / A03.41 — Cross-environment ordered hub lifetimes and connected reservation contention

Baseline FE-043: f3cf332f302ae217a9cd85020296bfa633faa244.
GitHub Actions run 52685312405 completed successfully on Ubuntu and
Windows, including compilation, regression, recovery and ABI checks.
No failed jobs required reruns.

## Implementation

* Add the transactional native `df_environment_hub_mutation_trace`
  export, with matching managed declaration. It executes one of the six
  existing environmental commands on a canonical isolated native candidate,
  records the actual successful hub insertions and removals in their native
  relative order, reconciles the entire native membership at the command
  boundary, and commits only after validation and output-capacity checks.
  Actor and item releases are still endpoint-certified, not represented as
  native interleaving with hub mutations. Existing exports are unchanged.
* Hub-lifetime worlds now select op44 for environmental commands. Native
  mutation receipts enter the same per-site lifetime epoch inventory as
  ordered simulation ticks. The first op44 persists an environmental-order
  marker, after which op31 is prohibited on that world. Legacy op31
  archives preceding that marker remain exactly replayable.
* Independent archive verification recognizes op44, validates phase-one
  grammar and persistent order authority, and rejects checksum-valid
  rehashed downgrade and hidden zero-net hub lifetime forgeries.
* The connected general access fixture re-admits an actual native
  reservation, promotes lifetime authority, departs with three basalt
  units, blocks delivery at the guarded hub, applies environmental heat to
  release the actor while escrow remains in transit, then removes the hub
  and settles. The actor and hub epochs survive independent cold seals.
* A new independent two-process CAS campaign pits connected arrival
  against cancellation of the same receipt. Both candidates are prepared
  before release of the barrier; normal races have exactly one winner,
  and a forced pre-CAS process exit leaves the other producer able to
  commit. Recovery checks attribution, the winning receipt stage,
  zero transit basalt and rejection of the opposite terminal settlement.
* Both the focused push gate and broad manual/scheduled recovery execute
  these fixtures and oracles. No new push-triggered workflow.

## Qualification

GCC 14.2 C++17 release (-O1 -DNDEBUG) direct compilation of the native
item/allocation fixture and engine/durable attempt test succeeded. CMake
is not installed locally; the CMake/MSVC and full CTest campaign remains
the existing two-platform CI gate.

The six environmental command paths, invalid-command atomic rollback,
persistent hub tombstone, actual live general access release during
connected escrow, independent archive reconstruction and rehashed
forgery rejection passed. The FE-043 guarded hub edit allocation sampling
again rejected all three of 930 measured allocation points without
changing the prior tail and retried to the canonical result. The prior
FE-040 combined production, FE-041 affected access, FE-042 ordered and
marked custody, and FE-043 multi-profile replacement/custody fixtures
and archive proofs passed. Prior FE-014 magma/blocked arrival/cancellation
passed. The final connected two-producer race passed both the normal
contention and forced pre-CAS process-loss scenarios, including winning
receipt material balance, cold recovery and immutable terminal conflict.
The ABI source audit passed 339 signatures, 42 structures and
299 managed fields. Workflow policy audit confirmed one ordinary engine
push workflow. Python syntax, JSON manifest and staged diff checks passed.

## Remaining scope / recommended next iteration

FE-045 / A03.42 — Native cross-environment ephemeral mutation causality and
connected multi-profile resource contention.

The six environmental fixtures observed no actual hub insertion/removal;
the native observer path is installed and independently checked, but a
positive naturally occurring environmental hub mutation has not yet been
qualified. The hidden zero-net pair is an explicit adversarial proof
fixture, not a native occurrence. Actor-release ordering relative to
individual hub mutations still uses endpoints, not exact interleaving.
The connected live-release fixture is the general profile; emergency
and corridor retain the preceding native replacement evidence. The
race covers settlement contention, not every competing producer pair or
allocation point.

Next: obtain a positive native environmental hub mutation fixture and
naturally occurring zero-to-zero hub lifetimes, extend exact native actor
release ordering through commands, integrate emergency/corridor and
multi-recipe production with connected custody, and qualify operation-
specific allocation/contended durable environmental publication. Maintain
the single ordinary workflow and retain wider campaigns in manual or
scheduled recovery.
