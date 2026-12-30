# FE-045 / A03.42 — Native cross-environment ephemeral mutation causality and connected multi-profile resource contention

Baseline FE-044: 4879858cf1230218b42987e13a7cdaa19ba5cec1.
GitHub Actions run 52693533612 completed successfully on Ubuntu and
Windows, including compilation, regressions, recovery and ABI. No failed
jobs required rerun.

## Implementation

* Add transactional C ABI `df_environment_causal_trace` and its managed
  declaration. On a canonical non-recording structural world, observe
  native resource, nutrition, rescue, access and hub mutations in one
  chronological stream. Enforce bounded output, canonical checkpoint
  round-trip, entire hub-membership reconciliation and atomic publication.
  Reject unsupported native event kinds rather than silently omit them.
  The FE-044 hub-only API retains its prior behavior.
* Add explicit coordinator/archive/durable environmental op45. Initial
  use requires existing hub-lifetime authority; it persists a causal
  marker (and environmental-order marker). Later environmental commands
  select op45 automatically. Older op31/op44 history remains replayable
  before promotion; subsequent downgrades are prohibited.
* Compare native reservation/actor releases to independently enumerated
  endpoint tuples without replacing native ordering. Append path receipts
  only after the native stream; reconcile native state, energy, hub epochs,
  items and connected custody. The independent Python verifier understands
  the causal grammar and rejects a checksum-valid, rehashed downgrade.
* Qualify a real bridge-disaster gravity-delivery reservation on a
  historical native checkpoint: attempt native scheduling, observe actual
  temporary hub admission, then heat the worker until native kind12
  release precedes kind20 hub retirement. Compare against the untraced
  command's native checkpoint and demonstrate atomic short-buffer refusal.
* Qualify a live general-access reservation in a lifetime-authorized
  connected world with three basalt units in escrow. Compare the exact
  native event prefix and checkpoint after heat; verify actor epoch
  increment, successful connected settlement, normal op45 routing and
  independent cold proof. The existing three native access-profile
  replacement fixtures remain unchanged.
* Race durable causal intervention against cancellation of a connected
  receipt. The two processes prepare distinct durable candidates before
  CAS. Exactly one publication succeeds; process loss before CAS leaves
  the competing producer able to publish. Inspect immutable attribution,
  transit balance, and recovery. Independently test process exits before
  and after CAS for the op45 durable wrapper, exact retry and conflict.
* Extend the current focused push and broad manual/scheduled recovery
  gates and native manifest. No new workflow or push trigger.

## Qualification

GCC 14.2 C++17 release (-O1 -DNDEBUG) direct compilation of the native
item/allocation test and engine/durable attempt test passed. CMake is
unavailable locally; the existing two-platform GitHub Actions gate
provides CMake/MSVC and selected CTest qualification.

All six causal environmental actions passed native checkpoint equality,
invalid-command rollback and cold replay, including promotion from an
existing FE-044 op44 archive. These six control actions produce no hub
mutations. The actual gravity-delivery hub retirement, native general-profile
release under connected escrow, native checkpoint equality, short-buffer
rollback, cold archive reconstruction and independent rehashed downgrade
rejection passed. Op45 allocation sampling passed at three of 1,367
measured allocation points: three rejected with unchanged prior tail,
then exact canonical retry; no internally recovered cases. This is a
sample, not an exhaustive sweep. The FE-043 hub edit sampling again passed
at three of 930 measured points. The durable environmental/cancellation
race passed normal contention and pre-CAS process-loss tests; the op45
durable wrapper passed actual process exits before and after CAS, exact
attempt retry and immutable conflict. Prior three-profile native
replacement, connected general custody, FE-042 ordered topology and
connected custody, FE-044 legacy environmental/control proof, and FE-014
magma/blocked settlement recovery passed. ABI source audit: 340 native
signatures, 42 structures and 299 managed fields. One ordinary engine
push workflow confirmed; Python syntax, JSON and diff checks passed.

## Remaining scope / recommended next iteration

FE-046 / A03.43 — Integrated connected multi-profile custody and
bidirectional environmental hub mutation authority.

Positive native environmental retirement is established for the gravity
delivery profile; this bridge checkpoint is outside the coordinator's
certified basalt envelope. The connected live-release proof uses general
access. Emergency/corridor native replacement evidence is retained,
but simultaneous connected environmental contention across those
profiles and multi-recipe resource consumption is not yet certified.
Zero-net native admission/retirement within one environmental command
and positive non-thermal hub mutations remain open. Extend certified
bridge import and resource receipt reconciliation, prove multi-profile
connected interleaving with concurrent production and escrow, and
exercise native environmental admission/removal across fluids; increase
allocation coverage with manual/scheduled shards. Maintain the single
ordinary workflow policy.
