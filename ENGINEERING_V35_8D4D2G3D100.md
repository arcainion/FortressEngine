# FortressEngine v0.35.8d.4d.2g.3d.100 — allocation-failure regression portability

Status: `CLOSURE_WINDOWS_REGRESSION_PORTABILITY_FIX_LINUX_VALIDATED_WINDOWS_RETRY_REQUIRED`; series OPEN.

User reported CTest case 368 `structural_closure_disaster_evac_atomicity_tests` failed in Windows v3d.99 qualification, exit 8, run `20261206-140527-830-234febd2`. The exact failed assertion and complete Windows evidence bundle were not provided. Source inspection found exact `rejected==2` and `rebuild==2` assertions. MSVC STL tree node/sentinel allocation counts can differ from libstdc++; this is a probable cause, not a confirmed diagnosis of the Windows failure.

## Changes
Only `evacuation_atomicity387()` and its leading comments changed in the frozen source/test inputs. The sweep visits every allocation failure position until a successful non-injected call, with a fail-closed limit of 64 attempts for each operation and at least two actual rejections. It requires the injection and exception to agree, unchanged authoritative checkpoint/derived occupancy/counters on rejection, successful same-world retry, correct destination occupancy and counter, checkpoint restoration, and identical committed checkpoint across fault and nonfault trials. Rebuild intentionally starts with a stale derived index and checks restoration after the rebuild, not before. This is a narrow single-worker no-active-task regression; whole-tick atomicity is not established. No production engine, ABI, persistence format, fixture, or registered test name changed.

## Executed qualification
- GCC 14 Release `-O1 -DNDEBUG`, build `structural_closure_disaster_tests`: exit 0.
- CTest eight cases in that executable group: 8/8, exit 0, including corrected case 368. GCC observed 2 evacuation and 2 occupancy rebuild rejections, all with successful same-world retry. Whole collapse 57 allocation rejections passed. Original shared safe arrival 1000/1000 at tick 26.
- Previous verified 390-case evidence is retained as historical evidence; the eight group results are superseded by fresh results. Remaining 382 cases retained on the basis of the exact test-only function delta and unchanged production code, not newly executed. The other qualification executable includes the changed source but does not invoke the modified function; not rebuilt here. The 296 replay passes and maximum-world performance/memory profile are retained, not rerun.
- Updated frozen verifier: 1112 inputs, exactly one changed, 390 total cases (8 fresh + 382 retained). Platform auditor 14/14 synthetic self-tests. No MSVC or Unity execution here. Prior Windows failure remains open.

## Windows retry
Extract the complete archive to a NEW folder, rather than modifying the old frozen checkout. For a fast targeted retry, run from the new source root in PowerShell:

```powershell
cmake -S . -B build-portability -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON "-DCMAKE_CXX_FLAGS_RELEASE=/O1 /DNDEBUG"
cmake --build build-portability --config Release --target structural_closure_disaster_tests --parallel 2
ctest --test-dir build-portability -C Release -R "^structural_closure_disaster_evac_atomicity_tests$" --output-on-failure -V
```

If it passes, run `./Qualify-WindowsUnity.ps1 -Jobs 2 -TestJobs 1` (supply `-UnityEditor` if required). Full runner still requires all 390 named tests, ABI/replay, foundation recovery and actual Unity player build/runtime. Return `platform-evidence.zip` whether it passes or fails. If targeted retry fails, send verbose test output and the prior Windows bundle if available. Do not use the old runner with patched source: its old manifest intentionally rejects it. The v3d.100 auditor is `python3 validation/stage400/audit-platform-evidence.py platform-evidence.zip`; the v3d.97 auditor remains historical. No prior Windows passes are automatically imported.

Scoped memory acceptance remains a release-owner decision. Formal 3d closure remains blocked pending actual platform results and memory disposition. Next target: Windows retry and platform acceptance, not new gameplay functionality.
