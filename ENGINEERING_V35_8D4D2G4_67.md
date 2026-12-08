# v0.35.8d.4d.2g.4.67 — scaled autonomous reconstruction qualification candidate

Base commit: `7bda1e4ba5f43b82a38ac1eb28b3a76e1ec6e61b` (v4.66). This is a qualification-only increment; no production engine, ABI, feature, checkpoint, journal or Unity changes. The authoritative v4.66 evidence remains intact.

## Implementation

- Generalize the previously successful prepared dual-admission full-tick C++ probe to 32×32×12 (10 workers), 64×64×16 (25), 128×128×32 (100), and 256×256×64 (1000), with either initial slot selectable. Geometry is embedded and admitted by production search before a canonical checkpoint; subsequent simulation uses only full public ticks.
- Require both original material UIDs (not merely vector positions) to remain unique, of the original kit type, and installed. Continue checking logistics, global staircase capacity, terrain access records, real barrier removal, dual-active ticks, exact canonical reload and deterministic replay. Free the restored comparison world before replay to limit peak memory.
- Add a bounded Clang restricted-O1 runner that records source, fixture and executable hashes, commands, compiler version, logs and separate exit receipts. Nonzero exit, timeout, missing PASS marker or changed inputs cannot qualify a case.

## Acceptance

Run the control and the three scaled cases independently; require successful compilation and clean exit with the full assertions. A timeout is incomplete, not an assertion failure. The prepared geometry is not a naturally generated world, and a successful trajectory does not establish general conflict liveness or exhaustive rollback.

Status at commit: IMPLEMENTED qualification harness; compilation, scaled execution and new native regression receipts NOT_RUN. No qualification counts increased. Prior scope: 353/589 registered native passes, 433/433 frozen-binary replay receipts as documented in stage471; 236 native cases outstanding. Windows/MSVC, licensed Unity, unrestricted O1, mutual conflict liveness and maximum-world injected landing rollback remain open. Series closure not approved.

Run from a checkout:
```bash
bash validation/stage472/run-scaled-autonomous.sh /tmp/stage472-64 64 0 900
```

## GitHub Actions evidence snapshot

Tested commit: `e8a2b89f1acd218973b1b2c4f0635d715e89498e`; [run 48163815837](https://github.com/arcainion/FortressEngine/actions/runs/48163815837).

- Scaled autonomous side 64: completed, success; end tick 782, dual-active ticks 28, removed barriers 5, final states 4/4.
- Scaled autonomous side 32: completed, success; end tick 781, dual-active ticks 28, removed barriers 5, final states 4/4.
- Scaled autonomous side 128: completed, success; end tick 781, dual-active ticks 28, removed barriers 5, final states 4/4.
- Scaled autonomous side 256: in_progress, no final conclusion.
- Outstanding registered native cases: completed, success; restricted-O1 shared engine and three direct targets compiled; exact ten previously outstanding cases passed.

3/4 scaled cases have successful completed jobs and matching full-tick canonical/replay log markers. Cumulative registered native passes: 363/589 (226 outstanding); no increase inferred from running jobs. CI job log excerpts and artifact identities are recorded in `validation/stage472/ci-receipts.json` and adjacent excerpts; original full logs and artifacts are hosted by GitHub Actions. No fresh frozen-binary replay sweep or platform qualification claimed. Master unchanged; series remains open.
