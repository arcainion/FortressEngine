# FE-001 / A02.1 — Internal canonical identity and command contract

**Status:** scoped research handoff accepted; original C++ engineering begun.

**Baseline:** 61d41c256502e3b6a919ac7b2e8f4dc5fffb3274 (RBX-002), native ABI 1 / feature 228, native series v0.35.8d.4d.2i.67.

**Owner approval recorded:** 23 December 2026 (Australia/Brisbane).

## RE-100 closure decision

The project owner explicitly accepted the scoped RE-100 research handoff and evidence classifications, including outstanding knowledge and qualification gaps, approved closure of the numbered RE-001–RE-100 roadmap, and authorized FE-001 implementation, compilation, qualification, commit and push. This closes the research roadmap only. The master index accounts for 97 mechanical records and three handoff deliverables, including 55 identified topics, 42 unknown earlier topics and 74 unavailable earlier qualification artifacts. The outstanding engineering and release qualification remain open. No native-game mechanical equivalence or full decompilation established. The following original engine contract is an incremental design, independent of any proprietary binary.

## Scope and implemented contracts

- New internal header: src/coordinator/canonical_command.h. Type-tagged world, settlement and actor IDs carry nonzero scope, value, generation; request IDs use their own scope/value namespace. A read/write in-memory identity authority supports binding, generation advancement (checked overflow), retirement and stale/cross-kind checks. Rebinding an already bound or retired identity value is rejected; identities in different kind namespaces are distinct.
- Checked logical clock: unsigned 64-bit tick (zero valid), explicit phase enum (intake/proposal/arbitration/validation/commit/observation/snapshot) and nonzero 64-bit sequence. Order is numeric tuple (tick, phase, sequence); explicit next-tick and next-sequence helpers return empty on overflow. No implicit rollover.
- V1 typed command envelope uses a separate request ID, clock, actor and variant payload with a typed target. ObserveWorld and InspectSettlement are synthetic contract fixtures; **no actual game effect is dispatched**. Scope checks and type-specific decoding prevent cross-kind reference use.
- Canonical batch ordering: validate and bound to 4,096 envelopes, numeric logical key then request scope/value, full wire as deterministic tie-break. Sorting is not admission or transactional batch execution. A repeated clock key is rejected for a new request, regardless of tie-break.
- Single-writer ReceiptLog: accept new valid current-identity requests in strictly increasing key order up to 4,096 entries. Identical retry returns original receipt even after identity retirement/generation change; conflicting duplicate ID rejects; stale identity, invalid scope/key, nonmonotonic key and full log reject without changing committed snapshot. Prior request IDs are checked before current-identity/time/capacity checks after structural envelope validation. Each accepted request produces a stable 1-based ordinal, not a game action receipt.
- Versioned little-endian encoding is explicit, no native struct layout copy. Restore creates a fresh bounded log, verifies header, version, reserved bytes, count, exact length, each typed envelope, scope, unique request IDs and strict monotonic order. Historical referenced identities need not still be active; a future identity authority migration/persistence and cross-service transaction layer will be separate. No cryptographic integrity or durable receipt guarantee in this slice. Well-formed edits can be accepted structurally; snapshots are not trusted/authenticated inputs.
- All code is opt-in and only compiled by the new contract target/test. The default CTest inventory, production DFWorld library, C ABI structs, existing save envelopes and local tick sequence are unchanged. No change to Unity or Roblox code. CMake option FE_COORDINATOR_QUALIFICATION defaults OFF.

### Wire layout V1

All integers are unsigned little-endian and fixed width.

| Offset | Size | Meaning |
|---:|---:|---|
| 0 | 4 | FEC1 magic |
| 4 | 2 | Version = 1 |
| 6 | 1 | Payload tag: 1 observe world, 2 inspect settlement |
| 7 | 1 | Reserved zero |
| 8 | 8 | Request scope |
| 16 | 8 | Request value |
| 24 | 8 | Logical tick |
| 32 | 1 | Phase |
| 33 | 8 | Sequence |
| 41 | 21 | Actor ref (kind:u8, scope:u64, value:u64, generation:u32) |
| 62 | 21 | Typed target ref in same format |
| 83 | 4 | Marker (zero for observe) |

Receipt snapshot: 20-byte FEL1 header (magic 4, version 2, reserved 2, scope 8, count 4), then exactly count canonical 87-byte envelopes in strict committed order; receipt ordinals reconstituted from position. Capacity 4,096 and max receipt snapshot 356,372 bytes are **prototype contract choices**, not tuned production budgets. The temporary in-memory identity authority is deliberately not persisted by this log. No concurrency, authorization, disk durability, global allocation or actual resource custody promised.

## Local qualification

Rebuilt production shared library with GCC 14.2, C++17, O1, NDEBUG, PIC, hidden visibility; observed byte-for-byte match to the freshly built RE-100 reference library at the same committed source revision (SHA-256 e147e28f7fc51253146928c38f1b5cf386bd9b04832d3e71efdbb23b643f0035). Public header and engine translation unit unchanged. 313 native API exports validated by existing platform probe, ABI 1 feature 228. The probe passed 10,000-tick continuous restore and 100 paired checkpoint cycles covering 20,000 simulated ticks.

| Local check | Outcome |
|---|---|
| Contract GCC release with -Wall -Wextra -Wpedantic -Werror, NDEBUG | 9,515 checks passed; no reliance on assert |
| Contract UBSan, no recovery | Same 9,515 checks passed |
| Numeric ordering | 720/720 permutations; tie-break deterministic |
| Independent Python struct.pack oracle | Exact 281-byte golden snapshot, FNV-1a64 3063d7236793839f (non-cryptographic regression digest) |
| Receipt log capacity | 4,096 accepted, retry/reject/restore verified; all 281 truncations rejected |
| Selected native regressions | 9/9: persistence, replay, scheduling, structural burial survival, connectivity, production recovery, vapor, item lifecycle, environmental telemetry |
| Existing public ABI probe | Passed, 313/313 expected exports, replay and save/restore matched |
| Retained historical native fixtures | 433/433 passed: exact expected replay bytes, canonical restore, and logistics audit |

The complete retained-fixture receipt is preserved in validation/fe001/retained_replay.txt, with the local qualification manifest in validation/fe001/local_qualification.json.

CMake was unavailable in the execution environment, so these local tests were directly built with GCC. The added workflow configures the opt-in target and runs the independent Python oracle, five CTest invocations (four selected native and the contract) and the platform retained-fixture probe on Linux GCC and Windows MSVC. Full configured native CTest, Windows results, Unity licensed runtime and Roblox Studio qualification are **not** claimed by local tests. Existing native platform series gates remain open.

## Reproduce

    python3 validation/fe001/golden_oracle.py
    cmake -S . -B build -DBUILD_TESTING=ON -DFE_COORDINATOR_QUALIFICATION=ON -DFE_PLATFORM_QUALIFICATION=ON
    cmake --build build --target canonical_command_tests persistence_tests replay_tests scheduling_tests structural_burial_survival_tests fortress_platform_probe
    ctest --test-dir build --output-on-failure -R '^(fe001_canonical_command|persistence|replay|scheduling|structural_burial_survival)_tests$'
    ./build/fortress_platform_probe --fixtures validation

For Windows multi-config use --config Release on build, -C Release on CTest and build/Release/fortress_platform_probe.exe. For isolated native-independent GCC test: g++ -std=c++17 -O1 -DNDEBUG -Wall -Wextra -Wpedantic -Werror -Isrc tests/canonical_command.cpp -o canonical_command_tests.

## Next engineering target

FE-002 / A02.2 — canonical domain schema registry, versioned identity authority snapshots, persistent reference validation and migration gates. Preserve FE-001 exact encodings/receipts and legacy native ABI/save fixtures; reject stale, retired, dangling or cross-kind references atomically across snapshot loading. Build a candidate authority plus receipt log, verify coherent scope and committed snapshot, publish only after complete validation. Defer new real game-domain adapters and resource custody to A03. The 4,096 capacities, fixture payloads and simple linear receipt lookup should be reviewed under actual workloads before enabling the coordinator in production.
