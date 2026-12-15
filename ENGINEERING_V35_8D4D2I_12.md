# v0.35.8d.4d.2i.12 — Concurrent construction resource contention

**PARENT STAGE583 2/2 PASS / RESOURCE CONTENTION QUALIFICATION CANDIDATE / CI PENDING.** Parent 54136129a9ffc41459a3eada3a983ff340651d4c. Stage583 run49445584652, MSVC job152205771634 and Clang job152205771835 successful. Inherited production unchanged since 0945af1 (82/82 workflows passed).

## Scope and decision
The existing engine owns each explicit staging tile exclusively via constructionTargets, structuralWorkshops and physical stockpile reservations. This iteration qualifies rejection of competing staging use and actual sequential reuse after cancellation, not simultaneous multi-target sharing. A shared-stage queue would need an explicit ownership model and a persistence/replay design, so it is deferred. Existing scheduler fairness is ordinal rotation, not priority-weighted per-project fairness. Priority gates activation only. Stage584 measures bounded progress in specific fixtures, not a general starvation-freedom guarantee.

## Stage584
- shortage: two independent active wall projects in 16x16x8 world, two workers and one kit. Independently valid alternative target denied an owned staging tile; ID, checkpoint and journal unchanged. Actual reservation identifies winner dynamically. Inject first allocation failure during public cancellation, require exact rollback; successful cancellation preserves kit UID and physical tile, peer ownership, and dependent draft gate. Clone repeats cancellation and full suffix; peer installs UID1; blocked join explicitly cancelled; same physical workface re-admitted as ID4 and installs UID2.
- overlap: two active mixed-recipe roots (recipes7–10), dependent join (11–12), eight workers, four kits initially. Require actual cross-project simultaneous reservations with distinct workers/staging destinations; audit every tick, checkpoint clone with full concurrent suffix, both roots within 500 ticks, explicit completion gates join, replenish two kits, require all six unique physical kit UIDs and fresh replay. Record root completion ticks and reservation evidence.
- All authoritative mutations through public API. Internal observation only. Exact source and probe blobs retained by CI, both modes attempted independently.

No production changes: feature227 / ABI1 / 304 exports / envelope173 / registry v1/v2 / journal211–217 retained. Frozen v2h closure unchanged. Native -O1 Clang/MSVC compilation and physical runtime gates pending; no licensed Unity run or local engine compilation claimed.

## Next
After Stage584 passes, qualify true scheduling saturation (>16 active worksites across projects, varied priorities, repeated supply batches, per-project wait and progress bounds), then design queued shared-stage admission with exclusive active leases and deterministic release, if warranted. Recover any failed Stage584 gate before expansion.
