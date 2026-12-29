# FE-027 / A03.24 — Chronological nutrition custody and FE-026 MSVC recovery

## Baseline

FE-026 master 487a0d1032d559a050cf4303b87430966efa95ce.
Recovery run 52405700305: Linux passed 51/51 tests, including the
9,000-merge scale and durable process-exit oracles. Windows failed at
compile time. Stage496 run 52405703327 likewise failed nine native
shards on the same fixture line. Windows RPC headers define small and
large, conflicting with two DFConfig fixture names. Rename both to
sourceConfig and destinationConfig without altering test semantics.
The retrieved push run listing reported 99 success and one failure;
the direct FE recovery job listing additionally showed the failed
Windows job. The repaired revision requires new cross-platform CI.

## Implementation

- Opt-in native trace entrypoint df_step_nutrition_production_trace,
  ABI feature 240 (330 C exports, unchanged ABI major and layouts).
- Kind 13 records structural nutrition acquisition (loose/stored to
  reserved), release, and consumption, with exact UID, site, worker,
  prior/new custody tuple and consumed enthalpy. Recipe encodes the
  consumer actor and secondary_uid the consumption energy (zero for
  other transitions). Structural consumption now retires item heat
  through the existing native energy-removal ledger.
- Unified operation 17 and archive/durable wrappers replay native
  nutrition with continuous structural custody. Exact chronological
  UID state and energy-removal checks; nutrition epoch observation
  is separate from exchange-enrolled claim tokens and available for
  current or consumed native items. Food is not exchange-enrolled.
- Independent archive oracle verifies nutrition row grammar,
  chronological predecessor and cross-seal epoch continuity. It
  rejects a forged consumer/worker pair with repaired proof CRC,
  checkpoint epoch row and cryptographic hash.
- Prior trace dialects and checkpoint layouts remain unchanged
  (the native structural consumption enthalpy correction applies
  universally to coupled-item worlds).

## Qualification

Native remote consumption fixture: acquisition, exact native versus
coordinator image, seal/cold restart and consumption. The second
fixture physically stages a hot worker's claim and then uses the
actual native scheduler to release it, reacquire it by another
worker, and consume it on the same tick. Short trace buffer rejects
without advancement or output changes. Allocation sweep measures
the coordinator acquisition operation. The local full sweep covered
575 allocation points, each rejected atomically and retried to the
exact successful state; the final observation-accessor build also
passed the scoped shard (9 points). CI runs the full sweep.
The durable attempt oracle exercises actual process exit before
and after CAS with a nonempty nutrition acquisition receipt, exact
immutable retry and conflict rejection.

The native ABI smoke passed all 330 exports, 100 checkpoint cycles,
10,000 continuous ticks and 20,000 paired-world ticks. The FE-026
9,000-merge regression and both independent oracles passed locally.

52 selected recovery CTests; 616 unique Stage476 inventory entries.
No thresholds relaxed. The native 9,000 merge scenario is unchanged.

## Outstanding and recommended next target

FE-028 / A03.25 — Native rescue reservation lifecycle and extended
cross-domain authority. FE-027 establishes chronological nutrition
custody and local observation, not rescue authority, nutrition
compare-and-release tokens or inter-world food transfer. The
imported binding undergoing changed mass across repeated geological
turnovers, exhaustive operation 16 allocation testing and nonempty
operation 16 process-loss recovery also remain open. Review the
FE-027 Windows/Linux qualification and Stage496 recovery first.
A03/GATE-2 remains open.
