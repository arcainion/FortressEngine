# v0.35.8d.4d.2i.13 — Saturated multi-project scheduling

**PARENT STAGE584 4/4 PASS / SATURATION QUALIFICATION CANDIDATE / CI PENDING.** Parent 62bc46a8310d69af27955793e148e00c17864c0a; Stage584 run49447329900, Clang job152211774821 and MSVC job152211775056 successful (shortage and overlap). Inherited production remains at 0945af1 with 82/82 accepted workflows.

## Stage585 design
Two 24x24x8 scenarios, four/eight workers, twenty separated independently feasible wall sites, four five-site projects interleaved by spatial ordinal. Priorities 1,200,30,200; explicit activation verifies descending priority and ID tie-break. All twenty physically pending at tick zero; independently demonstrate the old 16-entry scan excludes the final site. Existing fair full ordinal scheduler enabled; no scalable scheduler or new production policy.

Five waves of four shared kits, each released only after the preceding batch physically installs. Every tick checks worker and destination uniqueness, exact project ownership, logistics and physical membership. Record actual per-site first reservation and installation, project first reservation/completion ticks, peak simultaneous workers/projects, distinct workers, held worker ticks and maximum wait/service time. Require exact twenty original supplied kit UIDs installed, all four projects complete within 1800 ticks, actual overlapping project reservations and surviving workers. Public needs provisioning reuses the established Stage563 method; consumable UIDs never confused with kit UIDs. A live first-batch checkpoint clone repeats every subsequent public supply/tick and completion; exact bytes and fresh replay required.

## Scope
Finite closed workload, not an infinite-arrival starvation proof or priority-weighted scheduling claim. Wall-only saturation deliberately isolates scheduling; mixed recipes previously qualified by Stage584. No synthetic workers, prepared needs, direct placement or fabricated reservation. Simultaneous shared staging still deferred. Production, feature227/ABI1/304 exports/envelope173/registry v1-v2/journal211–217 unchanged. No local full-engine compile, runtime results or licensed Unity execution claimed. CI compiles Clang/MSVC and attempts both modes independently.

## Next
If Stage585 passes, design a queued shared-stage ownership model with exclusive active leases and deterministic admission/release; begin isolated registry and codec qualification before integrating physical jobs. Recover any failed Stage585 gate without weakening its criteria.
