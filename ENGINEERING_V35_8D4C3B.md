# v0.35.8d.4c.3b — Transactional structural iron smelting

Base: v0.35.8d.4c.3a. Native ABI 1; feature 61. Recipe 4 converts one iron ore (2) and one coal (5) into one iron bar (6) after 40 processing ticks. Existing recipes 1–3 retain their old paths. One worker transports inputs sequentially; a workshop reserves both inputs before committing. The inactive input is held in state 13 (stored origin retained if applicable). At ore delivery the ore is staged and the coal becomes the active haul. Neither input is retired until output allocation succeeds. Ordinary hauling cannot reserve held inputs. Collapse, death, evacuation and rescue cancellation reuse the existing drop_haul path; held-source collapse/removal also cancels the transaction. Stored stockpile capacity remains occupied until pickup. The separate held record is indexed spatially but not in available inventory.

Envelope 51 wraps envelope 50, adding a 20-byte framing overhead and 8 bytes per active transaction (workshop tile and held item slot). The inner item record encodes held material as loose/stored, and the outer loader validates and reconstructs state 13 and availability indexes. Existing envelopes reject recipe 4 without this context. Journal commands 76/77 are reused. Unity uses the same ABI, with a recipe-specific feature check. Item state 13 is exposed by df_copy_items (10 still denotes burial).

## Executed validation (Linux Release)

- Missing coal, two competing smelters, sequential staging, checkpoint equality every observed tick, actual workshop collapse during processing, input preservation, excavation and output recovery, two retired inputs and one iron bar, command replay: PASS (84 ticks).
- Stored ore and coal, source capacity retained until respective pickup, held coal source collapse and cancellation, buried checkpoint and excavation occupancy, malformed held slot with recomputed checksum rejected, final conservation and replay: PASS (127 ticks including initial stockpile delivery). Test initializes worker locations before starting the second journal.
- CTest final: kitchen, workshops, stored crafting and smelting 4/4 passed, 0.86s. Initial compatibility build timed out during kitchen; separate retries succeeded. See validation logs.

## Limits

Single fixed two-input recipe, no generic quantity vectors or parallel input carriers. Candidate selection scans available ore/coal sets to locate reachable inputs, unlike bounded rotating probes in single-input crafting; large inventories and fairness remain unqualified. Allocation failure injection, rescue reassignment specifically during smelting, multiple simultaneously active smelters with disjoint inputs, full 89-test suite, standalone shared-library build, Windows and Unity runtime execution remain unqualified. Historical retired records are still append-only. No gameplay claims beyond the controlled tests.
