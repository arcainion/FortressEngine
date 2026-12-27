# FE-017 / A03.14 — Structural reservation epochs and multi-recipe energy provenance

Baseline: FE-016 master de81cc5f40759ba20858a79d244b1d93f91a2fb9.
GitHub Actions 52173774719: Linux job 161334787461 and Windows job
161334787850 both successful, 27/27 selected tests per platform,
433/433 historical fixtures, 323 native exports, independent archive
and actual process/client receipt tests, and optimized allocation recovery.

## Contract

FEP3/FPT1 operation 10 (`step_structural`) is an explicit opt-in
coupled v117 production tick. FE-016 operation 2 retains its existing
smelting-only proof interpretation. Once a world has structural epoch
observations it must use operation 10; old ticks cannot bypass the
epoch authority. Kind 8 observes endpoint changes and refreshes every
active state 1/2 reservation even at identical endpoints, making a
structural token valid for the observed tick only. This conservative
rule rejects stale tokens even if a release and reacquisition inside a
tick result in an identical endpoint. Epochs survive archive seals.
Held state 13 is subordinate to its active worker's reservation;
the held item is not independently cancellable.

Operation 11 compares canonical identity, world, native UID, epoch,
worker, site, state and destination through the live token; the additive
native API df_cancel_coupled_reservation compares native UID, worker and
destination against the haul slot, stages a release of the whole haul
including held counterparts and publishes a validated native checkpoint.
The coordinator certifies no material creation, consumption, elapsed tick
or net energy change. A release is trace kind 8; environmental operation
9 also advances structural epochs when authority is active. The old
ordinary cancellation operation 6 cannot cancel structural tokens.
The raw native API has no coordinator epoch; clients must use the
unified/archive command for stale-token protection.

Operation 10 reconciles structural recipes 3 (stone -> block),
4 (ore + coal -> iron), and 5 (iron + coal -> pickaxe). Receipt recipe
IDs are 1/3/4 respectively; structural forge's explicit input material
fields differ from ordinary two-iron forge. Completion trace kind 6 is
followed by kind 7 input rows; output energy is floor(sum / input count)
and native surplus is deposited in the lattice. All fresh IDs and exact
input consumption are verified, tracked counterparts adopted and retired,
and combined native energy conserved. FE-016 receipt framing remains
unchanged. Native feature 236, ABI 1, 324 C/C# signatures; native
save envelope v117, FEP3/FPT1/FPA1 versions unchanged.

## Qualification scope

The added structural item enthalpy epochs mode exercises the three
recipes, direct native differential, archive reopen with a live token,
guarded release of held inputs, stale and forged tokens, injected
publication failure, legacy-tick rejection, fresh UID and energy
reconciliation, and archive ancestry. The existing FE-016 authority
mode remains a compatibility regression. See validation/fe017 for local
receipts; remote CI must complete before asserting cross-platform pass.

Multi-quantity construction kit production (structural recipe 6)
still needs a variable-input canonical receipt; basalt provenance
transport, non-production consumption/creation, independent remote
authority authentication and physical power-loss qualification are
not closed. Existing optimized allocation sweep covers the earlier
operations; exhaustive allocation faults for coupled cancellation
and tick are outstanding.

## Recommended next

FE-018 / A03.15 — Variable-input structural production receipts and
basalt provenance custody. Review FE-017 platform qualification
first; extend the authenticated receipt format to arbitrary bounded
inputs, qualify structural recipe 6 and basalt extraction/transfer,
and exhaust new coupled API allocation-failure boundaries.
A03/GATE-2 remains open.
