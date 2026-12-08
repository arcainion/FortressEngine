# FortressEngine v0.35.8d.4d.2g.3d.98 — External acceptance pending

**CLOSURE_PLATFORM_EVIDENCE_REQUIRED_MEMORY_PROFILE_PARTIAL / SERIES_OPEN.** Qualification-only increment. No frozen production, tests, fixture or Unity source changes. The Linux frozen verifier was rerun: 390/390 retained passing cases, zero outstanding; 296/296 replay retained, not rerun. Retained Linux DLL-equivalent library hash matches the recorded v3d.94 hash. The stage397 auditor's 14 synthetic cases passed again, not actual platform qualification.

## Platform evidence
No new platform-evidence.zip was supplied. The historical stage373 Windows record does not qualify feature 173. Keep the v3d.97 evidence producer and auditor unchanged deliberately, so already generated v3d.97 bundles remain compatible with the identical frozen production inputs in v3d.98. Run from the extracted engine directory:

```powershell
.\Qualify-WindowsUnity.ps1 -UnityEditor "C:\Path\To\Unity.exe" -Jobs 2 -TestJobs 1
```

Return the generated platform-evidence.zip whether success or failure. Audit using `python3 validation/stage397/audit-platform-evidence.py platform-evidence.zip`. A synthetic auditor pass, a native-only pass, or matching hashes alone cannot establish Unity qualification. No Windows or Unity execution occurred in this increment.

## Supplemental Linux memory measurement
The separate stage398 harness compiles frozen production code via the existing test include chain; it is not a registered regression and does not change the 390-case inventory. Initial build failed due to main macro collision; corrected. Five-trial restored-prestate execution timed out after preparation without a completed sample. The shortened retry uses the staged live maximum-world prestate, measures the actual structural landing after 2,071 preparation phases, and then attempts checkpoint comparison/restoration. It produced one measured landing: baseline RSS 357,956 KiB, phase high-water 365,312 KiB, difference 7,356 KiB; direct wrapped malloc/free peak net usable bytes 26,151,768; allocation traffic 26,279,944 bytes; net end delta 180,424 bytes. Actual burial, ownership and mass/energy comparisons passed. The checkpoint comparison/restoration did not finish before timeout; the supplemental executable has no successful exit. This is preliminary evidence only. Linux VmHWM is approximate and allocator reuse affects RSS; linker wrappers omit other entry points and allocations internal to shared libraries. No total incremental live memory acceptance or waiver inferred. The previously recorded 30 latency samples and correctness evidence remain intact.

## Closure decision
Production freeze candidate remains established, native regression gate passed on matching-input retained evidence. Formal series closure is blocked on actual Windows/MSVC and Unity evidence and formal memory disposition. No further gameplay development or discretionary optimization is recommended. The next increment is evidence-driven, not another version-number-only release.
