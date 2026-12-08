# v0.35.8d.4d.2g.4.63 — scoped maximum-world canonical terrain rollback and checkpoint component profiling

Status: TARGETED_VALIDATED_MAX_WORLD_SCOPED_LATE_ROLLBACK_NATIVE_PARTIAL_SERIES_OPEN. No production source, managed code, ABI, checkpoint format or frozen v4.59 ELF change. 433/433 prior clean replay receipts preserved against exact ELF; 227/589 registered native cases with distinct executable identities (15 new clean receipts). 362 outstanding. 1,592 frozen inputs. Windows and licensed Unity NOT RUN. The 4-series remains open.

## Evidence

- Existing structural-closure executable: chunk and dense-page isolation clean passes (2 and 4 assign rejection positions plus dense detach rejection). Cumulative qualification group 12/16. Scan-only atomicity was interrupted after reporting stage 1 and four rejected allocations; no registered pass. Three maximum-world profile cases not retried.
- Four standalone header-based cases pass: structural support, burial ledger, rescue reservations, rescue frontier. The initial inventory was overwritten during subsequent CTest discovery; four fresh receipts against retained inventory supersede it.
- Newly built concurrent-topology suite 5/5; recovery-liveness suite 4/5 (full descent-publication sweep interrupted; previous historical qualification remains but no new clean receipt). See stage468/receipt-summary.json and build-identities.json. No genuine mutual deadlock demonstrated.
- Scoped canonical terrain carve: prepared barrier on 524,288 cells/100 workers and 4,194,304 cells/1,000 workers. Control clone preserves selected capacities; inject at last observed allocation index in successful control (290/2082). The original live world throws, retains local invariants, and exact before/after checkpoint bytes match (19,412,860/155,318,652). Same-world retry succeeds, compared to control locally. Only two saves; no repeated load or complete successful control checkpoint comparison. Earlier v4.62 public API roundtrip is separate. Not a replacement for the full registered structural/terrain profile, exhaustive failure sweep, or concurrent live-project qualification. Peak control requested allocation bytes 4,904,992/25,925,408. Measured control elapsed 0.4295/24.6595 ms; individual observations, not a bound. Probe uses production commit after controlled local staging, not scheduler admission.
- Public API envelope component probe: actual checkpoint bytes at 65,536, 524,288 and 4,194,304 cells; each has 48 checksum-verified suffix-nested envelopes (walk stops when no valid suffix child). Independent FNV-1a loop matches source formula, and per-layer memcpy followed by equality check; these are isolated component measurements, not inclusive profiling or a complete cost attribution. The envelope traversal itself is excluded from timed component sums. See envelope*.log. Max 5,877,769,660 aggregate bytes, 7,034.945 ms hashing, 543.807 ms copying, full df_save 14,322.975 ms. No optimization yet; do not change production serializer without a new binary and fresh replay qualification.

## Reproduction (Linux x86-64)

From repository root, use the frozen candidate (check its SHA-256 against stage464/build-identity.json).

```
LD_LIBRARY_PATH="$PWD/validation/stage464/linux-x86_64" ./validation/stage468/linux-x86_64/checkpoint_envelope_probe 256
./validation/stage468/linux-x86_64/scoped_canonical_carve 256
python validation/stage468/reconcile-receipts.py
```

Probe compilation flags and dependencies in build-identities.json. Original executable permissions may need restoration after ZIP extraction. See individual execution logs and receipt files in validation/stage468. No timing result implies a resource acceptance limit.

## Next target v4.64

Finish structural scan atomicity and full publication sweep; continue outstanding direct native suites using bounded cases. Qualify two active concurrent projects on a large world and a sampled canonical rollback with full successful-control checkpoint equivalence, then broaden fault positions. Retain fail-closed guard unless a reproducible mutual deadlock establishes need for arbitration; explicit owner scope required if unresolved. Preserve fully replay-qualified ELF unless a production defect requires rebuild. Complete Windows/MSVC and licensed Unity acceptance using updated manifest and runner. Do not formally close without remaining evidence or explicit owner approval.
