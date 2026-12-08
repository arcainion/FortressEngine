# FortressEngine v0.35.8d.4d.2g.3d.72a — MSVC portability recovery

**Status: MSVC_PORTABILITY_SOURCE_FIXED / LOCAL_VALIDATED / WINDOWS_RETRY_REQUIRED.** The user-supplied first Windows qualification attempt exposed two localized portability defects. This candidate addresses both while preserving the production feature freeze. It is not a qualified Windows DLL or final v3d.73 release.

## Baseline and original failure evidence

Cumulative baseline: v0.35.8d.4d.2g.3d.72, 3,348 archive files. The original supplied `build.log` is retained byte-for-byte in `validation/stage372a/windows-original-build.log` with a machine-readable grouped diagnostic inventory. It contains MSBuild 17.14.60 and MSVC 14.44.35207 diagnostics, 755 error messages and 154 warnings. It ends without a final build summary. Six cascading diagnostics in `src/engine.cpp` repeat across 117 project targets (702 error messages); remaining 53 errors concern string declarations and related cascades in six test sources. The C4190 warning repeats 117 times. The log confirms working compiler invocation, not a successful Windows DLL build.

## Implemented changes

1. `src/engine.cpp`: private `demolition_reservations`, `demolition_access`, `demolition_access_losses`, `preview_deconstruction` and `collect_demolition_hazards` now have explicit C++ linkage. The forward declaration of the last helper is also C++ linkage. The enclosing public C ABI resumes after this internal block. No helper body, function signature at the public boundary, simulation operation or persistent field was changed. Remaining static helpers inside the public linkage region return integer, void or opaque pointers; no other C++ class-by-value return was found there. This is a source audit, not a comprehensive MSVC compilation.
2. Added explicit `<string>` headers to the six observed failing test sources: `structural_scalable_workshops.cpp`, `structural_construction_scheduling.cpp`, `structural_rescue_ablation.cpp`, `structural_rescue_adaptive.cpp`, `structural_rescue_capacity.cpp`, `structural_rescue_deadline.cpp`. The same direct-use audit found 40 additional test sources without an explicit header. All 46 changes are exactly a single include line, with no changed assertions. Added the header to `validation/platform/native_probe.cpp` as well. See `header-additions.json`.
3. `Qualify-WindowsUnity.ps1`: evidence version now 72a. Build preflights first compile the library/probe and six affected test targets, in separate logs, before the unchanged complete build and testing gates. This limits repeated compiler diagnostics and stops on a failing native stage. The script was not executed on Windows in this environment.
4. Updated roadmap and platform handoff documentation. Source-only `portability.patch` (49 files) passes a dry-run against the original source tree. It is provided for inspection or exact-baseline patching, not necessary when extracting the cumulative archive.

No feature bump or new test registrations. Feature 157, ABI 1, save envelope 112, journal command 143, 213 exports, 307 CTest entries. Public header, CMake file and all Unity scripts unchanged. Prior 307/307 Linux v3d.71 result remains historical evidence.

## Actual local qualification

| Gate | Result |
|---|---|
| GCC 14.2.0 fresh x64 Release `-O1 -DNDEBUG` library | PASS |
| Clang 17 `-Werror=return-type-c-linkage` full Linux syntax check | PASS; old baseline also passes, so not a reproduction of MSVC C2526 |
| Six originally failing test executables | 6/6 freshly compiled and linked |
| Associated registered tests | 9/9 PASS |
| Safety / production / egress / scheduling tests and four ABI consumer cases | 19/19 PASS, including 64-site queue (66.20 s) |
| Fresh ABI-linked registered cases | 51/51 PASS |
| Combined selected registered cases | 75 distinct / 75 PASS, 79 total passing executions (4 overlap) |
| Registered but not freshly executed | 232 / 307 |
| Fresh independent ABI smoke | PASS; 213 exports, feature 157/ABI 1, public command replay, 100 paired cycles (20,000 ticks), continuous 10,000-tick primary world |
| Retained native replay corpus | 237/237 PASS, canonical final bytes, independent load/save, applicable resource ownership audit |
| Export list | Byte-identical 213 entries versus v3d.72 |
| Linux compiled `.text` section | Byte-identical SHA-256 `6b36b658fda0d9f7686d46385efac41aeb3dc13bf427a9d3f8a5c130ef60bec6` versus original library (whole library hashes differ) |
| Native/managed source ABI audit | 213 signatures, 39 structures, 274 fields PASS |
| Test inventory | All 307 names exactly match baseline |
| Actual MSVC compile / Windows native tests | NOT_RUN |
| Actual Unity build / runtime / marshaling | NOT_RUN |

Evidence directory `validation/stage372a/` contains compilation logs, test JUnit XML and selected attempt register, full native replay log, smoke, export list/diff, source patch, original MSVC log, diagnostic grouping and summary JSON. `reproduce-local.sh` contains the repeatable local qualification commands. The retained corpus was rerun against the corrected library with the probe before its final include-only change; the final rebuilt probe passed the complete standalone smoke. No fixtures were regenerated. The unchanged `.text` section is specific to the Linux GCC build and not proof of identical code generation on Windows. No Windows binary was produced.

## Actual Windows retry

Extract the cumulative archive into a new short local path, e.g. `C:\FE372a\FortressEngine`. In 64-bit PowerShell:

```powershell
Set-Location C:\FE372a\FortressEngine
.\Qualify-WindowsUnity.ps1 -NativeOnly -Jobs 2
```

The updated harness creates fresh run directories and preflights native compilation. Return the run-specific `qualification-status.json`, `native-preflight-build.log`, `portability-preflight-build.log`, `build.log` (if generated), and if successful `native-ctest.xml` and `native-consumer.log`. If Windows native gates pass, run full qualification with the actual licensed Unity Editor path:

```powershell
.\Qualify-WindowsUnity.ps1 -UnityEditor 'C:\Program Files\Unity\Hub\Editor\YOUR_VERSION\Editor\Unity.exe' -Jobs 2
```

Acceptance remains all 307 native Windows tests, 237 retained replay fixtures, 213 exports and standalone Unity managed runtime and exact plugin identity checks. Both preflights must pass; partial build logs are not qualification. Warning cleanup beyond C4190 is deferred to avoid unrelated production modifications, and further compiler errors may become visible on the retry. Structural-thermal compatibility scope and combined foundation-dependent rescue remain open, as do other previously recorded release limitations. Final v3d.73 is conditional on acceptance gates, not automatic.
