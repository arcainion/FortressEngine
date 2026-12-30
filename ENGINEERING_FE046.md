# FE-046 / A03.43 — Integrated connected multi-profile custody and bidirectional environmental hub mutation authority

Baseline FE-045: 5d11a17fdf783f421436af784690d4c09e6653a5.
GitHub Actions run 52712205124 completed successfully on Ubuntu and
Windows, including compilation, regressions, recovery and ABI. No
failed jobs required rerun.

## Implementation

* Provide a bounded typed connected intervention (1–32 subcommands) on
  ArchivedProductionSession. Environmental edits use native causal op45,
  hub admission/retirement requires exact lifetime epochs (op43), ordered
  production ticks use op40, and terminal receipt settlement uses the
  explicit connected endpoints (op37/38). Actions affecting a native
  world require connected and hub-lifetime authority; settlement requires
  both connected endpoints and an existing in-transit scoped receipt.
* Execute on a privately cloned canonical exchange, journal and epoch
  inventory. Commit by nonthrowing move only if every subcommand succeeds
  and capacity/count constraints hold. A late stale-epoch rejection,
  invalid scope or terminal conflict cannot expose an earlier successful
  subcommand. The existing archive wire dialects remain unchanged.
* Add a dedicated durable append with one expected head and exactly the
  requested number of new authenticated subcommands. The existing generic
  append still requires exactly one new command. Validate prefix extension
  and full deterministic replay before one authoritative CAS. Archive
  receipts retain subcommand chronology; the durable CAS (not a new wire
  opcode) defines the atomic publication boundary.
* Build a three-world fixture with live native general-access and
  nutrition reservations and two connected basalt receipts (3+2 units).
  Independently observe both native causal environmental releases, admit
  and retire one quiet temporary hub (0→1→2 epoch), retire the delivery
  guard, arrive the first receipt and cancel the second. These are
  actual guarded native edits, not an assertion that the environmental
  command spontaneously created a hub. A stale late edit must roll back
  the complete intervention. Independently verify persisted epochs,
  both native release receipts, zero-net membership and terminal custody.
* Extend the existing durable process exit and concurrent producer
  campaigns for intervention publication versus cancellation. Extend the
  focused and broad qualification lists in place, with no new workflow.

## Qualification

Direct GCC 14.2 C++17 release (-O1 -DNDEBUG) build of the native
item/allocation fixture and engine/durable attempt test. Local CMake is
unavailable, so Windows/MSVC and CMake/CTest remain the existing remote
development gate's responsibility. The FE-043, FE-044 and FE-045 control
archive oracles, prior actual gravity-delivery hub retirement and all six
causal environmental control commands passed. Native ABI unchanged:
340 signatures, 42 structures, 299 managed fields; workflow policy
confirmed one ordinary engine push workflow.

The seven-subcommand integrated fixture passed exact native release
prefix comparison, two receipts (arrival and cancellation), five basalt
units reconciled, persistent zero-net hub lifetime, cold replay and the
independent archive oracle. The production tick subcommand passed native
checkpoint parity separately. Empty/oversize batches, unauthorized
worlds, wrong scope, late stale epoch and terminal receipt conflicts
preserved the original tail. Allocation sampling measured 9,617 points,
three injected failures rejected atomically and retried exactly (not an
exhaustive sweep). An initial harness counted allocations outside the
intervention; the corrected measurement and final native fixture passed.
Actual pre/post-CAS exits passed exact retry and immutable conflict.
The separate two-process intervention/cancellation race passed both
normal contention and forced pre-CAS process exit, with exactly one
publication and correct attribution and material/epoch reconciliation.
Prior FE-040 production and FE-036/043 native profile/custody regressions
also passed.

## Remaining scope / recommended next iteration

FE-047 / A03.44 — Certified native bridge custody and intra-command
environmental admission/retirement chronology.

This iteration integrates environmental general-access and nutrition
release profiles with separate connected receipts and one publication
boundary. The gravity-delivery bridge remains outside the certified
basalt envelope; emergency/corridor profiles and multi-recipe production
are not yet simultaneously qualified in connected environmental custody.
The bidirectional hub pair comprises explicit guarded native edits
within the atomic intervention; spontaneous native environmental
admission and retirement within one environmental command, especially
non-thermal mutations, remain open. Extend certified bridge import,
native cross-profile actor/resource chronology, multi-recipe material
provenance, and naturally occurring fluid/thermal hub lifetimes; keep
exhaustive allocation campaigns in scheduled or manual qualification.
