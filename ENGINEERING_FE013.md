# FE-013 / A03.10 — Hazard-interrupted production custody and authority service integration

## Baseline and recovery priority

Parent 16b7fdd9cd16131717bb61b865c6dc307a7bba15, independently fetched.
Of 100 returned push runs, 95 succeeded and five failed. FE-012 run
52057866691 and FE-011/010/009 recovery runs 52057866525, 52057866644,
52057866676 each passed Linux but failed MSVC compilation of
unified_native_allocation_tests. First error C2059 at engine.cpp:1012
on TerrainAccessDig::far; later kit1/kit2/worker errors are cascades.
FE-012 placed windows.h before directly including engine.cpp.
Move native implementation before Windows SDK declarations, preserving
/O1, diagnostic capture, DbgHelp symbols and allocation positions.
No engine changes or ABI version bump; native feature remains 233.
Windows compiler and runtime recovery are not confirmed locally.
The separate RBX Windows gateway reset (run 52057866733) is outside
this scoped production iteration. Stage582 run 52057868517 passed.

## Replayable environmental interventions

FEP3/FPT1 accepts op 9 with world, action (1 heat, 2 cool, 3 water,
4 drain, 5 magma, 6 drain magma), tile, zero b/c/units and empty
production/trace receipt. Existing records and bytes are unchanged;
older readers reject new op 9 records and must be upgraded before
exchange. The independent framing oracle recognizes this operation.
Commands are staged on the cloned exchange and use native APIs.
Re-load canonical state, confirm tick and exact native item rows
unchanged, reconcile actor/physical IDs and commit atomically.
Unsupported envelopes/actions, invalid tiles and fault publication
leave state unchanged. Hydrology and ordinary thermal wrappers only:
the engine decides permitted operations. No coupled item-energy,
telemetry/structural wrappers, or new native save versions.

Hazard response remains native: the environmental event itself never
fabricates a reservation event; the next tick owns release, safety
movement, resumption and material conversion. A verified hot worker
releases the original claim, crosses an archive seal and reacquires
a strictly newer epoch, finishes the original job with conserved
material and energy. A stale cancellation is rejected. This is a
release/reacquire lifecycle, not a pause preserving original progress.
In-transit delivery is rejected at newly hot or wet cells until cooled
or drained. Neither rejected arrival nor intervention changes custody.

## Authority response reconciliation

Optional Attempt output records the expected and exact candidate Head
once object publication is durable and immediately before CAS. It is
reset for every invocation. resolve() observes the linearizable
authority and verifies recoverability of the observed head:
confirmed (exact successor), unchanged (expected head at read),
superseded (another head at same/higher revision), unavailable
(service outage, rollback, corrupt/missing objects, invalid attempt).
This is observational, not a retry or historical proof; unchanged
cannot exclude a delayed request. Confirmed identifies exact
candidate bytes, not the winning caller. The caller must retain
the Attempt independently; this API does not persist a client receipt
across its own crash. Do not issue a new command on a successor simply
because acknowledgement was lost. Existing FileAuthority is used via
a test adapter failing before CAS, after durable commit, and on read.
No real remote service, authentication, HSM, multi-host replication,
or resistance to rollback of the independent authority itself.
Protect authority storage independently.

## Qualification

Direct optimized GCC 14.2 shared native build (CMake unavailable);
tests link exact library. FE-013 dedicated suite and independent
FPA1 proof oracle, replay payload tamper with repaired CRC, failure
publication, reservation epoch lifecycle, thermal/hydraulic custody,
and authority failure/ambiguity. See validation/fe013 for actual local
receipts. FE-013 GitHub Actions retains all FE-012 native/ABI gates,
including real process exits and full optimized allocation sample.
MSVC, licensed Unity, physical power loss and independent remote
authority deployment remain unqualified.

## Next

FE-014 / A03.11 — Cross-platform recovery closure and coupled material
energy custody. Review optimized MSVC and process-exit gates before
claiming closure; fix any captured allocation failure. Extend coupled
item enthalpy and environmental energy reconciliation only with
explicit conservation, sealed replay and rollback tests. Qualify a
real provisioned authority service with persistent client operation
receipts, request ambiguity and authenticated recovery. A03/GATE-2
remains open.
