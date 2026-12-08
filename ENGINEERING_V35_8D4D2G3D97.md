# FortressEngine v0.35.8d.4d.2g.3d.97 — Series closure mode

**CLOSURE_PLATFORM_HANDOFF_READY_WINDOWS_UNITY_NOT_RUN / SERIES_OPEN.** No frozen input changes. All 390 native cases and 296 replay cases remain retained evidence, not fresh tests. Frozen evidence verifier passed. Fresh C/C# source audit 231 signatures, 39 records, 274 fields; GCC layout assertion compilation passed. Windows/Unity runner strengthened, offline auditor passed 14 synthetic tests. Windows/MSVC and Unity NOT_RUN; formal total rollback memory disposition remains open. See `ENGINEERING_V35_8D4D2G3D97.md` and `validation/stage397/release-gates.json`.

---

## Qualification handoff

- Freeze manifest and exact registry hash checked before and after Windows execution; verify 1,112 inputs and exact names of all 390 tests.
- Build parallelism defaults to two, CTest to one to avoid the v3d.96 memory contention failure. Use `-TestJobs` to override only if sufficient memory is available.
- Every completed subprocess records its actual exit code. Evidence bundle includes status, logs, JUnit, proof files and SHA-256 index. The bundle is created after normal or exceptional execution once the run directory exists; startup failures before directory creation may have no bundle. No build trees or Unity caches are included.
- Offline verifier cross-checks exact test and native/managed fixture paths, return codes, DLL identity records, source and manifest identities, proof fields and memory smoke samples. It rejects incomplete evidence; native-only evidence never implies Unity pass. It does not authenticate the producer or independently execute Windows binaries.
- Fourteen synthetic positive/negative cases exercised the Python auditor; synthetic bundles are temporary and are never release qualification evidence. The PowerShell runner has only been statically reviewed on Linux, not parsed or executed in PowerShell.
- The retained 30-trial scalar allocation traffic maximum is 26,057,952 bytes (24.85 MiB); this bounds new scalar payload for that measured transaction, not total incremental live memory. The proposed 256 MiB total memory requirement remains open; no waiver is inferred.

## Run on Windows

Extract into a clean directory. Use Windows x64 PowerShell with VS 2022 C++ Desktop Development, CMake supporting JUnit output, and a licensed Unity editor with Windows x64 Mono support. For example, replace the path below with the installed Editor executable:

```powershell
.\Qualify-WindowsUnity.ps1 -UnityEditor "C:\Path\To\Unity.exe" -Jobs 2 -TestJobs 1
```

The script prints the location of `qualification-win/<run-id>/platform-evidence.zip`. Return this ZIP even if a stage fails; if packaging fails, return the raw logs, status, XML and proofs. `-NativeOnly` is explicitly partial acceptance. If execution policy prevents launch, use a process-scoped policy appropriate to the trusted extracted script rather than changing machine policy.

Audit the returned bundle:

```bash
python3 validation/stage397/audit-platform-evidence.py /path/to/platform-evidence.zip
```

The audit cannot close the series automatically. Review the actual platform results and settle the proposed memory criterion before issuing a formal closure decision. No discretionary production changes or new gameplay scope.
