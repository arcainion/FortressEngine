# v4.59 — Frozen restricted-optimization Linux qualification candidate

Production simulation source, feature 221, ABI 1, envelope 170, journal 205 and all 284 exports unchanged. The standard Clang -O1 build was interrupted; a separate build succeeded with `-O1 -DNDEBUG -w -fno-inline-functions -fno-vectorize -fno-slp-vectorize`. This is an alternate optimized configuration, not the previous standard O1 configuration. The exact ELF and SHA-256 are retained under `validation/stage464/linux-x86_64/` and `build-identity.json`. It is a Linux qualification candidate, not a Windows DLL or formally accepted release binary.

## Fresh evidence

- Baseline CRC and 1,577 input hashes pass. Same production source and public headers/bindings.
- 27 rebuilt linked targets; all 69 selected CTest-registered cases pass via independent subprocesses (not a full CTest run). 520 registered native cases not executed against this candidate. These 69 were already covered historically; no newly outstanding native cases closed.
- 150 previously outstanding replay fixtures pass with exact marker and clean child exit. First 70 exit 0; next 54 recorded before outer interruption; remaining 26 independently retried with exit 0. 283 fresh replay passes remain outstanding. Full-queue isolated retry interrupted with no new result.
- ABI consumer passes all 284 exports, 100 checkpoint cycles, 20,000 paired and 10,000 continuous ticks.
- Optimized bridge atomicity test build interrupted; no result for the remaining direct tests. First linked-target selector yielded an empty list, and its build invocation failed; corrected linked target selection passed.
- No production behaviour changes, new conflict fixture, maximum-world canonical or active-project transaction, Windows or licensed Unity execution. No formal series closure.

## Reproduction / continuation

Keep using the exact frozen Linux ELF to avoid resetting replay coverage due to binary changes. Verify its SHA-256 from `freeze-manifest.json` before and after every batch. From repository root:

```bash
sha256sum validation/stage464/linux-x86_64/libFortressEngine.so
python validation/stage464/replay-batch.py validation/stage464/linux-x86_64/libFortressEngine.so validation/stage464/replay-outstanding-paths.txt --timeout 900 --jobs 2
```

Use `replay-final-receipt.txt` for the long full-queue fixture in isolation. The runner requires exact PASS and zero child exit. A locally recompiled binary requires separate qualification. Native direct-include tests must be independently compiled and executed; the linked test results cannot replace them. Windows/MSVC and licensed Unity evidence remain mandatory unless explicitly scoped by release owner. Existing `Qualify-WindowsUnity.ps1` pins updated for this candidate.

## Next target v4.60

Complete outstanding direct bridge atomicity and native regression cases on a suitable optimized build, continue the remaining 283 replay fixtures on the frozen ELF, obtain clean full-queue receipt, complete or explicitly scope maximum-world canonical and live-project rollback and mutual-conflict liveness, and execute Windows/Unity platform qualification. Do not add unrelated gameplay features. Formal closure requires the remaining evidence or explicit release-owner acceptance of defined limitations.
