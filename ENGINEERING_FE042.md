# FE-042 / A03.39 — Cross-phase topology chronology and durable connected custody attempts

Baseline: FE-041, 96dc13cbd83f07338ea83fadafb9b9c915fa8d00.
GitHub Actions run 52672322465 completed successfully on Ubuntu and Windows,
including the focused compile, native/ABI gate, archive proofs and recovery
checks. The prior focused gate omitted the two new FE-041 fixture modes (they were registered in the weekly recovery suite); FE-042 corrects this selection so both FE-041 modes and both FE-042 modes, archive oracles and connected attempt checks run on the ordinary push gate. No recovery dispatch was necessary.

## Implementation

* Op39 explicitly promotes ordered topology, including mutation authority;
  op40 advances it. Native topology rows retain their original sequence,
  are reinserted in exact interleaving with item, actor and production
  rows, and precede synthesized endpoint/path observations. Existing
  mutation/phase proof dialects retain their historical framing. Ordered
  worlds reject the downgraded mutation tick; ordinary access ticks select
  the ordered dialect. An independent checkpoint epoch marker survives seals.
* Op41 explicitly promotes connected custody for a topology-certified
  world. Legacy departure or global settlement cannot touch a marked
  endpoint. New transfers continue to use FE-041 op36–38 with explicit
  source/destination. Promotion cannot strand a legacy in-flight receipt
  whose other endpoint lacks topology authority. Old archives remain
  replay-compatible; unmarked legacy transfer routes remain available.
* Independent oracle validates the new epoch markers, ordered grammar
  and connected downgrade boundaries, incremental escrow promotion guard,
  and receipt lifecycle when legacy and certified commands coexist.
  Actual endpoints of legacy transfers are excluded from exact topology
  membership verification, rather than disabling membership checks for
  unrelated covered worlds. Native replay remains the final authority
  for exact event interleaving.
* Reuse expected-head durable append and immutable attempt receipt
  protocol for ordered promotion, departure, arrival, cancellation and
  affected-site edits. The existing process-exit oracle checks pre/post
  CAS interruption, exact retry and immutable attempt conflicts.
* Existing C ABI is unchanged. Extend the existing single ordinary push
  qualification workflow and Linux group; no new workflow or dispatch.

## Qualification scope

Local GCC C++17 release (-O1 -DNDEBUG) builds of both the native
item suite and durable attempt suite compiled. The final ordered and
marked custody fixtures passed, as did their independent archive oracles.
Preceding FE-040 mutation topology/production, FE-041 connected custody and
affected access, and historical FE-034 bidirectional geological binding
regressions and independent archive checks passed. Python syntax, staged
diff checks, workflow policy (one ordinary engine push) and ABI source
audit (338 signatures, 42 sequential structures, 299 managed fields) passed.
The prior FE-014 magma intervention/blocked arrival/cancellation regression
passed. Connected departure, arrival, cancellation and affected hub
publication passed eight actual pre/post-CAS process exits with exact
attempt retry, recovery and immutable conflicts. Ordered promotion passed
two actual interruption cases in the local durable build.


Native fixtures exercise actual construction hub relocation immediately
followed by nutrition reservation, exact native event stream comparison,
forged relative-order rejection, persistent markers, connected basalt
custody and blocked arrival, cancellation and mixed legacy escrow.
A pending mixed escrow cannot be stranded by promotion. The independent
oracle includes forged destination, legacy downgrade and unrelated
certified hub-membership tests. The allocation sweep for ordered
promotion samples first, middle and last allocation points.

## Outstanding / next engineering target

FE-043 / A03.40 — Native ephemeral hub and multi-profile reservation
lifetimes under connected custody.

* Qualify naturally occurring same-site hub insertion/removal and real
  emergency/corridor intra-tick admission/release sequences; extend
  cross-phase fixture beyond nutrition into native multi-recipe production
  and these actor profiles.
* Extend ordered mutation observation through environmental commands
  (currently the existing endpoint environmental dialect).
* Add mandatory connected-custody-specific allocation and concurrent
  independent producer CAS sweeps. The FE-042 process-exit campaign checks
  interruption before/after publication and exact retry, not exhaustive
  allocation or operation-specific concurrent writers.
* Strengthen independent event-order witnesses (the native replay checks
  exact order; independent grammar alone cannot prove an arbitrary native
  execution ordering). Extend genesis escrow promotion checks and mixed
  legacy endpoint coverage where warranted.
* Keep historical replay and the single ordinary CI workflow. A03/GATE-2
  remains open.
