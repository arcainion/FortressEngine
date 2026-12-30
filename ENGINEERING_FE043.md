# FE-043 / A03.40 — Native ephemeral hub and multi-profile reservation lifetimes under connected custody

Baseline: FE-042, 6d969feb81ca52cf774708a592665da9235b4208.
GitHub Actions run 52677539519 completed successfully on Ubuntu and Windows.
No baseline recovery dispatch or failure fix was necessary.

## Implementation

* Op42 explicitly promotes hub lifetime authority on ordered topology without
  advancing native time. The current native membership receives epoch 1;
  a previously unobserved site starts at epoch 0. The persistent marker and
  a disjoint bounded site-key namespace are carried in the existing archive
  epoch envelope.
* Op43 compares the caller's expected site epoch before applying an
  affected-site guarded edit. Each successful admission or removal advances
  the epoch, including a removal tombstone, so an add/remove/add cycle
  cannot resurrect an obsolete authority token. Marked worlds cannot use
  the older quiet or affected edit dialects. The convenience affected edit
  routes through the new dialect with the current token.
* Ordered native tick mutation events and environmental endpoint hub deltas
  advance the same per-site epochs. Compare the epoch inventory against the
  native hub membership before and after the append and on cold open.
  Connected custody retains the existing native endpoint guards. Existing
  unmarked archives retain their original command framing.
* Independent archive verification checks the promotion, hub event grammar,
  exact per-site predecessor/epoch continuity, native final membership,
  explicit edit coordinate/token and mandatory downgrade boundary.
  A valid-CRC, rehashed stale-token forgery is rejected.
* Durable expected-head wrappers expose promotion and guarded edit; both
  operations join the existing process-exit oracle. Native fixtures also
  exercise real emergency, corridor and general release/re-admission in
  one tick, reject omitted releases, and check a natural general profile
  admission/release followed by recovery and connected custody while the
  actor is live. An unrelated transfer cannot change its epoch or face.
* No C ABI change. Extend the existing primary focused gate, weekly/manual
  recovery and Linux test group; no additional push-triggered workflow.

## Local qualification

GCC 14.2 C++17 release (-O1 -DNDEBUG) compiled the structural item binary,
its allocation-injection variant, and the native engine/durable attempt
binary. CMake was not installed locally; the equivalent direct compiler
targets were used, not a full CTest run.

The hub fixture reproduced native construction relocation across cold
seals, retained the old site tombstone, exercised connected basalt
departure and a blocked arrival, then add/remove ABA at a distinct site,
stale-token rejection and successful delivery. The final edit site has
epoch 4 and zero membership. Both FE-043 fixture modes and both independent
archive oracles passed. Three sampled allocation failures (first, middle,
last of 930 allocation points) rejected without changing the tail and
retried to the exact canonical result.

The preceding FE-040 mutation topology/production, FE-041 affected access,
FE-042 ordered topology/marked custody fixtures and corresponding
independent archive oracles passed. The FE-014 magma/blocked-arrival/
cancellation native test passed. Both new durable operations passed four
actual process interruptions (pre/post head CAS), exact immutable retry,
head recovery and conflict checks. ABI source audit: 338 signatures,
42 sequential structures, 299 managed fields. Workflow audit: one ordinary
engine push workflow, with Linux and Windows jobs. Python syntax and staged
diff passed.

## Remaining scope / recommended next iteration

FE-044 / A03.41 — Cross-environment ordered hub lifetimes and connected
reservation contention.

The native hub relocation is not a naturally occurring same-site ephemeral
admission/removal: the tested ABA is an explicit guarded-edit sequence.
Emergency and corridor were observed on actual native same-tick replacement
paths, not zero-to-zero admission/release, and the connected live
reservation fixture uses the general profile. The environmental dialect
still provides endpoint delta rather than exact mutation chronology.
A bounded early-profile water experiment did not reproduce admission/
release, so it was not retained as a passing test.

Next: obtain naturally occurring same-site ephemeral hub and early-profile
zero-to-zero native lifetimes; extend native mutation observation through
environmental commands; exercise multiple recipes and all actor profiles
with connected custody; add connected operation-specific independent
producer CAS and allocation campaigns. Maintain the one ordinary workflow
policy and defer broad swept qualification to weekly/manual recovery.
