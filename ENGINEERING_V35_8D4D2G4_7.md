# FortressEngine 0.35.8d.4d.2g.4.7 — Support-kit ownership, carrying-fall replacement and serial industrial recovery

Production change: extend automatic bridge original-material ownership to physical columns directly beneath registered banks or interior deck cells, derived from destroyed/pending column provenance. Ordinary clearance hauling is still permitted. Same-site repairs remain eligible; connected original support kits in transit defer spare consumption. Existing ABI, feature 177, save envelope 126 and command 159 unchanged.

## Executed acceptance

- Bank claim: actual thermal failure of bank column UID 1, opposite bank retains all four decks, reconstruction disabled while a competing wall waits. Spare UID 6 completes wall, original bank UID 1 reused after reactivation. Tick 534. Unmodified 4.6 negative control fails wall-incomplete assertion (exit 1); corrected 4.7 passes.
- Carrying-stage gravity replacement: worker 3 carries kit UID 1, excavation removes support, worker and kit fall from level 4 to 3. Worker 2 reacquires and is final carrier through installation. Tick 51. No teleport.
- Serial industrial recovery: two four-segment bridge spans connecting three surface regions; explicit salvage removes one segment from each. Ore UID 9 and coal UID 10 remain live and no iron produced while either connection is broken. Both spans rebuilt autonomously using eight original kit UIDs following commanded staircase access and clearance stockpile designations. Both original inputs cross into far bank and are consumed; iron UID 11 produced. Tick 612.
- All new scenarios use public C ABI, audit ownership, restore checkpoint and byte-identical journal replay. Final CTest reports: 27 bridge + 52 historical linked + 11 related reconstruction/industrial = 90/417, 0 failures, 327 unrun. All 320 retained replay paths passed in one final native consumer execution, including 317 historical and 3 new. ABI smoke 237 exports, paired 20,000 ticks, continuous 10,000 ticks, 100 checkpoint cycles. C/C# source audit 237 signatures, 39 structs, 274 fields. Platform auditor synthetic 14/14. Windows and Unity NOT_RUN. Frozen inputs 1192.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG'
cmake --build build --target physical_bridge_industry_tests --parallel 2
ctest --test-dir build -R '^physical_bridge_(bank_claim|industry_recovery|carry_fall_replacement)_tests$' --output-on-failure -V
python3 validation/stage412/verify-evidence.py
```

The evidence verifier checks recorded results, not fresh execution. Full Windows qualification uses the updated `Qualify-WindowsUnity.ps1` and 417-test/320-fixture inventory.

## Limits / next target

Autonomous creation of access to inaccessible salvage remains open and was not silently replaced with commanded staircase creation. The industrial recovery uses explicit salvage, not dual simultaneous thermal destruction. Column material claims are geometrically scoped to the immediate level under the registered span. In-transit support-kit wait and intermediate pier claims need dedicated contention/fault regressions. Broader regression execution remains outstanding. Next v4.8: conservative autonomous salvage access using existing physical staircase construction, access safety and reservation integration; test inaccessible salvage and competing access demand, then integrated thermal two-span recovery and platform qualification.
