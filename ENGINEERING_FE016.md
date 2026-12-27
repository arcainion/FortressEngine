# FE-016 / A03.13 — Coupled environmental authority and production reconciliation

Baseline: FE-015 master 925ef9f8b3a1ca25359c5da4345bda6b862b1853.
GitHub Actions 52088838992: Linux job 161062524004 and Windows job
161062524418 passed all stages, including 26/26 selected tests,
433/433 historical replays, 322 exports, actual process exits,
persistent client receipts and optimized allocation-failure recovery.

## Scoped contract

FE-016 extends the existing unified session environmental operation
to exact v117 coupled worlds. The staged native command must preserve
UIDs/material/count, logical tick, canonical checkpoint, actor authority
and the item-energy ledger. Heat and magma inputs and outputs must
match the exact native lattice ledger deltas (heat +/-800, magma
+1800, drain temperature+400 removed; water +293 and drain removes
pre-command tile temperature).
Immediate thermal claim release may change states 1, 2, 9 or 13 to
loose/stored state 0/3 only, with worker/destination cleared. The
actual endpoint row is replay-certified (trace kind 8); other changes
are rejected before publication.

New additive C ABI df_step_coupled_production_trace performs a staged
native tick with completion-time evidence. Native thermal_product
emits kind 6 (fresh output UID, secondary_uid=input count) followed
by kind 7 rows (input UID, secondary_uid=output UID); after_destination
carries integer event-time enthalpy, not a tile. Capacity overflow
rejects the whole candidate. The ordinary trace contract is unchanged.
Native feature 235, ABI 1; 323 exports and matching Unity declarations.

Unified coupled tick requires exact v117 extended crafting, native
logistics audit, no unaccounted material disappearance/creation or
in-place mutation and unchanged combined native lattice/item energy.
FE-016 certifies structural recipe 4 (smelting, ordinary recipe 3)
only: ore and coal exact UIDs, output iron UID fresh, event-time
enthalpy equals floor(input sum / 2), and native surplus remains in
the lattice. If either input is tracked, the other is adopted from
the exact pre-tick inventory and both retire; a new canonical output
identity is minted. Native endpoint transitions are recorded as kind
8. These structural receipts are not ordinary construction claim
epochs and are not exposed as ordinary cancellation tokens. Existing
FEP3/FPT1 framing and FPA1 checkpoint format remain unchanged; the
proof binds the exact trace and native checkpoint by re-execution.

No general structural construction, other structural recipes,
basalt provenance, unsupported consumption/creation, nonconservative
ticks, or structural claim-token cancellation are qualified. A staged
candidate fails closed instead of guessing missing provenance.
FE-015 transit energy remains separately conserved. Remote service
authentication and physical power-loss qualification are still open.

## Qualification

The existing FE-014/015 Linux/Windows workflow includes a sixth
structural enthalpy mode (authority): sensible-water-energy round trip, magma-blocked arrival, cancelled
escrow, native heat interruption and release, direct native byte
differential through smelting, counterpart adoption, exact trace,
capacity rollback, seal/reopen, and CRC-repaired forged proof rejection.
The test also injects a session publication failure. See validation/fe016
for local observations; a queued CI run is not a platform pass.

## Recommended next

FE-017 / A03.14 — Structural reservation epochs and multi-recipe
energy provenance. Review FE-016 platform qualification first;
introduce structural claim-token cancellation with authoritative
release and reacquisition, extend completion reconciliation to stone,
forge and multi-quantity recipes, qualify basalt provenance transport
and exhaust coupled allocation-failure boundaries. Authenticated
independent authority service remains outstanding. A03/GATE-2 open.
