# v0.35.8d.4d.2g.4.47 — Deep pure descent and dormant-goal retry

## Production increment

Opt-in `df_enable_deep_descent_recovery` (feature 214, envelope 163, journal command 197) requires pinned-goal recovery and no active terrain project. The new envelope adds no payload bytes relative to 162. For original material below the worker by at least three levels, the new policy performs a bounded pure descent attempt before mixed search, respecting the remaining global 4,096 terrain search budget and available natural staircase capacity. The legacy minimum depth remains two, and historical checkpoint policies are unchanged. The reverse-frontier predicate in the new mode also requires the remote landing and kit tile to be valid dry-path destinations: a dry search can start below a solid overhead cell but cannot enter it, so a forward-only source search previously admitted a one-way recovery. No public structure layout changes. This policy is not a globally optimal planner; the additional search can consume fallback budget.

## Actual executed scenarios

Controlled baseline from stage448 prepared an isolated lower ledge and relocated original kit 4 before recording. The initial three-stage attempt carved all three pairs but failed hauling: the remote endpoint had a solid overhead cell. A separate pinned-mode attempt selected a four-stage mixed detour instead of the available three pure descents. The new policy rejects the roofed endpoint and selects three distinct supported columns with a clear remote landing. The four-stage case additionally prepares a higher platform, an existing ordinary staircase to the original bank and a relocated worker before recording; no worker relocation after recording.

| Event | Three-stage | Four-stage | Dormant retry |
|---|---:|---:|---:|
| Initial publication | 509 | 509 | 509 |
| Dormant after final barrier heat | — | — | 510 |
| Autonomous retry after cooling | — | — | 519 |
| Physical descent 1 | 527 (374) | 521 (457) | 536 (374) |
| Physical descent 2 | 540 (280) | 534 (374) | 549 (280) |
| Physical descent 3 | 614 (185) | 547 (280) | 673 (185) |
| Physical descent 4 | — | 669 (185) | — |
| Original kit 4 installed, pin released | 663 | 722 | 722 |

All prior natural pair identities retained. Four-stage case ends at 16/16 natural pair capacity, three-stage cases at 15/16. Independent physical capacity controls test rejection above 13 existing pairs for a 3-stage plan, and above 12 for a 4-stage plan. Canonical checkpoint every tick, invalid face/pin records rejected, journal command with invalid argument rejected, authoritative logistics and byte-identical replay verified. Heating and cooling are explicit recorded external interventions. A blocked route preserves a dormant pin, then autonomously retries after hazard removal. Scoped rollback: 188 publication allocation failures, 739 fourth-carve allocation failures, one activation journal allocation failure; canonical bytes and same-world retries passed. No whole-tick rollback or large-world guarantee.

## Qualification

Clang Release -O1 -DNDEBUG: production shared library and five new native CTest cases passed. Four older natural-access cases rebuilt with Clang -O0 -DNDEBUG and passed; the capacity-frontier case was interrupted and remains unqualified (its exact version assertion was updated to 214). 9/544 fresh native passes, one interrupted, 534 not executed. 90/404 selected independent shared-library replay triples passed. 275 exports, 39 public structures and 274 managed fields audited; native ABI consumer passed 100 checkpoint cycles, 20,000 paired ticks and 10,000 continuous ticks. Synthetic platform auditor 14/14; Windows/MSVC and licensed Unity NOT RUN. Grouped build interrupted after the test target; shared library built separately. Consumer build initially lacked FE_PLATFORM_QUALIFICATION, corrected and passed. See stage452 release-gates and logs.

## Remaining / next closure target

Genuinely competing viable original repair routes remain open. The retained disaster's later repair claims use destroyed staging cells, so merely moving their kits does not create independent viable goals. Construct a second independently supported repair frontier, confirm both routes from the same post-hazard worker origin, and qualify pin preservation versus an unpinned control. Then address permanent obstruction fairness, global capacity allocation, concurrent workers, memory/latency and complete native/replay/platform qualification. Do not expand into the 5-series before scoped closure approval.
