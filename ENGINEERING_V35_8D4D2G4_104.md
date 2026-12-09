# v4.104 — Native-qualified release; formal platform acceptance gate
Recovered parent 04831b3a37300e7da3da7b94d2d2cdf788055b73: corrected Stage507 48416852304 job 148707199896 PASS, synthetic 20/20, actual 1557 input digest checks, integrated executable PASS admission 181 and paused/final replay 200/496, 2 external commands. Source-equivalent initial v4.103 commit 52e6562ed3c10a46346a442575065ee00ca68a1b refreshed Stage496 48416708616 aggregate 148722397472 PASS 589/589, ABI job 148706679126 PASS 284 exports, 433/433 retained replay, foundation rescue. Stage506 48416708739 PASS and Stage497 48416708639 preflight PASS. No licensed v4.103 runtime bundle available. No engine, managed, test, retained fixture or harness modifications.

## Release decision contract
Stage508 tests source equivalence and fail-closed explicit owner approval, bound to candidate, qualified source, harness, platform checkout, exact compressed bundle SHA-256 and player DLL SHA-256. No automatic waiver, owner identity authentication or Git mutation. Synthetic approvals are test-only. Exit 2 means missing bundle, exit 3 consistent evidence awaiting approval, exit 1 rejected, exit 0 ready for owner-authorized closure commit (not closed). Fresh Stage507 integrated native recompile triggered by manifest and Stage508 pending.

Keep the **v4.103 harness version and exact blob bb7165a392cc7cc04d3e4619a17248e1f6c85944** for this release to avoid needlessly invalidating already collected matching evidence. On licensed Windows host use:
```powershell
.\Qualify-WindowsUnity-Current.ps1 -UnityEditor 'C:\Program Files\Unity\Hub\Editor\<version>\Editor\Unity.exe' -Jobs 2 -TestJobs 1
```
Return platform-evidence.zip. Use:
```text
python validation/stage508/release_gate.py --bundle platform-evidence.zip
```
Review returned binding and statement. A genuine owner may explicitly provide a separate JSON containing those exact binding fields plus decision APPROVE_SERIES_CLOSURE, statement matching statement_to_review, and approved_by. Then invoke with --approval path/to/approval.json. Do not create real approval on behalf of owner. Evidence hashes prove consistency, not authenticity. No closure commit or tag until actual evidence and genuine owner authorization are available. No more version-only iterations while waiting for external gate.

## Closure gate hardening
Stage508 initial run 48421689164 job 148724361177 passed 19/19 and produced a blocked-closure receipt. Additional gate checks bind all 1557 input blobs across accepted native, refreshed and current commits; reject dirty tracked qualification inputs and untracked production or retained fixtures; reject malformed platform checkout/DLL digests and placeholder owner declarations. CLI negative cases cover approval without bundle, invalid ZIP, and a deliberately dirty tracked input restored after test. No actual approval or platform evidence. Fresh Stage508 required.
