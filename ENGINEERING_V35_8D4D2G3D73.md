# FortressEngine v0.35.8d.4d.2g.3d.73 — final-series release candidate

**Classification: RELEASE_CANDIDATE_LOCAL_VALIDATED / PLATFORM_RETRY_AND_SCOPE_DECISION_REQUIRED.** This is not an unconditional final release. Baseline: cumulative v3d.72a. Native feature 157, ABI 1, save envelope 112, journal command 143, 213 exports and 307 registered CTest cases remain unchanged.

## 1. Imported platform evidence

All nine original user-supplied logs from run `20261205-123044-421-f1ac2e41` are preserved unmodified under `validation/stage373/windows-72a/`. `audit-windows-evidence.py` checks their consistent run identity, compiler/linker errors, exact CTest names and IDs, complete retained fixture path sets, pass markers and editor exit evidence. `windows-evidence.json` records the results and each raw log SHA-256. The text evidence establishes the following for **v3d.72a**, not a fresh Windows execution of this candidate:

| Gate | Verified from supplied logs |
|---|---|
| MSVC x64 build | 0 compiler/linker errors; 187 distinct executable output records and DLL |
| Previously failing preflight | 6/6 targets |
| Complete native suite | 307/307; 353.18 s wall, 640.38 s cumulative execution |
| Native exports | 213/213 |
| Native retained replay | 237/237 |
| Unity 6000.6.10f1 Mono Windows x64 standalone | Build and runtime pass |
| Managed layout | 39 structures, 274 fields |
| Managed retained replay | 237/237, same exact fixture paths as native |
| Sustained and continuous execution | 20,000 paired ticks and 10,000 continuous ticks |
| Memory telemetry | NOT_QUALIFIED: privateBytesBefore=0, privateBytesAfter=0 |

The separate aggregate `qualification-status.json`, native preflight log, JUnit XML, standalone proof files and DLL artifacts/hashes were not supplied. The logs are strong execution evidence but cannot independently authenticate the DLL identity or aggregate status. No MSVC/Unity run was performed in this Linux environment.

## 2. Narrow production portability correction

`DFWorld::access_alternative` now names its existing 4,096-probe ceiling and explicitly converts the priority queue score and node ordinal to their already-existing 16-bit types. Compile-time assertions establish representability: one initial node and no more than one appended node per probe give maximum ordinal 4,096 (and the alternative caller separately supplies a smaller allowance of 256). Valid prefixes are bounded by the existing route limits and the search score is depth + 9 × walls (maximum 9 + 27 = 36 for a valid full route). Both fit uint16_t. The shared budget, queue ordering, search, ownership and safety algorithms are unchanged. This addresses the repeated `engine.cpp:2225` C4267 source. Other narrowing warnings in test constructors are not suppressed; a fresh Windows build is required to establish actual warning elimination. The corrected Linux binary has been tested, but no claim of machine-code byte identity is made for this release.

## 3. Combined foundation-reconstruction-dependent rescue — qualified

An independent opt-in executable `fortress_foundation_acceptance` is built under `FE_PLATFORM_QUALIFICATION=ON`. It uses the shipping engine implementation and existing structural test helpers; it is not a new default CTest entry. Three workers, a physical bank wall, dependent bridge and elevated victim island are constructed in a 16×16×8 seeded world. Worker occupancy and physiological state are staged before the disaster checkpoint. Two spare kits and salvage destinations are provisioned before the disaster. The bank is physically excavated at tick 83 and the dependent bridge is lost; actual geological burial occurs at tick 84. Subsequent repair and rescue are autonomous, with no post-disaster supply or terrain repair commands in the enabled world.

| Event | Tick |
|---|---:|
| Physical bridge built / bank excavated | 83 |
| Actual geological burial | 84 |
| Physical bank restored | 133 |
| Physical bridge restored | 178 |
| Living victim recovered | 193 |

The comparison starts from the same damaged checkpoint and disables only the bank's reconstruction. It remains without the bank and bridge and the living victim remains buried throughout the matched 109-tick interval. No recovery is permitted before bridge restoration in the enabled world. Final victim health is 35.5% in the enabled world, 35.0% in the still-buried control. All five original resource UIDs occur exactly once in both worlds. Original bank/bridge kit records (UID 1 and 2) finish in incorporated state 4; spare UIDs 3 and 4 finish stored; burial/debris UID 5 remains physical. Every stepped world passes the logistics audit; the enabled restored continuation matches every tick byte-for-byte. Both enabled and disabled final checkpoints restore canonically and both command journals replay exactly. The final executable emits `FOUNDATION_DEPENDENT_RESCUE_PASS wall=133 bridge=178 recovered=193 health=3550 disabledHealth=3500 retainedUIDs=5 checkpoints=2 replays=2` and exits 0. This demonstrates the specific foundation-dependency acceptance criterion, not naturally initialized worker occupancy or every possible recovery topology. Prior fatal foundation replacement and staircase-dependent rescue tests remain separate evidence.

The initial experimental include caused a nested main collision, then two experiments used the wrong bridge provenance helper (`live` checks wall/stair records rather than infrastructure). These test-harness issues were corrected and their logs and source variants retained. The final strengthened experiment passed. No production rescue changes were necessary. The optional acceptance executable does not emit new retained binary fixture triples; the frozen corpus remains 237. The Windows harness requires this executable's pass marker in addition to the frozen native tests.

## 4. Memory instrumentation and Unity build API

The disposable Unity editor harness now calls `PlayerSettings.SetScriptingBackend(NamedBuildTarget.Standalone, ...)` instead of the obsolete BuildTargetGroup overload. Shipping managed engine bindings and runtime wrapper files are unchanged.

The revised player directly calls Win32 `GetCurrentProcess` and `K32GetProcessMemoryInfo` with a sequential `PROCESS_MEMORY_COUNTERS_EX` mirror (two DWORDs, nine SIZE_Ts; x64 size 80 and PrivateUsage offset 72 checked at runtime). It requires positive private and resident memory samples, after GC and after ten warm-up paired checkpoint cycles, at cycles 10, 20, ..., 100 and after the continuous run (cycle 101). It checks that the peak sampled private bytes do not exceed the warm baseline by more than **64 MiB**, an engineering-selected short smoke acceptance ceiling, and logs all eleven samples, baseline, peak, final and growth. PowerShell independently checks the count, order, positive readings and growth limit; the memory pass marker and proof marker must be present. Both qualified and staged DLL hashes are now recorded in the aggregate state. Missing/invalid memory evidence fails closed; native-only mode leaves Unity and memory NOT_RUN.

The independent Python memory evidence parser was exercised on one synthetic valid sample set, five invalid cases (missing, zero, misordered, excessive growth, inconsistent summary), and the historical zero-reading log. These are parser tests, not Windows memory observations. The new C# and PowerShell code has not been compiled/executed here: Windows and Unity qualification must be rerun. Even a successful short smoke ceiling does not prove long-duration leak freedom or full-scale performance.

## 5. Fresh current-release Linux qualification

GCC 14.2.0, CMake 3.31.6, Ninja 1.12.1, Release `-O1 -DNDEBUG`. `FE_PLATFORM_QUALIFICATION=ON`. Library and probe built successfully; both complete-prefix and indexed-prefix executable targets freshly compiled and all 12 selected CTest entries passed. The 51 ABI-linked regression executables were freshly compiled and all 51 tests passed. Total **63/63 distinct registered tests**, plus the independent foundation acceptance test. The other 244 registered cases were not rerun on this candidate; prior v3d.71 Linux and supplied v3d.72a Windows complete-suite evidence is retained, not reclassified as current execution. The fresh native public consumer passed all 213 exports, 20,000 paired ticks, 10,000 continuous ticks, and all 237 retained replay/checkpoint/ownership checks. The first consumer run exited 135 (bus error) after three fixtures; the separate full retry completed with exit 0 and all 237 fixtures including the previously interrupted family. Cause not established; do not conceal the initial failure. Native/managed source audit passed 213 signatures, 39 records, 274 fields. Export list and CTest inventory exactly match baseline. Public C ABI header and shipping Unity scripts unchanged. No new production features or save/journal changes.

## 6. Closure status and residual risks

The combined foundation-dependent recovery criterion is now locally validated. The historical Windows and Unity gates are supported by actual logs. This candidate has a minor production source change and a modified platform harness, so current Windows compilation, all 307 Windows tests, new foundation acceptance, 237 native and managed replays, positive memory samples and DLL identity evidence remain required. Prior platform logs do not prove those new checks. Structural/thermal mode incompatibility remains an explicitly unsupported combined mode; proposal is to defer integrated structural–thermal coupling to a subsequent engineering family, **subject to explicit acceptance**. No deferral is treated as approved. General starvation freedom, persistent alternative-prefix frontiers, asynchronous geological provenance, IL2CPP, long-duration leak freedom and graphical performance remain outside demonstrated coverage. The fixed 3d release boundary can close once remaining required qualification and scope decisions are satisfied; no further feature expansion is recommended.

## 7. Reproduction and Windows handoff

From archive root, run on Linux:

```sh
cmake -S . -B build-373 -G Ninja -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG' -DFE_PLATFORM_QUALIFICATION=ON
cmake --build build-373 --target FortressEngine fortress_platform_probe structural_complete_prefix_tests structural_indexed_prefix_tests fortress_foundation_acceptance -j2
ctest --test-dir build-373 -R '^structural_(complete_prefix|indexed_prefix)_' --output-on-failure
cmake --build build-373 --target $(cat validation/stage362-abi-targets.txt) -j3
ctest --test-dir build-373 -R "$(cat validation/stage357-abi-linked.regex)" --output-on-failure
./build-373/fortress_platform_probe --fixtures validation
./build-373/fortress_foundation_acceptance
python3 validation/platform/audit_bindings.py
python3 validation/stage373/audit-windows-evidence.py validation/stage373/windows-72a
python3 validation/stage373/test-memory-evidence.py
```

On Windows extract to a clean directory, then run in 64-bit PowerShell (actual Editor path from supplied logs):

```powershell
.\Qualify-WindowsUnity.ps1 -UnityEditor 'E:\Unity 6000.6.10f1\Editor\Unity.exe' -Jobs 2
```

Return `qualification-status.json`, `native-ctest.xml`, `foundation-acceptance.log`, `native-consumer.log`, `unity-build.log`, `unity-runtime.log`, `unity-build-pass.txt`, `unity-runtime-pass.txt`. Both DLL hashes should be equal and positive memory samples plus `WINDOWS_MEMORY_SMOKE_PASS` are required. No native-only pass may be treated as Unity qualification. `validation/stage373/release-gates.json` is the machine-readable current release status; `windows-evidence.json` is explicitly prior-release log evidence.
