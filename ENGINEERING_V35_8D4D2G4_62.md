# v0.35.8d.4d.2g.4.62 — Native convergence and maximum-world checkpoint phase qualification

Qualification-only continuation from v4.61. Exact frozen v4.59 ELF and production sources unchanged. Verified 1582 baseline inputs; 1582 updated frozen inputs.

## New executable qualification

| Suite | Registered | Clean passes |
|---|---:|---:|
| Structural closure disaster | 8 | 8 |
| Structural closure integrated | 1 | 1 |
| Structural closure qualification | 16 | 10 |
| Geological recovery | 6 | 6 |
| Concurrent disaster recovery | 7 | 7 |
| Total | 38 | 32 |

107 linked + 73 previous direct + 32 new direct = **212/589** unique registered cases. 377 unqualified; no reported assertion failure. One 90-second child timeout, five missing receipts. Direct executable identities and all individual receipts retained. Historical 433/433 replay clean receipts apply to the identical frozen library; no fresh full replay run.

## Maximum-world checkpoint phase probe

The public API probe uses the same coupled structural-thermal activation sequence as the existing terrain commit profile, but no internal worker relocation, active bridge project or injected failure. Prepared two local excavations, saved, destroyed the original, loaded, resaved, compared exact bytes, audited logistics. Both 524288-cell/100-worker and 4194304-cell/1000-worker runs returned 0.

| Phase | Medium ms | Maximum ms |
|---|---:|---:|
| Save sizing | 0.015361 | 0.018301 |
| First save | 2571.96 | 27020.2 |
| Load | 2517.06 | 18062.1 |
| Resave | 2211.55 | 31349.8 |
| Compare | 3.93228 | 32.6638 |
| Checkpoint bytes | 19412860 | 155318652 |

The maximum roundtrip spends 76.432 seconds in the three save/load/save calls alone. Source inspection shows nested serialization wrappers, repeated whole-buffer checksum and copying, and byte-at-a-time Writer::u; these are candidate costs, not independently profiled hotspots. Repeated full-world serialization plausibly explains the long earlier probes. Timings are single observations under concurrent qualification load, not an isolated performance benchmark. No production optimization was applied; it would require a new binary identity and regression qualification.

## Open gates and interruptions

Maximum-world roundtrip PASS does not imply canonical terrain rollback. Structural maximum rollback case timed out at 90 s; the longer existing terrain commit probe (450 s configured) was explicitly terminated after ~142 s at the turn boundary (exit 143), without a completed result. Structural scan atomicity partial stage 1/2 logs are not counted; the runner was explicitly interrupted (exit 143). Full active-project maximum-world transactions, mutual topology liveness, remaining native cases, standard O1, Windows/MSVC and licensed Unity remain open. No formal closure.

## Next v4.63

Continue the 377 outstanding native cases, especially interrupted closure scans, dense/chunk rollback, direct integrated recovery, then qualify scoped maximum-world rollback using a longer isolated allowance. Consider separately profiling nested checkpoint encoding/checksum/copy costs; do not alter the frozen production candidate without a reproduced defect or a separately qualified optimization. Establish active-project resource and mutual-conflict acceptance and Windows/Unity evidence before closure.
