# FE-002 / A02.2 — Canonical domain schema and persistent identity

## Scope and prerequisite

Original FortressEngine coordinator infrastructure, following the scoped RE-100 research handoff.
Baseline remote master: `0a75329c8b2ab23076ee7893b1c0a97da7bc05c5`.
FE-001's [dedicated qualification](https://github.com/arcainion/FortressEngine/actions/runs/51178503078)
completed successfully on GCC/Linux and MSVC/Windows. All 94 push-associated
workflow runs returned success when reviewed before this iteration.

FE-002 extends the **opt-in** C++17 coordinator contract, not the production
DFWorld engine or its public ABI. The command and receipt byte formats (FEC1,
FEL1) remain unchanged.

## Authority and schemas

- Static domain registry: world, settlement and actor (domain version 1).
- Static reference slot registry: settlement-to-world and actor-to-home-settlement
  (slot version 1). Every live reference is scope-, kind-, ID- and generation-checked.
- Authority owns the immutable nonzero scope, per-kind persistent identifiers,
  active/retired binding state, inclusive issued generation ranges, typed live
  reference edges and historical FE-001 receipts.
- Allocation is monotonic above the largest recorded value of the requested kind,
  including retired IDs. Explicit binding can seed unused identifiers. Retired
  identifiers cannot be rebound; invalid IDs, capacity and integer exhaustion
  are rejected without wraparound. Generations advance one at a time.
- Retirement or generation advance is rejected while the identity participates
  in a live reference. Callers must explicitly remove or redirect the edges.
  There is no implicit repair or cascade deletion.
- FE-001 identical historical retries resolve to their recorded receipts even
  after referenced identities advance generation or retire. Restored historical
  command references must denote issued generations of an existing binding,
  rather than merely plausible IDs.

## Canonical checkpoint format

All integers are little-endian; no C++ memory layout is serialized.

| Component | FES1 (migration input) | FES2 (current writer) |
|---|---|---|
| Header | 28 bytes | 28 bytes |
| Identity row | 18 bytes | 20 bytes |
| Live-reference row | 43 bytes | 45 bytes |
| Receipt section | Exact FEL1 snapshot | Exact FEL1 snapshot |
| Trailer | IEEE CRC-32, 4 bytes | IEEE CRC-32, 4 bytes |

Header: magic (4 bytes), format version (u16), reserved zero (u16), scope
(u64), identity count (u32), reference count (u32), receipt-section byte length
(u32). Magic and version must agree.

FES2 identity row: kind (u8), state (u8; active=1, retired=2), domain schema
version (u16), value (u64), first issued generation (u32), current/last issued
generation (u32). FES1 omits the domain version, implying version 1. Identity
rows are strictly ordered by (kind, value).

A reference endpoint is kind (u8), scope (u64), value (u64), generation (u32).
FES2 live-reference row: owner endpoint (21 bytes), slot (u8), slot schema
version (u16), target endpoint (21 bytes). FES1 omits the slot version,
implying version 1. Rows are strictly ordered by (owner kind, owner value, slot).
Both endpoints must be current and obey the registry.

The nested FEL1 scope must match the checkpoint scope. Its canonical encoding,
ordering, unique command IDs and historical references are independently
validated. CRC-32 covers every preceding byte, including the embedded FEL1 section.

Each contract bounds identity, live-reference and receipt counts at 4096.
Under the present slot registry, the maximum populated reference count with
at least one target-only world is 4095. A fully populated test with 4096
identities, 4095 references and 4096 receipts produces 622599 bytes. Limits
are scoped engineering choices, not production entity capacity claims.

## Migration and failure guarantees

FES1 is a **synthetic complete checkpoint migration contract introduced in
this iteration**, not an asserted historical native game save or FE-001 feature.
The independent Python oracle generates both formats from the same semantic
fixture. Reading FES1 implies schema version 1 for each row; new writes always
emit FES2. No tombstones, generations, references or receipt history are
fabricated. A standalone FE-001 FEL1 receipt log cannot be safely promoted to a
complete identity checkpoint and is rejected.

Unknown versions, duplicate or unordered keys, malformed framing, invalid row
states, bad CRCs, foreign scopes, dangling/stale/wrong-kind references and
impossible historical receipts are rejected. Load builds and validates an
isolated candidate before committing with a nonthrowing move assignment.
Failure, including an allocation exception during preparation, leaves the
destination logically unchanged; allocation failures are not injected in this
qualification.

This is a single-writer in-memory contract. CRC is accidental-corruption
detection, not authentication, authorization or anti-rollback. Production save
integration, file/transaction durability, full domain schemas, authoritative
native ID reconciliation, cross-world transactions, dynamic schema registration,
future-version migrations and bounded-memory production design remain open.

## Qualification

Run the independent oracle from the repository root:

```sh
python3 validation/fe002/golden_oracle.py
```

Opt-in CMake targets and CTest selection:

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DFE_COORDINATOR_QUALIFICATION=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --target canonical_command_tests persistent_identity_tests
ctest --test-dir build --output-on-failure -R '^(fe001_canonical_command|fe002_persistent_identity)_tests$'
```

Local qualification used GCC 14.2, direct C++17 compilation (CMake unavailable
in this execution environment), optimized tests with active checks and an
additional undefined-behavior sanitizer run. See
[`local_qualification.json`](validation/fe002/local_qualification.json) and
[`retained_replay.txt`](validation/fe002/retained_replay.txt).

- Independent golden V1 (471 bytes) and V2 (483 bytes) exact migration.
- FE-001: 9515 checks and 720 ordering permutations.
- FE-002: 18204 checks in each of optimized and UBSan builds.
- 954 truncations, 954 one-bit changes and 32 explicit semantic/framing defects
  rejected; prior state retained.
- Combined full authority/reference/receipt capacity run; byte-identical restoration.
- Nine native regression executables passed.
- ABI smoke: 313 native exports; continuous 10000 ticks; 100 paired checkpoint
  cycles, 20000 simulated ticks; 433/433 retained replay fixtures.
- Production GCC shared-library SHA-256 is unchanged from the FE-001 baseline.
  No public header, engine source or native save-format changes.

The new scoped GitHub Actions workflow repeats the golden oracle, CMake
configuration, coordinator tests, selected native regressions and retained
fixture probe on Linux GCC and Windows MSVC. Its result must be reviewed against
the published FE-002 revision before claiming cross-platform qualification.
