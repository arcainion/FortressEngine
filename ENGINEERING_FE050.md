# FE-050 / A03.47 — Durable autonomous topology publication and simultaneous multi-recipe geological custody

Baseline: FE-049 9319ebbfe2d7fce4722be19cb8e15e206d73d5ca.
GitHub Actions 52851352965 passed Ubuntu 24.04 and Windows Server 2022.
No recovery run required.

## Engineering

* Extend typed RecipeExpectation with an optional exact consumed basalt
  mass. A present zero excludes geological input, seven requires a
  full-unit stone recipe. Match the kind-10 chronological receipt to
  the manufactured output UID, recipe, site and exact input UID;
  reject duplicate persistent input identities across the entire
  expected completion set. The existing replay receipt is authoritative
  and no native/managed ABI or archive version changes are needed.
* Qualify simultaneous stone processing and iron smelting in one native
  world, with a third (forging) workshop competing for the same sole
  coal input. Use a deterministic delayed native queue start rather
  than editing production progress. The fixture seeds a canonical
  seven-unit harvested basalt stone, not an actual magma harvest.
  Native completions coincide on logical tick 54; the forge remains
  queued, three exact input identities retire, and the unused iron
  remains live. Validate direct native checkpoint and energy parity,
  wrong mass, missing completion, duplicate identity and wrong tick
  rejection, and authenticated archive replay.
* Independent archive oracle validates genesis, promotion and completion
  links, two same-tick recipe completions, exclusive input identities,
  and the explicit geological consumption-to-output witness. This is
  historical production provenance rather than a new basalt mass field
  on the manufactured item.
* Durable qualification covers native opcode 48 retirement and a
  two-command connected transaction (guarded simultaneous recipe tick
  followed by an environmental heat edit). Actual process exits before
  and after head CAS, immutable receipt retry and successor conflict;
  competing producers use distinct local locks and a common independent
  authority. Compete against escrow cancellation and a standalone heat
  edit respectively, including pre-CAS producer loss. Assert the exact
  winning head, superseded attribution, recipe retirement, hub epoch
  and escrow balance. The bridge seed is a verified existing archive
  checkpoint installed in an isolated test store; the CAS and attempt
  publication under test use production code. Geological seed is
  initialized and promoted using the ordinary durable API.
* Reuse existing focused and scheduled/manual workflows. Do not
  add a push-triggered workflow, rerun or manually dispatch.

## Qualification

Direct GCC C++17 Release (-O1 -DNDEBUG) native test and durable consumer
compilation and linking; CMake and MSVC unavailable locally.
The new simultaneous fixture and independent archive oracle pass.
FE-049 autonomous regression and independent oracle pass.
Additional native control modes ephemeral_profiles, environment_hub_lifetimes,
integrated_custody and mutation_production pass. FE-046 and FE-040 archive
oracles pass. Both durable operation campaigns pass four process exits
(pre/post CAS), immutable retry and successor conflict. Both races pass
four contests total (two ordinary and two forced pre-CAS producer exits),
with one confirmed winner and one superseded candidate per contest.
ABI audit: 343 signatures, 42 structures, 299 managed fields.
Full Ubuntu/Windows qualification is supplied by the single development gate.

## Remaining scope / next iteration

FE-051 / A03.48 — Shared geological custody chains and fluid-driven
original-ledge readmission under multi-profile authority.

FE-050 preserves the existing topology tick dialect and does not certify
natural redistribution causing original-ledge readmission. Integrate
emergency/corridor access releases with the same native connected
bridge/production intervention; qualify a full native magma-to-stone
harvest-to-product chain (rather than fixture-seeded harvested basalt)
and multiple simultaneous orders competing before either has secured
coal. Extend the independent proof checks and durable recovery controls
to that integrated scenario. Maintain one ordinary CI workflow.
