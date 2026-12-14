# v0.35.8d.4d.2h.50 — Independent full Windows/Unity evidence audit

**NATIVE CI ACCEPTED / WINDOWS AND UNITY PASS_RECORDED / STRICT OFFLINE AUDIT PASS / OWNER ACCEPTANCE PENDING / SERIES OPEN.**

The owner supplied a fresh complete v2h.49 platform archive (SHA-256 `6f84ee53e816b08b519bb10b22a1727b1cacef268573bbaeabbe13c2dad40900`). The previous missing-cl.exe blocker is absent. No raw owner logs, host paths or archive published. See [sanitized machine-readable receipt](validation/receipts/owner-platform-v2h50.json).

## Independent reference and audit

Stage572 [run 49214049349](https://github.com/arcainion/FortressEngine/actions/runs/49214049349), job 151400216078, completed SUCCESS at exact checkout `9ea75857fa63c2373ef192e4c2a34b8a590297e9`. Logs explicitly confirm cl.exe absent from PATH, CMake/MSBuild boundary compilation, strength and demolition replay, 10/10 original boundary hashes, reference generation and 14 rejection tests. [CI artifact 16717453634](https://github.com/arcainion/FortressEngine/actions/runs/49214049349/artifacts/16717453634) downloaded independently; actual archive SHA-256 matched GitHub metadata, CRC passed, reference and auditor/contract hashes matched internal CI hash receipt. Executed unmodified artifact auditor locally against owner archive, without native-only or preflight allowances: exit 0. All 31 evidence hashes and 2069 input hashes accepted; exact 589 test names and exact 433 native and 433 managed replay names; all 14 process exits zero. All ten owner boundary files also compared byte-for-byte with CI exports and matched.

## Recorded execution

Windows x64 native 589/589 CTest, 0 failures, 1479 seconds; 292 exports, feature225 ABI1, 433/433 native replay, foundation rescue tick193. Unity 6000.6.10f1 Mono standalone build and runtime PASS, 39 layouts/274 fields, 433/433 managed replay, 2/2 managed boundaries (strength tick43 and demolition tick56, envelope172), 20,000 paired-world ticks and 10,000 additional continuous ticks. Reported native DLL and player DLL hashes equal; both frozen input checks PASS. No execution was repeated by the auditor; DLL bytes not included, equality of recorded hashes checked only.

11 memory samples: baseline 213700608, peak 213708800, final 210755584 private bytes; peak growth 8192 bytes versus 67108864-byte limit. Scoped smoke PASS_RECORDED. Total rollback memory remains OPEN_SCOPED, not a universal maximum-world or long-duration bound.

Native accepted candidate remains 0a9421751171cb607ee1e5a223604b0c4c5510c4, engine blob d9aecc69610db6174e11e591c25c4ef788236d3e; prior 76/76 push workflows and 13495 distinct fault positions retained with prior scope. No changes to engine, ABI, persistence, harness, reference contract, tests or managed code. No new compilation claimed.

## Closure decision

Technical evidence gates for the defined platform contract are satisfied; offline audit verifies recorded consistency, not independent licensed execution, operator identity or attestation. Explicit owner acceptance of licensed execution provenance and scoped memory qualification is still required, as is explicit approval of formal closure. Submission alone does not constitute approval. Series remains OPEN. Next v2h.51: record explicit acceptance and formal closure, then proceed to v2i concurrent construction projects. No feature expansion before closure.
