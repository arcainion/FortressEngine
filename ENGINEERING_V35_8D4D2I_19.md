# v0.35.8d.4d.2i.19 — Exhaustive shared-staging transaction qualification

**PARENT 89/89 PASS / STAGE590 QUALIFICATION CANDIDATE / CI PENDING.** Parent 3174a280632731a1abb616974c27401d784eda14; Stage589 run49489564756 Clang152352599484 and MSVC152352600191 successful. Clang mixed typed scenario tick100, cancellation tick33.

## Stage590 qualification
Faults: four independent exhaustive observed scalar-allocation sweeps on restored worlds with recording enabled. Grouped admission with dependency, atomic multi-member physical acquisition, queued cancellation and active cancellation while two distinct original kits are held by different workers. Measure the successful transaction allocation count, inject each position, require exact snapshot and journal rollback with untouched output ID, successful retry or exact committed result, and deterministic replay. Actual physical successor consumes the original two kits, not substitutes.

Codec: 11 checksum-correct malformed envelope174 payloads that independently decode and roundtrip in both standalone registries but violate cross-registry/physical consistency. Test wrong project, recipe, priority, target, geometry, queued/leased/completed/cancelled lifecycle and actual workface mapping. Reject 14 malformed journal frames, including malformed header, member ordering, duplicate target, dependency, invalid acquisition, orphan/truncated frame. Verify valid checkpoint and replay.

Capacity: real 48x48x8 world and 65 separated workfaces; reject 33-member group, admit two 32-member groups plus one queued successor, acquire 64 physical sites, reject overflow without publication, cancel one group and reacquire successor, then release all. Stable 65 request IDs and exact save/replay. This is maximum per-group size and legacy 64-workshop physical cap, not an exhaustive 4096-request world capacity proof or saturation throughput benchmark.

Production source and existing ABI/persistence unchanged: feature227, ABI1, exports304, legacy envelope173, experimental envelope174, journal218–228. Frozen v2h unchanged. No local full-engine compile or licensed Unity execution claimed. Clang/MSVC native build and all three modes pending.

## Next
Recover any failed Stage590 gates first. Then implement non-wall completed-worksite migration with recipe-specific provenance and structure-worklist updates; qualify physical reconstruction across recipes8–14. Public ABI remains gated.
