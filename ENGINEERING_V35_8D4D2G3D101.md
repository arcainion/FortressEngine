# v0.35.8d.4d.2g.3d.101 — Evacuation allocation consistency repair

Windows v3d.100 case 368 failed at line 53 after allocation positions 0–4. The compound assertion detects a checkpoint, occupancy or escape-count difference. The raw evidence bundle is not supplied; the exact changed component and allocation stack remain unknown.

Source inspection identifies the redundant `routes[i]={}` after the occupancy cleanup handler as a potential throwing operation on MSVC (empty map sentinel construction). The fix introduces allocation-free `Route::reset()` using existing containers, applies it in the four cancellation helpers, and removes the redundant reset after the handler. It preserves route metadata and logical contents on successful cancellation. Clearing vectors retains capacity; memory and latency profiles need fresh qualification. This is not a claim of standalone atomicity of every active-task cancellation: other cancellation allocations remain within the existing coupled-phase rollback boundary where applicable.

Fresh GCC Release `-O1 -DNDEBUG`: production shared library built, 8/8 closure tests and 8/8 linked tests passed. The populated route-reset test asserts no allocation even with failure armed at the first allocation. Rejected evacuation operations preserve checkpoint, occupancy, counter and position; same-world retries pass. Whole-collapse sweep: 57 rejections and zero mismatches. Native consumer: 231 exports, 100 checkpoint cycles and 30,000 simulated ticks passed. Full retained fixture replay not run. 14/14 synthetic platform auditor cases passed; no Windows/Unity qualification claimed.

Production source changed, so previous 390/390 and 296/296 passes are historical. Current native evidence: 16/390 fresh passes; 374 not run. ABI 1, feature 173, checkpoint 123 and journal 155 unchanged. Reverify via `python3 validation/stage401/verify-frozen-evidence.py`. Comprehensive Linux runner: `python3 validation/stage401/qualify-batches-linux.py --jobs 2`.

Windows targeted retest (new clean extraction):

```powershell
cmake -S . -B build-portability -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON "-DCMAKE_CXX_FLAGS_RELEASE=/O1 /DNDEBUG"
cmake --build build-portability --config Release --target structural_closure_disaster_tests --parallel 2
ctest --test-dir build-portability -C Release -R "^structural_closure_disaster_evac_atomicity_tests$" --output-on-failure -V
```

If successful, run `./Qualify-WindowsUnity.ps1 -UnityEditor "C:\Path\To\Unity.exe" -Jobs 2 -TestJobs 1`. Return the platform evidence ZIP even on failure. Platform qualification and full Linux regression/replay qualification must be completed before closure; no new gameplay scope.
