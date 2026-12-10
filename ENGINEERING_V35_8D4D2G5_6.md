# v5.6 — Explicit transactional overload failure

Parent e2b69f8fabe21c68e0aebfa585df1fdb93ec8d46. v5.4 all 21 workflows and v5.5 all 22 workflows successful, including Stage496 48498802586 and 48502620155. Existing default tick behavior and checkpoint envelopes unchanged.

Additive public ABI feature 222: df_get_structural_overload reports deterministic candidate tile, original kit UID, and capacity excess; df_apply_structural_overload explicitly opts in to exactly one revalidated candidate, rejecting stale tile/UID or unsupported mode. No persistent enable flag or automatic tick collapse. Journal 206 carries tile and UID, reserved c must be zero. All fallible mutation on independent COW DFWorld image, retaining construction record and physical kit, then existing gravity, hauling reconciliation, access cancellation, provenance/audit/load conservation verification and journal append. Commit via nonallocating move only on success. Scope nonthermal, no natural-stair recovery, directly occupied solid members protected; surfaces may be occupied and use existing gravity/burial. Existing topology-driven dependent destruction remains enabled. Does not select a second candidate or change capacity ratings. Unity feature-gated P/Invoke and wrapper added; licensed Unity not executed.

Stage515 candidate: public real bridge with worker actually carrying a tool across the deck, physical overload, worker and original kit/three tools fall, release cargo reservation, no time advance, stale and malformed journal rejection, byte-identical replay and checkpoint. Second actual upper bridge on two built columns, overload via tools on upper bank, selected column failure and retained original upper deck with opposite-bank redistribution. Sample scalar allocation failure positions from fresh canonical control, first/last and interleaved offsets, unchanged rejected state and deterministic same-world retry. No claim of exhaustive fault coverage or runtime acceptance prior to actual CI receipts.

Next: recover Stage515 receipts, qualify any open modes and broader failure scope before introducing opt-in automatic tick scheduling and iterative cascade limits.

## Observed Stage515 acceptance

Exact implementation commit a798d722ba2514b4a694b2ca32fa73347f47fe84; engine blob fa53da3f24e862048b32752b06601666e4d06493; header blob 271a88cdd0a8d5a14c1e6c14561ee29a5f3f8adb. Stage515 run 48510580237 completed successfully, Clang job 149027493299 and MSVC job 149027492777. Clang compiled the production shared library and direct-source executable; MSVC compiled the direct-source production executable. Both deck and column modes passed on both platforms. Stage513 cumulative load regression run 48510580186 also succeeded.

Both compilers: public occupied one-cell bridge failed at tick 42, excess 25, worker fell exactly one level, health 10000 -> 8750 after gravity/debris impact, original bridge kit and all three physical tools (UIDs 1..4) retained at landing, active carried-tool reservation released. No tick advancement. Public column failure at tick 123, excess 58, original column UID 1 released and elevated bridge UID 3 retained; right bank receives entire deck input 14. Both scenarios: exact checkpoint restore and journal replay, three malformed command variants rejected, stale command rejected without mutation, logistics audit and post-failure load conservation passed.

| Compiler | Fixture | Ordinary scalar allocation count | Sampled rejected positions | Deterministic retry |
|---|---|---:|---:|---|
| Clang | deck | 85 | 41 | PASS |
| Clang | column | 155 | 45 | PASS |
| MSVC | deck | 220 | 45 | PASS |
| MSVC | column | 293 | 47 | PASS |

178/178 sampled injected failures rejected with unchanged canonical state and journal, same-world retry equal to no-fault canonical control. Not exhaustive and not an allocator-wide guarantee (ordinary scalar new only). No fault coverage yet for maximum world or multiple active projects; whole-world image resource cost remains open. Explicit command revalidates priority/tile/kit, not the exact previously previewed overload magnitude. Direct solid occupancy, coupled thermal and natural-stair modes excluded; wall/ordinary floor/platform destruction paths implemented but not independently physically qualified. Existing dependent topology failure and immediate gravity may affect other structures/entities. No persistent activation or automatic tick scheduling; no overload-specific history event type. New native exports and managed bindings added; dedicated new-symbol DLL consumer/licensed Unity not yet qualified. Old journal/checkpoint layout unchanged, command 206 needs feature 222 to replay.

At observation 4/23 v5.6 workflows successful, 5 running, 14 queued, no reported failures. Stage514 48510580012 and full Windows Stage496 48510580072 queued. Local git hostname resolution failed; compilation evidence is from CI. Targeted cross-platform validated, cumulative and licensed Unity not claimed. This documentation-only follow-up preserves qualified production blobs.

Next v5.7: finish cumulative and additive ABI qualification; qualify ordinary wall/floor/platform overload failure, active project and maximum-world transaction resource/fault bounds; then design bounded opt-in automatic scheduling with journaled activation and deterministic per-tick failure budget, retaining default behavior. Do not enable unconstrained cascade or silently broaden excluded modes.
