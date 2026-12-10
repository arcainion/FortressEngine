# v5.5 — Autonomous stacked structural load qualification candidate

Parent 32998dece65b5e436e54a4009b1602d190a1acd7. Stage513 v5.4 run 48498802719 both compilers passed all six modes, including prepared shared footing and maximum-world source/retry/checkpoint checks. Maximum 4,194,304-cell query: Clang 328.806 ms, MSVC 116.222 ms, dense output 167772160 bytes, geological FIFO reservation 8389632 bytes. 20/21 parent workflows passed at observation; Stage496 full Windows still pending. Different runner timings are not a compiler comparison.

Production: replace full coordinate conversion in geological BFS with exact ordered upward and in-plane neighbours, skip lateral coordinate calculation in vertical-only mode. Reverse propagation uses the same boundary-safe lateral enumeration. Add internal, read-only constructed overload selector: greatest absolute capacity excess first, lowest canonical tile ID ties; skip unsupported/blocked/natural cells. It neither mutates authority nor schedules collapse. No public ABI, journal or persistence change.

Stage514 generates a test-only translation unit containing the exact v5.3 query from pinned commit ecfe89402b40bb9ff6d029a21611eeecbedaee70. Compare all fields and timing over three interleaved pairs at 6,783, 524,288, and 4,194,304 cells; graph mode for first two and vertical-only at maximum. Public 8x8x8 candidate builds two real columns and two real decks at differing heights using four original kits, public primitive access stairs, and real tools on the lower deck. Excavation isolates a shared lateral footing; a subsequent edit must remove both left reactions while original deck kits survive and right reactions take the full weights. Check load selection is non-mutating, logistics audit, allocation-failure output/checkpoint invariance, exact pinned query differential and replay. No private terrain, worker, ownership, or feature mutations in public scenario. CI runs independently on Linux and MSVC; new tests not yet executed at publication. No performance or new behavior acceptance claim before receipts.

Next: reconcile Stage514 and cumulative receipts; if public stacked scenario fails, diagnose without weakening physical checks. Add opt-in overload failure transaction only after policy, safety, ownership and rollback semantics are explicitly qualified.

## Observed Stage514 and Stage513 acceptance

Exact production commit c6ea8b288e672d8dc82299776d1d98bc319e8456; engine blob 3592bb3782b4322d4d758389f4cd533cab940b0b and structural load header blob 81b9a4e8d0947fc3a6df356839ba8703cd718aeb. Stage514 run 48502620283 completed success: Clang job 149000423636 and MSVC job 149000423231. Both public and paired modes exited successfully on both platforms. Stage513 run 48502620201 also completed success; production shared library and prior generalized-load gates passed on Clang, direct-source executable and six modes passed on MSVC.

Both compilers: left/right columns UID 1/2 at ticks 37/77; lower/upper decks UID 3/4 at ticks 129/170. Public shared footing lower/upper left reactions 39/7, shared total 82, lower deck overload excess 17. Both left reactions lost after one public common-footing excavation, right reactions equal whole deck inputs, original deck UIDs retained; exact pinned-reference equivalence, physical resource conservation, audit, checkpoint and replay passed. Five injected query allocation failures before and five after the edit per platform retained output and checkpoint invariance. No overload failure was executed; selection is read-only.

Three interleaved same-runner pairs, median milliseconds (v5.3 -> v5.5):

| Cells | Graph | Clang | MSVC |
|---:|---:|---:|---:|
| 6783 | 1 | 0.481168 -> 0.262017 | 0.2365 -> 0.1656 |
| 524288 | 1 | 39.4107 -> 21.1722 | 15.5601 -> 11.4708 |
| 4194304 | 0 | 350.018 -> 220.106 | 129.883 -> 80.0401 |

All pairs exact snapshot equality and checkpoint invariant. Maximum-world latency reduction 37.1% Clang, 38.4% MSVC relative to v5.3 on the corresponding runner. Scope: generated terrain, maximum vertical-only, three pairs; no same-process peak memory measurement or maximum graph-mode benchmark yet. Not a cross-compiler comparison.

At evidence snapshot 6/22 v5.5 workflows successful, 2 running, 14 queued; Stage496 48502620155 queued. v5.4 20/21 succeeded, Stage496 48498802586 in progress. Targeted and prior structural-load compatibility validated; full cumulative and licensed Unity on new commit not claimed. Local git network resolution unavailable; compilation/execution evidence comes from Actions. This report-only follow-up preserves the exact qualified production source. Next v5.6: design and implement explicit opt-in, revalidated single-candidate overload destruction transaction (no default behavior change), preserve original kits, worker/resource ownership and canonical rollback; prove deterministic failure ordering, hazard cascades, checkpoint/journal replay and allocation-fault atomicity before widening scope.
