# FortressEngine 0.35.8d.4d.2g.4.6 — Dual-bank restoration and replacement-worker recovery

Qualification increment; production C++ and ABI remain byte-identical to 4.5. The existing engine supports the demonstrated scenarios without a further production modification.

## Acceptance evidence

- Carrying-stage thermal interruption: worker 2 releases UID 1; worker 1 acquires and completes the bridge at tick 59.
- Installation-stage thermal interruption: worker 2 spends five ticks at staging; worker 1 acquires original UID 1 and completes at tick 51.
- Dual-bank failure: both physical columns thermally fail, all four deck segments collapse, all six original kits become live. After commanded cooling, both columns and all four segments are autonomously restored from original kits, with the plan active throughout. Route from bank to bank is restored. Tick 500. No replacement materials.
- All three scenarios use public C ABI commands, ownership/energy audits, byte-identical replay and checkpoint restoration.
- Fresh Linux CTest: 24 bridge + 52 linked tests = 76/414, zero failures. 338 outstanding. Three new fixture triples. All 63 formerly outstanding replays and all 3 new fixtures passed. Combined 317/317 = 251 retained matching-library passes + 66 fresh. Long queue rerun completed alone.
- Frozen manifest: 1182 files. ABI audit: 237 signatures, 39 structures, 274 fields. Synthetic platform auditor: 14/14; Windows/Unity NOT_RUN.

## Limits / next target

Existing stair access, clearance stockpiles and commanded cooling are prerequisites in tested dual-bank recovery. Carrying replacement is thermal, not gravity-triggered. No production edits needed for these cases; autonomous salvage access and integrated industrial delivery across independently damaged bridges remain open. Next: 4.7 — autonomous salvage access and multi-span industrial recovery, including a real material-consuming workshop at the far end and original bank-kit protection under competing demand if a regression demonstrates the need. Complete platform qualification remains outstanding.
