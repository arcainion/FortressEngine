# v0.35.8d.4d.2i.16 — Experimental shared-staging world handover

**PARENT 51/51 PASS / WORLD INTEGRATION CANDIDATE / CI PENDING.** Parent 0dfcf5724beb44d80ee11f9146fb375b72475a3d. Stage586 run49468310636 Linux job152282093259 and MSVC job152282093736 successful; Stage584/585 reruns successful.

## Scoped authoritative integration
Opt-in internal commands only, enabled at tick zero after an empty construction-project registry. One wall (recipe7) per project, at most one prerequisite, no mixing with normal blueprint admission. Queue creates project and request with identical stable IDs; queued drafts have no physical workshop and cannot activate. Acquisition validates dependency readiness, stage priority/FIFO, physical preflight, publishes the existing explicit worksite and lease in one rollback image. Existing activation respects leased eligibility. Unfinished cancellation atomically releases physical reservations and the lease, cancels project, preserves original kit and allows next request to acquire. Direct ordinary cancellation of shared projects is rejected. Legacy explicit construction admission and dynamic staging relocation are prevented from taking live request footprints. Dynamic relocation of leased jobs is deliberately suppressed.

Completed projects retain the physical lease because existing constructionTargets/structuralWorkshops records are required for provenance and reconstruction. Completion-to-successor handover without demolition is not implemented; requires provenance-safe migration to another valid workface or decoupling completed records from worksite ownership. Shared request registry does not claim perpetual terrain availability. A blocked higher-priority request can block its stage; no eligibility bypass or aging. Broad mixed-recipe, multi-member, hazard and ordinary public edit interaction qualification remain open. No public ABI additions.

## Persistence and replay
Experimental envelope174 carries both canonical project and request word payloads with strict inner172 and checksum. Queued project membership and physical lease consistency audited after decode. Legacy envelope173 unchanged. Journal218 enable, 219 request frame, 220 prerequisite, 221 acquire, 222 unfinished cancel; existing 215/216 activation/completion. No public feature or export change (227/ABI1/304 exports). Frozen v2h evidence unchanged.

## Qualification
Stage587 two competing wall projects on one physical staging tile plus blocked dependent. Require draft gate, conflicting direct designation rejection, first physical reservation, first allocation failure rollback, exact original UID handover following cancellation, checkpoint suffix, dependent rejection, completion retaining lease, malformed replay rejection. Native library/probe Clang/MSVC CI pending. No local full-engine compilation or licensed Unity execution claimed.

## Next
Recover any failed Stage587 gate. Then implement a provenance-safe completed-worksite migration and explicit lease release, test actual two completed walls sharing one stage sequentially, and add exhaustive transactional faults/corrupt envelope coverage before ABI publication.
