# FortressEngine v0.35.8d.4d.2g.3d.75 — Coupled water/vapor enthalpy and occupancy

Status: WATER_VAPOR_COUPLING_TARGETED_VALIDATED / SERIES_OPEN. This is an incremental implementation of the user's required structural–thermal coupling, not approval to defer it or close the series. Baseline is the actual cumulative v3d.74 ZIP (hash in validation/stage375/baseline.sha256).

## Production changes

- New opt-in `df_enable_structural_phases`, feature 159, ABI 1, journal 145 (zero arguments), envelope 114. Requires existing structural sensible heat mode and a dry world; rejects a wet upgrade atomically. Repeated activation is idempotent. Magma addition/drain are still rejected. Existing legacy thermal modes and envelope 113 are unchanged.
- Reuse existing discrete phase model: capacity 8 + water + steam, latent 800 units per vapor unit, external water injection 293 energy units/unit, removal at local integer temperature; conservative sensible advection, vapor moves with latent+sensible enthalpy, evaporation and condensation conserve total energy. Evaporation requires sufficient energy at 373; condensation below 350 (model temperature units). The 7-unit liquid and separate 7-unit steam limits are inherited; no pressure or equation of state is implied.
- Geological fall exchanges solid cell energy with displaced liquid/vapor cell energy and relocates its phases to the vacated source. This avoids enthalpy being advected then inadvertently swapped back. All three geological fall code paths use the same helper in the new mode. Solid cells cannot retain liquid or vapor. Thermal masks updated after exchange.
- Hydraulic masonry burial preflights spatial capacity AND exact sequential enthalpy headroom before committing transfers. Refuses vapor-bearing burial sites rather than deleting vapor. Direct masonry debris impact and construction readiness/commit refuse vapor occupancy. Primitive wall command already rejected it. Reconcile route and logistics hazard state on water commands and phase-driven depth changes. No new resource identities or public record layout changes.
- Envelope 114 wraps existing canonical structural envelope 112 with energy, thermal cursor, environment counters, two uint64 phase counters and uint32 steam entries. Explicit length, checksum, energy bound, latent floor, vapor occupancy, water counter and vapor balance checks. Derived thermal activity and hot mask reconstructed. Existing 113 bytes unchanged; inner legacy thermal size accounting explicitly excluded for coupled phase mode.

## Actual tests

GCC/CMake/Ninja Release -O1 -DNDEBUG. Six new direct-source cases passed in final run (`validation/stage375/test-final.log`):

| Test | Result |
|---|---|
| Activation | Dry activation, wet rejection atomic, idempotence, forbidden magma, invalid command and four checksum-valid malformed saves rejected |
| Advection | Exact helper transfer 746 energy units; actual public tick 1 receiving water 2, energy 3103; independent continuation/replay |
| Vapor | Evaporated 2, upper cell steam 1 at tick 2; wall placement into vapor rejected; condensed 1 at tick 4 after cooling |
| Wet collapse | Actual geological burial tick 2; 3 water units retained; hot landing energy 7605; cooled autonomous recovery tick 28, health 7698/10000 |
| Vapor displacement | Actual geological fall tick 3 after support excavation; prior landing liquid 4 and steam 1; final vapor 3, no phase trapped in solid |
| Displacement | Isolated staged maximum-energy receiver: atomic rejection despite spatial headroom; after cooling commits 3 water units and burial with audits |

All applicable scenarios audit lattice energy, liquid/vapor mass, latent floor, absence of phases in solid cells and resource ownership. Five fixture triples retained. The displacement case directly invokes helpers and stages a maximum-energy cell, not a full public replay. Advection exact transfer is a helper comparison followed by independent actual public flow and replay. Worker positions in wet collapse and displacement are staged. Cooling is via external public commands. All new replayable fixtures check canonical restoration/replay; legacy sensible-heat tests freshly recompiled 4/4. 51 old ABI-linked executables from build74 rerun with LD_LIBRARY_PATH pointing at build75 and ldd verification: 51/51. Total distinct 61/317 registered tests; 256 not run.

Native ABI consumer freshly compiled: 215 exports, feature 159, ABI 1, 100 paired checkpoint cycles (20,000 ticks), continuous 10,000 ticks PASS. All 246 fixture-level replay/restore/audit assertions recorded PASS (199 initial consumer run before timeout, remaining 18+16+13 in Python native-library batches). Exact unique path set equals entire archive inventory. Last batch printed all 13 passes but the tool timed out before returning a normal process exit; do not classify that batch as a clean exit. Initial macro collision in test helper fixed; initial native consumer target unavailable until FE_PLATFORM_QUALIFICATION=ON; failure logs retained. Replay completion evidence is per fixture, not a single successful full-corpus process exit. All 214 prior exports retained. C/C# source declaration audit 215 signatures, 39 layouts, 274 fields. Updated platform harness and managed smoke test prepared, not executed on Windows/Unity.

## Outstanding and decisions

Water and vapor only: magma, rock production/solidification, melt enthalpy, structural support changes during phase deposition, thermo-mechanical strength, heat damage during burial, item enthalpy and integrated industrial thermal disasters remain outstanding. No general pressure, temperature-dependent conductivity or real-world energy calibration. No claim of exhaustive construction or industrial phase interactions. Windows and Unity tests for feature 159 and full native suite not executed. Prior v3d.73 aggregate evidence is historical. The 3d series remains open under the user's explicit requirement to implement coupling. Next v3d.76: authoritative magma/rock transport, solidification occupancy and support transaction semantics, integrated thermal hazard/rescue and conservation; followed by strength/burial/industry and full cross-platform qualification.
