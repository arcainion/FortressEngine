# v0.35.8d.4d.2g.3d.103 — Frozen Linux qualification continuation

**CLOSURE_FROZEN_LINUX_REQUALIFICATION_281_OF_390 / SERIES_OPEN.**

The v3d.102 archive matched the working tree byte-for-byte before execution. No frozen production, test, fixture or platform inputs were changed. The Linux library SHA-256 remains identical to v3d.101. Using the existing stage402 runner, 36 previously uncovered executable groups were built with GCC Release `-O1 -DNDEBUG` and executed serially in nine batches. All 166 cases passed. The stage402 cumulative verifier reports 281/390 combined current-candidate passes (115 retained from v3d.102 + 166 new), zero failed, 109 outstanding in 92 groups. This is cumulative evidence, not an uninterrupted complete suite. The selected run ended normally; no background work remains. The prior stage402 register and status snapshots are retained in stage403. The live stage402 register and outstanding list are extended in place so the existing resume tooling continues to work.

The Windows/MSVC and Unity evidence is unchanged and re-audited by the verifier (390 native, 296 native and managed replays). The previously requalified Linux replay (296/296), maximum-world scan/landing latency (0.119/0.920 ms P95) and scoped memory (7,296 KiB resident growth, 26,151,768 peak net tracked usable heap bytes) remain valid retained evidence on unchanged inputs, not newly executed in this increment. Formal scoped memory acceptance remains the release owner's decision. Universal memory bounds are not claimed.

## Verify and resume

```bash
python3 validation/stage402/verify-current-evidence.py
python3 validation/stage402/qualify-remaining-linux.py --plan
python3 validation/stage402/qualify-remaining-linux.py --jobs 2 --batch-size 4
```

The original matching GCC Release toolchain/library hash is required. No new production features or discretionary optimization. Next: finish the remaining 109 native cases, settle formal scoped memory disposition, and formally close the series. Windows/Unity need not be repeated provided relevant frozen inputs and accepted evidence remain unchanged.
