# FE-008 / A03.5 — Native production traces, geological custody and archival integrity

## Baseline

Parent `9a7e3c68e92df8dc0796cd8c659483141ae0f169` (tree
`da6ddb8e3fd7b919d678ed60e03c34b3ac075118`).
[FE-007 dedicated qualification](https://github.com/arcainion/FortressEngine/actions/runs/51932780741)
succeeded on Linux GCC and Windows MSVC, including independent golden
oracles, configuration, native build, contracts, ABI and retained replay.
All 100 returned push workflows were successful. The retrieval is bounded
to 100, not an assertion about any additional runs. A03/GATE-2 remains open.

## Native material authority

Five additive ABI exports; ABI 1, feature 230. Native save encoding and
default simulation semantics are unchanged.

- `df_extract_profile_material`, `df_import_profile_material`: allow
  canonical base v11 and geological profile-1 v12 wrapping v11. The FE-005
  loose-material APIs remain v11-only. Journal-active, non-long-horizon,
  unsupported envelopes, wet/blocked/claimed inputs, occupied workshop
  destinations, and oversize images fail closed. Candidate state is
  canonical save/load/save checked before no-throw publication.
- `df_convert_material_batch`: one candidate for 1–64 independent recipe
  units (stone→block, ore+coal→bar, two bars→pickaxe). Validate all
  distinct pre-command physical inputs and destinations; retire all
  inputs, mint a fresh UID per unit, and publish once. An output from
  one unit cannot become another unit's input. No autonomous workshop
  counters are incremented; this is an explicit conversion transaction,
  not time-based production. Return -1 for malformed request/capacity,
  -2 for unavailable resources/envelope, -3 for internal failure.
  Caller outputs are not written on failure.
- FEI1/FEP1/FEP2 physical custody/production accept the qualified
  geological envelope through the profile APIs, with unchanged framing.
  FEP2 retains the existing independently staged per-unit command history;
  the new native multi-unit batch API is separately qualified and is not
  yet a single grouped FEP2 provenance command.

## Authoritative native production trace

`df_step_production_trace` performs one native tick on a canonical
candidate. `df_cancel_production_trace` cancels an exact construction
recipe/site on a candidate. The transient observer is installed only
during those operations; no pointer or trace is serialized in the world.

Events are ordered by native tick and command-local sequence and include
recipe, site, stable UID, before/after material, reservation state, worker,
destination and paired UID where applicable. Kind 1=claim, 2=phase,
3=release, 4=completion, 5=consumption. The observer captures transitions
inside `construct` and `release_build`, including both acquisition and
progress for the same UID in one tick. A two-input completion records
the surviving primary and retired secondary. An insufficient output
capacity returns -2 without advancing the world or modifying caller
outputs; oversized or exceptional operations reject without publication.
These events cover the native construction/workshop path, not arbitrary
hauling, nutrition, thermal or structural production.

`NativeProductionTrace` (opt-in internal coordinator) stores a canonical
native baseline, up to 4096 step/cancel commands, 65536 ordered events,
a canonical final native checkpoint, and CRC32. Each command is limited to
8192 events. Cold restore reruns every command using the actual native
trace APIs and compares every field plus exact final bytes. UID epochs
count every traced transition, including sub-tick transitions, survive
cold restore, and reject stale cancellation tokens. Tokens are scoped
to the segment; an unobserved baseline claim cannot be authorized.
This does not replace the older FEP2 endpoint-observation ledger.

FET1 encoding (little-endian): magic 'FET1', version u32=1,
baseline byte length, final byte length, command count, event count (u32
each), baseline bytes, command records (five i32 words: op, recipe, x,y,z;
u32 event count; 15-word event rows), final bytes, CRC32. Op=1 step
(all other command arguments zero), op=2 cancel. Native images are
limited to 8 MiB each. Historical native save bytes are not rewritten.

## External archival integrity

`validation/fe008/archive_chain.py` independently checks the FET1 framing
and adjacent final/start native checkpoint byte equality. The SHA-256
chain domain-separates each segment, binds predecessor digest, ordinal,
length and exact bytes. Verification requires an externally retained
trusted head. A manifest alone cannot establish authenticity; this
tool is not a signature service or a replacement for native FET1 replay.
All segments must be retained to verify complete ancestry.

## Qualification

Local GCC 14.2, optimized native ELF SHA-256
`2ad162f08fb13229781a88df4e202548d35b3d9bc3c963e8a7934d1143e34c9c`.
Direct compilation because CMake is unavailable in this environment.
See [local receipts](validation/fe008/local_qualification.json).

- 5592 optimized checks including generated two-segment archive; 5591
  UBSan checks (coordinator/test TU only; native shared library not
  instrumented, archive-output check omitted).
- Mixed recipes on base and geological profiles with fresh UID and
  exact inventory reconciliation; wrong duplicate/late invalid input
  and destination, capacity and unchanged prepublication output checks.
  64-unit conversion from 128 inputs, 64 fresh outputs, 65-unit rejection.
- Geological FEI1 transfer and FEP2 fresh conversion with cold restoration.
- Actual smelting completes at tick 119 with two-input provenance and
  differential native bytes at every observed tick. Two reservations
  released on cancellation, restored token parity, stale token rejection.
- Same UID transitions 0→5→6 in the same tick and epoch=2, with simulated
  allocation failure at the coordinator's prepublication boundary.
- 4096-command trace saturation and full cold replay; truncation and
  resealed modified event rejection.
- Independent two-segment archive verification rejects reorder, truncation,
  repeated segment, corruption and a resealed/rehashed forgery against
  the retained trusted head.
- FE-001–007 and six selected native regressions pass, all 320 native
  exports, 41 C/C# structures, 295 managed fields, ABI smoke and all
  433 historical fixtures pass. Licensed Unity execution not performed.

Dedicated `fe008-native-production.yml` repeats contracts, historical
native replays and archive verification on Linux and Windows. Its results
must be checked before declaring cross-platform qualification.

## Recommended next engineering target

**FE-009 / A03.6 — Unified native production receipts and continuous
reservation authority.** Review FE-008 Actions first. Integrate the
authoritative trace and grouped native conversion receipts into the
canonical FEP2 successor while preserving legacy replay semantics,
carry claim epochs safely across segments under a trusted archive
anchor, expand physical recipe/envelope coverage only with dedicated
native conservation and interruption tests, approach the 4096 enrolled
identity/receipt limits under sustained transfers and production,
and add native allocator-failure injection across candidate mutation
and publication. The current native batch, trace and archive mechanisms
are scoped foundations rather than a closed end-to-end production gate.
