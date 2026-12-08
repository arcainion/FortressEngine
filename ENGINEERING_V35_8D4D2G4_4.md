# v0.35.8d.4d.2g.4.4 — Explicit bridge salvage and physical bank recovery

**4_SERIES_EXPLICIT_SALVAGE_AND_BANK_RECOVERY_TARGETED_VALIDATED / SERIES_OPEN.** Feature 177, ABI 1, envelope 126, journal 159. New `df_salvage_bridge_segment` preserves original site and kit identity using existing destroyed-surface persistence; legacy command 128 retains permanent abandonment semantics. Spare-kit regression now passes under explicit salvage; actual thermal bank-column loss and autonomous reconstruction passed. Fresh Linux 70/408, 0 failures, 338 not run; 311/311 distinct replays in two batches (199 before timeout, 112 on retry). Windows/Unity NOT_RUN. See `ENGINEERING_V35_8D4D2G4_4.md` and `validation/stage409/release-gates.json`. Next: carrying/installation interruption and original-kit reservation under competing jobs.

---

## Production and API

The new explicit salvage command retains the construction workshop mapping and destroyed-surface kit record, releases the original item via the existing physical salvage operation, and leaves plan intent unchanged. It rejects unregistered/non-completed segments, occupied targets, and hazardous targets under the established demolition policy. Journal command 159 records the operation. It reuses existing checkpoint envelopes 124–126. Legacy deconstruction and explicit abandonment remain unchanged. A full DFWorld backup protects the explicit command, with existing copy-on-write terrain/thermal/navigation pages and reserved scanner/access capacities; allocation rejection restores the world by nonthrowing move assignment. Maximum-world salvage performance is not qualified.

## Executed acceptance

- Original competing-kit scenario: physical salvage retains UID 1 while retired, later reactivation and lower-level recovery reinstall UID 1, spare UID 9 remains unconsumed, all eight original deck kits remain accounted for. Tick 591. The unchanged legacy removal is checked on a cloned control; explicit abandonment is checked separately.
- Actual thermal destruction of a built bank column: one failure, original UID 1 recovered and installed, four deck cells remain supported by opposite bank; checkpoint/replay pass at tick 269. Initial attempts used an invalid staging direction and excessive cooling; a later attempt stalled because the salvaged kit blocked its own site. The passing setup uses accessible clearance stockpiles and staircase access plus bounded cooling. No replacement material supplied.
- Explicit salvage allocation sweep: 131 injected rejection positions, unchanged checkpoint/journal, ownership audit, same-world retry, canonical restoration and invalid journal operands rejected. Prior 67 bridge rejection cases rerun.
- 18 bridge-specific tests and 52 linked native regressions pass. Full native suite not run. Native ABI smoke 237 exports, 30,000 ticks, 100 checkpoint cycles. All 311 retained paths matched byte-for-byte across two runs; first full invocation timed out at 199 passing paths, continuation executed remaining 112 on identical binary. The native/managed audit verified 237 signatures, 39 layouts, 274 fields; 14 synthetic platform evidence tests pass. No Windows or Unity execution.

## Next engineering target

Qualify original-kit protection under competing construction jobs; actual interruption while carrying and installing bridge material, recovery and replacement assignment; autonomous access for inaccessible salvage; reconstruction of both lost supports and industrial transport across independently damaged spans. Keep existing limits, compatibility and 3d closure. The scoped bank recovery test does not establish reconstruction of arbitrary natural banks or support creation from nothing.
