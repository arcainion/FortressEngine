# FortressEngine v0.35.8d.4d.2g.3d.72 — Windows/Unity platform qualification handoff

## Result and release classification

**PLATFORM_HARNESS_READY / LOCAL_NATIVE_VALIDATED; WINDOWS_MSVC_NOT_RUN; UNITY_PLAYER_NOT_RUN.** This is an intermediate cumulative source candidate, not a verified Windows DLL release. v3d.73 remains conditional on platform evidence and remaining acceptance criteria.

Baseline: v3d.71 cumulative source archive. The native simulation source, public header, all prior native test sources and all P/Invoke declarations are byte-identical to that baseline. Feature 157, ABI 1, highest save envelope 112, journal command 143, 213 native exports remain unchanged. The optional consumer build target and one managed snapshot fix are the only existing source-file changes; no native feature mode or serialized layout is added. The original `Build-Windows.ps1` is retained unchanged. See `validation/stage372-baseline-integrity.json` and `stage372-managed-snapshot.patch`.

## Actual current-session qualification

| Gate | Actual result | Evidence |
|---|---|---|
| Fresh Linux x64 shared-library Release build | PASS, GCC 14.2.0, `-O1 -DNDEBUG` | `stage372-linux-build.log`, `.exit` |
| Public ABI source comparison | PASS: 213 matched P/Invoke declarations, 39 mirrored sequential records, 274 managed fields | `stage372-binding-audit.log`, `platform/abi_contract.json` |
| Native record layout | PASS: every size, alignment and field offset assertion under GCC | `stage372-layout-compilers.log` |
| Microsoft Windows x64 target layout | PASS: Clang 17 targeting `x86_64-pc-windows-msvc` compiled a header-only x64 COFF object | `stage372-layout-compilers.log`, `.exit` |
| Actual Linux native exports | PASS: all 213 dynamically resolved; exact exported names match v3d.71 | `stage372-native-exports.txt`, `stage372-native-smoke.log` |
| Independent public C++ consumer | PASS: native config, layer/dwarf/chunk/revision buffers, short-buffer rejection, by-value route, borrowed name, invalid checkpoint rejection, journal replay | `stage372-native-smoke.log` |
| Repeated deterministic continuation | PASS: 100 paired checkpoint cycles, 20,000 simulated ticks across two branches, byte-identical step partition and restoration | `stage372-native-smoke.log` |
| Continuous simulation | PASS: 10,000 ticks on one primary world with a restored comparison at tick 5,000 | `stage372-native-smoke.log` |
| Retained native binary replay | PASS: 237/237, exact final bytes, independent load/save and logistics audit, final consumer rerun exit 0 | `stage372-native-replay.log`, `.exit`; first run retained separately |
| Managed fixture assumptions | PASS through native ctypes only: safe guarded demolition/rejection, 2 persisted route points, 258 global history events and 4 matching site records | `stage372-managed-fixture-assumptions.log` |
| Native regression inventory | 307 identical registered case names; current version listing only | `stage372-test-inventory.json` |
| Full v3d.71 native suite | 307/307 prior Linux result retained; not rerun in this increment | `stage371-summary.json`, per-case register |
| Windows MSVC DLL | NOT_RUN, no Windows SDK/MSVC/Windows host | `stage372-environment.log` |
| Actual C# compiler/runtime, Unity Editor and player | NOT_RUN, no C# runtime/compiler, PowerShell or Unity | `stage372-environment.log` |

The header-only Windows target check is **not MSVC compilation of the engine** and does not link or run a DLL. The C/C# declaration audit validates source-level types, widths, parameter counts and pointer correspondence, not the managed runtime marshaller. The runtime-generated managed assertions are unexecuted until Windows Unity runs. No Windows binary has been fabricated or delivered.

Local native workload measurement: `stage372-native-smoke.log` records wall time and maximum resident set size (8,260 KiB in the final local run); this is a Linux single-process smoke workload and not a general memory limit or proof that all long-run leaks are absent. The paired-world test is 100 independent cycles of 100 ticks in each branch, distinct from the continuous 10,000-tick experiment.

## Managed integration correction

`FortressSimulation.OperationalGuardedDeconstruction` previously called the native command directly without `Refresh()` when successful. Other mutating construction/deconstruction wrappers publish the snapshot on success. A paused simulation could therefore retain stale managed layer/dwarf/stat arrays and not notify `SnapshotChanged` after successful operational demolition. The wrapper now refreshes once for return code zero and does not refresh on a rejected call. This does not change native command behavior or determinism.

The new Windows player regression reconstructs the real `stage363-fixtures/operational_haul_protection` pre-removal boundary at tick 51 using the original journal prefix. A native-only independent check proved that target `(7,7,5)` has provenance UID 1, the direct operational guard succeeds and produces the original retained final bytes, and repeat rejection leaves those bytes unchanged. In Unity the smoke loads this prefix state while paused, subscribes to `SnapshotChanged`, requires exactly one notification on success, zero on rejection, and compares both resulting checkpoints. That event assertion is **not yet executed**; source correction and fixture assumptions are verified, managed runtime behavior remains pending.

## Reproducible platform harness

`Qualify-WindowsUnity.ps1` runs in a 64-bit Windows PowerShell session; no production Unity project is modified. It creates a unique run-specific evidence directory, builds the native x64 Release DLL with VS 2022 and CMake, runs all 307 CTest cases with JUnit, resolves all 213 DLL symbols via a linked public C++ consumer, and checks the complete 237-triple corpus. The build adds an opt-in target `FE_PLATFORM_QUALIFICATION`; default CTest registration is unchanged.

The second phase creates a disposable Unity project using the supplied licensed Editor executable, copies all five shipping C# scripts and the exact DLL, and stages the Editor builder, generated `Marshal.SizeOf`/`Marshal.OffsetOf` checks, and standalone player smoke component. It builds a Windows x64 **Mono** player and checks the bundled DLL SHA-256 against the qualified MSVC DLL. The player executes actual MonoBehaviour lifecycle and P/Invoke checks, all 237 replay triples, history/route queries, successful/rejected guarded demolition snapshot publication, repeated and continuous deterministic simulation. The runtime writes a unique pass proof only after checks complete and the simulation component is destroyed. The harness records private process memory before/after GC; no arbitrary unqualified memory cap is imposed. It does not qualify IL2CPP, render performance, a separate user game project, or integrated thermal mode.

The script checks process exits, required log/sentinel markers, JUnit count and failures/skips, artifact presence and DLL identity. A native-only run returns `WINDOWS_NATIVE_PASS_UNITY_NOT_RUN`; a completed standalone runtime run returns `WINDOWS_UNITY_PLATFORM_PASS`. Failure or a blocked tool/license records `FAIL_OR_BLOCKED` for the active gate, rather than falsely completing subsequent gates. A new run creates a new evidence directory to avoid stale pass evidence. The PowerShell and Unity harness source is unexecuted here; actual platform/compiler/version/tool-specific failures may still require correction. See `validation/platform/README.md` for prerequisites and acceptance criteria.

```powershell
.\Qualify-WindowsUnity.ps1 -UnityEditor 'C:\Program Files\Unity\Hub\Editor\YOUR_VERSION\Editor\Unity.exe' -Jobs 2
```

Use the real installed Editor path, not the literal placeholder. For native-only qualification: `.\Qualify-WindowsUnity.ps1 -NativeOnly -Jobs 2`. Return `qualification-win/<run-id>/qualification-status.json` plus logs/JUnit/proof files. This is the next required real-world action on the Windows host.

## Local reproduction and scope

See `validation/platform/README.md` for commands and evidence interpretation. Native consumer was built with the new opt-in target and executed as a separate dynamically linked C++ program. The retained 237 fixtures were run twice (first complete run, then final executable with additional export, continuous and by-value route tests); both passed. The layout assertions compile for Windows's Microsoft target without a Windows SDK because the translation unit uses only freestanding native declarations and compiler-provided fixed-width integer headers. No full Windows C++ standard-library compile was attempted in the absence of the SDK.

Outstanding release gates: actual Windows x64 MSVC DLL compile, full Windows CTest and native replay/consumer qualification, actual Unity standalone build and runtime, platform memory diagnostics, combined foundation-reconstruction-dependent victim recovery, structural/populated-thermal incompatibility resolution or explicitly accepted deferral. The unresolved alternative-prefix/provenance/automatic salvage/general fairness limitations from the roadmap remain open; no silent scope waiver. The native feature freeze remains intact. v3d.73 must not be classified as final until accepted release criteria are evidenced or explicitly scoped.
