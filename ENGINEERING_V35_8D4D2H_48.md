# v0.35.8d.4d.2h.48 — Frozen platform readiness receipt and owner handoff

**NATIVE CI ACCEPTED / PLATFORM PREPARATION PASS / LICENSED EXECUTION NOT RUN / SERIES OPEN.**

No production, test, harness or workflow input changes. The native candidate remains `0a9421751171cb607ee1e5a223604b0c4c5510c4` (engine blob `d9aecc69610db6174e11e591c25c4ef788236d3e`, feature 225, ABI 1, envelope 172). Prior native acceptance: 76/76 push workflows and 13,495 distinct fault positions. See v2h.46 for scope. This increment records observed CI rather than claiming a fresh complete build.

## Observed platform preparation

Stage572 run [49203352436](https://github.com/arcainion/FortressEngine/actions/runs/49203352436), job [151365800458](https://github.com/arcainion/FortressEngine/actions/runs/49203352436/job/151365800458), exact harness checkout `74a36fd4d1ae4067550876929775135c1b143840`: completed SUCCESS. Parser and actual frozen-input preflight passed. MSVC direct native boundary probe compiled, exported strength tick 43 and demolition tick 56, both replay PASS. Stage573 independently generated a reference covering 2067 frozen input files, 589 registered CTest cases, 433 fixture triples and 10 boundary file hashes. Actual preflight audit passed with Unity and Windows full native execution NOT_RUN. Synthetic schema tests and 14 rejection cases passed; synthetic data are NOT execution evidence.

[Machine-readable receipt](validation/stage573/readiness-v2h48.json) retains selected actual job log lines and artifact identity. [Trusted reference artifact](https://github.com/arcainion/FortressEngine/actions/runs/49203352436/artifacts/16713288176) expires 2027-03-14T03:09:38Z; preserve the downloaded artifact. GitHub reports archive SHA-256 `9fea6d2c19a53ad854222b00ca4db18245426158e46fc09e47334283f2b278e2`; archive bytes were not independently downloaded in this increment. The receipt is not a replacement for the trusted reference JSON.

## Owner execution (Windows x64, licensed Unity, VS 2022 x64 developer PowerShell)

Use a clean clone or clean working tree. The audit contract and harness version remain v2h.47; the v2h.48 record does not change them. Do not run from the moving master checkout.

```powershell
git fetch origin master
git switch --detach 74a36fd4d1ae4067550876929775135c1b143840
git rev-parse HEAD
.\Qualify-WindowsUnity-2h.ps1 -UnityEditor "C:\Program Files\Unity\Hub\Editor\<installed-version>\Editor\Unity.exe" -Jobs 2 -TestJobs 1
```

Replace the placeholder with the actual licensed editor path. Return the generated `platform-evidence.zip` even if a gate fails. If the script reports bundle creation failure, return the raw evidence directory as an archive. Native-only and preflight modes are not licensed qualification. Do not alter the frozen checkout or rerun with relaxed gates.

## Independent review

Download the CI reference artifact from the run above, extract it, and use its `evidence/frozen-reference.json` (locate by filename if extraction layout differs). Run the exact v2h.47 auditor against the owner bundle and trusted reference:

```powershell
python validation/stage573/audit_evidence.py "C:\path\platform-evidence.zip" "C:\path\frozen-reference.json"
```

Do not use an owner-supplied reference as the independent authority. Require matching exact checkout, 589/589 CTest, 433/433 native and managed replay inventories, DLL equality, 2/2 managed boundary replays, 11 memory samples and <=64 MiB scoped growth. The auditor checks recorded consistency, not independent execution or owner provenance. Explicit owner provenance and scope acceptance remain mandatory before formal closure. Total rollback memory remains open/scoped. After receipt and audit of authentic licensed execution, seek closure approval before beginning v2i concurrent construction projects.

No additional feature work, fresh full CTest, licensed execution, owner approval, or closure is claimed.
