# v0.35.8d.4d.2g.4.68 — sampled actual structural landing fault qualification and cross-platform CI

Cumulative base: `fe298fc267054f2480e00f122474af16b802cc8b` (v4.67). Qualification-only; no production C++, ABI, feature, checkpoint, journal or Unity changes. Baseline 363/589 registered Linux native cases, 226 outstanding; 433 historical exact frozen ELF replay receipts. All four v4.67 scaled full-tick cases passed.

New direct C++ probe prepares the existing coupled water/magma/heat occupied landing fixture, reaches the actual stage-4 landing boundary, verifies protected versus unchecked canonical equality and enumerates sampled allocation failures at first, second, quarter, midpoint, three-quarter and final measured scalar allocation. Each injected throw must leave the complete checkpoint and ledgers intact; retries on the same and canonically restored world must produce the same actual burial and checkpoint as a clean control. Three world scales up to 4,194,304 cells/1000 workers. This is scoped phase atomicity, not whole-tick rollback or exhaustive maximum-world injection.

CI selects 31 previously outstanding Linux native cases in three groups, verifies registration and disjointness from the preceding stage, compiles and runs them; independent Windows 2022 MSVC Release DLL plus linked thermal consumer and two structural direct tests. Licensed Unity is outside this workflow. Tests and CI outcomes remain NOT_RUN until clean evidence is retrieved.

Series closure remains open. Mutual topology conflict liveness not established; no speculative production changes.

## CI qualification evidence

Tested commit `916b26ee60d3b18b238b8c6f2a489e575123332f`, [run 48165351766](https://github.com/arcainion/FortressEngine/actions/runs/48165351766).

- Windows MSVC native consumer and structural tests: completed, success; 3 named tests PASS, MSVC Release DLL built and linked thermal consumer passed.
- Landing fault injection side 256: in_progress, no final conclusion.
- Linux native basalt: completed, success; 9 named tests PASS.
- Landing fault injection side 32: completed, success; 6 sampled throws, rollback and both retry paths PASS, 260 measured allocations.
- Linux native evacuation: completed, success; 15 named tests PASS.
- Landing fault injection side 128: completed, success; 6 sampled throws, rollback and both retry paths PASS, 385 measured allocations.
- Linux native foundation-debris: completed, success; 7 named tests PASS.

Linux registered cumulative 394/589, 195 outstanding; 31 newly qualified cases, no duplicate Windows counting. 2/3 landing scales verified; sampled rollback only, not exhaustive or whole-tick atomicity. Windows targeted qualification PASS (three cases, not full Windows acceptance). Historical frozen ELF replay receipts unchanged; fresh full replay sweep and licensed Unity not run. Evidence logs and artifact identities are recorded in stage473. Series closure remains open.

## Recommended next engineering target

First reconcile the outstanding maximum-world landing job from run 48165351766; do not mark it qualified without clean receipts. Expand the remaining 195 registered native cases and Windows native coverage, attempt a genuine mutual-topology conflict fixture, preserve fail-closed policy, and secure full Windows and licensed Unity acceptance. Keep master unchanged until approved.
