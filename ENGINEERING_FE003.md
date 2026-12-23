# FE-003 / A02.3 — Deterministic RNG namespaces, logical time and replay

## Scope and baseline

Original FortressEngine opt-in coordinator infrastructure following the scoped
RE-100 handoff. Verified remote master parent:
`19ce9da8e5c6811360ebcdd2530bd06a6c72a1d3`.
All 95 push-associated FE-002 workflows passed, including the
[dedicated Linux GCC and Windows MSVC qualification](https://github.com/arcainion/FortressEngine/actions/runs/51205746170).
FE-001 FEC1/FEL1 and FE-002 FES1/FES2 encodings are unchanged. The native game
simulation and public ABI remain unmodified.

## Deterministic temporal contract

`SimulationState` owns the FE-002 domain authority, the immutable-in-execution
scope and seed, explicit logical frontier and RNG counters. A new accepted
command must have a strictly greater (tick, phase, sequence) key than the
frontier, in addition to all FE-001 identity and ledger admission checks.
Receipt duplicates and conflicts are resolved before the frontier check;
identical retries return their original receipt without time or RNG consumption.
An explicit monotonic clock advance creates a barrier: the next new command
must exceed it. Sequence zero, invalid phases, equal/regressive keys,
sequence overflow, tick overflow and phase overflow never advance state.
Phase advancement resets sequence to one, while tick advancement resets phase
to intake and sequence to one. No implicit wall-clock dependency or tick wrap.

The two existing contract-only commands consume one target draw and one issuer
behaviour draw on acceptance. Execute stages a copy of the authority and stream
map, validates both draws and performs nonthrowing publication of all three
components (ledger, RNG, time). Failed admission, a saturated second stream,
counter exhaustion or an exception preparing private state leaves the original
unchanged. Samples are diagnostics of first acceptance only; duplicate receipt
replay returns the original receipt but no second sample or draw.
No simulation effects or production journal additions are claimed.

## RNG algorithm and namespace registry

Each stream is independently addressed by (scope, seed, namespace, persistent
entity value, issued generation). The namespace implies the entity type:
geography=1/world, climate=2/world, economy=3/settlement, behaviour=4/actor.
A new generation begins its own stream; old generation counters persist even
after retirement. New draws require a current identity; read-only historical
counter inspection and restore require issued identity history. A stream
stores the number consumed, not mutable implementation-specific RNG state.

Algorithm ID 1 uses a SplitMix64-style finalizer: for unsigned 64-bit x,
`x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9`;
`x = (x ^ (x >> 27)) * 0x94d049bb133111eb`; return `x ^ (x >> 31)`.
All operations are modulo 2^64. Start with the mixer of seed XOR
0x46452d524e472d31, then mix the preceding value XOR each of scope, namespace,
entity value and generation, in that order. A zero-based index i returns the
mixer of that result plus 0x9e3779b97f4a7c15 times (i+1).
Counter maximum (2^64-1) is saturation, not another draw. This is a
reproducibility contract, not a cryptographic RNG or statistical-quality claim.
No raw C++ object bytes, process hash, platform RNG or floating point is used.

Explicit standalone `draw` calls are supported for current typed entities,
including non-command climate streams. They consume only their own stream,
do not advance the logical clock, and must be replayed in the same stream order
by the caller. They are not ledger entries. Independent streams may be
interleaved without changing their individual sequences; global simulation
event scheduling and replay of arbitrary effects belong to later milestones.
Streams are capped at 4096, with no implicit eviction. This and the fixed
namespace set are scoped design choices, not production scaling guarantees.

## FES3 canonical checkpoint

Every integer is little-endian. The wrapper stores exact canonical FES2 bytes
plus clock and deterministic RNG history. New writes use FES3; FE-002's writer
remains FES2. Header (54 bytes):

| Offset | Field |
|---:|---|
| 0 | Magic FES3 (4 bytes) |
| 4 | Format version u16 = 3 |
| 6 | RNG algorithm u16 = 1 |
| 8 | Scope u64 |
| 16 | Seed u64 |
| 24 | Clock present u8 (0 or 1) |
| 25 | Phase u8 |
| 26 | Tick u64 |
| 34 | Sequence u64 |
| 42 | Pre-bootstrap legacy receipt count u32 |
| 46 | Inner checkpoint byte length u32 |
| 50 | Stream row count u32 |

When absent, all clock fields are zero. Otherwise clock is valid and no lower
than the latest receipt. Next comes the canonical FES2 image, exactly as emitted
by FE-002; nested FES1 is rejected as a noncanonical alternate representation.
Stream rows are 21 bytes (namespace u8, value u64, generation u32, consumed
count u64), strictly sorted by (namespace, value, generation); no zero
counts or unknown, unissued identities are accepted. Scope and kind are
implied by the outer scope and namespace. A four-byte IEEE CRC-32 covers all
previous bytes. The outer and inner checksums are both validated. The maximum
wrapper size is 708718 bytes by declared capacities (not a native memory budget).

FES1 and FES2 migration is explicit: `SimulationState::migrate(legacy, seed)`
preserves the exact authority, normalizes the nesting to FES2, initializes
the frontier to the latest committed receipt (or absent for an empty log),
and sets counters to empty. Old checkpoints contain no RNG or independent
clock history, so no past draws are invented. The legacy receipt count records
that bootstrap boundary. Post-bootstrap receipts must have corresponding
stream counters at least as large as the mandatory command draws; explicit
draws can increase them further. This is a necessary consistency check, not
proof of arbitrary historical interleaving. Standalone FEL1 is not migratable.

Restore validates framing, bounded counts, CRC, inner canonical bytes, scope,
clock frontier, ordering, namespace/generation validity, positive counters and
the post-bootstrap receipt coverage; publication is a nonthrowing move from a
fully validated candidate. Scope-mismatched loads are rejected. The seed is
part of persistent state and is restored with the checkpoint. Canonical digest
is FNV-1a64 of the complete FES3 bytes including the CRC. These checks and
digest are not authentication, anti-rollback or protection against deliberate
well-formed rewrites (including legacy-boundary rewrites).

## Qualification and boundaries

The independent Python integer/struct oracle builds 150 RNG vectors, the
541-byte migrated checkpoint and 799-byte continued checkpoint, and a
21,113-byte 240-command replay checkpoint with final FNV-1a64
`9ed16bad5aa3a04a`. The C++ suite matches them and compares each step of a
240-command paired replay with 35 cold restorations, duplicate retries,
clock/counter exhaustion, namespace isolation, generation history and
combined stream/receipt saturation. It rejects all truncations, single-bit
mutations and explicitly resealed structural/semantic defects without
altering the destination. The previous tests and native fixture probe are
rerun; exact local result receipts are in `validation/fe003/local_qualification.json`
and `validation/fe003/retained_replay.txt`.

Reproduce the oracle and the scoped coordinator suite:

```sh
python3 validation/fe003/golden_oracle.py
cmake -S . -B build -DBUILD_TESTING=ON -DFE_COORDINATOR_QUALIFICATION=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target canonical_command_tests persistent_identity_tests deterministic_simulation_tests
ctest --test-dir build --output-on-failure -R '^fe00[123]_.*_tests$'
```

Local qualification uses direct GCC C++17 compilation (CMake unavailable
locally); the new dedicated GitHub Actions workflow repeats the scoped tests,
oracles and retained native fixture probe with CMake on GCC and MSVC.
Production runtime integration, native RNG replacement, file durability,
full causal/event journals, cross-world ownership, allocation-failure injection,
parallel scheduling and production-scale performance remain open. Candidate
copying is a bounded, correctness-oriented implementation and is not qualified
for the production tick hot path. The FE-003 new workflow must pass before
cross-platform qualification is claimed. A02/GATE-1 is scoped to this
independent coordinator foundation, not to full production simulation replay.
