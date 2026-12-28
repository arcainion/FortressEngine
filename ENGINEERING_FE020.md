# FE-020 / A03.17 — Advanced basalt production provenance and coupled allocation recovery

Parent FE-019: 303fab35822eca670c81392ab4fc4d1ad83de8e1.
FE-019 run 52210629086 passed native Linux and Windows, 30 tests,
433 historical fixtures and 327 exports per platform. Stage481
52210629084 passed 30/30 jobs; Stage496 52210629157 passed 18/18.
RBX 52210629217 passed, confirming the previous Windows socket fix.
Stage582 52210629265 failed its pinned memory comparison on both
MSVC and Clang: full_two_runs total or peak increased.

## Allocation correction

FE-019 added 16 bytes to every DFWorld. Store custody counters in
a metadata prefix of the existing optional basalt history vector,
rather than inline on every world. This introduces one 32-byte
metadata row only when basalt history/custody is present; visible
ring count, ring limit, data order and native serialization stay
unchanged. Ordinary worlds allocate no new storage. The unchanged
Stage582 comparison against pinned source 27997752752890d04e1a23e2bb823946ca410bad
passed locally on GCC: 745 raw checkpoint records identical, all
four allocation modes and original peak/total thresholds passed.

## Native and coordinator authority

Feature 238, ABI 1, 327 exports. Bare coupled basalt save v177
remains byte compatible. v178–182 mirror v119–123 respectively,
adding the two 64-bit custody counters only when nonzero. Native
import/export can operate on these advanced profiles with the same
safe-site and exact UID/tag checks. Legacy v113–123 remain intact.

Coordinator variable-production ticks are allowed only on basalt
profiles with recorded merge provenance (v120–123, v179–182).
The before/after native merge history must retain its exact prefix;
the mass of every pre-existing UID is reconciled against the newly
recorded donor/receiver rows. Fully merged donors retire. Partial
donors retain their identity; the real receiver is adopted if it or
the donor is already tracked. Production of a full tagged stone
retains its geological mass on the native historical input tag
and links the exact input to the fresh output. Op12 proof rows 9
and 10 bind fragment merge mass/energy and tagged production input
mass/energy respectively; existing proof framing remains intact.
The independent archive oracle checks these new row semantics.

Live receipt-backed mass and subsequent departures are reconciled
against the exact native merge history, rather than requiring the
original imported tag to remain unchanged forever. Native import
and export counters still reconcile exactly to FEI1 v4 transfers.
No new public ABI symbols or FEI1 version are needed.

The end-to-end scenario harvests three units in one world, transfers
them to a second world that harvested four locally, records the
real native seven-unit merge, interrupts a reservation with heat,
releases the stale token, cools the destination, completes a
stone-block recipe and verifies native total energy, per-world
mass balances, retired identities and authenticated replay.

## Transaction allocation recovery

A successful traced variable recipe originally could postpone the
completion when an internal allocation exception was swallowed.
Traced coupled completions and fragment merges now propagate
allocation exceptions to the staged transaction boundary;
unobserved native scheduling retains its existing retry behavior.
The new fault sweeps verify the staged native recipe output buffer
and exact world bytes, and the coupled coordinator environmental
release transaction including its canonical claim state. The environmental
sweep reopens a sealed checkpoint for each injection to avoid redundant
setup replay. The coordinator CI time budget increases from 30 to 45
minutes to accommodate exhaustive coverage without reducing tests.

## Scope / next target

Native advanced thermal profile persistence is supported within the
bare envelope; later structural wrappers are not qualified. A
coordinated basalt tick rejects new geological harvesting or a
truncated/rolled-over native merge history instead of fabricating
lineage. Automatic geological harvesting during coordinator ticks,
bounded merge-history compaction with durable prefix proofs,
additional environmental operations and broad coupled merge
allocation coverage remain open. CMake and MSVC qualification
require remote CI.

FE-021 / A03.18 — Certified basalt history compaction and
geological production authority. Review FE-020 remote allocation
and full inventory results, then reconcile geological harvest
events with exact native/canonical UIDs, preserve mass/energy
lineage beyond the native 4096-row merge ring, and qualify archive
segmentation and fault recovery on longer coupled workloads.
A03/GATE-2 remains open.
