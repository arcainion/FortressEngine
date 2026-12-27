# FE-011 / A03.8 — Durable archive publication and hazard-aware native custody

## Baseline and recovery

Parent 41f9f7d5ae3d2753ac4f808d418daf2cb9aa8b80, tree
2eddc00441c84a10ece5608947f5db82198615ca. Of 100 retrieved push
runs, 98 passed and two failed. FE-010 run 52045072670 Linux job
160922626186 passed, Windows job 160922625963 compiled successfully and
passed 16/17 tests; FE-009 recovery run 52045072643 Linux job 160922625779
passed, Windows job 160922626166 compiled and passed 15/16. Both Windows
failures: fe009_unified_native_allocation_tests, exit 0xc0000409.
Dedicated FE-010 archive test passed Windows. The reported exception
does not establish which allocation or source boundary terminated.
The prior missing <string> compilation failure is resolved.

Retain optimized mandatory fault sweep; isolate global replacement
operator new/delete into a separate compilation unit to prevent
cross-function inlining of the throwing injector, and install a
termination receipt with operation, index and fired flag. This is a
candidate harness isolation and diagnostic, not a confirmed MSVC fix.
No failing position excluded. Extend the standalone instrumented
engine test to sampled real allocation failures during inter-world
depart and arrive, comparing byte-identical rejection and exact retry.
No new exported symbols, ABI 1, feature 232.

## Durable archive

DurableArchive accepts pre-provisioned local directories: data objects
and a separate trusted authority directory. Exclusive per-authority
OS file lock serializes readers/writers. FPH1 head is exactly 76 bytes:
magic, LE u64 monotonic revision, SHA256 of FPA1 checkpoint, SHA256
of FPT1 pending tail. Objects are named by hex SHA256 and verified
before reuse/read; retain proofs as immutable objects addressed by the
proof digest inside the associated FPA1 checkpoint. Objects capped
at 256 MiB. File writes use a temporary sibling, flush, then atomic
rename and directory fsync on POSIX; Windows uses FlushFileBuffers
and MoveFileExW with REPLACE_EXISTING and WRITE_THROUGH. Existing
objects are checked; interrupted temporary files are never considered
committed. A failed write, failed barrier or exception returns
indeterminate, including post-publication errors; re-read trusted
head and recover before retrying. Rejected means semantic rejection,
conflict means CAS mismatch, committed means successful barriers.

Genesis independently replays FEP3 before establishing head.
append replays the exact trusted head/tail while locked, invokes one
command, requires exact canonical command/receipt prefix and one
additional command, then independently replays candidate before
publishing successor. No arbitrary tail rollback or fork replacement.
seal verifies the successor against the previous checkpoint and
proof before persisting checkpoint, proof and empty tail, then CAS
publishes the next revision. Caller must not reenter store in command
callback; callback is trusted local code. Old FPA1/FPT1 remain intact.

The head directory is the trusted authority, not an external signed
monotonic register. Protect it from unauthorized edits, rollback
and deletion; an independently retained expected Head can detect a
stale store on recovery. Do not share one object directory across
different authority locks or allow untrusted filesystem namespace
modifications/symlinks. No remote filesystem, hardware power-loss,
adversarial OS, distributed CAS, signatures, or garbage collection
qualification. Windows durability semantics require remote platform
qualification; POSIX tests actually terminate child processes after
each of five seal stages and race two child writers. Windows runs
logical interruption hooks rather than process-kill tests.

## Hazard-aware custody

Share one conservative framing predicate among native profile
exchange, physical ledger and trace adapter. Accept base v11,
geological v12 wrapping v11, populated hydrology v14/v15 (mode 1)
and unrestricted v16 (mode 2), all with v11 inner economy payloads
and bounded hydraulic rows. Native load and byte-equal save/load
validation remain mandatory. Legacy non-profile loose API remains
v11 only. Reject wet or solid sites, active journals, reserved items,
heat/basalt enthalpy, and unsupported thermal/structural wrappers.
No change to save bytes or recipe semantics.
Tests exercise v14/v15/v16 import/extract persistence, actual native
kit conversion in a populated hydrology world, timed trace step,
in-transit delivery rejection on flooded target, cancellation and
subsequent dry delivery, exact material count and water preservation,
authenticated seal/replay and explicit thermal rejection.
Thermal/structural conservation is intentionally not opened.

## Qualification

Evidence under validation/fe011. Direct GCC 14.2 C++17 -O1 -DNDEBUG
shared build (CMake unavailable in local executor); ELF SHA256
57c78df4ce06108bb2890fc7bf1455b7cf2fffe1b817e8d36b22e26d4181a7db.
Dedicated CI repeats existing coordinator suite on GCC and optimized
MSVC, plus durable archive test, independent storage oracle and ABI
audit. UBSan covers test/coordinator translation unit, not native
library. Unity licensed execution is not performed locally.
A03/GATE-2 remains open pending optimized Windows recovery, broader
hazard envelope support, and storage/platform acceptance.

## Next target

FE-012 / A03.9 — Cross-platform archive durability and environmental
production reconciliation. Review FE-011, FE-009, FE-010 Windows
recovery results first; localize any remaining optimized allocation
termination with per-operation receipts and symbolized stacks;
qualify true process interruptions on Windows and storage authority
rollback protection under an independent monotonic head service;
extend narrowly to thermal production with material and thermal-energy
conservation through interrupted operations. Keep A03/GATE-2 open
until required acceptance gates are satisfied.
