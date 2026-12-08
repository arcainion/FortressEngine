# v0.35.8d.4d.2g.4.45 — Persistent mixed-direction terrain access

## Implementation

Opt-in `df_enable_mixed_direction_recovery` (feature 212, envelope 161, command 195). Existing fixed-size project record uses bit 9 as mixed marker, bits 0–3 for upward stages, bits 5–8 for downward stages. Legacy mask 16 remains exclusively downward. The planner charges bounded search operations, validates stage direction and continuous footing, reserves pending vertical capacity, checks exclusive footprint and actual safe intermediate transit, and atomically carves natural directional staircase pairs or horizontal barriers. Pending direction bits advance with the stage record; no public ABI layout changes. Original repair goals are selected using existing physical ownership checks. Search is deterministic and bounded, not globally optimal.

## Executed controlled recovery

| Event | Down/horizontal | Down/horizontal/up |
|---|---:|---:|
| Initial checkpoint | 499 | 499 |
| Project publication | 509 | 509 |
| First physical descent (374) | 527 | 527 |
| Physical horizontal crossing (375) | 538 | 538 |
| Physical ascent (364/460) | — | 600 |
| Original kit 4 reinstalled | 583 | 666 |
| Stair pairs initially | 12 | 12 |
| Stair pairs finally | 13 | 14 |

All intermediate checkpoints canonical; journal replay byte-identical. Existing pair identities retained. The two-stage fixture relocates original kit 4 and prepares two terrain cells before recording. The three-stage fixture additionally relocates kits 5 and 6 and prepares an upper ledge before recording. Only original kit 4 completion is asserted, not complete seven-kit reconstruction, unique route necessity, or natural unmodified disaster geometry.

Physical 16-pair saturation control refuses new mixed search without operations; physical 15-pair checkpoint rejects a pending two-vertical-stage count, permits one. This is a capacity-predicate control, not a mixed route published in that other world. Conflicting direction bits, trailing bits and older-envelope mixed records rejected.

## Fault sweeps

Publication 115; descent carve 705; horizontal carve 690; upward carve 711. Total 2,221 injected allocation rejections, scoped canonical rollback, authoritative logistics and same-world retry. Not a whole-tick atomicity or large-world memory guarantee.

## Qualification

62/537 native cases freshly passed (36 Release, 26 O0); 86/400 independent retained replay fixtures passed; 273 native exports and C/C# signature audit; 39 structures, 274 managed fields; 100 checkpoint cycles, 20,000 paired ticks and 10,000 continuous ticks passed. Synthetic platform auditor 14/14. Windows and Unity not run. Initial fixture geometry failed safety checks and was corrected before recording. Initial grouped probe build lacked opt-in platform target; initial linked build used CTest name instead of sustainability executable. Both corrected and rerun. No interrupted or unsuccessful result counted as a pass. See stage450 release gates and logs.

## Remaining

Pure three-/four-stage descent physical qualification, mixed-stage hazard replacement with pinned original goal under competition, search completeness and fallback fairness, global staircase reservations, multiple workers, large-world rollback cost, full native/replay qualification and platform gates. Next increment v4.46 should implement goal pinning and qualify deeper descent. Series remains open.
