# v0.35.8d.4d.2i.14 — Stage585 entry-point compile recovery

**PARENT STAGE585 COMPILE FAILURE / TEST HARNESS CORRECTED / CI PENDING.** Parent 3cbcaa1005be17a5e4f94b88cadc9d62e96d5464, run49452002714. Clang job152227498820 linked the native shared library successfully, then failed at qualification.cpp:139, duplicate main with stage584/qualification.cpp:103. MSVC job152227499297 returned C2084 at the same source locations, before its DLL build step. Neither saturation runtime mode executed on either platform.

## Correction
The inherited Stage584 translation unit defines an unconditional main. Stage585 used an outer macro rename, which did not survive its nested qualification includes. Replace the rename with FE_STAGE584_NO_MAIN, following the existing FE_STAGE542_NO_MAIN convention; wrap only Stage584's entry point with its matching guard. Stage584 still has its original entry point when compiled standalone. Stage585 retains its own entry point and unchanged saturation body. Mechanical source-equivalence checks verified that removing the guard restores Stage584's original text, and the entire Stage585 saturation function and entry point are unchanged. No full local engine compile claimed.

## Qualification
The existing Stage584 and Stage585 workflows are triggered by the Stage584 source change. Require Stage584 shortage/overlap on both compilers, and Stage585 workers4/workers8 on both compilers with the original twenty sites, four projects, five batches, 1800 tick budget, actual cross-project reservation overlap, original UID set, worker survival and checkpoint/replay criteria. Native builds and ABI audit remain unchanged. Runtime acceptance is pending; the production scheduler has not been diagnosed as faulty from these compile logs.

Feature227, ABI1, 304 exports, envelope173, registry v1/v2 and journal211–217 unchanged. Frozen v2h closure unchanged. No licensed Unity execution.

## Next
Only after Stage585 runtime and Stage584 regression acceptance, begin isolated queued shared-stage ownership and codec qualification. If physical saturation fails, investigate the original fixture and scheduling evidence without reducing its acceptance thresholds.
