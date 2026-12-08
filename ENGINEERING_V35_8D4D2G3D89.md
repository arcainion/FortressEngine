# v0.35.8d.4d.2g.3d.89 — Qualification-first closure increment

Status: CLOSURE_QUALIFICATION_EXPANDED_WIDE_EGRESS_FAILED. Series OPEN. Production feature 172, ABI 1, envelope 122, journal command 154, 230 exports unchanged. Production source and retained library SHA-256 match v3d.88. No gameplay or production change. The full native build was attempted, then interrupted after 100/390 build steps. Existing verified direct-source binaries, verified historical dynamically linked consumers (resolved against current library), and freshly compiled objects linked into isolated executables were executed. See per-test command, return code and provenance in validation/stage389/test-results.json. 121/374 original tests passed (39 additional vs v3d.88), plus three new rollback profiles. One new broad evacuation regression failed; 253 of 378 registered cases were not run. The complete retained native consumer exited zero (295/295 replay paths, 230 exports, 30,000 simulation ticks and 100 checkpoint cycles).

## Structural rollback profiles

The test stages a trapped victim and wet/magma ceiling, advances one real tick, re-stages the victim and loads two canonical worlds. It runs actual protected structural phases and a private unchecked control; both land the terrain and bury the victim. Both final checkpoints are byte-identical, ownership/phase/energy audits pass and protected checkpoint restoration succeeds. The private unchecked function is only a test comparator, not an alternate public path. Early benchmark attempts failed the aggregate acceptance assertion before the positive-tick staging correction; their logs are retained. Times are direct phase means/maximums, not full ticks or isolated backup-only timings. Other compilation was concurrent. Process RSS is the high-water mark for both worlds, initialization and checkpoint work, not an isolated copy cost. No prescribed performance or memory SLA is established.

| Dimensions | Workers | Phases | Protected mean ms | Unchecked mean ms | Protected max ms | Process peak RSS KiB |
|---|---:|---:|---:|---:|---:|---:|
| 32x32x12 | 100 | 6 | 0.122 | 0.043 | 0.240 | 10148 |
| 64x64x16 | 500 | 33 | 0.253 | 0.081 | 1.019 | 43176 |
| 128x128x32 | 1000 | 262 | 3.452 | 0.202 | 30.372 | 294120 |

Maximum-config and fault injection at scale remain outstanding. Full df_step atomicity is not established.

## Mandatory new failing safety gate

64x64x12, 1000 workers staged inside a 60x60 heated region; external energy entered in ledger; canonical checkpoint precedes 128 full simulation ticks. Shared egress and fair egress enabled. Exhaustive test-only oracle shows 1000 feasible at tick zero (longest path 30) and 1000 remaining feasible at tick 128. All 1000 survive, none ever reaches a refuge, energy and budget assertions and deterministic restoration/replay pass. Original small retained scenario still passes. Repeated broad regression fails. The observed per-origin 1024-pop cap and discarded per-tick field are a likely cause, not a demonstrated complete diagnosis. No production change is made in this increment to preserve exact feature-172 qualification; the new failing regression is registered normally, not marked expected failure.

## Next corrective target v3d.90

Implement persistent or resumable deterministic shared thermal route discovery, with bounded total service, route invalidation on hazard/topology changes, explicit exhaustion versus proven infeasibility, and legacy replay compatibility. Qualify the unchanged 64x64 wide gate, larger search regions and retained narrow gate; then complete all remaining tests and platform qualification. Keep freeze deferred. Run `bash validation/stage389/qualification-linux.sh` for full fail-closed qualification, and `Qualify-WindowsUnity.ps1 -UnityEditor <licensed Unity.exe path>` on Windows. Linux cannot establish current MSVC or licensed Unity results. The Windows script will stop at a failed mandatory native gate. See release-gates.json and logs for exact limitations.
