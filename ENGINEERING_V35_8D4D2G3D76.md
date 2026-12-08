# FortressEngine v0.35.8d.4d.2g.3d.76 — Magma enthalpy and structural solidification

**Classification: MAGMA_SOLIDIFICATION_TARGETED_VALIDATED / SERIES_OPEN.** The cumulative v3d.75 archive was extracted and verified. This increment adds actual C++ production behavior behind a new opt-in flag. No approval to defer structural–thermal integration or close the series is inferred.

## Production implementation

- Feature 160, ABI 1, `df_enable_structural_magma` (journal 146), save envelope 115. Requires the existing coupled water/vapor mode; upgrading a wet coupled phase world is allowed because its energy and mass are already accounted for. Activation is idempotent. Older modes continue to reject coupled magma commands. The 113/114 encodings and legacy thermal modes remain unchanged.
- Reuse the existing integer phase model: cell capacity 8 + liquid water + vapor + magma + rock; latent energy 800 per vapor unit and 400 per magma unit. Public magma addition injects 1800 model energy units per mass unit. Drain removes local integer sensible plus latent enthalpy. Downward/lateral magma motion transfers sensible plus latent energy, within shared liquid/rock capacity 7 and thermal energy headroom. Cooling converts one magma unit to solidified rock per serviced phase step below model temperature 900. No calibrated physical temperatures, pressure law, or rock remelting are claimed.
- Coupled geological falls exchange the solid and displaced phase contents, including magma and solidified mass, together with cell energy. Full basalt retains seven rock units when falling as terrain. Partial solidified rock remains a cell phase (not a full solid obstacle). Full basalt placement requires no liquid/vapor/magma remaining and no protected occupancy, stairs, item or service/designation/infrastructure ownership. Deposition uses the existing topology invalidation, support restart and rescue-route reconciliation. Occupied locations defer terrain formation; it is not a general egress-connectivity guarantee. Construction readiness and masonry debris prevent overwriting magma/rock phases.
- Basalt excavation uses explicit mass and sensible-energy export accounting: the removed rock reduces rockVolume, increases derived external magma/rock removal in DFPhaseStats, and exports integer sensible enthalpy. It does not silently erase mass or produce an untracked resource. It does not yet create inventory basalt items. Structural excavation paths including rescue, access digging, dependent structure removal and public excavation reconcile phase rock. Physical construction kit identities remain separate and use existing salvage rules.
- Envelope 115 wraps the existing authoritative structural envelope 112, with energy/environmental/phase counters and packed steam/magma/rock lattice; checks bounded fields, shared capacity, latent energy floor, solid occupancy, magma mass balance and canonical restoration. Feature-gated C# activation and platform consumer updated; all 215 prior exports retained, 216 total; layouts unchanged.

## Executed acceptance cases

GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, Release -O1 -DNDEBUG. Native shared library freshly compiled. Nine new direct-source regression cases passed (`validation/stage376/test-extended.log`):

| Case | Observed result |
|---|---|
| Activation | Wet upgrade, idempotent activation, public magma add/drain, invalid activation journal and five checksum-valid malformed envelope mutations rejected |
| Transport | Isolated exact enthalpy transfer 4388; actual downward flow at tick 1, receiver magma 2 and energy 17664 |
| Contact | Actual tick 1: water 1, vapor 1, magma 4, rock 1, from 2 water + 5 magma; shared capacity rejection atomic |
| Deposition | Stockpile protects terrain through tick 7, removal permits full basalt tick 8; public excavation exports 7 rock units and 3717 energy units |
| Occupied | Full rock phase persists without solid terrain through tick 17, staged worker not buried, physical kit UID 1 preserved; magma damage telemetry 2100 |
| Geological displacement | Actual fall tick 3, prior 3 magma and 1 vapor at landing, all original phase mass retained and no phases trapped inside conventional landing solid |
| Rescue | Actual magma-bearing disaster burial tick 2, hot access held, public cooling and autonomous rescue tick 26, health 7539/10000 |
| Foundation | Basalt bank deposited tick 7, actual physical bridge constructed tick 52, bank excavation immediately invalidates span and original kit UID 1 is salvaged |
| Basalt fall | Actual unsupported deposited basalt falls at tick 9; all seven solidified mass units retained, no mass/energy discrepancy |

Every test checks conservation and logistics auditing, checkpoint restoration and deterministic journal replay; nine new fixture triples retained. Exact isolated transfer additionally uses a direct helper on a clone; actual gravity flow separately uses public commands. Worker positions and needs are staged before initial checkpoints in the occupied and rescue tests. Cooling, support excavation and stockpile removal are public intervention commands; subsequent flow, collapse, deposition, construction and rescue use engine ticks. This is targeted qualification, not exhaustive simulation safety.

## Cumulative verification

- 9 new plus 10 previous sensible-heat and water/vapor tests freshly compiled and passed. 51 previously compiled ABI-linked tests executed using the current shared library (ldd recorded). 70 distinct registered tests passed, 256/326 not rerun. Selected-test register and unexecuted inventory retained.
- Fresh external ABI consumer: all 216 exports, 100 paired checkpoint cycles (20,000 ticks), continuous 10,000-tick continuation, full 255/255 retained fixture replay/ownership/canonical restore checks, **normal process exit 0**. Exact unique successful fixture path set equals archived inventory. This replaces the previous timed-out replay process evidence with a successful full-corpus execution for the current library.
- C/C# declaration audit passes 216 signatures, 39 sequential records, 274 managed fields. The revised platform script requires 326 tests, 255 native and managed replays, 216 exports and new managed magma markers; actual Windows/MSVC and Unity compilation/execution not performed. The v3d.73 aggregate pass remains historical evidence, not current qualification.

## Limitations and next work

Temperature-dependent structural strength, irreversible thermal weakening and associated support invalidation, thermal exposure during burial, physical item enthalpy and integrated industrial thermal disaster recovery remain outstanding. Basalt excavation is an accounted external removal, not mined inventory production; partially solidified rock cannot yet be harvested directly. The new occupancy guards are conservative and can defer deposition indefinitely where workers, items or reservations remain. No general pressure, remelting, egress-preserving phase deposition or large-population coupled performance proof. The full native regression suite and current Windows/Unity platform qualification remain required. Next v3d.77: bounded deterministic thermal weakening and buried-worker heat exposure, with actual heat-induced support failure, comparative recovery and authoritative telemetry; then industrial/item thermal coupling and full cross-platform qualification. The 3d series remains open as explicitly requested.
