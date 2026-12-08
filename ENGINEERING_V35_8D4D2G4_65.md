# v0.35.8d.4d.2g.4.65 — Scaled concurrent-project rollback and native convergence

Qualification-focused increment; no production C++, public ABI, managed binding, checkpoint envelope or journal format change. The v4.59 frozen Linux ELF remains byte-identical and retains 433/433 clean independent replay receipts. The registered inventory remains 589 tests. Stage470 adds 41 distinct clean registered direct test receipts (309/589 cumulative). The new scoped probes are not registered cases.

## Method and limits

`scaled-active-project.cpp` and `scaled-secondary-project.cpp` restore the retained 768-cell topology-control fixture and step to the recorded dual-active state at tick 525. They build a fresh world with the same local recovery terrain, coordinate-map the original material and construction identities, natural stair pairs, bridge plan/ownership, workshop and stockpile records, and lifecycle history. Prepared surrounding rock isolates the region horizontally; other workers are positioned on the independent exterior surface. This is a test-only prepared geometry, not a production world resizing capability or a fully autonomous populated-world run. Neither active route record is copied. Production `terrain_access_step` performs admission for each worker using the controlled scheduling ticks; the selected slot is advanced under controlled worker calls until commit-ready. The secondary probe starts from the earlier source state and services the peer if required. It requires the exact selected slot and kit 4 or kit 5, distinct workers and disjoint footprints, live route and peer safety preflight, and valid global stair capacity before the commit. Full canonical input save/load/save, original ownership audit, successful physical mutation control, a sampled last allocation failure, full rollback byte comparison and same-world successful retry/control byte comparison are required. The peer-project record must be unchanged. The mutation is scoped to the production commit component, not the complete simulation tick. The measured allocation bytes are requested scalar new/new[] bytes, not whole process RSS. One sampled rejection per slot/scale is not an exhaustive sweep.

Initial prepared geometry failed canonical load due to missing lifecycle history. A diagnostic-only instrumented require trace isolated this; the final executables use the unchanged production source and include the remapped original history. A worker-2-first attempt allocated the primary slot and is not counted as secondary evidence; the later re-admission from tick 527 failed to admit the second project. The final secondary benchmark starts from tick 525, requires actual secondary slot and original kit identity, and does not count the earlier attempts. Logs are retained. The background workers are co-located in the exterior benchmark area and do not perform a full autonomous simulation tick during the scoped transaction.

## Scaled execution results — six clean receipts

| Cells | Workers | Slot | Original kit | Allocation calls | Injected rejection | Peak requested bytes | Carve ms | Checkpoint bytes |
|---:|---:|---|---:|---:|---:|---:|---:|---:|
| 12288 | 10 | Primary | 4 | 204 | 203 | 2025952 | 0.153862 | 459248 |
| 12288 | 10 | Secondary | 5 | 207 | 206 | 2026080 | 0.116546 | 459248 |
| 524288 | 100 | Primary | 4 | 325 | 324 | 4813972 | 0.413154 | 19414768 |
| 524288 | 100 | Secondary | 5 | 328 | 327 | 4814100 | 0.280344 | 19414768 |
| 4194304 | 1000 | Primary | 4 | 731 | 730 | 23773028 | 1.29411 | 155320560 |
| 4194304 | 1000 | Secondary | 5 | 735 | 734 | 23773212 | 1.19008 | 155320560 |

All six validated canonical input roundtrip, exact rollback bytes, peer-project preservation, authoritative logistics audit and complete retry/control checkpoint equality. Max tests ran serially. The scoped sampled maximum-world active-project gate passes at both slots; autonomous max-world reconstruction, exhaustive rejection positions and whole-tick atomicity remain unqualified.

## New registered suites

Natural access recovery 5/5; multi-stage downward 6/6; saturated horizontal 4/4; pinned goal 2/2; general structural access 4/4; persistent access 5/5; dynamic access 7/7; structural access safety 7/7; maximum-world scan profile 1/1. All completed with clean exits. The latter measured 3 scan phases: optimized mean 0.495 ms, full-copy mean 10.858 ms, peak process RSS 2301316 KiB, identical canonical checkpoints, 120.540906 s elapsed. This is scan-only, not structural landing rollback or a full tick.

## Outstanding

280 registered cases remain. Full registered maximum-world structural rollback and repeated maximum-world landing profile remain open. Mutual topology deadlock has not been reproduced and the fail-closed guard remains unchanged. Unrestricted standard -O1 and Windows/MSVC and licensed Unity acceptance have not been freshly qualified. Preserve source and frozen ELF unless a demonstrated defect requires modification. No formal series closure.

## Reproduction

From repository root, use the hash-identified executables (Linux x86-64):

```
./validation/stage470/linux-x86_64/scaled_active_project validation/stage456/fixtures/topology_control.expected 128 0
./validation/stage470/linux-x86_64/scaled_secondary_project validation/stage456/fixtures/topology_control.expected 128 1
```

For maximum world use 256 instead of 128; for intermediate use 32. Allow sufficient runtime for five full serializations/restoration. Run maximum-world probes serially due to memory requirements. See `validation/stage470/receipt-summary.json`, `probe-receipts.json`, and individual logs. The updated PowerShell script and synthetic auditor require all 589 registered native cases and 433 replays for Windows platform acceptance.
