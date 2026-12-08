# FortressEngine v0.35.8d.4d.2g.3d.80 — Thermal structural failure and basalt transaction hardening

**THERMAL_STRUCTURE_AND_HARVEST_TARGETED_VALIDATED / SERIES_OPEN**

Baseline: supplied cumulative v3d.79 archive, SHA-256 recorded in validation/stage380/baseline.sha256. Feature 164, ABI 1, envelope 118, journal command 150, 225 exports. No new serialized state or exported signatures. Successful historical command semantics preserved across retained fixtures.

## Production change

`create_loose` reserves vector capacity before inserting a new slot into indexes. On exception, rollback no longer dereferences a slot that may not exist; derived component/readiness caches are invalidated. `harvest_basalt` validates source/destination bounds and active thermal membership; preflights the allocating recipe-material promotion before phase or item enthalpy mutation, rolls promotion back if remainder creation throws, then commits the quantity and energy transfer. Existing active phase cell and reserved chunk queues allow the final thermal update without a fresh allocation in the tested paths. This is a targeted harvest fix, not a proof of whole-tick or generalized phase transaction atomicity.

## Executed tests

- Actual autonomously constructed load-bearing column, directional staircase and floor, heated via public commands until the existing weakening mechanism destroys the installed kit. Failure ticks 49, 41 and 95; each corresponding unheated control intact. All three original kit UIDs preserved, each final checkpoint canonical and journal replay byte-identical. New retained triples in stage380-fixtures. Controls are unheated, not identical-heating feature-disabled controls; the tests establish the specific heated outcome, not universal thermal behavior.
- Test-only global allocation injector in the direct-source safety test (not shipped in production shared library): 5 rejected allocation positions for new 3-unit harvest, 5 for 3+5 aggregation into 7+1. Every rejected command returns -3, preserves checkpoint bytes and journal length, passes item/logistics audit. Both successful cases conserve energy and retain expected quantities. Injection covers the tested ordinary `operator new` paths through first successful call, not every allocation site, aligned allocation, reused slot, or every derived cache path.
- Six previous basalt tests and eight freshly compiled ABI-linked thermal/phase regressions pass. Total 18/344 registered native cases freshly built and passed; 326 not run. GCC Linux Release -O1 -DNDEBUG.
- Consumer passed 225 exports, 100 paired checkpoint cycles (20,000 ticks) and 10,000 continuous ticks. Full uninterrupted consumer timed out externally after 199 per-path PASS results; no normal exit captured. Separate four-process retry of remaining 77 paths exits 0. Combined unique path coverage 276/276 with replay byte equality, canonical restoration, and ownership audits. No claim that the uninterrupted consumer gate passed. Source binding audit: 225 signatures, 39 layouts, 274 fields. No new ABI layout; Windows/Unity not run. Platform harness now requires feature 164, 344 native cases and 276 fixture paths.

## Outstanding work / next target

v3d.81: implement deterministic cross-site fragment relocation/consolidation with actual worker transport, preserved mass/enthalpy and provenance; phase-driven safe egress with evacuation and interrupted work recovery. Extend fault injection to phase displacement, reused item slots, warm caches and recovery operations. Profile large-fortress thermal scheduling and qualify remaining surface variants/dependent collapse. Full current native suite and uninterrupted native consumer plus Windows/Unity qualification remain outstanding. Do not formally close 3d until these coupling requirements and executable platform gates are satisfied.
