# v5.23 — Source aggregation and early exact fallback

Parent 70993fdc453bbab3d7c32f972dfc9567d19bc761. All 39 reported parent push workflows successful. Stage531 run 48756671471, MSVC job 149885769335 and Clang job 149885769865: all five modes each passed. Maximum independent roots, original kits, unrelated wall and 13-command replay passed; concurrent projects and rescue passed separately.

Paired maximum-world medians (ms, forced sparse / forced dense / adaptive):
| Resources | Clang | MSVC |
|---:|---|---|
| 256 | 60.5997 / 475.058 / 60.4113 | 13.9489 / 174.818 / 13.7644 |
| 4096 | 205.019 / 478.378 / 204.823 | 44.3828 / 177.707 / 42.7745 |
| 8192 | 371.722 / 480.472 / 372.36 | 77.9395 / 165.311 / 78.1681 |
| 16384 | 712.57 / 475.614 / 476.868 | 148.975 / 165.694 / 166.59 |

Retain the deterministic source cutoff and independent page/scratch caps: paired evidence disagrees on the crossover, and no portable timing SLA is justified. Production now aggregates duplicate live source records in place on large-source admissions, rejects impossible preflight coverage using unique tile count, and performs source-policy stop before copying or charging the paged cache generation. Source buffer charge still precedes allocation. Exact dense fallback, immutable publication, ABI, persistence and journal semantics unchanged. Sparse path does not use wall-clock input.

Stage532 prepared maximum-world stacked 32768-record fixture (128 old/new sites), immediately adjacent source cutoff workloads (10922/10923 moved records), direct published generation comparison against dense including all cells, spans, ledger and candidate counts, disabled-preflight comparison and unchanged reuse. Actual concurrent projects, rescue and policy rollback retained. Prepared source fixtures are not authoritative gameplay ownership tests. New compile/test results pending. Local Git network DNS blocked; CI required. No licensed Unity evidence for changed v5 source.

Next: recover Stage532 and all cumulative CI; qualify integrated independent autonomous reconstruction and overlapping rescue jobs from actual failures, then refine spatial work prediction from broader paired measurements and establish formal closure criteria. Do not claim simultaneous recovery from separate fixtures.
