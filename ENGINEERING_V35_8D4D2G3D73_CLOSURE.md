# FortressEngine v0.35.8d.4d.2g.3d.73 — Aggregate platform acceptance update

**Current status: WINDOWS_UNITY_PLATFORM_PASS / SCOPE_DECISION_PENDING.** On 5 December 2026 the supplied qualification-status.json reported all seven platform gates PASS, failure=null, feature 157, ABI 1, and run 20261205-135242-774-0d596e57. The independent strict evidence audit exited 0 against the complete retained log set, exact CTest and replay inventories and recorded matching native/player SHA-256 hashes. Recorded hash: A7AB033014C868D3975E8DE33E927BF6F6C45B4FC0F229DD7E40F772A14F10B2. The DLL binaries themselves were not supplied or independently hashed. No fresh native or Unity execution or production changes occurred in this evidence-only increment.

The aggregate status and recorded DLL identity gate is satisfied. The sole remaining formal closure decision is whether to defer unsupported populated structural/thermal coupling; explicit approval has not been supplied. Existing activation restrictions remain unchanged. The next substantial development family remains v0.35.8d.4d.2g.4 generalized multi-cell physical bridges after closure. Prior status sections below are historical. Earlier bus error, warnings, broader memory/performance limitations remain documented.

Evidence: validation/stage373-closure/windows-73/qualification-status.json, windows-evidence.json, release-gates.json and aggregate-strict-gate.log in validation/stage373-closure. Prior audit and status JSON are retained with pre-aggregate prefixes.

---

# FortressEngine v0.35.8d.4d.2g.3d.73 — platform-qualified closure package

**Classification: PLATFORM_EXECUTION_VALIDATED / CLOSURE_PENDING.** This package consolidates the current v3d.73 Windows evidence without changing the qualified production source or silently waiving an outstanding acceptance gate. It is not a new engine feature release or an unconditional final series closure.

## 1. Immutable baseline and evidence provenance

Baseline: `FortressEngine-0.35.8d.4d.2g.3d.73.zip`, SHA-256 `b80ffe7aff33fdea83247c923ee148762536170c9e165e60c7cc429d4fb8924c`, 3,438 entries, ZIP CRC check passed. The current Windows run is `20261205-135242-774-0d596e57` (5 December 2026, Brisbane local time). All twelve user-supplied files are copied byte-for-byte to `validation/stage373-closure/windows-73/` under normalized harness filenames. Original upload names are mapped in `uploaded-filenames.json`. Each original log's SHA-256 is recorded in `windows-evidence.json`. The original v3d.73 local report, original release-gates JSON and v3d.72a platform evidence remain intact as historical records.

This increment does not recompile or execute native or Unity code; it independently audits the actual supplied platform logs against the unchanged archived source inventory and prior executable evidence. The supplied text logs support execution results but are not independently authenticated build artifacts. No source, tests, CMake, shipping C# or platform qualification harness was changed. Native feature 157, ABI 1, 213 exports, save envelope 112, journal command 143, and frozen 307 CTest cases remain unchanged.

## 2. Current platform gates

| Gate | Current v3d.73 evidence |
|---|---|
| Windows MSVC build | PASS from logs; zero compiler/linker errors, 188 distinct executable output targets plus FortressEngine.dll |
| Native preflight | DLL and public consumer linked; six portability targets linked |
| Native CTest | 307/307, exact names match v3d.71 and v3d.73 archived registers, 356.84 s elapsed, 647.00 s summed |
| Native ABI | 213 exports; feature 157, ABI 1 x64 |
| Native replay | 237/237, exact unique archived fixture paths |
| Foundation-dependent rescue | PASS: bank 133, bridge 178, recovery 193, victim 3550, disabled victim 3500, 5 retained UIDs, 2 checkpoints, 2 replays |
| Unity project/build | Unity 6000.6.10f1 Windows x64 Mono; project creation and player build return code 0 |
| Unity managed runtime | PASS: 39 layouts, 274 fields, tick-20 lifecycle, guard snapshot, route/history, 237/237 exact unique archived fixture paths |
| Native and managed continuation | Each passed 20,000 paired and 10,000 continuous ticks |
| Windows memory smoke | PASS: 11 positive and correctly ordered samples, recomputed growth 2,793,472 bytes versus 67,108,864-byte ceiling |
| Runtime proof file | `UNITY_WINDOWS_PLAYER_PASS` and all nine key/value fields verified |
| Aggregate qualification status | NOT_SUPPLIED; cannot independently verify final script status |
| DLL identity | NOT_INDEPENDENTLY_VERIFIED; neither aggregate recorded hashes nor both binary files supplied |
| Structural-thermal coupling | UNSUPPORTED; proposed deferral not explicitly approved |

Historical full Linux suite: v3d.71 307/307; current v3d.73 local 63/63, foundation acceptance and 237 retained replays on successful retry, with initial bus-error exit 135 retained and unexplained. Do not report a fresh 307-test Linux rerun for this candidate. Exact Windows fixture path inventory equals both the actual archived initial fixtures and the managed inventory. 237 fixture triples across three execution environments, not 711 distinct scenarios.

## 3. Measured memory acceptance

Baseline private bytes 208,224,256; peak sampled 211,017,728; final 208,293,888. Growth 2,793,472 bytes (2.664 MiB, 4.16% of limit); final retained delta 69,632 bytes (68 KiB). All working set readings positive. The new Win32 memory instrumentation is validated in actual Unity execution, with no progressive increase across cycles 30–100 in this test. This short smoke test does not establish leak freedom, large-world memory limits, or graphical performance.

## 4. Remaining warnings and known limitations

35 primary warning occurrences across native preflight, portability preflight and full build: C4458 13, C4456 7, C4267 11, C4244 3, C4389 1. No compiler/linker errors. The previous access_alternative narrowing diagnostic is absent, but other AccessOrdinal narrowing sites at 2175 and 2191 and queue pair initialization at 2187 remain. Audit numeric ranges before modifying these sites; do not indiscriminately suppress warnings. The previous CS0618 Unity API warning is absent from the supplied build log. Licensing signature and token warnings did not prevent this run's project creation or player compilation. No evidence of an actual runtime defect in the latest logs.

The structural–thermal populated modes remain mutually exclusive. Separate thermal and structural regression success cannot validate their combined behavior. Deferral to a later milestone is recommended, not assumed approved. Existing limits include generalized starvation freedom, persistent alternative-prefix frontiers, asynchronous geological provenance, long-duration leak qualification, IL2CPP and graphical performance. These remain documented, not silently qualified. The earlier v3d.73 local consumer bus error was nonreproduced on retry and remains unexplained.

## 5. Independent audit and acceptance tooling

From the archive root:

```sh
python validation/stage373-closure/audit-release.py validation/stage373-closure/windows-73
python validation/stage373-closure/test-audit-release.py
```

The audit matched all twelve actual logs, recomputed the memory samples, and compared exact fixture and CTest inventories with the archived files. Ten negative mutation cases rejected bad evidence (run mismatch, compiler error, wrong test name, duplicate fixture, shifted foundation milestone, zero memory reading, failing runtime proof, unequal recorded hashes, unequal actual file hashes, failing aggregate gate). Positive synthetic aggregate and binary-match cases were also exercised. Synthetic evidence was temporary and is not included as real platform evidence. The strict audit intentionally exits 2 without aggregate JSON. `audit-tests.log` and `strict-gate.log` retain the results.

When the genuine aggregate JSON is available, run:

```sh
python validation/stage373-closure/audit-release.py validation/stage373-closure/windows-73 --status qualification-status.json --require-aggregate
```

The audit requires the matching run, feature, ABI, version, all seven PASS gate fields, final `WINDOWS_UNITY_PLATFORM_PASS` status and two equal valid SHA-256 strings. This validates the recorded hash equality, not independently read binary bytes. For direct binary identity verification, additionally pass `--native-dll path/to/native/FortressEngine.dll --player-dll path/to/player/FortressEngine.dll`. Both supplied files must match each other and, if present, the aggregate hash. This does not authenticate the compiler or the origin of the logs.

## 6. Collect missing evidence without rebuilding

On the original Windows host, from the same source directory (adjust if moved):

```powershell
$run = Join-Path $PWD 'qualification-win\20261205-135242-774-0d596e57'
Get-Content -LiteralPath (Join-Path $run 'qualification-status.json')
Get-FileHash -Algorithm SHA256 -LiteralPath (Join-Path $run 'native-build\Release\FortressEngine.dll')
Get-ChildItem -LiteralPath (Join-Path $run 'Player') -Filter FortressEngine.dll -Recurse -File | Get-FileHash -Algorithm SHA256
```

Return the actual `qualification-status.json` and hash output. Prefer also retaining the original `native-ctest.xml`, `unity-build-pass.txt`, and both DLLs if direct independent hashing is desired. No rebuild is necessary if this run directory and proof files still exist. A runtime proof alone cannot establish the final PowerShell aggregate status.

## 7. Closure decision and successor

All planned functional and platform execution gates are validated by supplied evidence. The final documentation package is assembled, but unconditional closure is still blocked by missing aggregate/DLL evidence and an explicit structural–thermal scope decision. Do not fabricate a status JSON, mark unexecuted checks passed, or silently approve a scope change. Once genuine aggregate evidence is verified and the thermal scope decision explicitly accepted, promote this unchanged feature-157 baseline to the final 3d-series release. The recommended next substantial production milestone is v0.35.8d.4d.2g.4 — generalized multi-cell physical bridges. No new features were implemented in this closure packaging increment.
