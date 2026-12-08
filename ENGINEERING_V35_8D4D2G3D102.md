# v0.35.8d.4d.2g.3d.102 — Current-production qualification continuation

**CLOSURE_PLATFORM_REPLAY_MEMORY_PASS_LINUX_REQUALIFICATION_OPEN / SERIES_OPEN.**

No changes to frozen production, tests, fixtures or platform inputs. v3d.101 manifest and Windows qualification protocol intentionally retained. The returned `platform-evidence.zip` is incorporated and accepted by the original stage401 auditor (390/390 MSVC, 296/296 native replay, 296/296 managed replay, Unity build/runtime and lifecycle pass). This is a consistency audit of returned records, not independent execution or attestation.

Fresh GCC Release `-O1 -DNDEBUG` library SHA-256 matches stage401. 52 linked tests + 25 closure tests + 38 additional access/frontier/magma/demolition cases = 115 distinct passes; 16 prior v3d.101 passes are included in these fresh cases, not double-counted. No observed final failures, 275 cases in 128 groups not yet run on corrected candidate. Previous pre-v3d.101 full Linux pass remains historical. All 296 fixture paths passed freshly, 231 exports, 30,000 ticks, 100 checkpoint cycles.

Maximum world (4,194,304 cells, 1,000 workers) correctness passed. Single protected landing 19.847 ms, optimized mean scan 0.212 ms. Repeated benchmark: scan P95 0.119 ms (100 samples), landing P95 0.920 ms (30 samples); 26,057,952 requested allocation bytes per landing. Full CTest output retained separately because JUnit truncates long output. Supplemental memory profile completed: 7,296 KiB resident growth, 26,151,768 peak net tracked usable heap bytes, 26,279,944 tracked traffic bytes, actual burial, ownership, checkpoint equivalence/restoration pass. These are scoped Linux measurements, not universal memory bounds. Proposed budgets met; formal memory acceptance remains a release-owner decision.

Verify and resume (matching GCC Release toolchain/library hash required):

```bash
python3 validation/stage402/verify-current-evidence.py
python3 validation/stage402/qualify-remaining-linux.py --plan
python3 validation/stage402/qualify-remaining-linux.py --jobs 2 --batch-size 4
```

The runner builds bounded groups, executes CTest serially, verifies frozen inputs and exact inventories, persists each completed batch and rejects incompatible hashes. Actual 38-case resume execution and deliberate report alteration rejection passed. Do not repeat Windows/Unity unless relevant frozen inputs change or evidence becomes invalid. No further discretionary production modifications. Complete remaining Linux cases, accept scoped memory qualification, and formally close 3d series before transition to generalized multi-cell physical bridges.
