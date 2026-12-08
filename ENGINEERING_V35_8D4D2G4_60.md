# v0.35.8d.4d.2g.4.60 — Frozen-binary qualification convergence

Qualification-only increment from v4.59. No production C++ or managed source, public ABI, checkpoint envelope or journal command changes. Exact v4.59 restricted-optimization Linux candidate retained at `validation/stage464/linux-x86_64/libFortressEngine.so` (SHA-256 a0cea4e73a9ab67f50f50d181bfe109927743a27343cc008a325e9e794714439). Source SHA-256 ebe315af55f3881308dd09bbc41791e778ac26740f5daf0dcc6aae02d4db8ddf. Baseline CRC and 1577 frozen hashes verified before work.

## Executed evidence

- 173 distinct additional replays (44, 50, 42, 37 completed clean child receipts in four outer-time-limited batches); no reported byte mismatch. 150 prior passes on the exact same binary + 173 new = 323/433. 110 without a passing receipt. Outer batch exit 124 in all four batches; missing receipts receive no credit. Isolated full-queue run timed out at 21 seconds and batch exit 1. Full-queue admission fixture also remains outstanding.
- CMake configured 589 registered tests. 38 additional linked executables built using the generated Ninja compile/link commands while retaining the exact frozen library. 37 new clean passes. Sustainability recovery test timed out at 12 seconds and again at 21 seconds. 69 prior linked passes + 37 new = 106/589. 483 remain without a pass (one timed out, 482 not executed against candidate). No new assertion failures recorded. The direct bridge atomicity executable was not rebuilt in this increment. Direct tests that embed engine.cpp require their own build identity and are not automatically qualified by a shared-library hash.
- Both copies of the library hash match and linked executables resolve the frozen library copy in the build directory. Historical v4.59 ABI probe remains evidence on the same ELF; not rerun this increment.
- `validation/stage465/reconcile-receipts.py` reconciles the recorded exact-path and exact-case lists, rejects duplicate new passes and unknown fixture/case names, and records batch exit and receipt counts. This is an inventory reconciler, not independent execution attestation.
- Windows qualification script and auditor updated; 14/14 synthetic auditor tests pass. No Windows/MSVC or Unity execution.

## Remaining acceptance

No new mutual-conflict fixture, maximum-world canonical rollback or active-project resource qualification. Fail-closed topology guard unchanged. Prior scoped evidence retained. No formal closure. Standard O1 compilation remains unqualified; candidate uses restricted O1 configuration of v4.59. All new runtime evidence is under `validation/stage465/`. Prior evidence remains in stage464. Estimated series completion retained at 95%; not a measured gate percentage.

## Next increment: v4.61

Continue exact frozen candidate replay coverage using stage465/replay-outstanding-paths.txt (110 fixtures); complete direct native bridge atomicity and remaining direct/standalone regression groups with appropriate executable-specific identities. Retry long full-queue and sustainability cases with sufficient runtime. Complete or explicitly scope maximum-world active-project/canonical resource gates and mutual topology conflict liveness. Execute Windows/MSVC and licensed Unity platform qualification, then request release-owner acceptance. Do not expand unrelated features or rebuild the frozen shared library unless required to fix a reproduced defect.
