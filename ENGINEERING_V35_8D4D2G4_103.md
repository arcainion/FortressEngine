# v4.103 — Native acceptance consolidated; licensed platform pending
Qualified parent 6c5684c5bc3fddd6469de83bff34e34ae9fa82ff: 15/15 workflows success. Stage506 48390794890 7/7, Clang job 148613747127 and MSVC job 148613746906 admission elapsed 181, external pause/resume elapsed 200, endpoint rejection and interior API PASS, intermediate paused checkpoint exact, physical ascent and recovered/full replay elapsed 496, two suffix commands. Four ledger jobs 28 exhaustive positions, peak 2756/2900 bytes Clang/MSVC; verifier 11/11. Stage498 and 499 pass. Stage496 48390795122 aggregate 148633199181 PASS 589/589; ABI job 148613747815 PASS 284 exports, feature 221 ABI 1 x64, 433/433 retained replay, continuous 10000 ticks, foundation rescue PASS. Stage497 48390795004 input preflight PASS only.

No changes to native or managed code, headers, tests or retained fixtures. Stage507 verifies ancestry, complete source/tree and fixture equivalence, executes synthetic platform evidence contract and builds/runs integrated C++ recovery. Native acceptance is historical source-equivalent, not a fabricated fresh result. Fresh Stage507/Stage496/Stage497 pending.

## Outstanding licensed Windows Unity gate
Run from checked-out v4.103 branch on licensed Windows x64 host with VS2022 and Unity Windows standalone Mono support:
```powershell
.\Qualify-WindowsUnity-Current.ps1 -UnityEditor 'C:\Program Files\Unity\Hub\Editor\<version>\Editor\Unity.exe' -Jobs 2 -TestJobs 1
```
Return actual platform-evidence.zip (or raw evidence if packaging fails). On a checkout with accepted Git history, validate:
```text
python validation/stage507/verify_platform.py path/to/platform-evidence.zip
```
Verifier rejects preflight/native-only/failed receipts, wrong version/checkout/tree, incomplete or tampered evidence hashes, missing/failed process exits, wrong 589 test inventory, missing native/managed replay/ABI/foundation/build/runtime markers, DLL hash disagreement, missing or excessive memory samples. Checks input manifest against exact Git blobs (allow Windows CRLF text). Hashes establish internal consistency, not independent proof of host execution or authenticity; owner must accept evidence provenance. Synthetic tests are not real Unity evidence. No licensed run or closure waiver exists. Formal closure remains NOT_APPROVED.

## Stage507 corrective follow-up
Initial candidate 52e6562ed3c10a46346a442575065ee00ca68a1b, run 48416708919, job 148706678829 passed the native source equivalence verifier but synthetic fixture construction failed with tuple/list concatenation before native compilation. Corrected list conversion and added actual Git-blob digest contract execution. No native source changes. Fresh rerun required.
